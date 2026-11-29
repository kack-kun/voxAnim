// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimPlayer.h"

#include "VoxelAnimAssets.h"

void FVoxelAnimPlayer::Reset()
{
	PlaybackData.Reset();
}

void FVoxelAnimPlayer::SetPlaybackData(const FVoxelAnimPlaybackData& InData)
{
	PlaybackData = InData;
}

const FVoxelPose* FVoxelAnimPlayer::GetCurrentPose(const FVoxelAnimDataSource*& OutData) const
{
	OutData = nullptr;

	const FVoxelAnimPlaybackEntry* Entry = GetPrimaryEntry();
	if (!Entry || !Entry->Sequence)
	{
		return nullptr;
	}

	OutData = Entry->Sequence->GetVoxelData(0);
	if (!OutData)
	{
		return nullptr;
	}

	int32 FrameIndex = Entry->Sequence->GetFrameIndexAtTime(Entry->PlaybackTime);
	if (!Entry->bLooping && Entry->PlaybackTime >= Entry->Sequence->GetTotalDuration())
	{
		FrameIndex = Entry->Sequence->GetNumberOfFrames() - 1;
	}

	return Entry->Sequence->GetPoseAtIndex(FrameIndex);
}

int32 FVoxelAnimPlayer::GetCurrentFrameIndex() const
{
	const FVoxelAnimPlaybackEntry* Entry = GetPrimaryEntry();
	if (!Entry || !Entry->Sequence)
	{
		return INDEX_NONE;
	}

	if (!Entry->bLooping && Entry->PlaybackTime >= Entry->Sequence->GetTotalDuration())
	{
		return Entry->Sequence->GetNumberOfFrames() - 1;
	}

	return Entry->Sequence->GetFrameIndexAtTime(Entry->PlaybackTime);
}
