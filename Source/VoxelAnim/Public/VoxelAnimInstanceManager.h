// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "VoxelAnimInstanceManager.generated.h"

class UVoxelMeshComponent;

UINTERFACE(MinimalAPI, BlueprintType)
class UVoxelAnimInstanceManager : public UInterface
{
	GENERATED_BODY()
};

class VOXELANIM_API IVoxelAnimInstanceManager
{
	GENERATED_BODY()

public:
	virtual AActor* GetOwningActor() const = 0;
	virtual UVoxelMeshComponent* GetVoxelMeshComponent() const = 0;
};
