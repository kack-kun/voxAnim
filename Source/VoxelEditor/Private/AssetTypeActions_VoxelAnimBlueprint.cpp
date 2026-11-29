// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#include "AssetTypeActions_VoxelAnimBlueprint.h"

#include "VoxelAnimBlueprint.h"
#include "BlueprintEditorModule.h"
#include "Modules/ModuleManager.h"

#define LOCTEXT_NAMESPACE "AssetTypeActions_VoxelAnimBlueprint"

FAssetTypeActions_VoxelAnimBlueprint::FAssetTypeActions_VoxelAnimBlueprint(uint32 InAssetCategory)
	: AssetCategory(InAssetCategory)
{
}

FText FAssetTypeActions_VoxelAnimBlueprint::GetName() const
{
	return LOCTEXT("VoxelAnimBlueprintName", "Voxel Animation Blueprint");
}

UClass* FAssetTypeActions_VoxelAnimBlueprint::GetSupportedClass() const
{
	return UVoxelAnimBlueprint::StaticClass();
}

FColor FAssetTypeActions_VoxelAnimBlueprint::GetTypeColor() const
{
	return FColor(110, 90, 210);
}

uint32 FAssetTypeActions_VoxelAnimBlueprint::GetCategories()
{
	return AssetCategory;
}

void FAssetTypeActions_VoxelAnimBlueprint::OpenAssetEditor(
	const TArray<UObject*>& InObjects,
	TSharedPtr<IToolkitHost> EditWithinLevelEditor)
{
	const EToolkitMode::Type Mode = EditWithinLevelEditor.IsValid()
		? EToolkitMode::WorldCentric
		: EToolkitMode::Standalone;

	FBlueprintEditorModule& BlueprintEditorModule =
		FModuleManager::LoadModuleChecked<FBlueprintEditorModule>(TEXT("Kismet"));

	for (UObject* Object : InObjects)
	{
		if (UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Object))
		{
			BlueprintEditorModule.CreateBlueprintEditor(Mode, EditWithinLevelEditor, Blueprint, false);
		}
	}
}

#undef LOCTEXT_NAMESPACE
