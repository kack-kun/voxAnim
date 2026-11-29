// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimNode_Base.h"
#include "VoxelAnimStateMachine.generated.h"

/**
 * A single state of a runtime state machine.
 *
 * The state owns the link to the animation entry node that plays its content.
 * EntrySinkLinkID is the index of that node in the generated class node list.
 */
USTRUCT()
struct VOXELANIM_API FVoxelAnimStateMachineState
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "State Machine")
	FName Name = NAME_None;

	/** Baked node index of this state's entry sink in the generated class node list. */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	int32 EntrySinkLinkID = INDEX_NONE;

	/** Resolved runtime link to the state's entry sink. Never serialized. */
	UPROPERTY(Transient)
	FVoxelAnimNodeLink EntrySink;

	/** Optional UFunction on the graph instance invoked when this state is entered. */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	FName OnEnterFunctionName = NAME_None;

	/** Optional UFunction on the graph instance invoked when this state is exited. */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	FName OnExitFunctionName = NAME_None;
};

/**
 * Transition between two states of a runtime state machine.
 *
 * Conditions, conduits and jumps keep their raw authored data here; the
 * transition evaluation itself lives in FVoxelAnimNode_StateMachine.
 */
USTRUCT()
struct VOXELANIM_API FVoxelAnimStateMachineTransition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "State Machine")
	int32 SourceStateIndex = INDEX_NONE;

	UPROPERTY(EditAnywhere, Category = "State Machine")
	int32 TargetStateIndex = INDEX_NONE;

	/** Lower value = evaluated first; ties are broken by declaration order. */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	int32 Priority = 0;

	/** When true, ConditionValue is used unless a dynamic condition function is set. */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	bool bHasCondition = false;

	/** Constant condition value, used when bHasCondition is true. */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	bool ConditionValue = true;

	/**
	 * Optional UFunction (bool return value) resolved on the graph instance.
	 * Takes precedence over the constant condition when set.
	 */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	FName ConditionFunctionName = NAME_None;

	/**
	 * Conduit transitions fire automatically when their source state is active
	 * and chain into further conduit transitions within the same evaluation.
	 */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	bool bIsConduit = false;

	/** State name addressed by a jump transition. Takes precedence over TargetStateIndex. */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	FName JumpName = NAME_None;
};

/**
 * Runtime state machine of an animation graph.
 *
 * Baked as a struct property on the generated class (decision D4) and owned by
 * the FVoxelAnimNode_StateMachine runtime node.
 */
USTRUCT()
struct VOXELANIM_API FVoxelAnimStateMachine
{
	GENERATED_BODY()

	/** Index of the state entered when the graph initializes; defaults to the first state. */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	int32 InitialState = 0;

	/** Named states of the machine, in declaration order. */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	TArray<FVoxelAnimStateMachineState> States;

	/** Transitions declared in the machine, in declaration order. */
	UPROPERTY(EditAnywhere, Category = "State Machine")
	TArray<FVoxelAnimStateMachineTransition> Transitions;

	int32 GetStateCount() const;

	/** Returns the index of the state with the given name, or INDEX_NONE. */
	int32 FindStateIndex(FName StateName) const;
};
