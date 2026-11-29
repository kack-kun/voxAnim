// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraph.h"
#include "VoxelAnimTransitionGraph.generated.h"

class UVoxelAnimStateMachineGraphNode_Transition;

/**
 * Sub-graph that authors the rule of a single transition.
 *
 * The graph owns a Result node whose boolean pin decides whether the
 * transition can be taken. It is created by
 * UVoxelAnimStateMachineGraphNode_Transition and registered as a child of the
 * state machine graph.
 */
UCLASS()
class VOXELEDITOR_API UVoxelAnimTransitionGraph : public UEdGraph
{
	GENERATED_BODY()

public:
	UVoxelAnimTransitionGraph(const FObjectInitializer& ObjectInitializer);

	/** Result node of this transition graph. */
	UPROPERTY()
	TObjectPtr<UEdGraphNode> ResultNode = nullptr;

	/** Transition node that owns this graph. */
	UPROPERTY()
	TObjectPtr<UVoxelAnimStateMachineGraphNode_Transition> OwnerTransitionNode = nullptr;
};
