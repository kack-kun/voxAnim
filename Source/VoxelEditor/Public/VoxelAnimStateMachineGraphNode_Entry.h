// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimStateMachineGraphNode_Base.h"
#include "VoxelAnimStateMachineGraphNode_Entry.generated.h"

class UVoxelAnimStateMachineGraphNode_State;

/**
 * Entry node of a state machine graph.
 *
 * Its single output pin selects which state is entered when the machine starts.
 */
UCLASS(Meta = (DisplayName = "Entry"))
class VOXELEDITOR_API UVoxelAnimStateMachineGraphNode_Entry : public UVoxelAnimStateMachineGraphNode_Base
{
	GENERATED_BODY()

public:
	UVoxelAnimStateMachineGraphNode_Entry(const FObjectInitializer& ObjectInitializer);

	// UEdGraphNode interface
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
	virtual void AllocateDefaultPins() override;
	virtual bool CanUserDeleteNode() const override { return false; }
	virtual bool CanDuplicateNode() const override { return false; }

	/** Returns the state connected to this entry node, or null. */
	UVoxelAnimStateMachineGraphNode_State* GetEntryState() const;
};
