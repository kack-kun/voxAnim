// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimCompilerTestInstance.h"
#include "UObject/UnrealType.h"

bool UVoxelAnimCompilerTestInstance::ShouldTransition(float StateTime, int32 StateIndex)
{
	LastConditionStateTime = StateTime;
	LastConditionStateIndex = StateIndex;
	return bCondition;
}

void UVoxelAnimCompilerTestInstance::OnEnterState()
{
	UpdateCurrentStateName();
	EnteredStates.Add(CurrentStateName);
}

void UVoxelAnimCompilerTestInstance::OnExitState()
{
	UpdateCurrentStateName();
	ExitedStates.Add(CurrentStateName);
}

void UVoxelAnimCompilerTestInstance::UpdateCurrentStateName()
{
	CurrentStateName = NAME_None;

	if (UClass* InstanceClass = GetClass())
	{
		// Iterate all properties to find the baked state machine node.
		// Note: We don't use ExcludeSuper because we want to be sure to find it
		// even if the hierarchy is complex, though here it's in the leaf class.
		for (TFieldIterator<FProperty> It(InstanceClass); It; ++It)
		{
			if (FStructProperty* StructProp = CastField<FStructProperty>(*It))
			{
				if (StructProp->Struct == FVoxelAnimNode_StateMachine::StaticStruct())
				{
					FVoxelAnimNode_StateMachine* StateMachine =
						StructProp->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(this);
					if (StateMachine)
					{
						CurrentStateName = StateMachine->GetCurrentStateName();
						break;
					}
				}
			}
		}
	}
}
