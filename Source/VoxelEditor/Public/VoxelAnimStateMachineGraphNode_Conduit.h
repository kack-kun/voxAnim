// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimStateMachineGraphNode_State.h"
#include "VoxelAnimStateMachineGraphNode_Conduit.generated.h"

/**
 * Conduit node of a state machine graph.
 *
 * A conduit has no animation content. Transitions leaving a conduit are baked
 * as conduit transitions, so the runtime chains through them in a single
 * evaluation.
 */
UCLASS(Meta = (DisplayName = "Conduit"))
class VOXELEDITOR_API UVoxelAnimStateMachineGraphNode_Conduit : public UVoxelAnimStateMachineGraphNode_State
{
	GENERATED_BODY()

public:
	UVoxelAnimStateMachineGraphNode_Conduit(const FObjectInitializer& ObjectInitializer);

	// UEdGraphNode interface
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;

	virtual bool IsConduit() const override { return true; }

protected:
	virtual bool ShouldCreateBoundGraph() const override { return false; }
};
