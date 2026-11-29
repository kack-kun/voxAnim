// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimGraphNode_Base.h"
#include "VoxelAnimGraphSchema.h"
#include "EdGraph/EdGraphPin.h"
#include "BlueprintActionDatabaseRegistrar.h"
#include "BlueprintNodeSpawner.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "VoxelAnimGraphNode_Base"

const FName FVoxelAnimPinCategory::Pose = TEXT("VoxelAnimPose");

UVoxelAnimGraphNode_Base::UVoxelAnimGraphNode_Base(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FText UVoxelAnimGraphNode_Base::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	// Base implementation - derived classes should override
	return Super::GetNodeTitle(TitleType);
}

FLinearColor UVoxelAnimGraphNode_Base::GetNodeTitleColor() const
{
	return FLinearColor(0.2f, 0.4f, 0.6f); // Dark blue for voxel anim nodes
}

FText UVoxelAnimGraphNode_Base::GetTooltipText() const
{
	// Base implementation - derived classes should override
	return LOCTEXT("VoxelAnimNodeTooltip", "Voxel Animation Node");
}

void UVoxelAnimGraphNode_Base::AllocateDefaultPins()
{
	Super::AllocateDefaultPins();
	CreateCustomPins();
}

void UVoxelAnimGraphNode_Base::ReconstructNode()
{
	Super::ReconstructNode();
	CreateCustomPins();
}

void UVoxelAnimGraphNode_Base::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	ReconstructNode();
}

bool UVoxelAnimGraphNode_Base::CanCreateUnderSpecifiedSchema(const UEdGraphSchema* DesiredSchema) const
{
	return DesiredSchema && DesiredSchema->IsA<UVoxelAnimGraphSchema>();
}

void UVoxelAnimGraphNode_Base::GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const
{
	UClass* ActionKey = GetClass();
	if (ActionRegistrar.IsOpenForRegistration(ActionKey))
	{
		UBlueprintNodeSpawner* NodeSpawner = UBlueprintNodeSpawner::Create(ActionKey);
		check(NodeSpawner);
		ActionRegistrar.AddBlueprintAction(ActionKey, NodeSpawner);
	}
}

FText UVoxelAnimGraphNode_Base::GetMenuCategory() const
{
	return LOCTEXT("VoxelAnimNodeCategory", "Voxel Animation");
}

UEdGraphPin* UVoxelAnimGraphNode_Base::GetInputPin() const
{
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin->Direction == EGPD_Input)
		{
			return Pin;
		}
	}
	return nullptr;
}

UEdGraphPin* UVoxelAnimGraphNode_Base::GetOutputPin() const
{
	for (UEdGraphPin* Pin : Pins)
	{
		if (Pin->Direction == EGPD_Output)
		{
			return Pin;
		}
	}
	return nullptr;
}

UEdGraphPin* UVoxelAnimGraphNode_Base::CreatePoseInputPin(const FName& PinName, const FText& FriendlyName)
{
	const FName Category = GetPosePinCategory();
	FName FinalPinName = PinName.IsNone() ? TEXT("Pose") : PinName;

	UEdGraphPin* NewPin = CreatePin(EGPD_Input, Category, FinalPinName);
	if (NewPin)
	{
		NewPin->PinFriendlyName = FriendlyName.IsEmpty() ? FText::FromName(FinalPinName) : FriendlyName;
		NewPin->bHidden = false;
	}
	return NewPin;
}

UEdGraphPin* UVoxelAnimGraphNode_Base::CreatePoseOutputPin(const FName& PinName, const FText& FriendlyName)
{
	const FName Category = GetPosePinCategory();
	FName FinalPinName = PinName.IsNone() ? TEXT("Pose") : PinName;

	UEdGraphPin* NewPin = CreatePin(EGPD_Output, Category, FinalPinName);
	if (NewPin)
	{
		NewPin->PinFriendlyName = FriendlyName.IsEmpty() ? FText::FromName(FinalPinName) : FriendlyName;
		NewPin->bHidden = false;
	}
	return NewPin;
}

#undef LOCTEXT_NAMESPACE