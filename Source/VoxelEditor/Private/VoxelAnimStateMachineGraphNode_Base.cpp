// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimStateMachineGraphNode_Base.h"

#include "VoxelAnimStateMachineGraph.h"
#include "VoxelAnimGraphNode_StateMachine.h"
#include "EdGraph/EdGraphPin.h"

#define LOCTEXT_NAMESPACE "VoxelAnimStateMachineGraphNode_Base"

const FName FVoxelAnimStateMachinePinCategory::Exec = TEXT("exec");

UVoxelAnimStateMachineGraphNode_Base::UVoxelAnimStateMachineGraphNode_Base(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FLinearColor UVoxelAnimStateMachineGraphNode_Base::GetNodeTitleColor() const
{
	return FLinearColor(0.25f, 0.25f, 0.25f);
}

FText UVoxelAnimStateMachineGraphNode_Base::GetTooltipText() const
{
	return LOCTEXT("BaseNodeTooltip", "State machine node");
}

void UVoxelAnimStateMachineGraphNode_Base::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();
}

UEdGraphPin* UVoxelAnimStateMachineGraphNode_Base::GetInputPin() const
{
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin->Direction == EGPD_Input && Pin->PinType.PinCategory == FVoxelAnimStateMachinePinCategory::Exec)
		{
			return Pin;
		}
	}
	return nullptr;
}

UEdGraphPin* UVoxelAnimStateMachineGraphNode_Base::GetOutputPin() const
{
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin->Direction == EGPD_Output && Pin->PinType.PinCategory == FVoxelAnimStateMachinePinCategory::Exec)
		{
			return Pin;
		}
	}
	return nullptr;
}

UVoxelAnimStateMachineGraph* UVoxelAnimStateMachineGraphNode_Base::GetStateMachineGraph() const
{
	return Cast<UVoxelAnimStateMachineGraph>(GetGraph());
}

UVoxelAnimGraphNode_StateMachine* UVoxelAnimStateMachineGraphNode_Base::GetOwnerStateMachineNode() const
{
	UVoxelAnimStateMachineGraph* Graph = GetStateMachineGraph();
	return Graph ? Graph->OwnerStateMachineNode.Get() : nullptr;
}

void UVoxelAnimStateMachineGraphNode_Base::NotifyStateMachineChanged()
{
	if (UVoxelAnimGraphNode_StateMachine* Owner = GetOwnerStateMachineNode())
	{
		Owner->OnStateMachineGraphChanged();
	}
}

UEdGraphPin* UVoxelAnimStateMachineGraphNode_Base::CreateExecInputPin(const FName& PinName, const FText& FriendlyName)
{
	UEdGraphPin* Pin = CreatePin(EGPD_Input, FVoxelAnimStateMachinePinCategory::Exec, PinName);
	if (Pin)
	{
		Pin->PinFriendlyName = FriendlyName;
	}
	return Pin;
}

UEdGraphPin* UVoxelAnimStateMachineGraphNode_Base::CreateExecOutputPin(const FName& PinName, const FText& FriendlyName)
{
	UEdGraphPin* Pin = CreatePin(EGPD_Output, FVoxelAnimStateMachinePinCategory::Exec, PinName);
	if (Pin)
	{
		Pin->PinFriendlyName = FriendlyName;
	}
	return Pin;
}

#undef LOCTEXT_NAMESPACE
