// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "EdGraphSchema_K2.h"
#include "VoxelAnimTransitionGraphSchema.generated.h"

/**
 * Schema of a transition rule graph.
 *
 * The graph only hosts the Result node, so every pin connection is disallowed.
 */
UCLASS()
class VOXELEDITOR_API UVoxelAnimTransitionGraphSchema : public UEdGraphSchema_K2
{
	GENERATED_BODY()

public:
	UVoxelAnimTransitionGraphSchema(const FObjectInitializer& ObjectInitializer);

	// UEdGraphSchema interface
	virtual EGraphType GetGraphType(const UEdGraph* TestEdGraph) const override;
	virtual void GetGraphDisplayInformation(const UEdGraph& Graph, FGraphDisplayInfo& DisplayInfo) const override;
	virtual void CreateDefaultNodesForGraph(UEdGraph& Graph) const override;
	virtual const FPinConnectionResponse CanCreateConnection(const UEdGraphPin* A, const UEdGraphPin* B) const override;
	virtual FLinearColor GetPinTypeColor(const FEdGraphPinType& PinType) const override;
};
