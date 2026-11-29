// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "Factories/BlueprintFactory.h"
#include "Misc/AssetCategoryPath.h"
#include "VoxelCharacterBlueprintFactory.generated.h"

UCLASS()
class UVoxelCharacterBlueprintFactory : public UBlueprintFactory
{
	GENERATED_BODY()

public:
	UVoxelCharacterBlueprintFactory(const FObjectInitializer& ObjectInitializer);

	virtual FText GetDisplayName() const override;
	virtual uint32 GetMenuCategories() const override;
	virtual TArray<FAssetCategoryPath> GetAssetMenuPathsForCategory(FName InCategory) const override;

	static void SetVoxelAnimAssetCategory(uint32 InCategory);
};
