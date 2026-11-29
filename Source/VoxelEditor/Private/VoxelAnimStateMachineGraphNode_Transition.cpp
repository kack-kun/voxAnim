// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimStateMachineGraphNode_Transition.h"

#include "VoxelAnimStateMachineGraphNode_State.h"
#include "VoxelAnimTransitionGraph.h"
#include "VoxelAnimTransitionGraphNode_Result.h"
#include "VoxelAnimTransitionGraphSchema.h"
#include "EdGraph/EdGraphPin.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"

#define LOCTEXT_NAMESPACE "VoxelAnimStateMachineGraphNode_Transition"

UVoxelAnimStateMachineGraphNode_Transition::UVoxelAnimStateMachineGraphNode_Transition(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bCanRenameNode = false;
}

FText UVoxelAnimStateMachineGraphNode_Transition::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	const UVoxelAnimStateMachineGraphNode_State* Source = GetSourceState();
	const UVoxelAnimStateMachineGraphNode_State* Target = GetTargetState();

	if (Source && Target)
	{
		return FText::Format(
			LOCTEXT("TransitionNodeTitle", "{0} to {1}"),
			FText::FromName(Source->StateName),
			FText::FromName(Target->StateName));
	}

	return LOCTEXT("TransitionNodeTitleFallback", "Transition");
}

FLinearColor UVoxelAnimStateMachineGraphNode_Transition::GetNodeTitleColor() const
{
	return FLinearColor(0.35f, 0.35f, 0.35f);
}

FText UVoxelAnimStateMachineGraphNode_Transition::GetTooltipText() const
{
	const UVoxelAnimStateMachineGraphNode_State* Source = GetSourceState();
	const UVoxelAnimStateMachineGraphNode_State* Target = GetTargetState();

	const FText Title = (Source && Target)
		? FText::Format(
			LOCTEXT("TransitionTooltipTitle", "{0} to {1}"),
			FText::FromName(Source->StateName),
			FText::FromName(Target->StateName))
		: LOCTEXT("TransitionTooltipTitleFallback", "Transition");

	const FText RuleText = GetConditionValue()
		? LOCTEXT("TransitionRuleTrue", "True")
		: LOCTEXT("TransitionRuleFalse", "False");

	return FText::Format(
		LOCTEXT("TransitionTooltip", "{0}\nTransition Rule (in words)\n{1}"),
		Title,
		RuleText);
}

void UVoxelAnimStateMachineGraphNode_Transition::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();
	CreateExecInputPin(TEXT("In"), LOCTEXT("TransitionInPin", "In"));
	CreateExecOutputPin(TEXT("Out"), LOCTEXT("TransitionOutPin", "Out"));
}

void UVoxelAnimStateMachineGraphNode_Transition::PostPlacedNewNode()
{
	Super::PostPlacedNewNode();
	EnsureBoundGraph();
	NotifyStateMachineChanged();
}

void UVoxelAnimStateMachineGraphNode_Transition::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.Property)
	{
		const FName PropertyName = PropertyChangedEvent.Property->GetFName();
		if (PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimStateMachineGraphNode_Transition, Priority)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimStateMachineGraphNode_Transition, bIsConduit)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimStateMachineGraphNode_Transition, ConditionFunctionName)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimStateMachineGraphNode_Transition, JumpName))
		{
			NotifyStateMachineChanged();
		}
	}
}

void UVoxelAnimStateMachineGraphNode_Transition::DestroyNode()
{
	if (BoundGraph)
	{
		if (UBlueprint* Blueprint = FBlueprintEditorUtils::FindBlueprintForNode(this))
		{
			FBlueprintEditorUtils::RemoveGraph(Blueprint, BoundGraph, EGraphRemoveFlags::None);
		}
		BoundGraph = nullptr;
	}

	NotifyStateMachineChanged();
	Super::DestroyNode();
}

UObject* UVoxelAnimStateMachineGraphNode_Transition::GetJumpTargetForDoubleClick() const
{
	return BoundGraph;
}

bool UVoxelAnimStateMachineGraphNode_Transition::CanJumpToDefinition() const
{
	return BoundGraph != nullptr;
}

void UVoxelAnimStateMachineGraphNode_Transition::JumpToDefinition() const
{
	if (BoundGraph)
	{
		FKismetEditorUtilities::BringKismetToFocusAttentionOnObject(BoundGraph);
	}
}

TArray<UEdGraph*> UVoxelAnimStateMachineGraphNode_Transition::GetSubGraphs() const
{
	TArray<UEdGraph*> SubGraphs;
	if (BoundGraph)
	{
		SubGraphs.Add(BoundGraph);
	}
	return SubGraphs;
}

void UVoxelAnimStateMachineGraphNode_Transition::EnsureBoundGraph()
{
	if (BoundGraph)
	{
		return;
	}

	UEdGraph* ParentGraph = GetGraph();
	if (!ParentGraph)
	{
		return;
	}

	BoundGraph = Cast<UVoxelAnimTransitionGraph>(
		FBlueprintEditorUtils::CreateNewGraph(
			this,
			NAME_None,
			UVoxelAnimTransitionGraph::StaticClass(),
			UVoxelAnimTransitionGraphSchema::StaticClass()));

	if (!BoundGraph)
	{
		return;
	}

	BoundGraph->OwnerTransitionNode = this;
	ParentGraph->SubGraphs.AddUnique(BoundGraph);
	BoundGraph->GetSchema()->CreateDefaultNodesForGraph(*BoundGraph);
}

UVoxelAnimTransitionGraphNode_Result* UVoxelAnimStateMachineGraphNode_Transition::GetResultNode() const
{
	if (!BoundGraph)
	{
		return nullptr;
	}

	for (UEdGraphNode* Node : BoundGraph->Nodes)
	{
		if (UVoxelAnimTransitionGraphNode_Result* Result =
			Cast<UVoxelAnimTransitionGraphNode_Result>(Node))
		{
			return Result;
		}
	}

	return nullptr;
}

UVoxelAnimStateMachineGraphNode_State* UVoxelAnimStateMachineGraphNode_Transition::GetSourceState() const
{
	UEdGraphPin* InputPin = GetInputPin();
	if (!InputPin)
	{
		return nullptr;
	}

	for (UEdGraphPin* LinkedPin : InputPin->LinkedTo)
	{
		if (UVoxelAnimStateMachineGraphNode_State* State =
			Cast<UVoxelAnimStateMachineGraphNode_State>(LinkedPin->GetOwningNode()))
		{
			return State;
		}
	}

	return nullptr;
}

UVoxelAnimStateMachineGraphNode_State* UVoxelAnimStateMachineGraphNode_Transition::GetTargetState() const
{
	UEdGraphPin* OutputPin = GetOutputPin();
	if (!OutputPin)
	{
		return nullptr;
	}

	for (UEdGraphPin* LinkedPin : OutputPin->LinkedTo)
	{
		if (UVoxelAnimStateMachineGraphNode_State* State =
			Cast<UVoxelAnimStateMachineGraphNode_State>(LinkedPin->GetOwningNode()))
		{
			return State;
		}
	}

	return nullptr;
}

bool UVoxelAnimStateMachineGraphNode_Transition::GetConditionValue() const
{
	if (const UVoxelAnimTransitionGraphNode_Result* ResultNode = GetResultNode())
	{
		return ResultNode->bCanEnterTransition;
	}

	return true;
}

#undef LOCTEXT_NAMESPACE
