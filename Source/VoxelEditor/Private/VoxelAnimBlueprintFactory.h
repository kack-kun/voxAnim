// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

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
