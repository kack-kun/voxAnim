// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraph.h"
#include "VoxelAnimStateGraph.generated.h"

class UVoxelAnimStateMachineGraphNode_State;

/**
 * Sub-graph that authors the animation content of a single state.
 *
 * The graph owns an "Output Animation" node whose Result pin is the final pose
 * of the state. It is created by UVoxelAnimStateMachineGraphNode_State and
 * registered as a child of the state machine graph.
 */
UCLASS()
class VOXELEDITOR_API UVoxelAnimStateGraph : public UEdGraph
{
	GENERATED_BODY()

public:
	UVoxelAnimStateGraph(const FObjectInitializer& ObjectInitializer);

	/** Output Animation node of this state graph. */
	UPROPERTY()
	TObjectPtr<UEdGraphNode> OutputNode = nullptr;

	/** State node that owns this graph. */
	UPROPERTY()
	TObjectPtr<UVoxelAnimStateMachineGraphNode_State> OwnerStateNode = nullptr;
};
