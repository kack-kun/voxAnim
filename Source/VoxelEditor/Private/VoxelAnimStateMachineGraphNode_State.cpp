// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimStateMachineGraphNode_State.h"

#include "VoxelAnimStateGraph.h"
#include "VoxelAnimStateGraphNode_Output.h"
#include "VoxelAnimStateGraphSchema.h"
#include "VoxelAnimStateMachineGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"

#define LOCTEXT_NAMESPACE "VoxelAnimStateMachineGraphNode_State"

UVoxelAnimStateMachineGraphNode_State::UVoxelAnimStateMachineGraphNode_State(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bCanRenameNode = true;
}

FText UVoxelAnimStateMachineGraphNode_State::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return StateName.IsNone()
		? LOCTEXT("StateNodeTitleFallback", "State")
		: FText::FromName(StateName);
}

FLinearColor UVoxelAnimStateMachineGraphNode_State::GetNodeTitleColor() const
{
	// PaperZD uses a warm orange for state headers.
	return FLinearColor(0.9f, 0.55f, 0.1f);
}

FText UVoxelAnimStateMachineGraphNode_State::GetTooltipText() const
{
	return StateName.IsNone()
		? LOCTEXT("StateNodeTooltipFallback", "Animation state")
		: FText::Format(LOCTEXT("StateNodeTooltip", "State: {0}"), FText::FromName(StateName));
}

void UVoxelAnimStateMachineGraphNode_State::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();
	CreateExecInputPin(TEXT("In"), LOCTEXT("StateInPin", "In"));
	CreateExecOutputPin(TEXT("Out"), LOCTEXT("StateOutPin", "Out"));
}

void UVoxelAnimStateMachineGraphNode_State::PostPlacedNewNode()
{
	Super::PostPlacedNewNode();

	if (StateName.IsNone())
	{
		GenerateUniqueStateName();
	}

	if (ShouldCreateBoundGraph())
	{
		EnsureBoundGraph();
	}

	NotifyStateMachineChanged();
}

void UVoxelAnimStateMachineGraphNode_State::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.Property)
	{
		const FName PropertyName = PropertyChangedEvent.Property->GetFName();
		if (PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimStateMachineGraphNode_State, StateName)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimStateMachineGraphNode_State, OnEnterFunctionName)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimStateMachineGraphNode_State, OnExitFunctionName))
		{
			NotifyStateMachineChanged();
		}
	}
}

void UVoxelAnimStateMachineGraphNode_State::DestroyNode()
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

void UVoxelAnimStateMachineGraphNode_State::OnRenameNode(const FString& NewName)
{
	StateName = FName(*NewName);
	NotifyStateMachineChanged();
}

UObject* UVoxelAnimStateMachineGraphNode_State::GetJumpTargetForDoubleClick() const
{
	return BoundGraph;
}

bool UVoxelAnimStateMachineGraphNode_State::CanJumpToDefinition() const
{
	return BoundGraph != nullptr;
}

void UVoxelAnimStateMachineGraphNode_State::JumpToDefinition() const
{
	if (BoundGraph)
	{
		FKismetEditorUtilities::BringKismetToFocusAttentionOnObject(BoundGraph);
	}
}

TArray<UEdGraph*> UVoxelAnimStateMachineGraphNode_State::GetSubGraphs() const
{
	TArray<UEdGraph*> SubGraphs;
	if (BoundGraph)
	{
		SubGraphs.Add(BoundGraph);
	}
	return SubGraphs;
}

void UVoxelAnimStateMachineGraphNode_State::EnsureBoundGraph()
{
	if (BoundGraph || !ShouldCreateBoundGraph())
	{
		return;
	}

	UEdGraph* ParentGraph = GetGraph();
	if (!ParentGraph)
	{
		return;
	}

	BoundGraph = Cast<UVoxelAnimStateGraph>(
		FBlueprintEditorUtils::CreateNewGraph(
			this,
			NAME_None,
			UVoxelAnimStateGraph::StaticClass(),
			UVoxelAnimStateGraphSchema::StaticClass()));

	if (!BoundGraph)
	{
		return;
	}

	BoundGraph->OwnerStateNode = this;
	ParentGraph->SubGraphs.AddUnique(BoundGraph);
	BoundGraph->GetSchema()->CreateDefaultNodesForGraph(*BoundGraph);
}

UVoxelAnimStateGraphNode_Output* UVoxelAnimStateMachineGraphNode_State::GetOutputNode() const
{
	if (!BoundGraph)
	{
		return nullptr;
	}

	for (UEdGraphNode* Node : BoundGraph->Nodes)
	{
		if (UVoxelAnimStateGraphNode_Output* Output = Cast<UVoxelAnimStateGraphNode_Output>(Node))
		{
			return Output;
		}
	}

	return nullptr;
}

void UVoxelAnimStateMachineGraphNode_State::GenerateUniqueStateName()
{
	UVoxelAnimStateMachineGraph* Graph = GetStateMachineGraph();
	if (!Graph)
	{
		StateName = TEXT("State");
		return;
	}

	TSet<FName> UsedNames;
	for (UEdGraphNode* Node : Graph->Nodes)
	{
		if (const UVoxelAnimStateMachineGraphNode_State* State =
			Cast<UVoxelAnimStateMachineGraphNode_State>(Node))
		{
			if (!State->StateName.IsNone())
			{
				UsedNames.Add(State->StateName);
			}
		}
	}

	FName Candidate = TEXT("State");
	int32 Suffix = 1;
	while (UsedNames.Contains(Candidate))
	{
		Candidate = FName(*FString::Printf(TEXT("State_%d"), Suffix++));
	}

	StateName = Candidate;
}

#undef LOCTEXT_NAMESPACE
