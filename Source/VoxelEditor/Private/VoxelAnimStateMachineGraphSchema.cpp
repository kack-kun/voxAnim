// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimStateMachineGraphSchema.h"

#include "VoxelAnimStateMachineGraph.h"
#include "VoxelAnimStateMachineGraphNode_Base.h"
#include "VoxelAnimStateMachineGraphNode_Conduit.h"
#include "VoxelAnimStateMachineGraphNode_Entry.h"
#include "VoxelAnimStateMachineGraphNode_Jump.h"
#include "VoxelAnimStateMachineGraphNode_State.h"
#include "VoxelAnimStateMachineGraphNode_Transition.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphNode_Comment.h"
#include "ConnectionDrawingPolicy.h"
#include "ScopedTransaction.h"

#define LOCTEXT_NAMESPACE "VoxelAnimStateMachineGraphSchema"

UVoxelAnimStateMachineGraphSchema::UVoxelAnimStateMachineGraphSchema(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

EGraphType UVoxelAnimStateMachineGraphSchema::GetGraphType(const UEdGraph* TestEdGraph) const
{
	return GT_StateMachine;
}

void UVoxelAnimStateMachineGraphSchema::GetGraphDisplayInformation(const UEdGraph& Graph, FGraphDisplayInfo& DisplayInfo) const
{
	DisplayInfo.PlainName = LOCTEXT("StateMachineGraphDisplayName", "State Machine");
	DisplayInfo.DisplayName = LOCTEXT("StateMachineGraphDisplayName", "State Machine");
}

void UVoxelAnimStateMachineGraphSchema::CreateDefaultNodesForGraph(UEdGraph& Graph) const
{
	FGraphNodeCreator<UVoxelAnimStateMachineGraphNode_Entry> Creator(Graph);
	UVoxelAnimStateMachineGraphNode_Entry* EntryNode = Creator.CreateNode();
	EntryNode->NodePosX = -320;
	EntryNode->NodePosY = 0;
	Creator.Finalize();

	if (UVoxelAnimStateMachineGraph* StateMachineGraph = Cast<UVoxelAnimStateMachineGraph>(&Graph))
	{
		StateMachineGraph->EntryNode = EntryNode;
	}
}

void UVoxelAnimStateMachineGraphSchema::GetGraphContextActions(FGraphContextMenuBuilder& ContextMenuBuilder) const
{
	Super::GetGraphContextActions(ContextMenuBuilder);

	UEdGraph* CurrentGraph = const_cast<UEdGraph*>(ContextMenuBuilder.CurrentGraph);
	if (!CurrentGraph)
	{
		return;
	}

	const FText Category = LOCTEXT("StateMachineNodeCategory", "State Machine");

	auto AddNodeAction = [&ContextMenuBuilder, CurrentGraph, &Category](
		const FText& MenuDesc,
		const FText& Tooltip,
		UClass* NodeClass)
	{
		FEdGraphSchemaAction_NewNode* Action =
			new FEdGraphSchemaAction_NewNode(Category, MenuDesc, Tooltip, 0);
		Action->NodeTemplate = NewObject<UEdGraphNode>(CurrentGraph, NodeClass);
		ContextMenuBuilder.AddAction(MakeShareable(Action));
	};

	AddNodeAction(
		LOCTEXT("AddAnimationState", "Animation State"),
		LOCTEXT("AddAnimationStateTooltip", "Add a new animation state"),
		UVoxelAnimStateMachineGraphNode_State::StaticClass());

	AddNodeAction(
		LOCTEXT("AddConduit", "Conduit"),
		LOCTEXT("AddConduitTooltip", "Add a conduit state that chains transitions"),
		UVoxelAnimStateMachineGraphNode_Conduit::StaticClass());

	AddNodeAction(
		LOCTEXT("AddJump", "Jump"),
		LOCTEXT("AddJumpTooltip", "Add a jump to another state"),
		UVoxelAnimStateMachineGraphNode_Jump::StaticClass());

	FEdGraphSchemaAction_NewNode* CommentAction = new FEdGraphSchemaAction_NewNode(
		Category,
		LOCTEXT("AddComment", "Comment"),
		LOCTEXT("AddCommentTooltip", "Add a comment"),
		0);
	CommentAction->NodeTemplate = NewObject<UEdGraphNode_Comment>(CurrentGraph);
	ContextMenuBuilder.AddAction(MakeShareable(CommentAction));
}

const FPinConnectionResponse UVoxelAnimStateMachineGraphSchema::CanCreateConnection(const UEdGraphPin* A, const UEdGraphPin* B) const
{
	if (!A || !B)
	{
		return FPinConnectionResponse(CONNECT_RESPONSE_DISALLOW, TEXT("Invalid pins"));
	}

	if (A->PinType.PinCategory != FVoxelAnimStateMachinePinCategory::Exec
		|| B->PinType.PinCategory != FVoxelAnimStateMachinePinCategory::Exec)
	{
		return FPinConnectionResponse(
			CONNECT_RESPONSE_DISALLOW,
			LOCTEXT("OnlyStateMachinePins", "Only state machine pins can be connected"));
	}

	const UEdGraphPin* SourcePin = nullptr;
	const UEdGraphPin* TargetPin = nullptr;
	if (A->Direction == EGPD_Output && B->Direction == EGPD_Input)
	{
		SourcePin = A;
		TargetPin = B;
	}
	else if (B->Direction == EGPD_Output && A->Direction == EGPD_Input)
	{
		SourcePin = B;
		TargetPin = A;
	}
	else
	{
		return FPinConnectionResponse(
			CONNECT_RESPONSE_DISALLOW,
			LOCTEXT("SameDirectionPins", "Pins must face opposite directions"));
	}

	const UEdGraphNode* SourceNode = SourcePin->GetOwningNode();
	const UEdGraphNode* TargetNode = TargetPin->GetOwningNode();

	// Entry can only feed a state, and only one state can be the initial one.
	if (Cast<UVoxelAnimStateMachineGraphNode_Entry>(SourceNode)
		&& Cast<UVoxelAnimStateMachineGraphNode_State>(TargetNode))
	{
		return FPinConnectionResponse(CONNECT_RESPONSE_BREAK_OTHERS_A, TEXT(""));
	}

	// State or conduit feeding a transition.
	if (Cast<UVoxelAnimStateMachineGraphNode_State>(SourceNode)
		&& Cast<UVoxelAnimStateMachineGraphNode_Transition>(TargetNode))
	{
		return FPinConnectionResponse(CONNECT_RESPONSE_MAKE, TEXT(""));
	}

	// Transition feeding a state, conduit or jump.
	if (Cast<UVoxelAnimStateMachineGraphNode_Transition>(SourceNode)
		&& Cast<UVoxelAnimStateMachineGraphNode_State>(TargetNode))
	{
		return FPinConnectionResponse(CONNECT_RESPONSE_MAKE, TEXT(""));
	}

	// State to state: the schema inserts a transition node automatically.
	if (Cast<UVoxelAnimStateMachineGraphNode_State>(SourceNode)
		&& Cast<UVoxelAnimStateMachineGraphNode_State>(TargetNode))
	{
		return FPinConnectionResponse(CONNECT_RESPONSE_MAKE, TEXT(""));
	}

	return FPinConnectionResponse(
		CONNECT_RESPONSE_DISALLOW,
		LOCTEXT("InvalidConnection", "These state machine nodes cannot be connected"));
}

bool UVoxelAnimStateMachineGraphSchema::TryCreateConnection(UEdGraphPin* A, UEdGraphPin* B) const
{
	const FPinConnectionResponse Response = CanCreateConnection(A, B);
	if (Response.Response == CONNECT_RESPONSE_DISALLOW)
	{
		return false;
	}

	UEdGraphPin* SourcePin = nullptr;
	UEdGraphPin* TargetPin = nullptr;
	if (A->Direction == EGPD_Output && B->Direction == EGPD_Input)
	{
		SourcePin = A;
		TargetPin = B;
	}
	else
	{
		SourcePin = B;
		TargetPin = A;
	}

	UEdGraphNode* SourceNode = SourcePin->GetOwningNode();
	UEdGraphNode* TargetNode = TargetPin->GetOwningNode();
	UEdGraph* Graph = SourceNode ? SourceNode->GetGraph() : nullptr;
	if (!Graph)
	{
		return false;
	}

	const bool bStateToState =
		Cast<UVoxelAnimStateMachineGraphNode_State>(SourceNode)
		&& Cast<UVoxelAnimStateMachineGraphNode_State>(TargetNode)
		&& !Cast<UVoxelAnimStateMachineGraphNode_Transition>(TargetNode);

	if (bStateToState)
	{
		// Insert a transition node between the two states, like PaperZD does.
		const FScopedTransaction Transaction(LOCTEXT("CreateTransition", "State Machine: New Transition"));
		Graph->Modify();

		FGraphNodeCreator<UVoxelAnimStateMachineGraphNode_Transition> Creator(*Graph);
		UVoxelAnimStateMachineGraphNode_Transition* TransitionNode = Creator.CreateNode();
		TransitionNode->NodePosX = (SourceNode->NodePosX + TargetNode->NodePosX) / 2;
		TransitionNode->NodePosY = (SourceNode->NodePosY + TargetNode->NodePosY) / 2 + 100;
		Creator.Finalize();

		if (UEdGraphPin* TransitionInput = TransitionNode->GetInputPin())
		{
			SourcePin->MakeLinkTo(TransitionInput);
		}

		if (UEdGraphPin* TransitionOutput = TransitionNode->GetOutputPin())
		{
			TransitionOutput->MakeLinkTo(TargetPin);
		}

		TransitionNode->NotifyStateMachineChanged();
		return true;
	}

	if (Response.Response == CONNECT_RESPONSE_BREAK_OTHERS_A)
	{
		SourcePin->BreakAllPinLinks();
	}
	else if (Response.Response == CONNECT_RESPONSE_BREAK_OTHERS_B)
	{
		TargetPin->BreakAllPinLinks();
	}

	SourcePin->MakeLinkTo(TargetPin);

	if (UVoxelAnimStateMachineGraphNode_Base* BaseNode = Cast<UVoxelAnimStateMachineGraphNode_Base>(SourceNode))
	{
		BaseNode->NotifyStateMachineChanged();
	}

	return true;
}

void UVoxelAnimStateMachineGraphSchema::BreakSinglePinLink(UEdGraphPin* SourcePin, UEdGraphPin* TargetPin) const
{
	if (SourcePin && TargetPin)
	{
		SourcePin->BreakLinkTo(TargetPin);

		if (UVoxelAnimStateMachineGraphNode_Base* BaseNode = Cast<UVoxelAnimStateMachineGraphNode_Base>(SourcePin->GetOwningNode()))
		{
			BaseNode->NotifyStateMachineChanged();
		}
	}
}

FLinearColor UVoxelAnimStateMachineGraphSchema::GetPinTypeColor(const FEdGraphPinType& PinType) const
{
	if (PinType.PinCategory == FVoxelAnimStateMachinePinCategory::Exec)
	{
		return FLinearColor(1.0f, 1.0f, 1.0f);
	}

	return Super::GetPinTypeColor(PinType);
}

FText UVoxelAnimStateMachineGraphSchema::GetPinDisplayName(const UEdGraphPin* Pin) const
{
	if (Pin && Pin->PinType.PinCategory == FVoxelAnimStateMachinePinCategory::Exec)
	{
		return Pin->PinFriendlyName.IsEmpty()
			? FText::FromName(Pin->PinName)
			: Pin->PinFriendlyName;
	}

	return Super::GetPinDisplayName(Pin);
}

FConnectionDrawingPolicy* UVoxelAnimStateMachineGraphSchema::CreateConnectionDrawingPolicy(int32 InBackLayerID, int32 InFrontLayerID, float InZoomFactor, const FSlateRect& InClippingRect, FSlateWindowElementList& InDrawElements, UEdGraph* InGraphObj) const
{
	return new FConnectionDrawingPolicy(InBackLayerID, InFrontLayerID, InZoomFactor, InClippingRect, InDrawElements);
}

#undef LOCTEXT_NAMESPACE
