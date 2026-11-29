// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimNode_StateMachine.h"

#include "VoxelAnimGraphInstance.h"
#include "UObject/UnrealType.h"

namespace
{
	/** Debug history is bounded so long-running instances do not grow without limit. */
	constexpr int32 MaxTransitionHistory = 16;
}

void FVoxelAnimNode_StateMachine::OnInitialize(const FVoxelAnimNodeInitContext& Context)
{
	CachedInitContext = Context;

	StateNameToIndex.Reset();
	for (int32 Index = 0; Index < StateMachine.States.Num(); ++Index)
	{
		const FName StateName = StateMachine.States[Index].Name;
		if (!StateName.IsNone())
		{
			StateNameToIndex.Add(StateName, Index);
		}
	}

	TransitionHistory.Reset();
	VisitedTransitions.Reset();

	int32 InitialIndex = StateMachine.InitialState;
	if (!StateMachine.States.IsValidIndex(InitialIndex))
	{
		InitialIndex = StateMachine.States.Num() > 0 ? 0 : INDEX_NONE;
	}

	// The initial state goes through the same entry path as any other state.
	CurrentStateIndex = INDEX_NONE;
	StateTime = 0.0f;
	if (InitialIndex != INDEX_NONE)
	{
		EnterState(InitialIndex, Context);
	}
}

void FVoxelAnimNode_StateMachine::OnUpdate(const FVoxelAnimNodeUpdateContext& Context)
{
	if (StateMachine.States.IsValidIndex(CurrentStateIndex))
	{
		StateMachine.States[CurrentStateIndex].EntrySink.Update(Context);
	}

	StateTime += Context.DeltaTime;
}

void FVoxelAnimNode_StateMachine::OnEvaluate(FVoxelAnimPlaybackData& OutData)
{
	if (!StateMachine.States.IsValidIndex(CurrentStateIndex))
	{
		return;
	}

	VisitedTransitions.Reset();

	// Transitions compete by priority. At most one normal transition fires per
	// evaluation; after the first transition (normal or conduit), only conduits
	// may chain from the entered state.
	EvaluateTransitions();

	if (!StateMachine.States.IsValidIndex(CurrentStateIndex))
	{
		return;
	}

	StateMachine.States[CurrentStateIndex].EntrySink.Evaluate(OutData);
}

void FVoxelAnimNode_StateMachine::EnterState(int32 NewStateIndex, const FVoxelAnimNodeInitContext& Context)
{
	if (!StateMachine.States.IsValidIndex(NewStateIndex))
	{
		return;
	}

	if (StateMachine.States.IsValidIndex(CurrentStateIndex))
	{
		InvokeStateFunction(StateMachine.States[CurrentStateIndex].OnExitFunctionName);
	}

	CurrentStateIndex = NewStateIndex;
	StateTime = 0.0f;

	FVoxelAnimStateMachineState& State = StateMachine.States[NewStateIndex];
	State.EntrySink.LinkID = State.EntrySinkLinkID;

	// Re-initializing the state's entry sink restarts its playback from frame 0.
	State.EntrySink.Initialize(Context);

	InvokeStateFunction(State.OnEnterFunctionName);
}

FName FVoxelAnimNode_StateMachine::GetCurrentStateName() const
{
	return StateMachine.States.IsValidIndex(CurrentStateIndex)
		? StateMachine.States[CurrentStateIndex].Name
		: NAME_None;
}

void FVoxelAnimNode_StateMachine::EvaluateTransitions()
{
	// Each transition is visited at most once per evaluation, so a closed chain
	// of satisfied transitions terminates instead of hanging.
	bool bTookTransition = false;
	const int32 MaxSteps = FMath::Max(1, StateMachine.Transitions.Num() + 1);

	for (int32 Step = 0; Step < MaxSteps; ++Step)
	{
		const int32 TransitionIndex = FindSatisfiedTransition(bTookTransition);
		if (TransitionIndex == INDEX_NONE)
		{
			break;
		}

		ApplyTransition(TransitionIndex);
		bTookTransition = true;
	}
}

bool FVoxelAnimNode_StateMachine::ApplyTransition(int32 TransitionIndex)
{
	if (!StateMachine.Transitions.IsValidIndex(TransitionIndex))
	{
		return false;
	}

	const FVoxelAnimStateMachineTransition& Transition = StateMachine.Transitions[TransitionIndex];
	const int32 SourceIndex = CurrentStateIndex;
	const int32 TargetIndex = ResolveTransitionTarget(Transition);
	const uint64 Key = MakeTransitionKey(SourceIndex, TransitionIndex);

	// Mark the transition before validating the target so an invalid target can
	// never make the evaluation loop retry it forever.
	VisitedTransitions.Add(Key);

	if (!StateMachine.States.IsValidIndex(TargetIndex))
	{
		return false;
	}

	EnterState(TargetIndex, CachedInitContext);
	RecordTransition(SourceIndex, TargetIndex);
	return true;
}

int32 FVoxelAnimNode_StateMachine::FindSatisfiedTransition(bool bConduitsOnly) const
{
	int32 BestIndex = INDEX_NONE;
	int32 BestPriority = MAX_int32;

	for (int32 Index = 0; Index < StateMachine.Transitions.Num(); ++Index)
	{
		const FVoxelAnimStateMachineTransition& Transition = StateMachine.Transitions[Index];
		if (Transition.SourceStateIndex != CurrentStateIndex)
		{
			continue;
		}

		if (bConduitsOnly && !Transition.bIsConduit)
		{
			continue;
		}

		if (VisitedTransitions.Contains(MakeTransitionKey(CurrentStateIndex, Index)))
		{
			continue;
		}

		// Strictly lower priority wins; equal priority keeps the first declared
		// transition, so candidates that cannot win are skipped before evaluating
		// their conditions.
		if (BestIndex != INDEX_NONE && Transition.Priority >= BestPriority)
		{
			continue;
		}

		if (!IsTransitionSatisfied(Transition))
		{
			continue;
		}

		BestIndex = Index;
		BestPriority = Transition.Priority;
	}

	return BestIndex;
}

bool FVoxelAnimNode_StateMachine::IsTransitionSatisfied(const FVoxelAnimStateMachineTransition& Transition) const
{
	if (!Transition.ConditionFunctionName.IsNone())
	{
		return EvaluateConditionFunction(Transition.ConditionFunctionName);
	}

	if (Transition.bHasCondition)
	{
		return Transition.ConditionValue;
	}

	return true;
}

int32 FVoxelAnimNode_StateMachine::ResolveTransitionTarget(const FVoxelAnimStateMachineTransition& Transition) const
{
	if (!Transition.JumpName.IsNone())
	{
		const int32* FoundIndex = StateNameToIndex.Find(Transition.JumpName);
		return FoundIndex ? *FoundIndex : INDEX_NONE;
	}

	return Transition.TargetStateIndex;
}

bool FVoxelAnimNode_StateMachine::EvaluateConditionFunction(FName FunctionName) const
{
	UVoxelAnimGraphInstance* Instance = CachedInitContext.Instance;
	if (!Instance || FunctionName.IsNone())
	{
		return false;
	}

	UFunction* Function = Instance->FindFunction(FunctionName);
	if (!Function)
	{
		return false;
	}

	// Design Q4 (settled): condition UFunctions are invoked with the minimal
	// state context (state index + frame info) of the state being evaluated.
	// The Phase 2 condition contract passes the context as typed parameters
	// (float StateTime, int32 StateIndex) followed by the bool return value.
	const int32 ParamBytes = sizeof(float) + sizeof(int32);
	const int32 ParmsSize = FMath::Max<int32>(Function->ParmsSize, static_cast<int32>(ParamBytes + sizeof(bool)));
	uint8* Parms = static_cast<uint8*>(FMemory_Alloca(ParmsSize));
	FMemory::Memzero(Parms, ParmsSize);

	FMemory::Memcpy(reinterpret_cast<void*>(Parms), &StateTime, sizeof(float));
	FMemory::Memcpy(reinterpret_cast<void*>(Parms + sizeof(float)), &CurrentStateIndex, sizeof(int32));

	Instance->ProcessEvent(Function, Parms);

	for (TFieldIterator<FProperty> It(Function); It; ++It)
	{
		if (It->HasAnyPropertyFlags(CPF_ReturnParm))
		{
			if (const FBoolProperty* BoolProperty = CastField<FBoolProperty>(*It))
			{
				return BoolProperty->GetPropertyValue_InContainer(Parms);
			}

			return false;
		}
	}

	return false;
}

void FVoxelAnimNode_StateMachine::InvokeStateFunction(FName FunctionName) const
{
	UVoxelAnimGraphInstance* Instance = CachedInitContext.Instance;
	if (!Instance || FunctionName.IsNone())
	{
		return;
	}

	if (UFunction* Function = Instance->FindFunction(FunctionName))
	{
		if (Function->ParmsSize > 0)
		{
			uint8* Parms = static_cast<uint8*>(FMemory_Alloca(Function->ParmsSize));
			FMemory::Memzero(Parms, Function->ParmsSize);
			Instance->ProcessEvent(Function, Parms);
		}
		else
		{
			Instance->ProcessEvent(Function, nullptr);
		}
	}
}

void FVoxelAnimNode_StateMachine::RecordTransition(int32 SourceIndex, int32 TargetIndex)
{
	const FName SourceName = StateMachine.States.IsValidIndex(SourceIndex)
		? StateMachine.States[SourceIndex].Name
		: NAME_None;
	const FName TargetName = StateMachine.States.IsValidIndex(TargetIndex)
		? StateMachine.States[TargetIndex].Name
		: NAME_None;

	TransitionHistory.Add(FName(*FString::Printf(TEXT("%s->%s"), *SourceName.ToString(), *TargetName.ToString())));

	if (TransitionHistory.Num() > MaxTransitionHistory)
	{
		TransitionHistory.RemoveAt(0, TransitionHistory.Num() - MaxTransitionHistory, EAllowShrinking::No);
	}
}

uint64 FVoxelAnimNode_StateMachine::MakeTransitionKey(int32 StateIndex, int32 TransitionIndex)
{
	return (static_cast<uint64>(static_cast<uint32>(StateIndex)) << 32)
		| static_cast<uint64>(static_cast<uint32>(TransitionIndex));
}
