// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimGraphSchema.h"
#include "VoxelAnimStateGraphSchema.generated.h"

/**
 * Schema of a state content graph.
 *
 * Derives from the main Voxel Animation schema so the same animation nodes are
 * available, but seeds the graph with the Output Animation node instead of the
 * root Sink node.
 */
UCLASS()
class VOXELEDITOR_API UVoxelAnimStateGraphSchema : public UVoxelAnimGraphSchema
{
	GENERATED_BODY()

public:
	UVoxelAnimStateGraphSchema(const FObjectInitializer& ObjectInitializer);

	// UEdGraphSchema interface
	virtual EGraphType GetGraphType(const UEdGraph* TestEdGraph) const override;
	virtual void GetGraphDisplayInformation(const UEdGraph& Graph, FGraphDisplayInfo& DisplayInfo) const override;
	virtual void GetContextMenuActions(UToolMenu* Menu, UGraphNodeContextMenuContext* Context) const override;
	virtual void CreateDefaultNodesForGraph(UEdGraph& Graph) const override;
};
