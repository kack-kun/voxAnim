// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "EdGraph/EdGraphNode.h"
#include "VoxelAnimStateGraphNode_Output.generated.h"

/**
 * Output Animation node of a state graph.
 *
 * Mirrors the root node of the animation graph: it receives the final pose of
 * the state through its Result pin. The compiler follows that link when baking
 * the state entry sink.
 */
UCLASS(Meta = (DisplayName = "Output Animation"))
class VOXELEDITOR_API UVoxelAnimStateGraphNode_Output : public UEdGraphNode
{
	GENERATED_BODY()

public:
	UVoxelAnimStateGraphNode_Output(const FObjectInitializer& ObjectInitializer);

	// UEdGraphNode interface
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
	virtual void AllocateDefaultPins() override;
	virtual bool CanUserDeleteNode() const override { return false; }
	virtual bool CanDuplicateNode() const override { return false; }

	/** Result pose pin of the state. */
	UEdGraphPin* GetResultPin() const;
};
