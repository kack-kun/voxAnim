// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimTransitionGraphSchema.h"

#include "VoxelAnimTransitionGraph.h"
#include "VoxelAnimTransitionGraphNode_Result.h"
#include "EdGraph/EdGraph.h"

#define LOCTEXT_NAMESPACE "VoxelAnimTransitionGraphSchema"

UVoxelAnimTransitionGraphSchema::UVoxelAnimTransitionGraphSchema(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

EGraphType UVoxelAnimTransitionGraphSchema::GetGraphType(const UEdGraph* TestEdGraph) const
{
	return GT_Ubergraph;
}

void UVoxelAnimTransitionGraphSchema::GetGraphDisplayInformation(const UEdGraph& Graph, FGraphDisplayInfo& DisplayInfo) const
{
	DisplayInfo.PlainName = LOCTEXT("TransitionGraphDisplayName", "Transition Graph");
	DisplayInfo.DisplayName = LOCTEXT("TransitionGraphDisplayName", "Transition Graph");
}

void UVoxelAnimTransitionGraphSchema::CreateDefaultNodesForGraph(UEdGraph& Graph) const
{
	FGraphNodeCreator<UVoxelAnimTransitionGraphNode_Result> Creator(Graph);
	UVoxelAnimTransitionGraphNode_Result* ResultNode = Creator.CreateNode();
	ResultNode->NodePosX = 200;
	ResultNode->NodePosY = 0;
	Creator.Finalize();

	if (UVoxelAnimTransitionGraph* TransitionGraph = Cast<UVoxelAnimTransitionGraph>(&Graph))
	{
		TransitionGraph->ResultNode = ResultNode;
	}
}

const FPinConnectionResponse UVoxelAnimTransitionGraphSchema::CanCreateConnection(const UEdGraphPin* A, const UEdGraphPin* B) const
{
	return FPinConnectionResponse(
		CONNECT_RESPONSE_DISALLOW,
		LOCTEXT("NoConnections", "Transition graphs only contain the Result node"));
}

FLinearColor UVoxelAnimTransitionGraphSchema::GetPinTypeColor(const FEdGraphPinType& PinType) const
{
	if (PinType.PinCategory == UEdGraphSchema_K2::PC_Boolean)
	{
		return FLinearColor(0.8f, 0.1f, 0.1f);
	}
	return Super::GetPinTypeColor(PinType);
}

#undef LOCTEXT_NAMESPACE
