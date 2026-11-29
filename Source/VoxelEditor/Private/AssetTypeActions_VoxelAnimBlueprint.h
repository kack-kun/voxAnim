// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "AssetTypeActions_Base.h"

/**
 * Content Browser actions for Voxel Animation Blueprint assets.
 */
class FAssetTypeActions_VoxelAnimBlueprint : public FAssetTypeActions_Base
{
public:
	explicit FAssetTypeActions_VoxelAnimBlueprint(uint32 InAssetCategory);

	//~ Begin FAssetTypeActions_Base Interface
	virtual FText GetName() const override;
	virtual UClass* GetSupportedClass() const override;
	virtual FColor GetTypeColor() const override;
	virtual uint32 GetCategories() override;
	virtual void OpenAssetEditor(
		const TArray<UObject*>& InObjects,
		TSharedPtr<IToolkitHost> EditWithinLevelEditor) override;
	//~ End FAssetTypeActions_Base Interface

private:
	uint32 AssetCategory;
};
