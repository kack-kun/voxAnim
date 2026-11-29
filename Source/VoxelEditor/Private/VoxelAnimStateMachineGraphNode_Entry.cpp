// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimStateMachineGraphNode_Entry.h"

#include "VoxelAnimStateMachineGraphNode_State.h"
#include "EdGraph/EdGraphPin.h"

#define LOCTEXT_NAMESPACE "VoxelAnimStateMachineGraphNode_Entry"

UVoxelAnimStateMachineGraphNode_Entry::UVoxelAnimStateMachineGraphNode_Entry(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bCanRenameNode = false;
}

FText UVoxelAnimStateMachineGraphNode_Entry::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return LOCTEXT("EntryNodeTitle", "Entry");
}

FLinearColor UVoxelAnimStateMachineGraphNode_Entry::GetNodeTitleColor() const
{
	return FLinearColor(0.2f, 0.7f, 0.2f);
}

FText UVoxelAnimStateMachineGraphNode_Entry::GetTooltipText() const
{
	return LOCTEXT("EntryNodeTooltip", "Entry point of the state machine");
}

void UVoxelAnimStateMachineGraphNode_Entry::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();
	CreateExecOutputPin(TEXT("Out"), LOCTEXT("EntryOutPin", "Out"));
}

UVoxelAnimStateMachineGraphNode_State* UVoxelAnimStateMachineGraphNode_Entry::GetEntryState() const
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

#undef LOCTEXT_NAMESPACE
