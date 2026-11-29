// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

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
