// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "VoxelAnimBlueprintFactory.generated.h"

/**
 * Creates Voxel Animation Blueprint assets with a default Sink + PlaySequence graph.
 */
UCLASS()
class UVoxelAnimBlueprintFactory : public UFactory
{
	GENERATED_BODY()

public:
	UVoxelAnimBlueprintFactory(const FObjectInitializer& ObjectInitializer);

	//~ Begin UFactory Interface
	virtual UObject* FactoryCreateNew(
		UClass* Class,
		UObject* InParent,
		FName Name,
		EObjectFlags Flags,
		UObject* Context,
		FFeedbackContext* Warn) override;
	//~ End UFactory Interface
};
