// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimationInstance.h"

#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "VoxelAnimAssets.h"
#include "VoxelMeshComponent.h"

UWorld* UVoxelAnimationInstance::GetWorld() const
{
	return MeshComponent ? MeshComponent->GetWorld() : nullptr;
}

void UVoxelAnimationInstance::Initialize(UVoxelMeshComponent* InMeshComponent)
{
	MeshComponent = InMeshComponent;
	CurrentSequence = DefaultSequence;
	bIsLooping = bDefaultLoop;
	PlayRate = FMath::Clamp(DefaultPlayRate, -10.0f, 10.0f);
	PlaybackTime = 0.0f;
	bIsPlaying = CurrentSequence != nullptr;
	bIsPaused = false;

	if (CurrentSequence && PlayRate < 0.0f)
	{
		PlaybackTime = CurrentSequence->GetTotalDuration();
	}

	bHasInitialized = true;
	OnVoxelAnimationInitialized();
	if (CurrentSequence)
	{
		OnSequenceStarted.Broadcast(CurrentSequence, CurrentSequence->GetFName());
	}
}

void UVoxelAnimationInstance::TickAnimation(float DeltaTime)
{
	if (!bHasInitialized || !MeshComponent)
	{
		return;
	}

	OnVoxelAnimationUpdate(DeltaTime);

	if (!bIsPlaying || !CurrentSequence)
	{
		return;
	}

	const float Duration = CurrentSequence->GetTotalDuration();
	if (Duration <= 0.0f)
	{
		UE_LOG(LogTemp, Error, TEXT("Voxel animation instance '%s' has an invalid sequence duration."), *GetName());
		StopVoxelAnimation();
		return;
	}

	const float PreviousTime = PlaybackTime;
	const float NewTime = PlaybackTime + DeltaTime * PlayRate;
	if (bIsLooping)
	{
		PlaybackTime = FMath::Fmod(NewTime, Duration);
		if (PlaybackTime < 0.0f)
		{
			PlaybackTime += Duration;
		}
		DispatchNotifies(PreviousTime, NewTime, Duration);
	}
	else
	{
		PlaybackTime = FMath::Clamp(NewTime, 0.0f, Duration);
		DispatchNotifies(PreviousTime, PlaybackTime, Duration);
		if ((PlayRate >= 0.0f && PlaybackTime >= Duration)
			|| (PlayRate < 0.0f && PlaybackTime <= 0.0f))
		{
			bIsPlaying = false;
			OnSequenceCompleted.Broadcast(CurrentSequence, CurrentSequence->GetFName());
		}
	}
}

bool UVoxelAnimationInstance::PlayVoxelAnimationSequence(UVoxelAnimSequence* Sequence, bool bLoop, float InPlayRate, float StartTime)
{
	if (!Sequence || Sequence->GetNumberOfFrames() <= 0 || Sequence->GetTotalDuration() <= 0.0f)
	{
		return false;
	}

	const bool bSequenceChanged = CurrentSequence != Sequence;
	CurrentSequence = Sequence;
	bIsLooping = bLoop;
	PlayRate = FMath::Clamp(InPlayRate, -10.0f, 10.0f);
	const float InitialTime = StartTime < 0.0f
		? (PlayRate < 0.0f ? Sequence->GetTotalDuration() : 0.0f)
		: StartTime;
	PlaybackTime = FMath::Clamp(InitialTime, 0.0f, Sequence->GetTotalDuration());
	bIsPlaying = true;
	bIsPaused = false;

	if (bSequenceChanged)
	{
		OnSequenceChanged.Broadcast(CurrentSequence, CurrentSequence->GetFName());
	}
	OnSequenceStarted.Broadcast(CurrentSequence, CurrentSequence->GetFName());
	const float NotifyStartTime = PlayRate < 0.0f
		? PlaybackTime + KINDA_SMALL_NUMBER
		: PlaybackTime - KINDA_SMALL_NUMBER;
	DispatchNotifies(NotifyStartTime, PlaybackTime, CurrentSequence->GetTotalDuration());
	return true;
}

void UVoxelAnimationInstance::StopVoxelAnimation()
{
	bIsPlaying = false;
	bIsPaused = false;
	PlaybackTime = 0.0f;
}

void UVoxelAnimationInstance::PauseVoxelAnimation()
{
	bIsPlaying = false;
	bIsPaused = true;
}

void UVoxelAnimationInstance::ResumeVoxelAnimation()
{
	bIsPaused = false;
	bIsPlaying = CurrentSequence != nullptr;
}

void UVoxelAnimationInstance::SetVoxelAnimationPlayRate(float InPlayRate)
{
	PlayRate = FMath::Clamp(InPlayRate, -10.0f, 10.0f);
}

float UVoxelAnimationInstance::GetVoxelAnimationProgress() const
{
	const float Duration = CurrentSequence ? CurrentSequence->GetTotalDuration() : 0.0f;
	return Duration > 0.0f ? FMath::Clamp(PlaybackTime / Duration, 0.0f, 1.0f) : 0.0f;
}

float UVoxelAnimationInstance::GetVoxelAnimationTimeRemaining() const
{
	if (!CurrentSequence)
	{
		return 0.0f;
	}

	const float Duration = CurrentSequence->GetTotalDuration();
	return PlayRate >= 0.0f
		? FMath::Max(0.0f, Duration - PlaybackTime)
		: FMath::Max(0.0f, PlaybackTime);
}

UVoxelAnimSequence* UVoxelAnimationInstance::GetCurrentVoxelSequence() const
{
	return CurrentSequence;
}

AActor* UVoxelAnimationInstance::GetOwningActor() const
{
	return MeshComponent ? MeshComponent->GetOwner() : nullptr;
}

int32 UVoxelAnimationInstance::GetCurrentFrameIndex() const
{
	if (!CurrentSequence)
	{
		return INDEX_NONE;
	}

	return !bIsLooping && PlaybackTime >= CurrentSequence->GetTotalDuration()
		? CurrentSequence->GetNumberOfFrames() - 1
		: CurrentSequence->GetFrameIndexAtTime(PlaybackTime);
}

bool UVoxelAnimationInstance::GetCurrentPose(const FVoxelPose*& OutPose, const FVoxelAnimDataSource*& OutData) const
{
	OutPose = nullptr;
	OutData = nullptr;
	if (!CurrentSequence)
	{
		return false;
	}

	const int32 FrameIndex = GetCurrentFrameIndex();
	OutPose = CurrentSequence->GetPoseAtIndex(FrameIndex);
	OutData = CurrentSequence->GetVoxelData(0);
	return OutPose && OutData;
}

void UVoxelAnimationInstance::DispatchNotifies(float FromTime, float ToTime, float Duration)
{
	if (!CurrentSequence || ToTime == FromTime || Duration <= 0.0f)
	{
		return;
	}

	const bool bForward = ToTime > FromTime;
	for (const FVoxelSequenceNotify& Notify : CurrentSequence->Notifies)
	{
		if (Notify.Time < 0.0f || Notify.Time > Duration)
		{
			continue;
		}

		if (!bIsLooping)
		{
			const bool bCrossed = bForward
				? Notify.Time > FromTime && Notify.Time <= ToTime
				: Notify.Time >= ToTime && Notify.Time < FromTime;
			if (bCrossed)
			{
				DispatchNotify(Notify);
			}
			continue;
		}

		if (bForward)
		{
			const int32 FirstCycle = FMath::FloorToInt((FromTime - Notify.Time) / Duration) + 1;
			const int32 LastCycle = FMath::FloorToInt((ToTime - Notify.Time) / Duration);
			for (int32 Cycle = FirstCycle; Cycle <= LastCycle; ++Cycle)
			{
				const float NotifyTime = Cycle * Duration + Notify.Time;
				if (NotifyTime > FromTime && NotifyTime <= ToTime)
				{
					DispatchNotify(Notify);
				}
			}
		}
		else
		{
			const int32 FirstCycle = FMath::CeilToInt((ToTime - Notify.Time) / Duration);
			const int32 LastCycle = FMath::CeilToInt((FromTime - Notify.Time) / Duration) - 1;
			for (int32 Cycle = LastCycle; Cycle >= FirstCycle; --Cycle)
			{
				const float NotifyTime = Cycle * Duration + Notify.Time;
				if (NotifyTime >= ToTime && NotifyTime < FromTime)
				{
					DispatchNotify(Notify);
				}
			}
		}
	}
}

void UVoxelAnimationInstance::DispatchNotify(const FVoxelSequenceNotify& Notify)
{
	AActor* Owner = GetOwningActor();
	if (Notify.Sound && Owner)
	{
		UGameplayStatics::PlaySoundAtLocation(this, Notify.Sound, Owner->GetActorLocation());
	}

	if (Notify.NiagaraEffect && Owner)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Notify.NiagaraEffect, Owner->GetActorLocation(), Owner->GetActorRotation());
	}

	if (!Notify.NotifyName.IsNone())
	{
		OnVoxelNotify.Broadcast(Notify.NotifyName);
	}
}
