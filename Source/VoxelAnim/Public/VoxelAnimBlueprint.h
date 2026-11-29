// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/Blueprint.h"
#include "VoxelAnimBlueprint.generated.h"

class UEdGraph;

/**
 * Asset that compiles into a UVoxelAnimGeneratedClass and drives a
 * UVoxelAnimGraphInstance at runtime.
 */
UCLASS(Blueprintable)
class VOXELANIM_API UVoxelAnimBlueprint : public UBlueprint
{
	GENERATED_BODY()

public:
	UVoxelAnimBlueprint(const FObjectInitializer& ObjectInitializer);

#if WITH_EDITORONLY_DATA
	/** Animation graph evaluated by the generated class. */
	UPROPERTY()
	TObjectPtr<UEdGraph> AnimationGraph = nullptr;
#endif

#if WITH_EDITOR
	virtual UClass* GetBlueprintClass() const override;
	virtual bool SupportedByDefaultBlueprintFactory() const override { return false; }
#endif
};
