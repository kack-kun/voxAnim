// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimNode_PlaySequence.h"

#include "VoxelAnimAssets.h"
#include "VoxelAnimGraphInstance.h"

void FVoxelAnimNode_PlaySequence::OnInitialize(const FVoxelAnimNodeInitContext& Context)
{
	ActiveSequence = AnimSequence;
	bActiveLoop = bLoopAnimation;
	ActivePlayRate = PlayRate;

	// Bootstrap path: a node without an explicit sequence uses the graph
	// instance defaults, which can be configured in the Blueprint Class Defaults.
	if (!ActiveSequence && Context.Instance)
	{
		ActiveSequence = Context.Instance->DefaultSequence;
		bActiveLoop = Context.Instance->bDefaultLoop;
		ActivePlayRate = Context.Instance->DefaultPlayRate;
	}

	ActivePlayRate = FMath::Clamp(ActivePlayRate, -10.0f, 10.0f);
	PlaybackTime = 0.0f;

	if (ActiveSequence)
	{
		const float Duration = ActiveSequence->GetTotalDuration();
		if (Duration > 0.0f)
		{
			const float Start = FMath::Clamp(StartPosition, 0.0f, Duration);
			PlaybackTime = ActivePlayRate >= 0.0f ? Start : Duration - Start;
		}
	}
}

void FVoxelAnimNode_PlaySequence::OnUpdate(const FVoxelAnimNodeUpdateContext& Context)
{
	if (!ActiveSequence)
	{
		return;
	}

	const float Duration = ActiveSequence->GetTotalDuration();
	if (Duration <= 0.0f)
	{
		PlaybackTime = 0.0f;
		return;
	}

	PlaybackTime += Context.DeltaTime * ActivePlayRate;
	if (bActiveLoop)
	{
		PlaybackTime = FMath::Fmod(PlaybackTime, Duration);
		if (PlaybackTime < 0.0f)
		{
			PlaybackTime += Duration;
		}
	}
	else
	{
		PlaybackTime = FMath::Clamp(PlaybackTime, 0.0f, Duration);
	}
}

void FVoxelAnimNode_PlaySequence::OnEvaluate(FVoxelAnimPlaybackData& OutData)
{
	if (!ActiveSequence || ActiveSequence->GetNumberOfFrames() <= 0)
	{
		return;
	}

	FVoxelAnimPlaybackEntry& Entry = OutData.Entries.AddDefaulted_GetRef();
	Entry.Sequence = ActiveSequence;
	Entry.PlaybackTime = PlaybackTime;
	Entry.Weight = 1.0f;
	Entry.bLooping = bActiveLoop;
}
