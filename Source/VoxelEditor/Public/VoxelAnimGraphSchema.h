// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "EdGraphSchema_K2.h"
#include "VoxelAnimGraphNode_Base.h"
#include "VoxelAnimGraphSchema.generated.h"

/**
 * Custom graph schema for Voxel Animation Graph.
 * Defines pin types, connection rules, and node factories.
 */
UCLASS()
class VOXELEDITOR_API UVoxelAnimGraphSchema : public UEdGraphSchema_K2
{
	GENERATED_BODY()

public:
	UVoxelAnimGraphSchema(const FObjectInitializer& ObjectInitializer);

	// UEdGraphSchema interface - match UEdGraphSchema_K2 signatures
	virtual void GetGraphDisplayInformation(const UEdGraph& Graph, FGraphDisplayInfo& DisplayInfo) const override;
	virtual void GetContextMenuActions(UToolMenu* Menu, UGraphNodeContextMenuContext* Context) const override;
	virtual FLinearColor GetPinTypeColor(const FEdGraphPinType& PinType) const override;
	virtual FText GetPinDisplayName(const UEdGraphPin* Pin) const override;
	virtual const FPinConnectionResponse CanCreateConnection(const UEdGraphPin* A, const UEdGraphPin* B) const override;
	virtual void BreakSinglePinLink(UEdGraphPin* SourcePin, UEdGraphPin* TargetPin) const override;
	virtual void CreateDefaultNodesForGraph(UEdGraph& Graph) const override;
	virtual FConnectionDrawingPolicy* CreateConnectionDrawingPolicy(int32 InBackLayerID, int32 InFrontLayerID, float InZoomFactor, const FSlateRect& InClippingRect, FSlateWindowElementList& InDrawElements, UEdGraph* InGraphObj) const override;
	virtual bool TryCreateConnection(UEdGraphPin* A, UEdGraphPin* B) const override;

	// Voxel Anim specific
	bool IsPosePin(const UEdGraphPin* Pin) const;
	FName GetPosePinCategory() const;
};