// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimStateMachine.h"

int32 FVoxelAnimStateMachine::GetStateCount() const
{
	return States.Num();
}

int32 FVoxelAnimStateMachine::FindStateIndex(FName StateName) const
{
	if (StateName.IsNone())
	{
		return INDEX_NONE;
	}

	for (int32 Index = 0; Index < States.Num(); ++Index)
	{
		if (States[Index].Name == StateName)
		{
			return Index;
		}
	}

	return INDEX_NONE;
}
