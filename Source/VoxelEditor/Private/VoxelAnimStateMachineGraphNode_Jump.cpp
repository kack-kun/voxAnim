// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimStateMachineGraphNode_Jump.h"

#define LOCTEXT_NAMESPACE "VoxelAnimStateMachineGraphNode_Jump"

UVoxelAnimStateMachineGraphNode_Jump::UVoxelAnimStateMachineGraphNode_Jump(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

FText UVoxelAnimStateMachineGraphNode_Jump::GetNodeTitle(ENodeTitleType::Type TitleType) const
{
	return JumpTargetStateName.IsNone()
		? LOCTEXT("JumpNodeTitle", "Jump")
		: FText::Format(LOCTEXT("JumpNodeTitleWithTarget", "Jump: {0}"), FText::FromName(JumpTargetStateName));
}

FLinearColor UVoxelAnimStateMachineGraphNode_Jump::GetNodeTitleColor() const
{
	return FLinearColor(0.75f, 0.65f, 0.1f);
}

FText UVoxelAnimStateMachineGraphNode_Jump::GetTooltipText() const
{
	return JumpTargetStateName.IsNone()
		? LOCTEXT("JumpNodeTooltip", "Jump: set the target state in the details panel")
		: FText::Format(LOCTEXT("JumpNodeTooltipWithTarget", "Jump to state: {0}"), FText::FromName(JumpTargetStateName));
}

void UVoxelAnimStateMachineGraphNode_Jump::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.Property
		&& PropertyChangedEvent.Property->GetFName()
			== GET_MEMBER_NAME_CHECKED(UVoxelAnimStateMachineGraphNode_Jump, JumpTargetStateName))
	{
		NotifyStateMachineChanged();
	}
}

#undef LOCTEXT_NAMESPACE
