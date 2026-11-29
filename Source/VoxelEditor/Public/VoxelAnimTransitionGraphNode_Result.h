// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraphNode.h"
#include "VoxelAnimTransitionGraphNode_Result.generated.h"

/**
 * Result node of a transition graph.
 *
 * The boolean value authored on this node is the constant condition used by
 * the runtime transition. Mirrors the Result node of PaperZD and the transition
 * result node of the engine animation state machine.
 */
UCLASS(Meta = (DisplayName = "Result"))
class VOXELEDITOR_API UVoxelAnimTransitionGraphNode_Result : public UEdGraphNode
{
	GENERATED_BODY()

public:
	UVoxelAnimTransitionGraphNode_Result(const FObjectInitializer& ObjectInitializer);

	/** Value returned by the transition rule when no dynamic condition is set. */
	UPROPERTY(EditAnywhere, Category = "Transition")
	bool bCanEnterTransition = true;

	// UEdGraphNode interface
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
	virtual void AllocateDefaultPins() override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual bool CanUserDeleteNode() const override { return false; }
	virtual bool CanDuplicateNode() const override { return false; }

	/** Result boolean pin. */
	UEdGraphPin* GetResultPin() const;

	/** Pushes bCanEnterTransition into the result pin default value. */
	void UpdateResultPin();
};
