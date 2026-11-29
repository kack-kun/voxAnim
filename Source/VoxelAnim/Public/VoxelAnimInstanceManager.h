// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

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
