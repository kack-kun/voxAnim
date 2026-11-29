// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#include "VoxelAnimBlueprint.h"

#include "VoxelAnimGeneratedClass.h"

UVoxelAnimBlueprint::UVoxelAnimBlueprint(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

#if WITH_EDITOR
UClass* UVoxelAnimBlueprint::GetBlueprintClass() const
{
	return UVoxelAnimGeneratedClass::StaticClass();
}
#endif