// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "UObject/ObjectPtr.h"
#include "VoxelAnimGraphTypes.generated.h"

class UVoxelAnimSequence;

/**
 * One sequence contribution produced by the animation graph.
 *
 * The mesh renders the entry with the highest weight. Phase 1 only ever
 * produces a single entry, but the data is already shaped for future blending.
 */
USTRUCT(BlueprintType)
struct VOXELANIM_API FVoxelAnimPlaybackEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Voxel Animation")
	TObjectPtr<UVoxelAnimSequence> Sequence = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Voxel Animation")
	float PlaybackTime = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Voxel Animation")
	float Weight = 1.0f;

	/** When false, a playback time at the end of the sequence holds the final frame. */
	UPROPERTY(BlueprintReadOnly, Category = "Voxel Animation")
	bool bLooping = true;
};

/**
 * Result of evaluating the animation graph for one frame.
 */
USTRUCT(BlueprintType)
struct VOXELANIM_API FVoxelAnimPlaybackData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Voxel Animation")
	TArray<FVoxelAnimPlaybackEntry> Entries;

	void Reset()
	{
		Entries.Reset();
	}

	bool IsValid() const
	{
		return Entries.Num() > 0;
	}

	/** Returns the entry with the highest weight, or nullptr when there is no data. */
	const FVoxelAnimPlaybackEntry* GetPrimaryEntry() const
	{
		const FVoxelAnimPlaybackEntry* Primary = nullptr;
		for (const FVoxelAnimPlaybackEntry& Entry : Entries)
		{
			if (!Primary || Entry.Weight > Primary->Weight)
			{
				Primary = &Entry;
			}
		}

		return Primary;
	}
};
