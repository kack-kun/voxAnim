// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimGraphNode_Base.h"
#include "VoxelAnimAssets.h"
#include "VoxelAnimNode_PlaySequence.h"
#include "VoxelAnimGraphNode_PlaySequence.generated.h"

/**
 * Visual node for playing a Voxel Animation Sequence.
 * Has an output pose pin and properties for sequence, loop, and play rate.
 */
UCLASS(Meta = (DisplayName = "Play Sequence"))
class VOXELEDITOR_API UVoxelAnimGraphNode_PlaySequence : public UVoxelAnimGraphNode_Base
{
	GENERATED_BODY()

public:
	UVoxelAnimGraphNode_PlaySequence(const FObjectInitializer& ObjectInitializer);

	// UEdGraphNode interface
	virtual FText GetNodeTitle(ENodeTitleType::Type TitleType) const override;
	virtual FLinearColor GetNodeTitleColor() const override;
	virtual FText GetTooltipText() const override;
	virtual void AllocateDefaultPins() override;
	virtual void ReconstructNode() override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	void SyncRuntimeNode();

	// Voxel Anim specific
	UEdGraphPin* GetOutputPin() const override;

	// Properties exposed to the editor
	UPROPERTY(EditAnywhere, Category = "Sequence")
	TObjectPtr<UVoxelAnimSequence> Sequence = nullptr;

	UPROPERTY(EditAnywhere, Category = "Playback")
	bool bLoop = true;

	UPROPERTY(EditAnywhere, Category = "Playback", meta = (ClampMin = "-10.0", ClampMax = "10.0"))
	float PlayRate = 1.0f;

	// Compiler interface
	virtual UScriptStruct* GetFNodeType() const override;
	virtual FVoxelAnimNodeLink* GetLinkForInputPin(UEdGraphPin* Pin) override;
	virtual const FStructProperty* GetFNodeProperty() const override;
	virtual void* GetRuntimeNodeMemory() override;

	// Runtime node data (baked by compiler)
	UPROPERTY(Transient)
	FVoxelAnimNode_PlaySequence AnimNode;
};