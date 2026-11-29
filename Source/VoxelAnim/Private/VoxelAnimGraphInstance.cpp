// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimGraphInstance.h"

#include "VoxelAnimAssets.h"
#include "VoxelAnimGeneratedClass.h"
#include "VoxelAnimNode_Sink.h"
#include "VoxelMeshComponent.h"

UWorld* UVoxelAnimGraphInstance::GetWorld() const
{
	if (IVoxelAnimInstanceManager* ManagerInterface = Manager.GetInterface())
	{
		if (AActor* OwningActor = ManagerInterface->GetOwningActor())
		{
			return OwningActor->GetWorld();
		}
	}

	return MeshComponent ? MeshComponent->GetWorld() : nullptr;
}

void UVoxelAnimGraphInstance::Initialize(UObject* InManager)
{
	Manager.SetObject(InManager);
	Manager.SetInterface(InManager ? Cast<IVoxelAnimInstanceManager>(InManager) : nullptr);
	MeshComponent = Manager.GetInterface()
		? Manager->GetVoxelMeshComponent()
		: Cast<UVoxelMeshComponent>(InManager);
	RootNode = nullptr;
	bHasInitialized = false;
	Player.Reset();

	UVoxelAnimGeneratedClass* AnimClass = Cast<UVoxelAnimGeneratedClass>(GetClass());
	if (!AnimClass)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Voxel animation graph instance '%s' does not use a VoxelAnimGeneratedClass."),
			*GetName());
		return;
	}

	RootNode = AnimClass->GetRootNode(this);
	if (!RootNode)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Voxel animation graph instance '%s' could not find its output sink node."),
			*GetName());
		return;
	}

	FVoxelAnimNodeInitContext Context;
	Context.Instance = this;
	Context.AnimClass = AnimClass;
	OnVoxelAnimationInitialized();
	RootNode->Initialize(Context);

	bHasInitialized = true;
}

void UVoxelAnimGraphInstance::TickAnimation(float DeltaTime)
{
	if (!bHasInitialized || !RootNode)
	{
		return;
	}

	FVoxelAnimNodeUpdateContext Context;
	Context.Instance = this;
	Context.DeltaTime = DeltaTime;
	RootNode->Update(Context);

	FVoxelAnimPlaybackData PlaybackData;
	RootNode->Evaluate(PlaybackData);
	Player.SetPlaybackData(PlaybackData);

	OnVoxelAnimationUpdate(DeltaTime);
}

UVoxelAnimSequence* UVoxelAnimGraphInstance::GetCurrentSequence() const
{
	const FVoxelAnimPlaybackEntry* Entry = GetPrimaryPlaybackEntry();
	return Entry ? Entry->Sequence.Get() : nullptr;
}

int32 UVoxelAnimGraphInstance::GetCurrentFrameIndex() const
{
	return Player.GetCurrentFrameIndex();
}

float UVoxelAnimGraphInstance::GetPlaybackTime() const
{
	const FVoxelAnimPlaybackEntry* Entry = GetPrimaryPlaybackEntry();
	return Entry ? Entry->PlaybackTime : 0.0f;
}

const FVoxelAnimPlaybackEntry* UVoxelAnimGraphInstance::GetPrimaryPlaybackEntry() const
{
	return Player.GetPrimaryEntry();
}

bool UVoxelAnimGraphInstance::GetCurrentPose(const FVoxelPose*& OutPose, const FVoxelAnimDataSource*& OutData) const
{
	OutPose = Player.GetCurrentPose(OutData);
	return OutPose != nullptr;
}

bool UVoxelAnimGraphInstance::HandleSequenceEvent(FName EventName, float PlaybackTime)
{
	UFunction* Function = FindFunction(EventName);
	if (!Function)
	{
		return false;
	}

	const int32 ParmsSize = FMath::Max<int32>(Function->ParmsSize, 1);
	uint8* Parms = static_cast<uint8*>(FMemory_Alloca(ParmsSize));
	FMemory::Memzero(Parms, ParmsSize);
	FMemory::Memcpy(reinterpret_cast<void*>(Parms), &PlaybackTime, sizeof(float));

	ProcessEvent(Function, Parms);

	for (TFieldIterator<FProperty> It(Function); It; ++It)
	{
		if (It->HasAnyPropertyFlags(CPF_ReturnParm))
		{
			if (const FBoolProperty* BoolProperty = CastField<FBoolProperty>(*It))
			{
				return BoolProperty->GetPropertyValue_InContainer(Parms);
			}

			return false;
		}
	}

	return false;
}

void UVoxelAnimGraphInstance::DispatchSequenceEvents(const FVoxelAnimPlaybackData& PlaybackData)
{
	const FVoxelAnimPlaybackEntry* Entry = PlaybackData.GetPrimaryEntry();
	if (!Entry || !Entry->Sequence)
	{
		return;
	}

	UVoxelAnimSequence* Sequence = Entry->Sequence.Get();
	if (!Sequence)
	{
		return;
	}

	if (Sequence != LastNotifiedSequence)
	{
		LastNotifiedSequence = Sequence;
		LastPlaybackTime = -1.0f;
	}

	const float PrevTime = LastPlaybackTime;
	LastPlaybackTime = Entry->PlaybackTime;

	const float Now = Entry->PlaybackTime;
	const bool bLooping = Entry->bLooping;
	const bool bForward = Now > PrevTime;
	const bool bReverse = Now < PrevTime;
	const bool bLooped = bLooping && bReverse;

	for (const FVoxelSequenceNotify& Notify : Sequence->Notifies)
	{
		bool bDue = false;
		if (bForward)
		{
			bDue = Notify.Time > PrevTime && Notify.Time <= Now;
		}
		else if (bReverse)
		{
			// While looping the playback wraps and the notify window restarts after the previous pass.
			// While playing backwards the notify window moves from high to low playback times.
			bDue = bLooped ? (Notify.Time > PrevTime || Notify.Time <= Now) : (Notify.Time >= Now && Notify.Time < PrevTime);
		}

		if (bDue)
		{
			HandleSequenceEvent(Notify.NotifyName, Notify.Time);
		}
	}
}

void UVoxelAnimGraphInstance::UpdateActiveSockets(const FVoxelAnimPlaybackData& PlaybackData)
{
	ActiveSocketNames.Reset();
	ActiveSocketTransforms.Reset();

	const FVoxelAnimPlaybackEntry* Entry = PlaybackData.GetPrimaryEntry();
	if (!Entry || !Entry->Sequence)
	{
		return;
	}

	const UVoxelAnimSequence* Sequence = Entry->Sequence.Get();
	if (!Sequence)
	{
		return;
	}

	const int32 FrameIndex = Sequence->GetFrameIndexAtTime(Entry->PlaybackTime);
	for (const FVoxelSequenceSocket& Socket : Sequence->Sockets)
	{
		FTransform SocketTransform;
		if (Sequence->GetSocketTransformAtFrame(Socket.SocketName, FrameIndex, SocketTransform))
		{
			ActiveSocketNames.Add(Socket.SocketName);
			ActiveSocketTransforms.Add(SocketTransform);
		}
	}
}

void UVoxelAnimGraphInstance::DispatchDurationEvents(const FVoxelAnimPlaybackData& PlaybackData)
{
	const FVoxelAnimPlaybackEntry* Entry = PlaybackData.GetPrimaryEntry();
	if (!Entry || !Entry->Sequence)
	{
		return;
	}

	UVoxelAnimSequence* Sequence = Entry->Sequence.Get();
	if (!Sequence)
	{
		return;
	}

	if (Sequence != LastDurationNotifiedSequence)
	{
		LastDurationNotifiedSequence = Sequence;
		LastDurationPlaybackTime = -1.0f;
	}

	const float PrevTime = LastDurationPlaybackTime;
	LastDurationPlaybackTime = Entry->PlaybackTime;

	const float Now = Entry->PlaybackTime;
	const bool bLooping = Entry->bLooping;
	const float Duration = Sequence->GetTotalDuration();

	// Begin: a freshly active sequence starts its duration notifies (first
	// evaluation of a sequence resets the window, which is detected below).
	if (PrevTime < 0.0f)
	{
		HandleSequenceEvent(FName(TEXT("OnBegin")), Now);
	}

	// Tick: fire while the sequence is active and playback advances.
	if (Now > PrevTime)
	{
		HandleSequenceEvent(FName(TEXT("OnTick")), Now);
	}

	// End: a non-looping sequence that reached its end closes its duration notifies.
	if (!bLooping && Now >= Duration)
	{
		HandleSequenceEvent(FName(TEXT("OnEnd")), Now);
	}
}
