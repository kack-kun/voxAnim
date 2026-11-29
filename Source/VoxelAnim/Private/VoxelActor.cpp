// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelActor.h"

#include "VoxelAnimationComponent.h"
#include "VoxelMeshComponent.h"
#include "Components/SceneComponent.h"

AVoxelActor::AVoxelActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	USceneComponent* SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	VoxelMeshComponent = CreateDefaultSubobject<UVoxelMeshComponent>(TEXT("VoxelMesh"));
	VoxelMeshComponent->SetupAttachment(SceneRoot);

	AnimationComponent = CreateDefaultSubobject<UVoxelAnimationComponent>(TEXT("VoxelAnimation"));
	AnimationComponent->SetRenderComponent(VoxelMeshComponent);
}
