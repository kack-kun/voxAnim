// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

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
