// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimGraphNode_StateMachine.h"

#include "VoxelAnimGraphSchema.h"
#include "VoxelAnimNode_StateMachine.h"
#include "VoxelAnimStateGraphNode_Output.h"
#include "VoxelAnimStateMachineGraph.h"
#include "VoxelAnimStateMachineGraphNode_Entry.h"
#include "VoxelAnimStateMachineGraphNode_Jump.h"
#include "VoxelAnimStateMachineGraphNode_State.h"
#include "VoxelAnimStateMachineGraphNode_Transition.h"
#include "VoxelAnimStateMachineGraphSchema.h"
#include "VoxelAnimTransitionGraphNode_Result.h"
#include "EdGraph/EdGraphPin.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "VoxelAnimGraphNode_StateMachine"

namespace
{
	bool HasStateNodes(UEdGraph* Graph)
	{
		if (!Graph)
		{
			return false;
		}

		for (UEdGraphNode* Node : Graph->Nodes)
		{
			const UVoxelAnimStateMachineGraphNode_State* State =
				Cast<UVoxelAnimStateMachineGraphNode_State>(Node);
			if (State && !State->IsJump())
			{
				return true;
			}
		}

		return false;
	}

	UVoxelAnimStateMachineGraphNode_Entry* FindEntryNode(UEdGraph* Graph)
	{
		if (!Graph)
		{
			return nullptr;
		}

		for (UEdGraphNode* Node : Graph->Nodes)
		{
			if (UVoxelAnimStateMachineGraphNode_Entry* Entry =
				Cast<UVoxelAnimStateMachineGraphNode_Entry>(Node))
			{
				return Entry;
			}
		}

		return nullptr;
	}
}

UVoxelAnimGraphNode_StateMachine::UVoxelAnimGraphNode_StateMachine(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FText UVoxelAnimGraphNode_StateMachine::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return LOCTEXT("StateMachineNodeTitle", "Vox State Machine");
}

FLinearColor UVoxelAnimGraphNode_StateMachine::GetNodeTitleColor() const
{
	return FLinearColor(0.5f, 0.2f, 0.7f);
}

FText UVoxelAnimGraphNode_StateMachine::GetTooltipText() const
{
	return LOCTEXT("StateMachineNodeTooltip", "State machine with states, transitions, conduits and jumps");
}

void UVoxelAnimGraphNode_StateMachine::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();
	CreatePoseOutputPin(TEXT("Pose"), LOCTEXT("StateMachineOutputPin", "Pose"));
	CreateStateInputPins();
}

void UVoxelAnimGraphNode_StateMachine::ReconstructNode()
{
	// Synchronize the runtime data before the pins are rebuilt so the state
	// pins always mirror the authored sub-graph.
	if (StateMachineGraph)
	{
		if (HasStateNodes(StateMachineGraph))
		{
			SyncFromStateMachineGraph();
		}
		else if (AnimNode.StateMachine.States.Num() > 0)
		{
			SyncToStateMachineGraph();
		}
	}

	// UEdGraphNode::ReconstructNode is empty, so the dynamic state pins have to
	// be refreshed explicitly. This also covers states added through the details
	// panel after the node was created.
	RebuildStatePins();

	Super::ReconstructNode();
}

void UVoxelAnimGraphNode_StateMachine::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	if (PropertyChangedEvent.Property)
	{
		const FName PropertyName = PropertyChangedEvent.Property->GetFName();
		if (PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimGraphNode_StateMachine, States)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimGraphNode_StateMachine, Transitions)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelAnimGraphNode_StateMachine, InitialState))
		{
			SyncToStateMachineGraph();
		}
	}

	// Base implementation calls ReconstructNode.
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

void UVoxelAnimGraphNode_StateMachine::PostPlacedNewNode()
{
	Super::PostPlacedNewNode();
	EnsureStateMachineGraph();
}

void UVoxelAnimGraphNode_StateMachine::DestroyNode()
{
	if (StateMachineGraph)
	{
		if (UBlueprint* Blueprint = FBlueprintEditorUtils::FindBlueprintForNode(this))
		{
			FBlueprintEditorUtils::RemoveGraph(Blueprint, StateMachineGraph, EGraphRemoveFlags::None);
		}
		StateMachineGraph = nullptr;
	}

	Super::DestroyNode();
}

UObject* UVoxelAnimGraphNode_StateMachine::GetJumpTargetForDoubleClick() const
{
	return StateMachineGraph;
}

bool UVoxelAnimGraphNode_StateMachine::CanJumpToDefinition() const
{
	return StateMachineGraph != nullptr;
}

void UVoxelAnimGraphNode_StateMachine::JumpToDefinition() const
{
	if (StateMachineGraph)
	{
		FKismetEditorUtilities::BringKismetToFocusAttentionOnObject(StateMachineGraph);
	}
}

TArray<UEdGraph*> UVoxelAnimGraphNode_StateMachine::GetSubGraphs() const
{
	TArray<UEdGraph*> SubGraphs;
	if (StateMachineGraph)
	{
		SubGraphs.Add(StateMachineGraph);
	}
	return SubGraphs;
}

UVoxelAnimStateMachineGraph* UVoxelAnimGraphNode_StateMachine::EnsureStateMachineGraph()
{
	if (StateMachineGraph)
	{
		return StateMachineGraph;
	}

	UEdGraph* ParentGraph = GetGraph();
	if (!ParentGraph)
	{
		return nullptr;
	}

	StateMachineGraph = Cast<UVoxelAnimStateMachineGraph>(
		FBlueprintEditorUtils::CreateNewGraph(
			this,
			NAME_None,
			UVoxelAnimStateMachineGraph::StaticClass(),
			UVoxelAnimStateMachineGraphSchema::StaticClass()));

	if (!StateMachineGraph)
	{
		return nullptr;
	}

	StateMachineGraph->OwnerStateMachineNode = this;
	ParentGraph->SubGraphs.AddUnique(StateMachineGraph);
	StateMachineGraph->GetSchema()->CreateDefaultNodesForGraph(*StateMachineGraph);

	return StateMachineGraph;
}

void UVoxelAnimGraphNode_StateMachine::OnStateMachineGraphChanged()
{
	if (bIsSyncingStateMachineGraph)
	{
		return;
	}

	ReconstructNode();

	if (UBlueprint* Blueprint = FBlueprintEditorUtils::FindBlueprintForNode(this))
	{
		FBlueprintEditorUtils::MarkBlueprintAsModified(Blueprint);
	}
}

void UVoxelAnimGraphNode_StateMachine::SyncFromStateMachineGraph()
{
	if (bIsSyncingStateMachineGraph || !StateMachineGraph)
	{
		return;
	}

	TGuardValue<bool> SyncGuard(bIsSyncingStateMachineGraph, true);

	TArray<UVoxelAnimStateMachineGraphNode_State*> StateNodes;
	TArray<UVoxelAnimStateMachineGraphNode_Transition*> TransitionNodes;
	UVoxelAnimStateMachineGraphNode_Entry* EntryNode = nullptr;

	for (UEdGraphNode* Node : StateMachineGraph->Nodes)
	{
		if (UVoxelAnimStateMachineGraphNode_Entry* Entry =
			Cast<UVoxelAnimStateMachineGraphNode_Entry>(Node))
		{
			EntryNode = Entry;
		}
		else if (UVoxelAnimStateMachineGraphNode_State* State =
			Cast<UVoxelAnimStateMachineGraphNode_State>(Node))
		{
			if (!State->IsJump())
			{
				StateNodes.Add(State);
			}
		}
		else if (UVoxelAnimStateMachineGraphNode_Transition* Transition =
			Cast<UVoxelAnimStateMachineGraphNode_Transition>(Node))
		{
			TransitionNodes.Add(Transition);
		}
	}

	// Stable index order: dragging nodes never remaps the baked links.
	StateNodes.Sort([](
		const UVoxelAnimStateMachineGraphNode_State& A,
		const UVoxelAnimStateMachineGraphNode_State& B)
	{
		const int32 IndexA = A.StateIndex != INDEX_NONE ? A.StateIndex : MAX_int32;
		const int32 IndexB = B.StateIndex != INDEX_NONE ? B.StateIndex : MAX_int32;
		return IndexA < IndexB;
	});

	for (int32 Index = 0; Index < StateNodes.Num(); ++Index)
	{
		StateNodes[Index]->StateIndex = Index;
	}

	const TArray<FVoxelAnimStateMachineState> OldStates = AnimNode.StateMachine.States;
	const TArray<FVoxelAnimStateMachineTransition> OldTransitions = AnimNode.StateMachine.Transitions;

	TArray<FVoxelAnimStateMachineState> NewStates;
	NewStates.Reserve(StateNodes.Num());

	for (UVoxelAnimStateMachineGraphNode_State* StateNode : StateNodes)
	{
		FVoxelAnimStateMachineState& NewState = NewStates.AddDefaulted_GetRef();
		NewState.Name = StateNode->StateName;
		NewState.OnEnterFunctionName = StateNode->OnEnterFunctionName;
		NewState.OnExitFunctionName = StateNode->OnExitFunctionName;

		// Preserve baked links by state name.
		for (const FVoxelAnimStateMachineState& OldState : OldStates)
		{
			if (OldState.Name == NewState.Name)
			{
				NewState.EntrySinkLinkID = OldState.EntrySinkLinkID;
				NewState.EntrySink = OldState.EntrySink;
				break;
			}
		}
	}

	TArray<FVoxelAnimStateMachineTransition> NewTransitions;
	NewTransitions.Reserve(TransitionNodes.Num());

	for (UVoxelAnimStateMachineGraphNode_Transition* TransitionNode : TransitionNodes)
	{
		UVoxelAnimStateMachineGraphNode_State* Source = TransitionNode->GetSourceState();
		UVoxelAnimStateMachineGraphNode_State* Target = TransitionNode->GetTargetState();
		if (!Source || !Target || Source->IsJump())
		{
			continue;
		}

		FVoxelAnimStateMachineTransition& NewTransition = NewTransitions.AddDefaulted_GetRef();
		NewTransition.SourceStateIndex = Source->StateIndex;
		NewTransition.Priority = TransitionNode->Priority;
		NewTransition.bHasCondition = true;
		NewTransition.ConditionValue = TransitionNode->GetConditionValue();
		NewTransition.ConditionFunctionName = TransitionNode->ConditionFunctionName;
		NewTransition.bIsConduit = Source->IsConduit() || TransitionNode->bIsConduit;

		if (Target->IsJump())
		{
			const UVoxelAnimStateMachineGraphNode_Jump* JumpNode =
				Cast<UVoxelAnimStateMachineGraphNode_Jump>(Target);
			NewTransition.JumpName = JumpNode ? JumpNode->JumpTargetStateName : NAME_None;
			NewTransition.TargetStateIndex =
				AnimNode.StateMachine.FindStateIndex(NewTransition.JumpName);
		}
		else
		{
			NewTransition.TargetStateIndex = Target->StateIndex;
			NewTransition.JumpName = TransitionNode->JumpName;
		}

		// Preserve dynamic condition bindings by source/target/priority.
		for (const FVoxelAnimStateMachineTransition& OldTransition : OldTransitions)
		{
			if (OldTransition.SourceStateIndex == NewTransition.SourceStateIndex
				&& OldTransition.TargetStateIndex == NewTransition.TargetStateIndex
				&& OldTransition.Priority == NewTransition.Priority)
			{
				if (NewTransition.ConditionFunctionName.IsNone())
				{
					NewTransition.ConditionFunctionName = OldTransition.ConditionFunctionName;
				}
				break;
			}
		}
	}

	AnimNode.StateMachine.States = MoveTemp(NewStates);
	AnimNode.StateMachine.Transitions = MoveTemp(NewTransitions);

	AnimNode.StateMachine.InitialState = 0;
	if (EntryNode)
	{
		if (UVoxelAnimStateMachineGraphNode_State* EntryState = EntryNode->GetEntryState())
		{
			if (!EntryState->IsJump() && EntryState->StateIndex != INDEX_NONE)
			{
				AnimNode.StateMachine.InitialState = EntryState->StateIndex;
			}
		}
	}

	// Mirror the runtime data into the details panel arrays.
	States = AnimNode.StateMachine.States;
	Transitions = AnimNode.StateMachine.Transitions;
}

void UVoxelAnimGraphNode_StateMachine::SyncToStateMachineGraph()
{
	if (bIsSyncingStateMachineGraph)
	{
		return;
	}

	UVoxelAnimStateMachineGraph* Graph = EnsureStateMachineGraph();
	if (!Graph)
	{
		return;
	}

	TGuardValue<bool> SyncGuard(bIsSyncingStateMachineGraph, true);

	// AnimNode is the source of truth; fall back to the details arrays.
	if (AnimNode.StateMachine.States.Num() == 0 && States.Num() > 0)
	{
		AnimNode.StateMachine.States = States;
		AnimNode.StateMachine.Transitions = Transitions;
	}

	// Remove every authored node except the entry node.
	TArray<UEdGraphNode*> NodesToRemove;
	for (UEdGraphNode* Node : Graph->Nodes)
	{
		if (!Cast<UVoxelAnimStateMachineGraphNode_Entry>(Node))
		{
			NodesToRemove.Add(Node);
		}
	}

	for (UEdGraphNode* Node : NodesToRemove)
	{
		Node->DestroyNode();
		Graph->RemoveNode(Node);
	}

	const FVoxelAnimStateMachine& Machine = AnimNode.StateMachine;

	constexpr float ColumnWidth = 320.0f;
	constexpr float RowHeight = 200.0f;
	constexpr int32 Columns = 3;

	TArray<UVoxelAnimStateMachineGraphNode_State*> StateNodes;
	StateNodes.SetNum(Machine.States.Num());

	for (int32 Index = 0; Index < Machine.States.Num(); ++Index)
	{
		FGraphNodeCreator<UVoxelAnimStateMachineGraphNode_State> Creator(*Graph);
		UVoxelAnimStateMachineGraphNode_State* StateNode = Creator.CreateNode();
		StateNode->StateName = Machine.States[Index].Name;
		StateNode->StateIndex = Index;
		StateNode->OnEnterFunctionName = Machine.States[Index].OnEnterFunctionName;
		StateNode->OnExitFunctionName = Machine.States[Index].OnExitFunctionName;
		StateNode->NodePosX = (Index % Columns) * ColumnWidth;
		StateNode->NodePosY = (Index / Columns) * RowHeight;
		Creator.Finalize();
		StateNodes[Index] = StateNode;
	}

	for (const FVoxelAnimStateMachineTransition& Transition : Machine.Transitions)
	{
		if (!StateNodes.IsValidIndex(Transition.SourceStateIndex))
		{
			continue;
		}

		// A jump transition stores only the target state name. Resolve it to a
		// node so the authored jump node can be placed and linked.
		UVoxelAnimStateMachineGraphNode_State* TargetNode = nullptr;
		if (StateNodes.IsValidIndex(Transition.TargetStateIndex))
		{
			TargetNode = StateNodes[Transition.TargetStateIndex];
		}
		else if (!Transition.JumpName.IsNone())
		{
			const int32 JumpTargetIndex = Machine.FindStateIndex(Transition.JumpName);
			if (StateNodes.IsValidIndex(JumpTargetIndex))
			{
				TargetNode = StateNodes[JumpTargetIndex];
			}
		}

		if (!TargetNode)
		{
			continue;
		}

		UVoxelAnimStateMachineGraphNode_State* SourceNode =
			StateNodes[Transition.SourceStateIndex];

		// A jump target is authored as a dedicated Jump node.
		UVoxelAnimStateMachineGraphNode_State* TransitionTargetNode = TargetNode;
		if (!Transition.JumpName.IsNone())
		{
			FGraphNodeCreator<UVoxelAnimStateMachineGraphNode_Jump> JumpCreator(*Graph);
			UVoxelAnimStateMachineGraphNode_Jump* JumpNode = JumpCreator.CreateNode();
			JumpNode->JumpTargetStateName = Transition.JumpName;
			JumpNode->NodePosX = (SourceNode->NodePosX + TargetNode->NodePosX) / 2;
			JumpNode->NodePosY = (SourceNode->NodePosY + TargetNode->NodePosY) / 2 + 120;
			JumpCreator.Finalize();
			TransitionTargetNode = JumpNode;
		}

		FGraphNodeCreator<UVoxelAnimStateMachineGraphNode_Transition> Creator(*Graph);
		UVoxelAnimStateMachineGraphNode_Transition* TransitionNode = Creator.CreateNode();
		TransitionNode->Priority = Transition.Priority;
		TransitionNode->bIsConduit = Transition.bIsConduit;
		TransitionNode->ConditionFunctionName = Transition.ConditionFunctionName;
		TransitionNode->JumpName = Transition.JumpName;
		TransitionNode->NodePosX =
			(SourceNode->NodePosX + TransitionTargetNode->NodePosX) / 2;
		TransitionNode->NodePosY =
			(SourceNode->NodePosY + TransitionTargetNode->NodePosY) / 2 + 60;
		Creator.Finalize();

		if (UEdGraphPin* TransitionInput = TransitionNode->GetInputPin())
		{
			if (UEdGraphPin* SourceOutput = SourceNode->GetOutputPin())
			{
				SourceOutput->MakeLinkTo(TransitionInput);
			}
		}

		if (UEdGraphPin* TransitionOutput = TransitionNode->GetOutputPin())
		{
			if (UEdGraphPin* TargetInput = TransitionTargetNode->GetInputPin())
			{
				TransitionOutput->MakeLinkTo(TargetInput);
			}
		}

		if (UVoxelAnimTransitionGraphNode_Result* ResultNode = TransitionNode->GetResultNode())
		{
			ResultNode->bCanEnterTransition = Transition.ConditionValue;
			ResultNode->UpdateResultPin();
		}
	}

	// Connect the entry node to the initial state.
	UVoxelAnimStateMachineGraphNode_Entry* EntryNode =
		Graph->EntryNode ? Graph->EntryNode.Get() : FindEntryNode(Graph);

	if (EntryNode)
	{
		if (UEdGraphPin* EntryOutput = EntryNode->GetOutputPin())
		{
			EntryOutput->BreakAllPinLinks();

			if (StateNodes.IsValidIndex(Machine.InitialState))
			{
				if (UEdGraphPin* InitialInput = StateNodes[Machine.InitialState]->GetInputPin())
				{
					EntryOutput->MakeLinkTo(InitialInput);
				}
			}
		}
	}

	States = AnimNode.StateMachine.States;
	Transitions = AnimNode.StateMachine.Transitions;
}

UVoxelAnimStateMachineGraphNode_State* UVoxelAnimGraphNode_StateMachine::GetStateNode(int32 StateIndex) const
{
	if (!StateMachineGraph || StateIndex == INDEX_NONE)
	{
		return nullptr;
	}

	for (UEdGraphNode* Node : StateMachineGraph->Nodes)
	{
		if (UVoxelAnimStateMachineGraphNode_State* State =
			Cast<UVoxelAnimStateMachineGraphNode_State>(Node))
		{
			if (!State->IsJump() && State->StateIndex == StateIndex)
			{
				return State;
			}
		}
	}

	return nullptr;
}

UVoxelAnimGraphNode_Base* UVoxelAnimGraphNode_StateMachine::GetLinkedNodeForState(int32 StateIndex) const
{
	// Legacy wiring: the state pose pin on this node wins.
	if (UEdGraphPin* StatePin = GetStateInputPin(StateIndex))
	{
		if (StatePin->LinkedTo.Num() > 0)
		{
			return Cast<UVoxelAnimGraphNode_Base>(StatePin->LinkedTo[0]->GetOwningNode());
		}
	}

	// Authored wiring: the Output Animation node of the state graph.
	UVoxelAnimStateMachineGraphNode_State* StateNode = GetStateNode(StateIndex);
	if (!StateNode)
	{
		return nullptr;
	}

	if (UVoxelAnimStateGraphNode_Output* OutputNode = StateNode->GetOutputNode())
	{
		if (UEdGraphPin* ResultPin = OutputNode->GetResultPin())
		{
			if (ResultPin->LinkedTo.Num() > 0)
			{
				return Cast<UVoxelAnimGraphNode_Base>(ResultPin->LinkedTo[0]->GetOwningNode());
			}
		}
	}

	return nullptr;
}

UEdGraphPin* UVoxelAnimGraphNode_StateMachine::GetOutputPin() const
{
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin->Direction == EGPD_Output && Pin->PinType.PinCategory == FVoxelAnimPinCategory::Pose)
		{
			return Pin;
		}
	}
	return nullptr;
}

UEdGraphPin* UVoxelAnimGraphNode_StateMachine::GetStateInputPin(int32 StateIndex) const
{
	FName PinName = *FString::Printf(TEXT("State_%d"), StateIndex);
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin->Direction == EGPD_Input && Pin->PinType.PinCategory == FVoxelAnimPinCategory::Pose && Pin->PinName == PinName)
		{
			return Pin;
		}
	}
	return nullptr;
}

int32 UVoxelAnimGraphNode_StateMachine::GetNumStateInputPins() const
{
	int32 Count = 0;
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin->Direction == EGPD_Input && Pin->PinType.PinCategory == FVoxelAnimPinCategory::Pose && Pin->PinName.ToString().StartsWith("State_"))
		{
			Count++;
		}
	}
	return Count;
}

int32 UVoxelAnimGraphNode_StateMachine::GetStateIndexForPin(UEdGraphPin* Pin) const
{
	if (!Pin || Pin->Direction != EGPD_Input || Pin->PinType.PinCategory != FVoxelAnimPinCategory::Pose)
	{
		return INDEX_NONE;
	}

	FString PinNameStr = Pin->PinName.ToString();
	if (PinNameStr.StartsWith("State_"))
	{
		FString IndexStr = PinNameStr.RightChop(6); // Remove "State_"
		return FCString::Atoi(*IndexStr);
	}
	return INDEX_NONE;
}

void UVoxelAnimGraphNode_StateMachine::RebuildStatePins()
{
	const int32 DesiredStateCount = AnimNode.StateMachine.States.Num();

	// Drop pins whose state no longer exists. Iterating backwards keeps the
	// indices of the remaining pins valid while the array shrinks.
	for (int32 PinIndex = Pins.Num() - 1; PinIndex >= 0; --PinIndex)
	{
		UEdGraphPin* Pin = Pins[PinIndex];
		if (!Pin
			|| Pin->Direction != EGPD_Input
			|| Pin->PinType.PinCategory != FVoxelAnimPinCategory::Pose)
		{
			continue;
		}

		const FString PinName = Pin->PinName.ToString();
		if (!PinName.StartsWith(TEXT("State_")))
		{
			continue;
		}

		const int32 StateIndex = FCString::Atoi(*PinName.RightChop(6));
		if (StateIndex >= DesiredStateCount)
		{
			Pin->BreakAllPinLinks();
			RemovePin(Pin);
		}
	}

	// Create the missing pins and refresh the labels of the existing ones.
	// Existing pins keep their links, so authoring survives graph edits.
	for (int32 StateIndex = 0; StateIndex < DesiredStateCount; ++StateIndex)
	{
		const FVoxelAnimStateMachineState& StateInfo = AnimNode.StateMachine.States[StateIndex];
		const FName PinName = *FString::Printf(TEXT("State_%d"), StateIndex);
		const FText FriendlyName = StateInfo.Name.IsNone()
			? FText::FromString(FString::Printf(TEXT("State %d"), StateIndex))
			: FText::FromName(StateInfo.Name);

		UEdGraphPin* Pin = GetStateInputPin(StateIndex);
		if (!Pin)
		{
			Pin = CreatePoseInputPin(PinName, FriendlyName);
		}
		else
		{
			Pin->PinFriendlyName = FriendlyName;
		}

		if (Pin)
		{
			Pin->PinToolTip = FText::Format(
				LOCTEXT("StateInputPinTooltip", "Input pose for state {0}"),
				FriendlyName).ToString();
		}
	}
}

void UVoxelAnimGraphNode_StateMachine::CreateStateInputPins()
{
	for (int32 Index = 0; Index < AnimNode.StateMachine.States.Num(); ++Index)
	{
		const FVoxelAnimStateMachineState& StateInfo = AnimNode.StateMachine.States[Index];
		FName PinName = *FString::Printf(TEXT("State_%d"), Index);
		FText FriendlyName = StateInfo.Name.IsNone()
			? FText::FromString(FString::Printf(TEXT("State %d"), Index))
			: FText::FromName(StateInfo.Name);

		UEdGraphPin* Pin = CreatePoseInputPin(PinName, FriendlyName);
		if (Pin)
		{
			Pin->PinToolTip = FText::Format(LOCTEXT("StateInputPinTooltip", "Input pose for state {0}"), FriendlyName).ToString();
		}
	}
}

UScriptStruct* UVoxelAnimGraphNode_StateMachine::GetFNodeType() const
{
	return FVoxelAnimNode_StateMachine::StaticStruct();
}

FVoxelAnimNodeLink* UVoxelAnimGraphNode_StateMachine::GetLinkForInputPin(UEdGraphPin* Pin)
{
	int32 StateIndex = GetStateIndexForPin(Pin);
	if (StateIndex != INDEX_NONE && StateIndex < AnimNode.StateMachine.States.Num())
	{
		return &AnimNode.StateMachine.States[StateIndex].EntrySink;
	}
	return nullptr;
}

const FStructProperty* UVoxelAnimGraphNode_StateMachine::GetFNodeProperty() const
{
	return FindFProperty<FStructProperty>(GetClass(), GET_MEMBER_NAME_CHECKED(UVoxelAnimGraphNode_StateMachine, AnimNode));
}

void* UVoxelAnimGraphNode_StateMachine::GetRuntimeNodeMemory()
{
	if (StateMachineGraph)
	{
		if (HasStateNodes(StateMachineGraph))
		{
			SyncFromStateMachineGraph();
		}
		else if (AnimNode.StateMachine.States.Num() > 0)
		{
			SyncToStateMachineGraph();
		}
	}

	return &AnimNode;
}

#undef LOCTEXT_NAMESPACE
