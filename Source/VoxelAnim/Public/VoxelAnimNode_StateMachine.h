// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimNode_Base.h"
#include "VoxelAnimStateMachine.h"
#include "VoxelAnimNode_StateMachine.generated.h"

/**
 * Runtime state machine node of the animation graph.
 *
 * The node owns the baked FVoxelAnimStateMachine, tracks the active state and
 * resolves that state's entry sink through the generated class node list. A
 * normal transition fires at most once per evaluation; conduit transitions
 * chain on entry, guarded by a per-evaluation visited set.
 */
USTRUCT()
struct VOXELANIM_API FVoxelAnimNode_StateMachine : public FVoxelAnimNode_Base
{
	GENERATED_BODY()

	/** Baked state machine owned by this node. */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	FVoxelAnimStateMachine StateMachine;

	/** Index into StateMachine.States of the currently active state. */
	UPROPERTY(Transient)
	int32 CurrentStateIndex = INDEX_NONE;

	/** Playback time of the active state. Reset when entering a new state. */
	UPROPERTY(Transient)
	float StateTime = 0.0f;

	/** Debug history of taken transitions, most recent last. Bounded. */
	UPROPERTY(Transient)
	TArray<FName> TransitionHistory;

	virtual void OnInitialize(const FVoxelAnimNodeInitContext& Context) override;
	virtual void OnUpdate(const FVoxelAnimNodeUpdateContext& Context) override;
	virtual void OnEvaluate(FVoxelAnimPlaybackData& OutData) override;

	/** Name of the currently active state, or NAME_None when there is none. */
	FName GetCurrentStateName() const;

	const TArray<FName>& GetTransitionHistory() const { return TransitionHistory; }

	/** Switches to a state, re-initializes its entry sink and dispatches callbacks. */
	void EnterState(int32 NewStateIndex, const FVoxelAnimNodeInitContext& Context);

	/**
	 * Returns the highest priority satisfied transition. When bConduitsOnly is
	 * true only conduit transitions are considered; otherwise both kinds compete
	 * by priority.
	 */
	int32 FindSatisfiedTransition(bool bConduitsOnly) const;

	bool IsTransitionSatisfied(const FVoxelAnimStateMachineTransition& Transition) const;

	/** Resolves a transition target, honouring jump names. */
	int32 ResolveTransitionTarget(const FVoxelAnimStateMachineTransition& Transition) const;

private:
	/** Context cached during initialization for runtime link resolution and UFunction calls. */
	FVoxelAnimNodeInitContext CachedInitContext;

	/** State name to index lookup built during initialization. */
	TMap<FName, int32> StateNameToIndex;

	/** Transitions already taken during the current evaluation (cycle guard). */
	TSet<uint64> VisitedTransitions;

	/** Applies satisfied transitions: at most one normal, then conduits chain. */
	void EvaluateTransitions();

	bool ApplyTransition(int32 TransitionIndex);

	bool EvaluateConditionFunction(FName FunctionName) const;
	void InvokeStateFunction(FName FunctionName) const;
	void RecordTransition(int32 SourceIndex, int32 TargetIndex);

	static uint64 MakeTransitionKey(int32 StateIndex, int32 TransitionIndex);
};
