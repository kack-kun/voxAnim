// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "VoxelAnimPlayer.h"
#include "VoxelAnimInstanceManager.h"
#include "VoxelAnimGraphInstance.generated.h"

class UVoxelAnimGeneratedClass;
class UVoxelAnimSequence;
class UVoxelMeshComponent;
struct FVoxelAnimDataSource;
struct FVoxelAnimNode_Sink;
struct FVoxelPose;

/**
 * Runtime instance of a Voxel Animation Blueprint.
 *
 * The generated class adds one struct property per graph node. This object
 * owns those values and drives the graph through Initialize/Update/Evaluate.
 */
UCLASS(BlueprintType, Blueprintable)
class VOXELANIM_API UVoxelAnimGraphInstance : public UObject
{
	GENERATED_BODY()

public:
	/**
	 * Bootstrap values used by a PlaySequence node that has no sequence of its
	 * own. They can be configured in the Blueprint Class Defaults.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Voxel Animation")
	TObjectPtr<UVoxelAnimSequence> DefaultSequence = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Voxel Animation")
	bool bDefaultLoop = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Voxel Animation", meta = (ClampMin = "-10.0", ClampMax = "10.0"))
	float DefaultPlayRate = 1.0f;

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation")
	void Initialize(UObject* InManager);

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation")
	void TickAnimation(float DeltaTime);

	UFUNCTION(BlueprintPure, Category = "Voxel Animation")
	UVoxelMeshComponent* GetMeshComponent() const { return MeshComponent; }

	bool IsInitialized() const { return bHasInitialized; }

	UFUNCTION(BlueprintPure, Category = "Voxel Animation")
	UVoxelAnimSequence* GetCurrentSequence() const;

	UFUNCTION(BlueprintPure, Category = "Voxel Animation")
	int32 GetCurrentFrameIndex() const;

	UFUNCTION(BlueprintPure, Category = "Voxel Animation")
	float GetPlaybackTime() const;

	/** Sequence events (notify, beat, completion, looped) dispatched by name. */
	bool HandleSequenceEvent(FName EventName, float PlaybackTime);

	/**
	 * Dispatches the sequence notifies of the primary playback entry that became
	 * due during the last evaluation window (time-based, loop wrap and reverse).
	 */
	void DispatchSequenceEvents(const FVoxelAnimPlaybackData& PlaybackData);

	/**
	 * Dispatches the duration notifies (Begin/Tick/End) of the primary playback entry.
	 */
	void DispatchDurationEvents(const FVoxelAnimPlaybackData& PlaybackData);

	const FVoxelAnimPlaybackData& GetPlaybackData() const { return Player.GetPlaybackData(); }

	void SetPlaybackData(const FVoxelAnimPlaybackData& InData) { Player.SetPlaybackData(InData); }

	/** Refreshes the socket transforms used by sequence events for the active frame. */
	void UpdateActiveSockets(const FVoxelAnimPlaybackData& PlaybackData);

	const TArray<FName>& GetActiveSocketNames() const { return ActiveSocketNames; }
	const TArray<FTransform>& GetActiveSocketTransforms() const { return ActiveSocketTransforms; }

	const FVoxelAnimPlaybackEntry* GetPrimaryPlaybackEntry() const;
	bool GetCurrentPose(const FVoxelPose*& OutPose, const FVoxelAnimDataSource*& OutData) const;

	UFUNCTION(BlueprintImplementableEvent, Category = "Voxel Animation")
	void OnVoxelAnimationInitialized();

	UFUNCTION(BlueprintImplementableEvent, Category = "Voxel Animation")
	void OnVoxelAnimationUpdate(float DeltaTime);

	virtual UWorld* GetWorld() const override;

private:
	UPROPERTY(Transient)
	TScriptInterface<IVoxelAnimInstanceManager> Manager;

	UPROPERTY(Transient)
	TObjectPtr<UVoxelMeshComponent> MeshComponent = nullptr;

	/** Sink node owned by this instance. */
	FVoxelAnimNode_Sink* RootNode = nullptr;

	FVoxelAnimPlayer Player;

	/** Last primary playback time used to compute the notify firing window. */
	float LastPlaybackTime = -1.0f;

	/** Sequence whose notifies were last evaluated; resets the firing window. */
	UVoxelAnimSequence* LastNotifiedSequence = nullptr;

	/** Sequence whose duration notifies were last evaluated. */
	UVoxelAnimSequence* LastDurationNotifiedSequence = nullptr;

	/** Last primary playback time used by the duration notify window. */
	float LastDurationPlaybackTime = -1.0f;

	/** Socket names refreshed for the currently active frame. */
	TArray<FName> ActiveSocketNames;

	/** Socket transforms refreshed for the currently active frame. */
	TArray<FTransform> ActiveSocketTransforms;

	bool bHasInitialized = false;
};
