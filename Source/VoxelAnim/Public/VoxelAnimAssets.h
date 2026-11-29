// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "VoxelFile.h"
#include "VoxelAnimAssets.generated.h"

class UNiagaraSystem;
class USoundBase;

USTRUCT(BlueprintType)
struct VOXELANIM_API FVoxelSequenceNotify
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notify", meta = (ClampMin = "0.0"))
	float Time = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notify")
	FName NotifyName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notify")
	TObjectPtr<USoundBase> Sound = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Notify")
	TObjectPtr<UNiagaraSystem> NiagaraEffect = nullptr;
};

/**
 * Render data of a voxel animation sequence.
 *
 * The sequence stores one entry for its imported frame list.
 */
USTRUCT(BlueprintType)
struct VOXELANIM_API FVoxelAnimDataSource
{
	GENERATED_BODY()

	/** Voxel poses (frames) that compose this animation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voxel")
	TArray<FVoxelPose> Frames;

	/** 256-entry RGBA palette extracted from the .vox file. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voxel")
	TArray<FColor> Palette;
};

USTRUCT(BlueprintType)
struct VOXELANIM_API FVoxelSequenceSocket
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Socket")
	FName SocketName = TEXT("Socket_0");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Socket")
	FTransform LocalTransform = FTransform::Identity;

	/** First one-based animation frame where this socket is active. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Socket", meta = (ClampMin = "1", UIMin = "1"))
	int32 StartFrame = 1;
};

/**
 * Animation sequence that renders MagicaVoxel animations.
 *
 * The sequence is the main asset created when importing a .vox file. It provides
 * the editor preview and lets the user scrub through its frames.
 */
UCLASS(BlueprintType, meta = (DisplayName = "Voxel Animation Sequence"))
class VOXELANIM_API UVoxelAnimSequence : public UObject
{
	GENERATED_BODY()

public:
	UVoxelAnimSequence(const FObjectInitializer& ObjectInitializer);

	/** Local transform applied uniformly to all animation data and frames in this sequence. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|AnimData", meta = (DisplayName = "AnimData Transform"))
	FTransform AnimDataTransform = FTransform::Identity;

	/** Animation data. One entry for non-directional sequences. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voxel")
	TArray<FVoxelAnimDataSource> AnimData;

	/** Frames per second used to convert the frame count into a duration. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Voxel", meta = (ClampMin = "1.0", UIMin = "1.0"))
	float FrameRate;

	/** Sound, Niagara, and Blueprint events keyed to sequence playback time. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Notifies")
	TArray<FVoxelSequenceNotify> Notifies;

	/** Named local transforms that can be used as attachment points on this sequence. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Sockets")
	TArray<FVoxelSequenceSocket> Sockets;

public:
	UFUNCTION(BlueprintPure, Category = "Voxel")
	float GetTotalDuration() const;

	UFUNCTION(BlueprintPure, Category = "Voxel")
	float GetFramesPerSecond() const;

	UFUNCTION(BlueprintPure, Category = "Voxel")
	int32 GetNumberOfFrames() const;

	/** Returns the animation data entry for the given direction (0 when non-directional). */
	const FVoxelAnimDataSource* GetVoxelData(int32 DirectionalIndex = 0) const;

	/** Returns the pose at the given frame index, or nullptr when out of range. */
	const FVoxelPose* GetPoseAtIndex(int32 FrameIndex) const;

	/** Returns the pose that should be displayed at the given playback time. */
	const FVoxelPose* GetPoseAtTime(float Time) const;

	/** Converts a playback time into a (wrapped) frame index. */
	int32 GetFrameIndexAtTime(float Time) const;

	UFUNCTION(BlueprintCallable, Category = "Voxel|Sockets")
	bool AddSocket(FName SocketName, const FTransform& LocalTransform);

	UFUNCTION(BlueprintCallable, Category = "Voxel|Sockets")
	bool SetSocketTransform(FName SocketName, const FTransform& LocalTransform);

	UFUNCTION(BlueprintPure, Category = "Voxel|Sockets")
	bool GetSocketTransform(FName SocketName, FTransform& OutLocalTransform) const;

	/** FrameIndex is zero-based; StartFrame is a one-based frame number. */
	UFUNCTION(BlueprintPure, Category = "Voxel|Sockets")
	bool GetSocketTransformAtFrame(FName SocketName, int32 FrameIndex, FTransform& OutLocalTransform) const;

	UFUNCTION(BlueprintCallable, Category = "Voxel|Sockets")
	bool RemoveSocket(FName SocketName);

	/** Fills the sequence with the data parsed from a .vox file. */
	void SetAnimationData(const TArray<FVoxelPose>& InFrames, const TArray<FColor>& InPalette, float InFrameRate = 12.0f);
};
