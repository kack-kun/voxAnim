// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraphNode.h"
#include "VoxelAnimStateMachineGraphNode_Base.generated.h"

class UEdGraphPin;
class UVoxelAnimStateMachineGraph;
class UVoxelAnimGraphNode_StateMachine;

/**
 * Pin category used by the state machine sub-graph.
 */
struct VOXELEDITOR_API FVoxelAnimStateMachinePinCategory
{
	static const FName Exec;
};

/**
 * Base class for every node authored inside a state machine sub-graph.
 */
UCLASS(Abstract)
class VOXELEDITOR_API UVoxelAnimStateMachineGraphNode_Base : public UEdGraphNode
{
	GENERATED_BODY()

public:
	UVoxelAnimStateMachineGraphNode_Base(const FObjectInitializer& ObjectInitializer);

	// UEdGraphNode interface
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
	virtual void AllocateDefaultPins() override;

	// State machine helpers
	virtual UEdGraphPin* GetInputPin() const;
	virtual UEdGraphPin* GetOutputPin() const;

	UVoxelAnimStateMachineGraph* GetStateMachineGraph() const;
	UVoxelAnimGraphNode_StateMachine* GetOwnerStateMachineNode() const;

	/** Notifies the owning state machine node that the authored data changed. */
	void NotifyStateMachineChanged();

protected:
	UEdGraphPin* CreateExecInputPin(const FName& PinName, const FText& FriendlyName);
	UEdGraphPin* CreateExecOutputPin(const FName& PinName, const FText& FriendlyName);
};
