// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimStateMachineGraphNode_Conduit.h"

#define LOCTEXT_NAMESPACE "VoxelAnimStateMachineGraphNode_Conduit"

UVoxelAnimStateMachineGraphNode_Conduit::UVoxelAnimStateMachineGraphNode_Conduit(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FText UVoxelAnimStateMachineGraphNode_Conduit::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return LOCTEXT("ConduitNodeTitle", "Conduit");
}

FLinearColor UVoxelAnimStateMachineGraphNode_Conduit::GetNodeTitleColor() const
{
	return FLinearColor(0.2f, 0.6f, 0.3f);
}

FText UVoxelAnimStateMachineGraphNode_Conduit::GetTooltipText() const
{
	return LOCTEXT("ConduitNodeTooltip", "Conduit: transitions chain through this node");
}

#undef LOCTEXT_NAMESPACE
