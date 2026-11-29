// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimStateGraphNode_Output.h"

#include "VoxelAnimGraphNode_Base.h"
#include "EdGraph/EdGraphPin.h"

#define LOCTEXT_NAMESPACE "VoxelAnimStateGraphNode_Output"

UVoxelAnimStateGraphNode_Output::UVoxelAnimStateGraphNode_Output(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bCanRenameNode = false;
}

FText UVoxelAnimStateGraphNode_Output::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return LOCTEXT("OutputNodeTitle", "Output Animation");
}

FLinearColor UVoxelAnimStateGraphNode_Output::GetNodeTitleColor() const
{
	return FLinearColor(0.1f, 0.5f, 0.8f);
}

FText UVoxelAnimStateGraphNode_Output::GetTooltipText() const
{
	return LOCTEXT("OutputNodeTooltip", "Final animation pose of this state");
}

void UVoxelAnimStateGraphNode_Output::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();

	UEdGraphPin* ResultPin = CreatePin(EGPD_Input, FVoxelAnimPinCategory::Pose, TEXT("Result"));
	if (ResultPin)
	{
		ResultPin->PinFriendlyName = LOCTEXT("ResultPin", "Result");
	}
}

UEdGraphPin* UVoxelAnimStateGraphNode_Output::GetResultPin() const
{
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin->Direction == EGPD_Input && Pin->PinType.PinCategory == FVoxelAnimPinCategory::Pose)
		{
			return Pin;
		}
	}
	return nullptr;
}

#undef LOCTEXT_NAMESPACE
