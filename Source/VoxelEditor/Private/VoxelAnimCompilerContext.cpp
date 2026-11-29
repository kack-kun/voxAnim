// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimCompilerContext.h"

#include "VoxelAnimBlueprint.h"
#include "VoxelAnimGeneratedClass.h"
#include "VoxelAnimGraph.h"
#include "VoxelAnimGraphNode_Base.h"
#include "VoxelAnimGraphNode_PlaySequence.h"
#include "VoxelAnimGraphNode_Sink.h"
#include "VoxelAnimGraphNode_StateMachine.h"
#include "VoxelAnimNode_Sink.h"
#include "VoxelAnimNode_StateMachine.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Kismet2/KismetReinstanceUtilities.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "VoxelAnimCompilerContext"

namespace
{
	/** Collects the graph and every nested sub-graph, in authoring order. */
	void CollectAnimGraphNodes(UEdGraph* Graph, TArray<UEdGraphNode*>& OutNodes)
	{
		if (!Graph)
		{
			return;
		}

		for (UEdGraphNode* Node : Graph->Nodes)
		{
			OutNodes.Add(Node);
		}

		for (UEdGraph* SubGraph : Graph->SubGraphs)
		{
			CollectAnimGraphNodes(SubGraph, OutNodes);
		}
	}
}

FVoxelAnimCompilerContext::FVoxelAnimCompilerContext(
	UBlueprint* Blueprint,
	FCompilerResultsLog& InMessageLog,
	const FKismetCompilerOptions& InCompileOptions)
	: Super(Blueprint, InMessageLog, InCompileOptions)
	, AnimBP(Cast<UVoxelAnimBlueprint>(Blueprint))
{
}

void FVoxelAnimCompilerContext::SpawnNewClass(const FString& NewClassName)
{
	NewAnimBlueprintClass = FindObject<UVoxelAnimGeneratedClass>(Blueprint->GetOutermost(), *NewClassName);

	if (!NewAnimBlueprintClass)
	{
		NewAnimBlueprintClass = NewObject<UVoxelAnimGeneratedClass>(
			Blueprint->GetOutermost(),
			FName(*NewClassName),
			RF_Public | RF_Transactional);
	}
	else
	{
		NewAnimBlueprintClass->ClassGeneratedBy = Blueprint;
		FBlueprintCompileReinstancer::Create(NewAnimBlueprintClass);
	}

	NewClass = NewAnimBlueprintClass;
}

void FVoxelAnimCompilerContext::OnNewClassSet(UBlueprintGeneratedClass* ClassToUse)
{
	NewAnimBlueprintClass = CastChecked<UVoxelAnimGeneratedClass>(ClassToUse);
}

void FVoxelAnimCompilerContext::OnPostCDOCompiled(const UObject::FPostCDOCompiledContext& Context)
{
	if (NewAnimBlueprintClass)
	{
		UObject* DefaultObject = NewAnimBlueprintClass->GetDefaultObject();
		NewAnimBlueprintClass->CacheRequiredNodes(DefaultObject);

		FVoxelAnimNode_Sink* RootNode = NewAnimBlueprintClass->GetRootNode(DefaultObject);
	}
}

void FVoxelAnimCompilerContext::MergeUbergraphPagesIn(UEdGraph* Ubergraph)
{
	// Animation graph nodes are UK2Nodes for Blueprint Editor compatibility,
	// but their runtime data is compiled separately below.
	UEdGraph* AnimationGraph = AnimBP ? AnimBP->AnimationGraph.Get() : nullptr;
	const bool bAnimationGraphIsUbergraphPage =
		AnimationGraph && Blueprint->UbergraphPages.Contains(AnimationGraph);

	if (bAnimationGraphIsUbergraphPage)
	{
		Blueprint->UbergraphPages.Remove(AnimationGraph);
	}

	Super::MergeUbergraphPagesIn(Ubergraph);

	if (bAnimationGraphIsUbergraphPage)
	{
		Blueprint->UbergraphPages.Add(AnimationGraph);
	}

	ProcessAnimGraph();
}

void FVoxelAnimCompilerContext::EnsureProperGeneratedClass(UClass*& InOutTargetClass)
{
	if (InOutTargetClass && !static_cast<UObject*>(InOutTargetClass)->IsA(UVoxelAnimGeneratedClass::StaticClass()))
	{
		FKismetCompilerUtilities::ConsignToOblivion(InOutTargetClass, Blueprint->bIsRegeneratingOnLoad);

		// The class is being purged. Clear the layout flag so the reinstancer
		// does not try to create a CDO for a dead class.
		InOutTargetClass->bLayoutChanging = false;
		InOutTargetClass = nullptr;
	}
}

void FVoxelAnimCompilerContext::ProcessAnimGraph()
{
	if (!AnimBP || !AnimBP->AnimationGraph)
	{
		return;
	}

	UEdGraph* Graph = AnimBP->AnimationGraph;

	// Synchronize every authored state machine before allocating node data.
	for (UEdGraphNode* GraphNode : Graph->Nodes)
	{
		if (UVoxelAnimGraphNode_StateMachine* StateMachineNode =
			Cast<UVoxelAnimGraphNode_StateMachine>(GraphNode))
		{
			StateMachineNode->SyncFromStateMachineGraph();
		}
	}

	// Animation nodes may live inside state graphs, so collect the whole graph
	// hierarchy before allocating properties.
	TArray<UEdGraphNode*> AnimGraphNodes;
	CollectAnimGraphNodes(Graph, AnimGraphNodes);
	for (UEdGraphNode* GraphNode : AnimGraphNodes)
	{
		if (UVoxelAnimGraphNode_PlaySequence* PlaySequenceNode =
			Cast<UVoxelAnimGraphNode_PlaySequence>(GraphNode))
		{
			PlaySequenceNode->SyncRuntimeNode();
		}
	}

	// Allocate one struct property per visual node. The compiler keeps the
	// property order so LinkIDs match the runtime discovery order.
	for (UEdGraphNode* GraphNode : AnimGraphNodes)
	{
		UVoxelAnimGraphNode_Base* VisualNode = Cast<UVoxelAnimGraphNode_Base>(GraphNode);
		if (!VisualNode || AllocatedAnimNodes.Contains(VisualNode))
		{
			continue;
		}

		UScriptStruct* NodeType = VisualNode->GetFNodeType();
		if (!NodeType)
		{
			MessageLog.Error(TEXT("@@ has no runtime animation node struct"), VisualNode);
			continue;
		}

		const FString NodeVariableName = ClassScopeNetNameMap.MakeValidName(VisualNode);

		FEdGraphPinType NodeVariableType;
		NodeVariableType.PinCategory = UEdGraphSchema_K2::PC_Struct;
		NodeVariableType.PinSubCategoryObject = NodeType;

		FStructProperty* NewProperty = CastField<FStructProperty>(
			CreateVariable(FName(*NodeVariableName), NodeVariableType));
		if (!NewProperty)
		{
			MessageLog.Error(TEXT("Failed to create the runtime property for @@"), VisualNode);
			continue;
		}

		AllocatedAnimNodes.Add(VisualNode, NewProperty);
		AllocatedNodePropertiesToNodes.Add(NewProperty, VisualNode);
	}

	// Record pose links. They are patched after the CDO receives the node data.
	for (UEdGraphNode* GraphNode : AnimGraphNodes)
	{
		UVoxelAnimGraphNode_Base* VisualNode = Cast<UVoxelAnimGraphNode_Base>(GraphNode);
		if (!VisualNode || !AllocatedAnimNodes.Contains(VisualNode))
		{
			continue;
		}

		if (const UVoxelAnimGraphNode_StateMachine* StateMachineNode =
			Cast<UVoxelAnimGraphNode_StateMachine>(VisualNode))
		{
			// State links are baked by state index, never by pin offset. The
			// linked node comes from the legacy state pin or from the state
			// graph Output Animation node.
			for (int32 StateIndex = 0;
				StateIndex < StateMachineNode->AnimNode.StateMachine.States.Num();
				++StateIndex)
			{
				UVoxelAnimGraphNode_Base* LinkedNode =
					StateMachineNode->GetLinkedNodeForState(StateIndex);
				if (LinkedNode && AllocatedAnimNodes.Contains(LinkedNode))
				{
					FVoxelAnimCompilerLinkRecord& Record =
						LinkRecords.AddDefaulted_GetRef();
					Record.LinkingNode = VisualNode;
					Record.LinkedNode = LinkedNode;
					Record.Link = nullptr;
					Record.StateIndex = StateIndex;
				}
			}

			continue;
		}

		for (UEdGraphPin* Pin : VisualNode->Pins)
		{
			if (!Pin || Pin->Direction != EGPD_Input)
			{
				continue;
			}

			FVoxelAnimNodeLink* Link = VisualNode->GetLinkForInputPin(Pin);
			if (!Link)
			{
				continue;
			}

			for (UEdGraphPin* LinkedPin : Pin->LinkedTo)
			{
				UVoxelAnimGraphNode_Base* LinkedNode = LinkedPin
					? Cast<UVoxelAnimGraphNode_Base>(LinkedPin->GetOwningNode())
					: nullptr;
				if (LinkedNode && AllocatedAnimNodes.Contains(LinkedNode))
				{
					FVoxelAnimCompilerLinkRecord& Record = LinkRecords.AddDefaulted_GetRef();
					Record.LinkingNode = VisualNode;
					Record.LinkedNode = LinkedNode;
					Record.Link = Link;
				}
			}
		}
	}

	ValidateStateMachineConditions(Graph);
	ValidateStateMachineCallbacks(Graph);
}

void FVoxelAnimCompilerContext::ValidateStateMachineConditions(UEdGraph* Graph)
{
	// The generated class inherits the Blueprint parent UFunctions, and at this
	// stage the parent is the authority available for signature checks.
	const UClass* FunctionOwner = AnimBP ? AnimBP->ParentClass.Get() : nullptr;
	if (!Graph || !FunctionOwner)
	{
		return;
	}

	for (UEdGraphNode* GraphNode : Graph->Nodes)
	{
		const UVoxelAnimGraphNode_StateMachine* StateMachineNode =
			Cast<UVoxelAnimGraphNode_StateMachine>(GraphNode);
		if (!StateMachineNode)
		{
			continue;
		}

		for (const FVoxelAnimStateMachineTransition& Transition
			: StateMachineNode->AnimNode.StateMachine.Transitions)
		{
			if (Transition.ConditionFunctionName.IsNone())
			{
				continue;
			}

			const FString FunctionName = Transition.ConditionFunctionName.ToString();
			UFunction* Function = FunctionOwner->FindFunctionByName(Transition.ConditionFunctionName);
			if (!Function)
			{
				MessageLog.Error(
					*FString::Printf(
						TEXT("@@ references unknown transition condition function '%s'"),
						*FunctionName),
					GraphNode);
				continue;
			}

			const bool bReturnsBool =
				CastField<FBoolProperty>(Function->GetReturnProperty()) != nullptr;

			int32 ParameterCount = 0;
			bool bParametersMatch = true;
			for (TFieldIterator<FProperty> It(Function); It; ++It)
			{
				FProperty* Parameter = *It;
				if (!Parameter->HasAnyPropertyFlags(CPF_Parm)
					|| Parameter->HasAnyPropertyFlags(CPF_ReturnParm))
				{
					continue;
				}

				const bool bMatches =
					(ParameterCount == 0 && Parameter->IsA<FFloatProperty>())
					|| (ParameterCount == 1 && Parameter->IsA<FIntProperty>());
				bParametersMatch = bParametersMatch && bMatches;
				++ParameterCount;
			}

			if (!bReturnsBool || !bParametersMatch || ParameterCount != 2)
			{
				MessageLog.Error(
					*FString::Printf(
						TEXT("@@ transition condition function '%s' must be declared as "
							"bool %s(float StateTime, int32 StateIndex)"),
						*FunctionName, *FunctionName),
					GraphNode);
			}
		}
	}
}

/** Validates state entry/exit callback functions against the Blueprint parent class. */
void FVoxelAnimCompilerContext::ValidateStateMachineCallbacks(UEdGraph* Graph)
{
	const UClass* FunctionOwner = AnimBP ? AnimBP->ParentClass.Get() : nullptr;
	if (!Graph || !FunctionOwner)
	{
		return;
	}

	for (UEdGraphNode* GraphNode : Graph->Nodes)
	{
		const UVoxelAnimGraphNode_StateMachine* StateMachineNode =
			Cast<UVoxelAnimGraphNode_StateMachine>(GraphNode);
		if (!StateMachineNode)
		{
			continue;
		}

		for (const FVoxelAnimStateMachineState& State
			: StateMachineNode->AnimNode.StateMachine.States)
		{
			for (const FName CallbackName : { State.OnEnterFunctionName, State.OnExitFunctionName })
			{
				if (CallbackName.IsNone())
				{
					continue;
				}

				const FString FunctionName = CallbackName.ToString();
				UFunction* Function = FunctionOwner->FindFunctionByName(CallbackName);
				if (!Function)
				{
					MessageLog.Error(
						*FString::Printf(
							TEXT("@@ references unknown state callback function '%s'"),
							*FunctionName),
						GraphNode);
					continue;
				}

				const bool bReturnsVoid = Function->GetReturnProperty() == nullptr;
				int32 ParameterCount = 0;
				for (TFieldIterator<FProperty> It(Function); It; ++It)
				{
					FProperty* Parameter = *It;
					if (!Parameter->HasAnyPropertyFlags(CPF_Parm)
						|| Parameter->HasAnyPropertyFlags(CPF_ReturnParm))
					{
						continue;
					}
					++ParameterCount;
				}

				if (!bReturnsVoid || ParameterCount != 0)
				{
					MessageLog.Error(
						*FString::Printf(
							TEXT("@@ state callback function '%s' must be declared as "
								"void %s()"),
							*FunctionName, *FunctionName),
						GraphNode);
				}
			}
		}
	}
}

void FVoxelAnimCompilerContext::CopyTermDefaultsToDefaultObject(UObject* DefaultObject)
{
	Super::CopyTermDefaultsToDefaultObject(DefaultObject);

	if (!DefaultObject || !NewAnimBlueprintClass)
	{
		return;
	}

	TMap<UVoxelAnimGraphNode_Base*, int32> LinkIndexMap;
	TMap<UVoxelAnimGraphNode_Base*, uint8*> NodeBaseAddresses;

	int32 LinkIndex = 0;
	for (TFieldIterator<FProperty> It(DefaultObject->GetClass(), EFieldIteratorFlags::ExcludeSuper); It; ++It)
	{
		FProperty* TargetProperty = *It;
		UVoxelAnimGraphNode_Base* GraphNode = AllocatedNodePropertiesToNodes.FindRef(TargetProperty);
		if (!GraphNode)
		{
			continue;
		}

		const FStructProperty* SourceProperty = GraphNode->GetFNodeProperty();
		const void* SourceMemory = GraphNode->GetRuntimeNodeMemory();
		if (!SourceProperty || !SourceMemory)
		{
			continue;
		}

		uint8* DestinationMemory = TargetProperty->ContainerPtrToValuePtr<uint8>(DefaultObject);

		if (UVoxelAnimGraphNode_Sink* SinkNode = Cast<UVoxelAnimGraphNode_Sink>(GraphNode))
		{
			FVoxelAnimNode_Sink SinkCopy = SinkNode->AnimNode;
			SinkCopy.Name = AnimBP && AnimBP->AnimationGraph
				? AnimBP->AnimationGraph->GetFName()
				: FName(TEXT("AnimGraph"));
			TargetProperty->CopyCompleteValue(DestinationMemory, &SinkCopy);
		}
		else
		{
			TargetProperty->CopyCompleteValue(DestinationMemory, SourceMemory);
		}

		LinkIndexMap.Add(GraphNode, LinkIndex++);
		NodeBaseAddresses.Add(GraphNode, DestinationMemory);
	}

	for (const FVoxelAnimCompilerLinkRecord& Record : LinkRecords)
	{
		// State records carry no Link: they are addressed by state index instead
		// of by the fixed-offset arithmetic used by plain node links.
		const bool bIsStateLink = Record.StateIndex != INDEX_NONE;
		if (!Record.LinkingNode || !Record.LinkedNode || (!Record.Link && !bIsStateLink))
		{
			continue;
		}

		const int32* LinkedIndex = LinkIndexMap.Find(Record.LinkedNode);
		const int32* LinkingIndex = LinkIndexMap.Find(Record.LinkingNode);
		uint8* const* DestinationBase = NodeBaseAddresses.Find(Record.LinkingNode);
		if (!LinkedIndex || !LinkingIndex || !DestinationBase)
		{
			continue;
		}

		// State links live inside the state array, so their heap offset differs
		// between the visual node and the CDO. Patch them by state index instead
		// of by the generic fixed-offset arithmetic used by plain node links.
		if (bIsStateLink)
		{
			FVoxelAnimNode_StateMachine* DestinationMachine =
				reinterpret_cast<FVoxelAnimNode_StateMachine*>(*DestinationBase);
			if (DestinationMachine && DestinationMachine->StateMachine.States.IsValidIndex(Record.StateIndex))
			{
				FVoxelAnimStateMachineState& DestinationState =
					DestinationMachine->StateMachine.States[Record.StateIndex];

				// EntrySinkLinkID is the serialized field the runtime copies into
				// EntrySink when the state is entered. EntrySink itself is transient.
				DestinationState.EntrySinkLinkID = *LinkedIndex;
				DestinationState.EntrySink.LinkID = *LinkedIndex;
				DestinationState.EntrySink.AnimNode = nullptr;
			}

			continue;
		}

		const uint8* SourceBase = static_cast<const uint8*>(Record.LinkingNode->GetRuntimeNodeMemory());
		if (!SourceBase)
		{
			continue;
		}

		const int32 LinkOffset = static_cast<int32>(
			reinterpret_cast<const uint8*>(Record.Link) - SourceBase);
		FVoxelAnimNodeLink* DestinationLink = reinterpret_cast<FVoxelAnimNodeLink*>(
			*DestinationBase + LinkOffset);
		DestinationLink->LinkID = *LinkedIndex;
#if WITH_EDITORONLY_DATA
		DestinationLink->SourceLinkID = *LinkingIndex;
#endif
		DestinationLink->AnimNode = nullptr;
	}

	// Ensure any compilation errors are reflected in the Blueprint status.
	if (MessageLog.NumErrors > 0 && AnimBP)
	{
		AnimBP->Status = BS_Error;
	}
}

#undef LOCTEXT_NAMESPACE
