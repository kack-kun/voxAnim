// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "VoxelCharacter.generated.h"

class UVoxelAnimationComponent;
class UVoxelMeshComponent;

UCLASS(BlueprintType, Blueprintable)
class VOXELANIM_API AVoxelCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AVoxelCharacter(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Voxel", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UVoxelMeshComponent> VoxelMeshComponent = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Voxel", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UVoxelAnimationComponent> AnimationComponent = nullptr;

	UFUNCTION(BlueprintPure, Category = "Voxel")
	UVoxelMeshComponent* GetVoxelMeshComponent() const { return VoxelMeshComponent; }

	UFUNCTION(BlueprintPure, Category = "Voxel")
	UVoxelAnimationComponent* GetVoxelAnimationComponent() const { return AnimationComponent; }
};
