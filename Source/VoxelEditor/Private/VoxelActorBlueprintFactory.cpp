// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#include "VoxelActorBlueprintFactory.h"

#include "VoxelActor.h"

#define LOCTEXT_NAMESPACE "VoxelActorBlueprintFactory"

namespace
{
	uint32 VoxelAnimAssetCategory = 0;
	const FName VoxelAnimAssetCategoryName(TEXT("VoxelAnim"));
}

UVoxelActorBlueprintFactory::UVoxelActorBlueprintFactory(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bCreateNew = true;
	bEditAfterNew = true;
	bSkipClassPicker = true;
	BlueprintType = BPTYPE_Normal;
	ParentClass = AVoxelActor::StaticClass();
	SupportedClass = UBlueprint::StaticClass();
}

FText UVoxelActorBlueprintFactory::GetDisplayName() const
{
	return LOCTEXT("VoxelActorBlueprintName", "Voxel Actor");
}

uint32 UVoxelActorBlueprintFactory::GetMenuCategories() const
{
	return VoxelAnimAssetCategory;
}

TArray<FAssetCategoryPath> UVoxelActorBlueprintFactory::GetAssetMenuPathsForCategory(FName InCategory) const
{
	if (InCategory == VoxelAnimAssetCategoryName)
	{
		return { FAssetCategoryPath(LOCTEXT("VoxelAnimCategory", "VoxelAnim")) };
	}

	return {};
}

void UVoxelActorBlueprintFactory::SetVoxelAnimAssetCategory(uint32 InCategory)
{
	VoxelAnimAssetCategory = InCategory;
}

#undef LOCTEXT_NAMESPACE
