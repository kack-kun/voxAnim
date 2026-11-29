// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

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