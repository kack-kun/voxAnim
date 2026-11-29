// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#include "VoxelCharacterBlueprintFactory.h"

#include "VoxelCharacter.h"

#define LOCTEXT_NAMESPACE "VoxelCharacterBlueprintFactory"

namespace
{
	uint32 VoxelAnimAssetCategory = 0;
	const FName VoxelAnimAssetCategoryName(TEXT("VoxelAnim"));
}

UVoxelCharacterBlueprintFactory::UVoxelCharacterBlueprintFactory(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bCreateNew = true;
	bEditAfterNew = true;
	bSkipClassPicker = true;
	BlueprintType = BPTYPE_Normal;
	ParentClass = AVoxelCharacter::StaticClass();
	SupportedClass = UBlueprint::StaticClass();
}

FText UVoxelCharacterBlueprintFactory::GetDisplayName() const
{
	return LOCTEXT("VoxelCharacterBlueprintName", "Voxel Character");
}

uint32 UVoxelCharacterBlueprintFactory::GetMenuCategories() const
{
	return VoxelAnimAssetCategory;
}

TArray<FAssetCategoryPath> UVoxelCharacterBlueprintFactory::GetAssetMenuPathsForCategory(FName InCategory) const
{
	if (InCategory == VoxelAnimAssetCategoryName)
	{
		return { FAssetCategoryPath(LOCTEXT("VoxelAnimCategory", "VoxelAnim")) };
	}

	return {};
}

void UVoxelCharacterBlueprintFactory::SetVoxelAnimAssetCategory(uint32 InCategory)
{
	VoxelAnimAssetCategory = InCategory;
}

#undef LOCTEXT_NAMESPACE
