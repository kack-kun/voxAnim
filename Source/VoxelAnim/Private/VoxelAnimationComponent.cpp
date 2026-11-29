// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimationComponent.h"

#include "VoxelAnimAssets.h"
#include "VoxelAnimGraphInstance.h"
#include "VoxelAnimPlayer.h"
#include "VoxelMeshComponent.h"
#include "Engine/World.h"

UVoxelAnimationComponent::UVoxelAnimationComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UVoxelAnimationComponent::OnRegister()
{
	Super::OnRegister();
	ResolveRenderComponent();
	LinkRenderComponent();
}

void UVoxelAnimationComponent::BeginPlay()
{
	Super::BeginPlay();
	ResolveRenderComponent();

	if (!RenderComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("Voxel animation component '%s' has no voxel mesh component."), *GetName());
		return;
	}

	LinkRenderComponent();

	if (!AnimInstanceClass && RenderComponent->AnimGraphClass)
	{
		AnimInstanceClass = RenderComponent->AnimGraphClass;
		UE_LOG(LogTemp, Warning,
			TEXT("Voxel mesh '%s' uses the deprecated AnimGraphClass property; move it to the Voxel Animation component."),
			*RenderComponent->GetName());
	}

	InitializeRuntime();
}

void UVoxelAnimationComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Player)
	{
		Player->StopVoxelAnimation();
	}

	if (LinkedRenderComponent.IsValid() && LinkedRenderComponent->GetAnimationComponent() == this)
	{
		LinkedRenderComponent->SetAnimationComponent(nullptr);
	}
	LinkedRenderComponent.Reset();

	Super::EndPlay(EndPlayReason);
}

void UVoxelAnimationComponent::SetAnimInstanceClass(TSubclassOf<UVoxelAnimGraphInstance> InClass)
{
	if (AnimInstanceClass == InClass)
	{
		return;
	}

	AnimInstanceClass = InClass;
	AnimInstance = nullptr;
	Player = nullptr;
	bPlayerInitialized = false;
	bDirectPlaybackOverride = false;

	if (UWorld* World = GetWorld(); World && World->IsGameWorld())
	{
		InitializeRuntime();
	}
}

void UVoxelAnimationComponent::SetRenderComponent(UVoxelMeshComponent* InRenderComponent)
{
	if (RenderComponent == InRenderComponent)
	{
		LinkRenderComponent();
		return;
	}

	RenderComponent = InRenderComponent;
	LinkRenderComponent();

	if (UWorld* World = GetWorld(); World && World->IsGameWorld())
	{
		InitializeRuntime();
	}
}

bool UVoxelAnimationComponent::PlayVoxelAnimationSequence(
	UVoxelAnimSequence* Sequence,
	bool bLoop,
	float PlayRate,
	float StartTime)
{
	if (!Sequence || Sequence->GetNumberOfFrames() <= 0 || Sequence->GetTotalDuration() <= 0.0f)
	{
		return false;
	}

	ResolveRenderComponent();
	if (!RenderComponent)
	{
		UE_LOG(LogTemp, Error, TEXT("Voxel animation component '%s' cannot play a sequence without a voxel mesh component."), *GetName());
		return false;
	}

	if (!Player || !bPlayerInitialized)
	{
		InitializePlayer(false);
	}

	if (!Player || !Player->PlayVoxelAnimationSequence(Sequence, bLoop, PlayRate, StartTime))
	{
		return false;
	}

	bDirectPlaybackOverride = true;
	SetComponentTickEnabled(true);
	return true;
}

void UVoxelAnimationComponent::StopVoxelAnimation()
{
	if (Player)
	{
		Player->StopVoxelAnimation();
	}

	bDirectPlaybackOverride = false;
	if (!AnimInstance && RenderComponent)
	{
		RenderComponent->ClearVoxelPose();
	}
	SetComponentTickEnabled(AnimInstance != nullptr || (bDirectPlaybackOverride && Player != nullptr));
}

void UVoxelAnimationComponent::PauseVoxelAnimation()
{
	if (Player && bDirectPlaybackOverride)
	{
		Player->PauseVoxelAnimation();
	}
}

void UVoxelAnimationComponent::ResumeVoxelAnimation()
{
	if (Player && bDirectPlaybackOverride)
	{
		Player->ResumeVoxelAnimation();
	}
}

void UVoxelAnimationComponent::SetVoxelAnimationPlayRate(float PlayRate)
{
	if (Player && bDirectPlaybackOverride)
	{
		Player->SetVoxelAnimationPlayRate(PlayRate);
	}
}

UVoxelAnimSequence* UVoxelAnimationComponent::GetCurrentVoxelSequence() const
{
	if (bDirectPlaybackOverride && Player)
	{
		return Player->GetCurrentVoxelSequence();
	}

	return AnimInstance ? AnimInstance->GetCurrentSequence() : nullptr;
}

int32 UVoxelAnimationComponent::GetCurrentFrameIndex() const
{
	if (bDirectPlaybackOverride && Player)
	{
		return Player->GetCurrentFrameIndex();
	}

	return AnimInstance ? AnimInstance->GetCurrentFrameIndex() : INDEX_NONE;
}

float UVoxelAnimationComponent::GetPlaybackTime() const
{
	if (bDirectPlaybackOverride && Player)
	{
		return Player->PlaybackTime;
	}

	return AnimInstance ? AnimInstance->GetPlaybackTime() : 0.0f;
}

float UVoxelAnimationComponent::GetVoxelAnimationProgress() const
{
	if (bDirectPlaybackOverride && Player)
	{
		return Player->GetVoxelAnimationProgress();
	}

	const UVoxelAnimSequence* Sequence = AnimInstance ? AnimInstance->GetCurrentSequence() : nullptr;
	return Sequence && Sequence->GetTotalDuration() > 0.0f
		? FMath::Clamp(GetPlaybackTime() / Sequence->GetTotalDuration(), 0.0f, 1.0f)
		: 0.0f;
}

float UVoxelAnimationComponent::GetVoxelAnimationTimeRemaining() const
{
	if (bDirectPlaybackOverride && Player)
	{
		return Player->GetVoxelAnimationTimeRemaining();
	}

	const UVoxelAnimSequence* Sequence = AnimInstance ? AnimInstance->GetCurrentSequence() : nullptr;
	if (!Sequence)
	{
		return 0.0f;
	}

	const float PlaybackTime = GetPlaybackTime();
	return FMath::Max(0.0f, Sequence->GetTotalDuration() - PlaybackTime);
}

AActor* UVoxelAnimationComponent::GetOwningActor() const
{
	return GetOwner();
}

UVoxelMeshComponent* UVoxelAnimationComponent::GetVoxelMeshComponent() const
{
	return RenderComponent;
}

void UVoxelAnimationComponent::TickComponent(
	float DeltaTime,
	ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!RenderComponent)
	{
		ResolveRenderComponent();
	}

	if (!RenderComponent)
	{
		SetComponentTickEnabled(false);
		return;
	}

	if (AnimInstance)
	{
		AnimInstance->TickAnimation(DeltaTime);
	}

	if (Player && (bDirectPlaybackOverride || !AnimInstance))
	{
		Player->TickAnimation(DeltaTime);
	}

	ApplyCurrentPose();
}

#if WITH_EDITOR
void UVoxelAnimationComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (!PropertyChangedEvent.Property)
	{
		return;
	}

	const FName PropertyName = PropertyChangedEvent.Property->GetFName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimationComponent, RenderComponent))
	{
		ResolveRenderComponent();
		LinkRenderComponent();
	}
	else if (PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimationComponent, AnimInstanceClass))
	{
		if (UWorld* World = GetWorld(); World && World->IsGameWorld())
		{
			InitializeRuntime();
		}
	}
}
#endif

void UVoxelAnimationComponent::ResolveRenderComponent()
{
	if (RenderComponent || !GetOwner())
	{
		return;
	}

	TArray<UVoxelMeshComponent*> MeshComponents;
	GetOwner()->GetComponents<UVoxelMeshComponent>(MeshComponents);
	if (MeshComponents.Num() == 1)
	{
		RenderComponent = MeshComponents[0];
		LinkRenderComponent();
	}
	else if (MeshComponents.Num() > 1)
	{
		UE_LOG(LogTemp, Error,
			TEXT("Voxel animation component '%s' has multiple voxel meshes; assign its Voxel Mesh Component property."),
			*GetName());
	}
}

void UVoxelAnimationComponent::LinkRenderComponent()
{
	if (LinkedRenderComponent.IsValid() && LinkedRenderComponent.Get() != RenderComponent)
	{
		if (LinkedRenderComponent->GetAnimationComponent() == this)
		{
			LinkedRenderComponent->SetAnimationComponent(nullptr);
		}
		LinkedRenderComponent.Reset();
	}

	if (RenderComponent)
	{
		if (GetOwner() && RenderComponent->GetOwner() != GetOwner())
		{
			UE_LOG(LogTemp, Error,
				TEXT("Voxel animation component '%s' can only use a mesh owned by the same actor."),
				*GetName());
			return;
		}

		RenderComponent->SetAnimationComponent(this);
		LinkedRenderComponent = RenderComponent;
	}
}

void UVoxelAnimationComponent::InitializeRuntime()
{
	SetComponentTickEnabled(false);
	ResolveRenderComponent();
	if (!RenderComponent)
	{
		return;
	}

	LinkRenderComponent();
	if (!LinkedRenderComponent.IsValid())
	{
		return;
	}
	AnimInstance = nullptr;
	Player = nullptr;
	bPlayerInitialized = false;
	bDirectPlaybackOverride = false;

	if (AnimInstanceClass)
	{
		UClass* GraphClass = AnimInstanceClass.Get();
		if (!GraphClass || !GraphClass->IsChildOf(UVoxelAnimGraphInstance::StaticClass()))
		{
			UE_LOG(LogTemp, Error, TEXT("Voxel animation component '%s' has an invalid AnimInstanceClass."), *GetName());
			RenderComponent->ClearVoxelPose();
			return;
		}

		AnimInstance = NewObject<UVoxelAnimGraphInstance>(this, GraphClass);
		if (!AnimInstance)
		{
			UE_LOG(LogTemp, Error, TEXT("Voxel animation component '%s' could not create its AnimGraph instance."), *GetName());
			RenderComponent->ClearVoxelPose();
			return;
		}

		if (!AnimInstance->DefaultSequence && RenderComponent->AnimationSequence)
		{
			AnimInstance->DefaultSequence = RenderComponent->AnimationSequence;
			AnimInstance->bDefaultLoop = RenderComponent->bLoopAnimation;
		}

		AnimInstance->Initialize(this);
		if (!AnimInstance->IsInitialized())
		{
			AnimInstance = nullptr;
			RenderComponent->ClearVoxelPose();
			return;
		}
	}
	else if (RenderComponent->AnimationSequence)
	{
		InitializePlayer(true);
	}
	else
	{
		RenderComponent->ClearVoxelPose();
	}

	SetComponentTickEnabled(AnimInstance != nullptr || Player != nullptr);
}

void UVoxelAnimationComponent::InitializePlayer(bool bStartDefaultSequence)
{
	if (!RenderComponent)
	{
		return;
	}

	if (bStartDefaultSequence
		&& (!RenderComponent->AnimationSequence
			|| RenderComponent->AnimationSequence->GetNumberOfFrames() <= 0
			|| RenderComponent->AnimationSequence->GetTotalDuration() <= 0.0f))
	{
		UE_LOG(LogTemp, Error,
			TEXT("Voxel animation component '%s' cannot start its invalid default sequence."),
			*GetName());
		return;
	}

	Player = NewObject<UVoxelAnimPlayer>(this);
	if (!Player)
	{
		UE_LOG(LogTemp, Error, TEXT("Voxel animation component '%s' could not create its sequence player."), *GetName());
		return;
	}

	if (bStartDefaultSequence)
	{
		Player->DefaultSequence = RenderComponent->AnimationSequence;
		Player->bDefaultLoop = RenderComponent->bLoopAnimation;
	}

	Player->Initialize(RenderComponent);
	bPlayerInitialized = true;
	bDirectPlaybackOverride = bStartDefaultSequence && Player->GetCurrentVoxelSequence() != nullptr;
}

void UVoxelAnimationComponent::ApplyCurrentPose()
{
	const FVoxelPose* Pose = nullptr;
	const FVoxelAnimDataSource* Data = nullptr;

	if (bDirectPlaybackOverride && Player)
	{
		if (Player->GetCurrentPose(Pose, Data) && Data)
		{
			const UVoxelAnimSequence* Sequence = Player->GetCurrentVoxelSequence();
			RenderComponent->SetVoxelPose(
				*Pose,
				Data->Palette,
				RenderComponent->VoxelScale,
				nullptr,
				Sequence ? Sequence->AnimDataTransform : FTransform::Identity);
		}
		else
		{
			RenderComponent->ClearVoxelPose();
		}
		return;
	}

	if (AnimInstance && AnimInstance->GetCurrentPose(Pose, Data) && Data)
	{
		const UVoxelAnimSequence* Sequence = AnimInstance->GetCurrentSequence();
		RenderComponent->SetVoxelPose(
			*Pose,
			Data->Palette,
			RenderComponent->VoxelScale,
			nullptr,
			Sequence ? Sequence->AnimDataTransform : FTransform::Identity);

		const FVoxelAnimPlaybackData& PlaybackData = AnimInstance->GetPlaybackData();
		AnimInstance->UpdateActiveSockets(PlaybackData);
		AnimInstance->DispatchSequenceEvents(PlaybackData);
		AnimInstance->DispatchDurationEvents(PlaybackData);
		return;
	}

	RenderComponent->ClearVoxelPose();
}
