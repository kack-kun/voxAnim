// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimStateMachineGraphNode_Base.h"
#include "VoxelAnimStateMachineGraphNode_Transition.generated.h"

class UVoxelAnimStateMachineGraphNode_State;
class UVoxelAnimTransitionGraph;
class UVoxelAnimTransitionGraphNode_Result;

/**
 * Transition between two states of a state machine graph.
 *
 * Each transition owns a rule graph (BoundGraph) whose Result node exposes the
 * boolean condition used by the runtime. The node tooltip mirrors PaperZD by
 * showing the rule in words.
 */
UCLASS(Meta = (DisplayName = "Transition"))
class VOXELEDITOR_API UVoxelAnimStateMachineGraphNode_Transition : public UVoxelAnimStateMachineGraphNode_Base
{
	GENERATED_BODY()

public:
	UVoxelAnimStateMachineGraphNode_Transition(const FObjectInitializer& ObjectInitializer);

	/** Lower value = evaluated first; ties are broken by declaration order. */
	UPROPERTY(EditAnywhere, Category = "Transition")
	int32 Priority = 0;

	/** When true, this transition chains through conduits on the same evaluation. */
	UPROPERTY(EditAnywhere, Category = "Transition")
	bool bIsConduit = false;

	/** Optional UFunction used as the dynamic condition. Takes precedence over the constant. */
	UPROPERTY(EditAnywhere, Category = "Transition")
	FName ConditionFunctionName = NAME_None;

	/** Optional state name used as a jump target. */
	UPROPERTY(EditAnywhere, Category = "Transition")
	FName JumpName = NAME_None;

	/** Rule graph of the transition. */
	UPROPERTY()
	TObjectPtr<UVoxelAnimTransitionGraph> BoundGraph = nullptr;

	// UEdGraphNode interface
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
	virtual void AllocateDefaultPins() override;
	virtual void PostPlacedNewNode() override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual void DestroyNode() override;
	virtual UObject* GetJumpTargetForDoubleClick() const override;
	virtual bool CanJumpToDefinition() const override;
	virtual void JumpToDefinition() const override;
	virtual TArray<UEdGraph*> GetSubGraphs() const override;

	/** Creates the rule graph if it does not exist yet. */
	void EnsureBoundGraph();

	/** Result node of the rule graph, or null. */
	UVoxelAnimTransitionGraphNode_Result* GetResultNode() const;

	/** State connected to the input pin, or null. */
	UVoxelAnimStateMachineGraphNode_State* GetSourceState() const;

	/** State connected to the output pin, or null. */
	UVoxelAnimStateMachineGraphNode_State* GetTargetState() const;

	/** Constant condition authored on the Result node. */
	bool GetConditionValue() const;
};
