// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimNode_Base.h"
#include "VoxelAnimNode_PlaySequence.generated.h"

class UVoxelAnimSequence;

/**
 * Plays one voxel animation sequence and exposes its playback time.
 *
 * Phase 1 bootstrap: when AnimSequence is null the node uses the owning graph
 * instance defaults (DefaultSequence / bDefaultLoop / DefaultPlayRate). This
 * makes the graph usable from Class Defaults before the graph editor exists.
 */
USTRUCT()
struct VOXELANIM_API FVoxelAnimNode_PlaySequence : public FVoxelAnimNode_Base
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Play Sequence")
	TObjectPtr<UVoxelAnimSequence> AnimSequence = nullptr;

	UPROPERTY(EditAnywhere, Category = "Play Sequence")
	bool bLoopAnimation = true;

	UPROPERTY(EditAnywhere, Category = "Play Sequence", meta = (ClampMin = "-10.0", ClampMax = "10.0"))
	float PlayRate = 1.0f;

	UPROPERTY(EditAnywhere, Category = "Play Sequence", meta = (ClampMin = "0.0"))
	float StartPosition = 0.0f;

	UPROPERTY(Transient)
	float PlaybackTime = 0.0f;

	/** Sequence actually used after applying the instance fallback. */
	UPROPERTY(Transient)
	TObjectPtr<UVoxelAnimSequence> ActiveSequence = nullptr;

	UPROPERTY(Transient)
	bool bActiveLoop = true;

	UPROPERTY(Transient)
	float ActivePlayRate = 1.0f;

	virtual void OnInitialize(const FVoxelAnimNodeInitContext& Context) override;
	virtual void OnUpdate(const FVoxelAnimNodeUpdateContext& Context) override;
	virtual void OnEvaluate(FVoxelAnimPlaybackData& OutData) override;
};
