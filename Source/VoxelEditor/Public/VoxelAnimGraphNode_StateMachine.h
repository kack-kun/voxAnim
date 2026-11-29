// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimGraphNode_Base.h"
#include "VoxelAnimStateMachine.h"
#include "VoxelAnimNode_StateMachine.h"
#include "VoxelAnimGraphNode_StateMachine.generated.h"

class UVoxelAnimStateMachineGraph;
class UVoxelAnimStateMachineGraphNode_State;

/**
 * Visual node for a State Machine in the Voxel Animation Graph.
 *
 * The node owns a state machine sub-graph where Entry, State, Conduit, Jump and
 * Transition nodes are authored. States and transitions are synchronized into
 * the runtime AnimNode before baking. Legacy per-state pose pins on this node
 * are still supported for direct pose wiring and for the compiler tests.
 */
UCLASS(Meta = (DisplayName = "Vox State Machine"))
class VOXELEDITOR_API UVoxelAnimGraphNode_StateMachine : public UVoxelAnimGraphNode_Base
{
	GENERATED_BODY()

public:
	UVoxelAnimGraphNode_StateMachine(const FObjectInitializer& ObjectInitializer);

	// UEdGraphNode interface
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
	virtual void AllocateDefaultPins() override;
	virtual void ReconstructNode() override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void PostPlacedNewNode() override;
	virtual void DestroyNode() override;
	virtual UObject* GetJumpTargetForDoubleClick() const override;
	virtual bool CanJumpToDefinition() const override;
	virtual void JumpToDefinition() const override;
	virtual TArray<UEdGraph*> GetSubGraphs() const override;

	// Voxel Anim specific
	UEdGraphPin* GetOutputPin() const override;
	UEdGraphPin* GetStateInputPin(int32 StateIndex) const;
	UEdGraphPin* GetStatePin(int32 StateIndex) const { return GetStateInputPin(StateIndex); }
	int32 GetNumStateInputPins() const;
	int32 GetStateIndexForPin(UEdGraphPin* Pin) const;

	// State machine data (baked from the state machine graph)
	// Uses the same structs as runtime for direct baking
	UPROPERTY(EditAnywhere, Category = "State Machine")
	TArray<FVoxelAnimStateMachineState> States;

	UPROPERTY(EditAnywhere, Category = "State Machine")
	TArray<FVoxelAnimStateMachineTransition> Transitions;

	UPROPERTY(EditAnywhere, Category = "State Machine")
	FName InitialState;

	UPROPERTY(EditAnywhere, Category = "State Machine")
	FName DefaultState;

	/** Authored state machine sub-graph. */
	UPROPERTY()
	TObjectPtr<UVoxelAnimStateMachineGraph> StateMachineGraph = nullptr;

	/** Creates the sub-graph on demand and registers it under the parent graph. */
	UVoxelAnimStateMachineGraph* EnsureStateMachineGraph();

	/** Reads the authored sub-graph into AnimNode.StateMachine. */
	void SyncFromStateMachineGraph();

	/** Rebuilds the authored sub-graph from AnimNode.StateMachine. */
	void SyncToStateMachineGraph();

	/** Called by sub-graph nodes after the authored data changes. */
	void OnStateMachineGraphChanged();

	/** State node that bakes to StateIndex, or null. */
	UVoxelAnimStateMachineGraphNode_State* GetStateNode(int32 StateIndex) const;

	/** Runtime node that feeds a state, honouring the legacy state pin first. */
	UVoxelAnimGraphNode_Base* GetLinkedNodeForState(int32 StateIndex) const;

	// Compiler interface
	virtual UScriptStruct* GetFNodeType() const override;
	virtual FVoxelAnimNodeLink* GetLinkForInputPin(UEdGraphPin* Pin) override;
	virtual const FStructProperty* GetFNodeProperty() const override;
	virtual void* GetRuntimeNodeMemory() override;

	// Runtime node data (baked by compiler)
	UPROPERTY(Transient)
	FVoxelAnimNode_StateMachine AnimNode;

	// Helper to rebuild state input pins from States array
	void RebuildStatePins();

protected:
	// Called to create state input pins
	void CreateStateInputPins();

	/** Guards against re-entrant syncs while the graph is being modified. */
	bool bIsSyncingStateMachineGraph = false;
};
