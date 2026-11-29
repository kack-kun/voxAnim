// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelCharacter.h"

#include "VoxelAnimationComponent.h"
#include "VoxelMeshComponent.h"
#include "Components/CapsuleComponent.h"

AVoxelCharacter::AVoxelCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.DoNotCreateDefaultSubobject(ACharacter::MeshComponentName))
{
	VoxelMeshComponent = CreateDefaultSubobject<UVoxelMeshComponent>(TEXT("VoxelMesh"));
	VoxelMeshComponent->SetupAttachment(GetCapsuleComponent());

	AnimationComponent = CreateDefaultSubobject<UVoxelAnimationComponent>(TEXT("VoxelAnimation"));
	AnimationComponent->SetRenderComponent(VoxelMeshComponent);
}
