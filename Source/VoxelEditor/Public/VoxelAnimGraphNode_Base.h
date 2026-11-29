// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "K2Node.h"
#include "VoxelAnimNode_Base.h"
#include "VoxelAnimGraphNode_Base.generated.h"

/**
 * Pin category for Voxel Animation Pose links.
 */
struct VOXELEDITOR_API FVoxelAnimPinCategory
{
	static const FName Pose;
};

/**
 * Base class for all visual nodes in the Voxel Animation Graph.
 * Provides common functionality like pose pin helpers.
 */
UCLASS(Abstract, HideCategories = (Object), Meta = (DisplayName = "Voxel Anim Node Base"))
class VOXELEDITOR_API UVoxelAnimGraphNode_Base : public UK2Node
{
	GENERATED_BODY()

public:
	UVoxelAnimGraphNode_Base(const FObjectInitializer& ObjectInitializer);

	// UEdGraphNode interface
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
	virtual void AllocateDefaultPins() override;
	virtual void ReconstructNode() override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual bool ShouldShowNodeProperties() const override { return true; }
	virtual bool CanCreateUnderSpecifiedSchema(const UEdGraphSchema* DesiredSchema) const override;
	virtual void GetMenuActions(FBlueprintActionDatabaseRegistrar& ActionRegistrar) const override;
	virtual FText GetMenuCategory() const override;

	/** Anim sub-graphs are authored data, never K2 code to merge into the ubergraph. */
	virtual bool ShouldMergeChildGraphs() const override { return false; }

	// Voxel Anim specific
	virtual UEdGraphPin* GetInputPin() const;
	virtual UEdGraphPin* GetOutputPin() const;
	virtual UEdGraphPin* GetPoseInputPin() const { return GetInputPin(); }
	virtual UEdGraphPin* GetPoseOutputPin() const { return GetOutputPin(); }

	// Compiler interface methods - override in derived classes
	virtual UScriptStruct* GetFNodeType() const PURE_VIRTUAL(UVoxelAnimGraphNode_Base::GetFNodeType, return nullptr;);
	virtual FVoxelAnimNodeLink* GetLinkForInputPin(UEdGraphPin* Pin) PURE_VIRTUAL(UVoxelAnimGraphNode_Base::GetLinkForInputPin, return nullptr;);
	virtual const FStructProperty* GetFNodeProperty() const PURE_VIRTUAL(UVoxelAnimGraphNode_Base::GetFNodeProperty, return nullptr;);
	virtual void* GetRuntimeNodeMemory() PURE_VIRTUAL(UVoxelAnimGraphNode_Base::GetRuntimeNodeMemory, return nullptr;);

protected:
	// Helper to create a pose input pin
	UEdGraphPin* CreatePoseInputPin(const FName& PinName = NAME_None, const FText& FriendlyName = FText::GetEmpty());
	// Helper to create a pose output pin
	UEdGraphPin* CreatePoseOutputPin(const FName& PinName = NAME_None, const FText& FriendlyName = FText::GetEmpty());

	// Called when pins are recreated, allows derived classes to add custom pins
	virtual void CreateCustomPins() {}

	// Access to schema
	FName GetPosePinCategory() const { return FVoxelAnimPinCategory::Pose; }
};