// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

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
