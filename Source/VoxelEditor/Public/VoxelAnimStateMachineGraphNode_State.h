// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimStateMachineGraphNode_Base.h"
#include "VoxelAnimStateMachineGraphNode_State.generated.h"

class UVoxelAnimStateGraph;
class UVoxelAnimStateGraphNode_Output;

/**
 * Animation state of a state machine graph.
 *
 * Each state owns a content graph (BoundGraph) whose Output Animation node
 * receives the pose played while the state is active. The state also stores the
 * optional UFunction callbacks invoked on enter and exit.
 */
UCLASS(Meta = (DisplayName = "Animation State"))
class VOXELEDITOR_API UVoxelAnimStateMachineGraphNode_State : public UVoxelAnimStateMachineGraphNode_Base
{
	GENERATED_BODY()

public:
	UVoxelAnimStateMachineGraphNode_State(const FObjectInitializer& ObjectInitializer);

	/** Name of the state, also used as the transition jump target. */
	UPROPERTY(EditAnywhere, Category = "State")
	FName StateName = NAME_None;

	/** Stable index used when baking; not derived from the node position. */
	UPROPERTY(VisibleAnywhere, Category = "State")
	int32 StateIndex = INDEX_NONE;

	/** Optional UFunction invoked when the state is entered. */
	UPROPERTY(EditAnywhere, Category = "State")
	FName OnEnterFunctionName = NAME_None;

	/** Optional UFunction invoked when the state is exited. */
	UPROPERTY(EditAnywhere, Category = "State")
	FName OnExitFunctionName = NAME_None;

	/** Content graph of the state. */
	UPROPERTY()
	TObjectPtr<UVoxelAnimStateGraph> BoundGraph = nullptr;

	// UEdGraphNode interface
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
	virtual void AllocateDefaultPins() override;
	virtual void PostPlacedNewNode() override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void DestroyNode() override;
	virtual void OnRenameNode(const FString& NewName) override;
	virtual UObject* GetJumpTargetForDoubleClick() const override;
	virtual bool CanJumpToDefinition() const override;
	virtual void JumpToDefinition() const override;
	virtual TArray<UEdGraph*> GetSubGraphs() const override;

	/** Creates the content graph if it does not exist yet. */
	void EnsureBoundGraph();

	/** Output Animation node of the content graph, or null. */
	UVoxelAnimStateGraphNode_Output* GetOutputNode() const;

	/** True for conduit nodes, which have no content graph. */
	virtual bool IsConduit() const { return false; }

	/** True for jump nodes, which have no content graph. */
	virtual bool IsJump() const { return false; }

protected:
	/** Whether PostPlacedNewNode should create a content graph. */
	virtual bool ShouldCreateBoundGraph() const { return true; }

	/** Generates a state name that is unique inside the state machine graph. */
	void GenerateUniqueStateName();
};
