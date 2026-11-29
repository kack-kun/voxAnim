// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimNode_Sink.h"

bool FVoxelAnimNode_Sink::IsMainSinkNode() const
{
	static const FName MainGraphName(TEXT("AnimGraph"));
	return Name.IsEqual(MainGraphName);
}

void FVoxelAnimNode_Sink::OnInitialize(const FVoxelAnimNodeInitContext& Context)
{
	Result.Initialize(Context);
}

void FVoxelAnimNode_Sink::OnUpdate(const FVoxelAnimNodeUpdateContext& Context)
{
	Result.Update(Context);
}

void FVoxelAnimNode_Sink::OnEvaluate(FVoxelAnimPlaybackData& OutData)
{
	Result.Evaluate(OutData);
}
