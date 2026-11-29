// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimTransitionGraphNode_Result.h"

#include "VoxelAnimStateMachineGraphNode_Transition.h"
#include "VoxelAnimTransitionGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"

#define LOCTEXT_NAMESPACE "VoxelAnimTransitionGraphNode_Result"

UVoxelAnimTransitionGraphNode_Result::UVoxelAnimTransitionGraphNode_Result(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bCanRenameNode = false;
}

FText UVoxelAnimTransitionGraphNode_Result::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return LOCTEXT("ResultNodeTitle", "Result");
}

FLinearColor UVoxelAnimTransitionGraphNode_Result::GetNodeTitleColor() const
{
	return FLinearColor(0.35f, 0.35f, 0.35f);
}

FText UVoxelAnimTransitionGraphNode_Result::GetTooltipText() const
{
	return LOCTEXT("ResultNodeTooltip", "Result of the transition rule");
}

void UVoxelAnimTransitionGraphNode_Result::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();

	UEdGraphPin* ResultPin = CreatePin(EGPD_Input, UEdGraphSchema_K2::PC_Boolean, TEXT("CanEnterTransition"));
	if (ResultPin)
	{
		ResultPin->PinFriendlyName = LOCTEXT("CanEnterTransitionPin", "Can Enter Transition");
		ResultPin->DefaultValue = bCanEnterTransition ? TEXT("true") : TEXT("false");
	}
}

void UVoxelAnimTransitionGraphNode_Result::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	UpdateResultPin();

	if (UVoxelAnimTransitionGraph* TransitionGraph = Cast<UVoxelAnimTransitionGraph>(GetGraph()))
	{
		if (UVoxelAnimStateMachineGraphNode_Transition* TransitionNode = TransitionGraph->OwnerTransitionNode)
		{
			TransitionNode->NotifyStateMachineChanged();
		}
	}
}

UEdGraphPin* UVoxelAnimTransitionGraphNode_Result::GetResultPin() const
{
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin->Direction == EGPD_Input && Pin->PinType.PinCategory == UEdGraphSchema_K2::PC_Boolean)
		{
			return Pin;
		}
	}
	return nullptr;
}

void UVoxelAnimTransitionGraphNode_Result::UpdateResultPin()
{
	if (UEdGraphPin* ResultPin = GetResultPin())
	{
		ResultPin->DefaultValue = bCanEnterTransition ? TEXT("true") : TEXT("false");
	}
}

#undef LOCTEXT_NAMESPACE
