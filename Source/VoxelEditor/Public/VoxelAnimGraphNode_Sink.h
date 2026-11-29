// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimGraphNode_Base.h"
#include "VoxelAnimNode_Sink.h"
#include "VoxelAnimGraphNode_Sink.generated.h"

/**
 * Visual node for the root Sink in the Voxel Animation Graph.
 * Has a single pose input pin that receives the final output pose.
 */
UCLASS(Meta = (DisplayName = "Sink"))
class VOXELEDITOR_API UVoxelAnimGraphNode_Sink : public UVoxelAnimGraphNode_Base
{
	GENERATED_BODY()

public:
	UVoxelAnimGraphNode_Sink(const FObjectInitializer& ObjectInitializer);

	// UEdGraphNode interface
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
	virtual void AllocateDefaultPins() override;
	virtual void ReconstructNode() override;
	virtual void PostPlacedNewNode() override;

	// Voxel Anim specific
	UEdGraphPin* GetInputPin() const override;

	// Compiler interface
	virtual UScriptStruct* GetFNodeType() const override;
	virtual FVoxelAnimNodeLink* GetLinkForInputPin(UEdGraphPin* Pin) override;
	virtual const FStructProperty* GetFNodeProperty() const override;
	virtual void* GetRuntimeNodeMemory() override;

	// Runtime node data (baked by compiler)
	UPROPERTY(Transient)
	FVoxelAnimNode_Sink AnimNode;
};