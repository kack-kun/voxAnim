// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimNode_Base.h"
#include "VoxelAnimNode_Sink.generated.h"

/**
 * Final node of the animation graph. Forwards evaluation to its linked node.
 */
USTRUCT()
struct VOXELANIM_API FVoxelAnimNode_Sink : public FVoxelAnimNode_Base
{
	GENERATED_BODY()

	/** Name of the graph that owns this sink. The main graph is named "AnimGraph". */
	UPROPERTY(EditAnywhere, Category = "Sink")
	FName Name = TEXT("AnimGraph");

	UPROPERTY()
	FVoxelAnimNodeLink Result;

	bool IsMainSinkNode() const;
	bool HasAnimationData() const { return Result.LinkID != INDEX_NONE; }

	virtual void OnInitialize(const FVoxelAnimNodeInitContext& Context) override;
	virtual void OnUpdate(const FVoxelAnimNodeUpdateContext& Context) override;
	virtual void OnEvaluate(FVoxelAnimPlaybackData& OutData) override;
};
