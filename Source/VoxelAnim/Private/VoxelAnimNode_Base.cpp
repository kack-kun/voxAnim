// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimNode_Base.h"

#include "VoxelAnimGeneratedClass.h"
#include "VoxelAnimGraphInstance.h"

void FVoxelAnimNodeLink::Initialize(const FVoxelAnimNodeInitContext& Context)
{
	if (!AnimNode && LinkID != INDEX_NONE && Context.AnimClass && Context.Instance)
	{
		AnimNode = Context.AnimClass->GetAnimNodeByLinkID(Context.Instance, LinkID);
	}

	if (AnimNode)
	{
		AnimNode->Initialize(Context);
	}
}

void FVoxelAnimNodeLink::Update(const FVoxelAnimNodeUpdateContext& Context)
{
	if (AnimNode)
	{
		AnimNode->Update(Context);
	}
}

void FVoxelAnimNodeLink::Evaluate(FVoxelAnimPlaybackData& OutData)
{
	if (AnimNode)
	{
		AnimNode->Evaluate(OutData);
	}
}

void FVoxelAnimNode_Base::Initialize(const FVoxelAnimNodeInitContext& Context)
{
	OnInitialize(Context);
}

void FVoxelAnimNode_Base::Update(const FVoxelAnimNodeUpdateContext& Context)
{
	OnUpdate(Context);
}

void FVoxelAnimNode_Base::Evaluate(FVoxelAnimPlaybackData& OutData)
{
	OnEvaluate(OutData);
}
