// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimStateMachineGraphNode_State.h"
#include "VoxelAnimStateMachineGraphNode_Jump.generated.h"

/**
 * Jump node of a state machine graph.
 *
 * A jump has no animation content. A transition that targets a jump is baked
 * with the jump target name, which the runtime resolves to a state index.
 */
UCLASS(Meta = (DisplayName = "Jump"))
class VOXELEDITOR_API UVoxelAnimStateMachineGraphNode_Jump : public UVoxelAnimStateMachineGraphNode_State
{
	GENERATED_BODY()

public:
	UVoxelAnimStateMachineGraphNode_Jump(const FObjectInitializer& ObjectInitializer);

	/** Name of the state the jump redirects to. */
	UPROPERTY(EditAnywhere, Category = "Jump")
	FName JumpTargetStateName = NAME_None;

	// UEdGraphNode interface
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;

	virtual bool IsJump() const override { return true; }

protected:
	virtual bool ShouldCreateBoundGraph() const override { return false; }
};
