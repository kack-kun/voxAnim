// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimGraphNode_PlaySequence.h"
#include "VoxelAnimGraphSchema.h"
#include "VoxelAnimNode_PlaySequence.h"
#include "EdGraph/EdGraphPin.h"

#define LOCTEXT_NAMESPACE "VoxelAnimGraphNode_PlaySequence"

UVoxelAnimGraphNode_PlaySequence::UVoxelAnimGraphNode_PlaySequence(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FText UVoxelAnimGraphNode_PlaySequence::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	FText Title = LOCTEXT("PlaySequenceNodeTitle", "Play Sequence");
	if (TitleType == ENodeTitleType::FullTitle && Sequence)
	{
		return FText::Format(LOCTEXT("PlaySequenceNodeTitleWithName", "Play Sequence: {0}"), FText::FromString(Sequence->GetName()));
	}
	return Title;
}

FLinearColor UVoxelAnimGraphNode_PlaySequence::GetNodeTitleColor() const
{
	return FLinearColor(0.1f, 0.6f, 0.2f); // Green for play sequence
}

FText UVoxelAnimGraphNode_PlaySequence::GetTooltipText() const
{
	return LOCTEXT("PlaySequenceNodeTooltip", "Plays a Voxel Animation Sequence");
}

void UVoxelAnimGraphNode_PlaySequence::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();
	CreatePoseOutputPin(TEXT("Pose"), LOCTEXT("PlaySequenceOutputPin", "Pose"));
}

void UVoxelAnimGraphNode_PlaySequence::ReconstructNode()
{
	Super::ReconstructNode();
	// Ensure we have exactly one output pose pin
	if (Pins.Num() == 0 || !GetOutputPin())
	{
		CreatePoseOutputPin(TEXT("Pose"), LOCTEXT("PlaySequenceOutputPin", "Pose"));
	}
}

void UVoxelAnimGraphNode_PlaySequence::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	SyncRuntimeNode();
}

void UVoxelAnimGraphNode_PlaySequence::SyncRuntimeNode()
{
	AnimNode.AnimSequence = Sequence;
	AnimNode.bLoopAnimation = bLoop;
	AnimNode.PlayRate = PlayRate;
}

UEdGraphPin* UVoxelAnimGraphNode_PlaySequence::GetOutputPin() const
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

UScriptStruct* UVoxelAnimGraphNode_PlaySequence::GetFNodeType() const
{
	return FVoxelAnimNode_PlaySequence::StaticStruct();
}

FVoxelAnimNodeLink* UVoxelAnimGraphNode_PlaySequence::GetLinkForInputPin(UEdGraphPin* Pin)
{
	// PlaySequence has no input pins
	return nullptr;
}

const FStructProperty* UVoxelAnimGraphNode_PlaySequence::GetFNodeProperty() const
{
	return FindFProperty<FStructProperty>(GetClass(), GET_MEMBER_NAME_CHECKED(UVoxelAnimGraphNode_PlaySequence, AnimNode));
}

void* UVoxelAnimGraphNode_PlaySequence::GetRuntimeNodeMemory()
{
	return &AnimNode;
}

#undef LOCTEXT_NAMESPACE