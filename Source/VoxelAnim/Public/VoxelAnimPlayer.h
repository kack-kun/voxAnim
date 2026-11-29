// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimGraphTypes.h"
#include "VoxelAnimationInstance.h"
#include "VoxelAnimPlayer.generated.h"

struct FVoxelAnimDataSource;
struct FVoxelPose;

/**
 * Holds the playback data produced by the graph and answers pose queries.
 *
 * The player is a plain value owned by the graph instance; the sequences it
 * references are kept alive by the node properties and instance defaults.
 */
struct VOXELANIM_API FVoxelAnimPlayer
{
public:
	void Reset();
	void SetPlaybackData(const FVoxelAnimPlaybackData& InData);

	const FVoxelAnimPlaybackData& GetPlaybackData() const { return PlaybackData; }
	const FVoxelAnimPlaybackEntry* GetPrimaryEntry() const { return PlaybackData.GetPrimaryEntry(); }

	/** Returns the pose for the current primary entry, or nullptr when there is none. */
	const FVoxelPose* GetCurrentPose(const FVoxelAnimDataSource*& OutData) const;
	int32 GetCurrentFrameIndex() const;

private:
	FVoxelAnimPlaybackData PlaybackData;
};

UCLASS(BlueprintType, Blueprintable)
class VOXELANIM_API UVoxelAnimPlayer : public UVoxelAnimationInstance
{
	GENERATED_BODY()
};
