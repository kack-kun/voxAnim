// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraph.h"
#include "VoxelAnimGraph.generated.h"

/**
 * Custom EdGraph for the main Voxel Animation Graph.
 * This graph holds the top-level animation logic (Sink, PlaySequence, StateMachine nodes).
 */
UCLASS()
class VOXELEDITOR_API UVoxelAnimGraph : public UEdGraph
{
	GENERATED_BODY()

public:
	UVoxelAnimGraph(const FObjectInitializer& ObjectInitializer);
};