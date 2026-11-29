// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraph.h"
#include "VoxelAnimStateMachineGraph.generated.h"

class UVoxelAnimStateMachineGraphNode_Entry;
class UVoxelAnimGraphNode_StateMachine;

/**
 * Sub-graph that authors the contents of a State Machine node.
 *
 * The graph holds an Entry node, State nodes and Transition nodes. It is
 * owned by the UVoxelAnimGraphNode_StateMachine that created it and is kept
 * in sync with the runtime data baked into that node.
 */
UCLASS()
class VOXELEDITOR_API UVoxelAnimStateMachineGraph : public UEdGraph
{
	GENERATED_BODY()

public:
	UVoxelAnimStateMachineGraph(const FObjectInitializer& ObjectInitializer);

	/** Entry node within the state machine. */
	UPROPERTY()
	TObjectPtr<UVoxelAnimStateMachineGraphNode_Entry> EntryNode = nullptr;

	/** State machine node that owns this graph. */
	UPROPERTY()
	TObjectPtr<UVoxelAnimGraphNode_StateMachine> OwnerStateMachineNode = nullptr;
};
