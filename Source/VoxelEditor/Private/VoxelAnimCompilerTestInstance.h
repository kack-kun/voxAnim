// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimGraphInstance.h"
#include "VoxelAnimNode_StateMachine.h"
#include "VoxelAnimCompilerTestInstance.generated.h"

/**
 * Test double used by the Phase 4 compiler tests.
 *
 * Provides UFunction-based transition conditions so compiled dynamic
 * transitions can be exercised without depending on a real game class.
 */
UCLASS()
class UVoxelAnimCompilerTestInstance : public UVoxelAnimGraphInstance
{
	GENERATED_BODY()

public:
	UPROPERTY()
	bool bCondition = false;

	/** Minimal state context observed by the dynamic condition, used by tests. */
	UPROPERTY()
	float LastConditionStateTime = -1.0f;

	/** Source state index observed by the dynamic condition, used by tests. */
	UPROPERTY()
	int32 LastConditionStateIndex = -1;

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Tests")
	bool ShouldTransition(float StateTime, int32 StateIndex);

	/** Callback tracking for OnEnter/OnExit state functions. */
	UPROPERTY()
	TArray<FName> EnteredStates;

	UPROPERTY()
	TArray<FName> ExitedStates;

	/** Current state name tracked for callback verification. */
	UPROPERTY()
	FName CurrentStateName = NAME_None;

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Tests")
	void OnEnterState();

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Tests")
	void OnExitState();

	/** Updates the tracked state name by querying the runtime state machine node. */
	UFUNCTION()
	void UpdateCurrentStateName();
};
