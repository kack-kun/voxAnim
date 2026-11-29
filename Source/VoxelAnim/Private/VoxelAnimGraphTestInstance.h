// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimGraphInstance.h"
#include "VoxelAnimGraphTestInstance.generated.h"

/**
 * Test double used by the Phase 2 state machine fixtures.
 *
 * Provides UFunction-based conditions and state callbacks without depending on
 * Blueprints or on the graph compiler.
 */
UCLASS()
class UVoxelAnimGraphTestInstance : public UVoxelAnimGraphInstance
{
	GENERATED_BODY()

public:
	UPROPERTY()
	bool bCondition = false;

	UPROPERTY()
	int32 EnterIdleCount = 0;

	UPROPERTY()
	int32 ExitIdleCount = 0;

	UPROPERTY()
	int32 EnterWalkCount = 0;

	UPROPERTY()
	int32 ExitWalkCount = 0;

	UPROPERTY()
	int32 EnterRunCount = 0;

	UPROPERTY()
	int32 ExitRunCount = 0;

	/** Ordered log of state callbacks, used to verify entry/exit ordering. */
	UPROPERTY()
	TArray<FString> CallbackLog;

	/** Minimal state context observed by the dynamic condition, used by tests. */
	UPROPERTY()
	float LastConditionStateTime = -1.0f;

	/** Source state index observed by the dynamic condition, used by tests. */
	UPROPERTY()
	int32 LastConditionStateIndex = -1;

	/** Playback time received by the last dispatched sequence event, used by tests. */
	UPROPERTY()
	float LastEventPlaybackTime = -1.0f;

	/** True when the last dispatched sequence event should be handled. */
	UPROPERTY()
	bool bHandleEvent = false;

	/** Number of sequence events dispatched to OnAttack so far, used by tests. */
	UPROPERTY()
	int32 EventCount = 0;

	/** Number of duration Begin events dispatched so far, used by tests. */
	UPROPERTY()
	int32 BeginCount = 0;

	/** Number of duration Tick events dispatched so far, used by tests. */
	UPROPERTY()
	int32 TickCount = 0;

	/** Number of duration End events dispatched so far, used by tests. */
	UPROPERTY()
	int32 EndCount = 0;

	UFUNCTION()
	bool ShouldTransition(float StateTime, int32 StateIndex)
	{
		LastConditionStateTime = StateTime;
		LastConditionStateIndex = StateIndex;
		return bCondition;
	}

	UFUNCTION()
	bool OnAttack(float PlaybackTime)
	{
		LastEventPlaybackTime = PlaybackTime;
		++EventCount;
		return bHandleEvent;
	}

	UFUNCTION()
	bool OnBegin(float PlaybackTime)
	{
		LastEventPlaybackTime = PlaybackTime;
		++BeginCount;
		return bHandleEvent;
	}

	UFUNCTION()
	bool OnTick(float PlaybackTime)
	{
		LastEventPlaybackTime = PlaybackTime;
		++TickCount;
		return bHandleEvent;
	}

	UFUNCTION()
	bool OnEnd(float PlaybackTime)
	{
		LastEventPlaybackTime = PlaybackTime;
		++EndCount;
		return bHandleEvent;
	}

	UFUNCTION()
	void OnEnterIdle()
	{
		++EnterIdleCount;
		CallbackLog.Add(TEXT("EnterIdle"));
	}

	UFUNCTION()
	void OnExitIdle()
	{
		++ExitIdleCount;
		CallbackLog.Add(TEXT("ExitIdle"));
	}

	UFUNCTION()
	void OnEnterWalk()
	{
		++EnterWalkCount;
		CallbackLog.Add(TEXT("EnterWalk"));
	}

	UFUNCTION()
	void OnExitWalk()
	{
		++ExitWalkCount;
		CallbackLog.Add(TEXT("ExitWalk"));
	}

	UFUNCTION()
	void OnEnterRun()
	{
		++EnterRunCount;
		CallbackLog.Add(TEXT("EnterRun"));
	}

	UFUNCTION()
	void OnExitRun()
	{
		++ExitRunCount;
		CallbackLog.Add(TEXT("ExitRun"));
	}
};
