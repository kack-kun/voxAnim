// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimStateGraphSchema.h"

#include "VoxelAnimStateGraph.h"
#include "VoxelAnimStateGraphNode_Output.h"
#include "VoxelAnimGraphNode_PlaySequence.h"
#include "VoxelAnimGraphNode_StateMachine.h"
#include "EdGraph/EdGraph.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "ScopedTransaction.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "VoxelAnimStateGraphSchema"

UVoxelAnimStateGraphSchema::UVoxelAnimStateGraphSchema(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

EGraphType UVoxelAnimStateGraphSchema::GetGraphType(const UEdGraph* TestEdGraph) const
{
	return GT_Animation;
}

void UVoxelAnimStateGraphSchema::GetGraphDisplayInformation(const UEdGraph& Graph, FGraphDisplayInfo& DisplayInfo) const
{
	DisplayInfo.PlainName = LOCTEXT("StateGraphDisplayName", "State Graph");
	DisplayInfo.DisplayName = LOCTEXT("StateGraphDisplayName", "State Graph");
}

void UVoxelAnimStateGraphSchema::GetContextMenuActions(UToolMenu* Menu, UGraphNodeContextMenuContext* Context) const
{
	// Skip UVoxelAnimGraphSchema so the state graph does not offer a Sink node.
	UEdGraphSchema_K2::GetContextMenuActions(Menu, Context);

	if (!Context || !Context->Graph)
	{
		return;
	}

	FToolMenuSection& Section = Menu->AddSection("VoxelAnimStateGraphActions", LOCTEXT("VoxelAnimStateActionsMenu", "State Graph Actions"));

	Section.AddMenuEntry(
		"AddPlaySequenceNode",
		LOCTEXT("AddPlaySequence", "Play Sequence"),
		LOCTEXT("AddPlaySequenceTooltip", "Add a play sequence node"),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateLambda([Context]()
		{
			if (UEdGraph* Graph = const_cast<UEdGraph*>(Context->Graph.Get()))
			{
				const FScopedTransaction Transaction(LOCTEXT("VoxelAnimNewNode", "Voxel Animation: New Node"));
				Graph->Modify();

				UVoxelAnimGraphNode_PlaySequence* NewNode = NewObject<UVoxelAnimGraphNode_PlaySequence>(Graph);
				Graph->AddNode(NewNode, true, true);
				NewNode->CreateNewGuid();
				NewNode->PostPlacedNewNode();
				NewNode->AllocateDefaultPins();
				NewNode->NodePosX = 0;
				NewNode->NodePosY = 0;
				NewNode->SnapToGrid(16);
			}
		}))
	);

	Section.AddMenuEntry(
		"AddStateMachineNode",
		LOCTEXT("AddStateMachine", "State Machine"),
		LOCTEXT("AddStateMachineTooltip", "Add a nested state machine node"),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateLambda([Context]()
		{
			if (UEdGraph* Graph = const_cast<UEdGraph*>(Context->Graph.Get()))
			{
				const FScopedTransaction Transaction(LOCTEXT("VoxelAnimNewNode", "Voxel Animation: New Node"));
				Graph->Modify();

				UVoxelAnimGraphNode_StateMachine* NewNode = NewObject<UVoxelAnimGraphNode_StateMachine>(Graph);
				Graph->AddNode(NewNode, true, true);
				NewNode->CreateNewGuid();
				NewNode->PostPlacedNewNode();
				NewNode->AllocateDefaultPins();
				NewNode->NodePosX = 0;
				NewNode->NodePosY = 0;
				NewNode->SnapToGrid(16);
			}
		}))
	);
}

void UVoxelAnimStateGraphSchema::CreateDefaultNodesForGraph(UEdGraph& Graph) const
{
	FGraphNodeCreator<UVoxelAnimStateGraphNode_Output> Creator(Graph);
	UVoxelAnimStateGraphNode_Output* OutputNode = Creator.CreateNode();
	OutputNode->NodePosX = 400;
	OutputNode->NodePosY = 0;
	Creator.Finalize();

	if (UVoxelAnimStateGraph* StateGraph = Cast<UVoxelAnimStateGraph>(&Graph))
	{
		StateGraph->OutputNode = OutputNode;
	}
}

#undef LOCTEXT_NAMESPACE
