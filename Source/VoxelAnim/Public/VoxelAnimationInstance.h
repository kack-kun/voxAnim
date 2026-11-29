// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "VoxelFile.h"
#include "VoxelAnimationInstance.generated.h"

class UVoxelAnimSequence;
class UVoxelMeshComponent;
struct FVoxelAnimDataSource;
struct FVoxelPose;
struct FVoxelSequenceNotify;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FVoxelAnimInstanceSequenceEvent, UVoxelAnimSequence*, Sequence, FName, SequenceName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FVoxelAnimInstanceNotifyEvent, FName, NotifyName);

UCLASS(BlueprintType, Blueprintable)
class VOXELANIM_API UVoxelAnimationInstance : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Voxel Animation")
	TObjectPtr<UVoxelAnimSequence> DefaultSequence = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Voxel Animation")
	bool bDefaultLoop = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Voxel Animation", meta = (ClampMin = "-10.0", ClampMax = "10.0"))
	float DefaultPlayRate = 1.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Voxel Animation|Playback")
	TObjectPtr<UVoxelAnimSequence> CurrentSequence = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Voxel Animation|Playback")
	float PlaybackTime = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Voxel Animation|Playback")
	bool bIsPlaying = false;

	UPROPERTY(BlueprintReadOnly, Category = "Voxel Animation|Playback")
	bool bIsPaused = false;

	UPROPERTY(BlueprintReadOnly, Category = "Voxel Animation|Playback")
	bool bIsLooping = true;

	UPROPERTY(BlueprintAssignable, Category = "Voxel Animation|Playback")
	FVoxelAnimInstanceSequenceEvent OnSequenceStarted;

	UPROPERTY(BlueprintAssignable, Category = "Voxel Animation|Playback")
	FVoxelAnimInstanceSequenceEvent OnSequenceChanged;

	UPROPERTY(BlueprintAssignable, Category = "Voxel Animation|Playback")
	FVoxelAnimInstanceSequenceEvent OnSequenceCompleted;

	UPROPERTY(BlueprintAssignable, Category = "Voxel Animation|Notifies")
	FVoxelAnimInstanceNotifyEvent OnVoxelNotify;

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Playback")
	bool PlayVoxelAnimationSequence(UVoxelAnimSequence* Sequence, bool bLoop = true, float PlayRate = 1.0f, float StartTime = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Playback")
	void StopVoxelAnimation();

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Playback")
	void PauseVoxelAnimation();

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Playback")
	void ResumeVoxelAnimation();

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Playback")
	void SetVoxelAnimationPlayRate(float PlayRate);

	UFUNCTION(BlueprintPure, Category = "Voxel Animation|Playback")
	float GetVoxelAnimationProgress() const;

	UFUNCTION(BlueprintPure, Category = "Voxel Animation|Playback")
	float GetVoxelAnimationTimeRemaining() const;

	UFUNCTION(BlueprintPure, Category = "Voxel Animation|Playback")
	UVoxelAnimSequence* GetCurrentVoxelSequence() const;

	UFUNCTION(BlueprintPure, Category = "Voxel Animation")
	AActor* GetOwningActor() const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Voxel Animation")
	void OnVoxelAnimationUpdate(float DeltaTime);

	UFUNCTION(BlueprintImplementableEvent, Category = "Voxel Animation")
	void OnVoxelAnimationInitialized();

	virtual UWorld* GetWorld() const override;

	void Initialize(UVoxelMeshComponent* InMeshComponent);
	void TickAnimation(float DeltaTime);
	bool GetCurrentPose(const FVoxelPose*& OutPose, const FVoxelAnimDataSource*& OutData) const;
	int32 GetCurrentFrameIndex() const;

private:
	UPROPERTY(Transient)
	TObjectPtr<UVoxelMeshComponent> MeshComponent = nullptr;

	float PlayRate = 1.0f;
	bool bHasInitialized = false;

	void DispatchNotifies(float FromTime, float ToTime, float Duration);
	void DispatchNotify(const FVoxelSequenceNotify& Notify);
};
