// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Factories/BlueprintFactory.h"
#include "Misc/AssetCategoryPath.h"
#include "VoxelActorBlueprintFactory.generated.h"

UCLASS()
class UVoxelActorBlueprintFactory : public UBlueprintFactory
{
	GENERATED_BODY()

public:
	UVoxelActorBlueprintFactory(const FObjectInitializer& ObjectInitializer);

	virtual FText GetDisplayName() const override;
	virtual uint32 GetMenuCategories() const override;
	virtual TArray<FAssetCategoryPath> GetAssetMenuPathsForCategory(FName InCategory) const override;

	static void SetVoxelAnimAssetCategory(uint32 InCategory);
};
