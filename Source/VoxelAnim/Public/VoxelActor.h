// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "VoxelActor.generated.h"

class UVoxelAnimationComponent;
class UVoxelMeshComponent;

UCLASS(BlueprintType, Blueprintable, meta = (DisplayName = "Voxel Actor"))
class VOXELANIM_API AVoxelActor : public AActor
{
	GENERATED_BODY()

public:
	AVoxelActor(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Voxel", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UVoxelMeshComponent> VoxelMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Voxel", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UVoxelAnimationComponent> AnimationComponent = nullptr;

	UFUNCTION(BlueprintPure, Category = "Voxel")
	UVoxelMeshComponent* GetVoxelMeshComponent() const { return VoxelMeshComponent; }

	UFUNCTION(BlueprintPure, Category = "Voxel")
	UVoxelAnimationComponent* GetVoxelAnimationComponent() const { return AnimationComponent; }
};
