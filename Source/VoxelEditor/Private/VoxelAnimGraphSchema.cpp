// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimGraphSchema.h"
#include "VoxelAnimGraphNode_Base.h"
#include "VoxelAnimGraphNode_Sink.h"
#include "VoxelAnimGraphNode_PlaySequence.h"
#include "VoxelAnimGraphNode_StateMachine.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Framework/Commands/UIAction.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "ConnectionDrawingPolicy.h"
#include "ToolMenus.h"
#include "Kismet2/BlueprintEditorUtils.h"

#define LOCTEXT_NAMESPACE "VoxelAnimGraphSchema"

UVoxelAnimGraphSchema::UVoxelAnimGraphSchema(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UVoxelAnimGraphSchema::GetGraphDisplayInformation(const UEdGraph& Graph, FGraphDisplayInfo& DisplayInfo) const
{
	DisplayInfo.PlainName = LOCTEXT("GraphDisplayName", "Voxel Anim Graph");
	DisplayInfo.DisplayName = LOCTEXT("GraphDisplayName", "Voxel Anim Graph");
}

void UVoxelAnimGraphSchema::GetContextMenuActions(UToolMenu* Menu, UGraphNodeContextMenuContext* Context) const
{
	Super::GetContextMenuActions(Menu, Context);

	if (!Context || !Context->Graph)
	{
		return;
	}

	FToolMenuSection& Section = Menu->AddSection("VoxelAnimGraphActions", LOCTEXT("VoxelAnimActionsMenu", "Voxel Animation Actions"));
	
	Section.AddMenuEntry(
		"AddSinkNode",
		LOCTEXT("AddSink", "Sink"),
		LOCTEXT("AddSinkTooltip", "Add a root sink node"),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateLambda([Context]()
		{
			if (UEdGraph* Graph = const_cast<UEdGraph*>(Context->Graph.Get()))
			{
				const FScopedTransaction Transaction(LOCTEXT("VoxelAnimNewNode", "Voxel Animation: New Node"));
				Graph->Modify();
				
				UVoxelAnimGraphNode_Sink* NewNode = NewObject<UVoxelAnimGraphNode_Sink>(Graph);
				Graph->AddNode(NewNode, true, true);
				NewNode->CreateNewGuid();
				NewNode->PostPlacedNewNode();
				NewNode->AllocateDefaultPins();
				NewNode->NodePosX = 300;
				NewNode->NodePosY = 0;
				NewNode->SnapToGrid(16);
			}
		}))
	);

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
				NewNode->NodePosX = 300;
				NewNode->NodePosY = 0;
				NewNode->SnapToGrid(16);
			}
		}))
	);

	Section.AddMenuEntry(
		"AddStateMachineNode",
		LOCTEXT("AddStateMachine", "Vox State Machine"),
		LOCTEXT("AddStateMachineTooltip", "Add a Vox animation state machine node"),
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
				NewNode->NodePosX = 300;
				NewNode->NodePosY = 0;
				NewNode->SnapToGrid(16);
			}
		}))
	);
}

FLinearColor UVoxelAnimGraphSchema::GetPinTypeColor(const FEdGraphPinType& PinType) const
{
	if (PinType.PinCategory == FVoxelAnimPinCategory::Pose)
	{
		return FLinearColor(0.0f, 0.8f, 1.0f); // Cyan for pose pins
	}
	return Super::GetPinTypeColor(PinType);
}

FText UVoxelAnimGraphSchema::GetPinDisplayName(const UEdGraphPin* Pin) const
{
	if (Pin && Pin->PinType.PinCategory == FVoxelAnimPinCategory::Pose)
	{
		return Pin->PinFriendlyName.IsEmpty() ? LOCTEXT("PosePin", "Pose") : FText::FromString(Pin->PinFriendlyName.ToString());
	}
	return Super::GetPinDisplayName(Pin);
}

const FPinConnectionResponse UVoxelAnimGraphSchema::CanCreateConnection(const UEdGraphPin* A, const UEdGraphPin* B) const
{
	if (!A || !B)
	{
		return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Invalid pins"));
	}

	// Only allow pose-to-pose connections
	bool bIsAPose = IsPosePin(A);
	bool bIsBPose = IsPosePin(B);

	if (bIsAPose && bIsBPose)
	{
		// Direction: output -> input
		if (A->Direction == EGPD_Output && B->Direction == EGPD_Input)
		{
			return FPinConnectionResponse(CONNECT_RESPONSE_MAKE, TEXT(""));
		}
		if (B->Direction == EGPD_Output && A->Direction == EGPD_Input)
		{
			return FPinConnectionResponse(CONNECT_RESPONSE_MAKE, TEXT(""));
		}
	}

	return Super::CanCreateConnection(A, B);
}

void UVoxelAnimGraphSchema::BreakSinglePinLink(UEdGraphPin* SourcePin, UEdGraphPin* TargetPin) const
{
	if (SourcePin && TargetPin)
	{
		SourcePin->BreakLinkTo(TargetPin);
	}
}

void UVoxelAnimGraphSchema::CreateDefaultNodesForGraph(UEdGraph& Graph) const
{
	// Create the Sink node (root output)
	FGraphNodeCreator<UVoxelAnimGraphNode_Sink> SinkCreator(Graph);
	UVoxelAnimGraphNode_Sink* SinkNode = SinkCreator.CreateNode();
	SinkNode->NodePosX = 400;
	SinkNode->NodePosY = 0;
	SinkCreator.Finalize();
}

FConnectionDrawingPolicy* UVoxelAnimGraphSchema::CreateConnectionDrawingPolicy(int32 InBackLayerID, int32 InFrontLayerID, float InZoomFactor, const FSlateRect& InClippingRect, FSlateWindowElementList& InDrawElements, UEdGraph* InGraphObj) const
{
	return new FConnectionDrawingPolicy(InBackLayerID, InFrontLayerID, InZoomFactor, InClippingRect, InDrawElements);
}

bool UVoxelAnimGraphSchema::IsPosePin(const UEdGraphPin* Pin) const
{
	return Pin && Pin->PinType.PinCategory == FVoxelAnimPinCategory::Pose;
}

FName UVoxelAnimGraphSchema::GetPosePinCategory() const
{
	return FVoxelAnimPinCategory::Pose;
}

bool UVoxelAnimGraphSchema::TryCreateConnection(UEdGraphPin* A, UEdGraphPin* B) const
{
	return Super::TryCreateConnection(A, B);
}

#undef LOCTEXT_NAMESPACE