// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimGraphNode_Sink.h"
#include "VoxelAnimGraphSchema.h"
#include "EdGraph/EdGraphPin.h"

#define LOCTEXT_NAMESPACE "VoxelAnimGraphNode_Sink"

UVoxelAnimGraphNode_Sink::UVoxelAnimGraphNode_Sink(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bCanRenameNode = false;
}

FText UVoxelAnimGraphNode_Sink::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return LOCTEXT("SinkNodeTitle", "Output Animation");
}

FLinearColor UVoxelAnimGraphNode_Sink::GetNodeTitleColor() const
{
	return FLinearColor(0.1f, 0.5f, 0.8f); // Professional blue-grey for output animation
}

FText UVoxelAnimGraphNode_Sink::GetTooltipText() const
{
	return LOCTEXT("SinkNodeTooltip", "Output animation pose of the Voxel Animation Graph");
}

void UVoxelAnimGraphNode_Sink::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();
	CreatePoseInputPin(TEXT("Result"), LOCTEXT("SinkInputPin", "Result"));
}

void UVoxelAnimGraphNode_Sink::ReconstructNode()
{
	Super::ReconstructNode();
	// Ensure we have exactly one input pose pin named Result
	if (Pins.Num() == 0 || !GetInputPin())
	{
		CreatePoseInputPin(TEXT("Result"), LOCTEXT("SinkInputPin", "Result"));
	}
}

void UVoxelAnimGraphNode_Sink::PostPlacedNewNode()
{
	Super::PostPlacedNewNode();
	AllocateDefaultPins();
}

UEdGraphPin* UVoxelAnimGraphNode_Sink::GetInputPin() const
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

UScriptStruct* UVoxelAnimGraphNode_Sink::GetFNodeType() const
{
	return FVoxelAnimNode_Sink::StaticStruct();
}

FVoxelAnimNodeLink* UVoxelAnimGraphNode_Sink::GetLinkForInputPin(UEdGraphPin* Pin)
{
	if (Pin == GetInputPin())
	{
		return &AnimNode.Result;
	}
	return nullptr;
}

const FStructProperty* UVoxelAnimGraphNode_Sink::GetFNodeProperty() const
{
	return FindFProperty<FStructProperty>(GetClass(), GET_MEMBER_NAME_CHECKED(UVoxelAnimGraphNode_Sink, AnimNode));
}

void* UVoxelAnimGraphNode_Sink::GetRuntimeNodeMemory()
{
	return &AnimNode;
}

#undef LOCTEXT_NAMESPACE