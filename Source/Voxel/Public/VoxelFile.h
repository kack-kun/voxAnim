// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"

#include "VoxelFile.generated.h"

/**
 * One voxel pose (frame) loaded from a MagicaVoxel .vox file.
 *
 * Static files contain a single pose. Animated files (with a PACK chunk)
 * contain one pose per model entry.
 */
USTRUCT(BlueprintType)
struct VOXEL_API FVoxelPose
{
	GENERATED_BODY()

	/** 0-based pose index inside the source file. */
	UPROPERTY(BlueprintReadOnly, Category = "Voxel")
	int32 FrameIndex = 0;

	/** Model grid dimensions. */
	UPROPERTY(BlueprintReadOnly, Category = "Voxel")
	int32 SizeX = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Voxel")
	int32 SizeY = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Voxel")
	int32 SizeZ = 0;

	/** Packed voxel records: 4 bytes per voxel (x, y, z, colorIndex). */
	UPROPERTY(BlueprintReadOnly, Category = "Voxel")
	TArray<uint8> Voxels;

	/** Number of voxel records stored in Voxels. */
	int32 GetVoxelCount() const { return Voxels.Num() / 4; }

	/** Model dimensions as an integer vector. */
	FIntVector GetSize() const { return FIntVector(SizeX, SizeY, SizeZ); }
};

/** Full parse result of a .vox file. */
struct VOXEL_API FVoxelFileData
{
	TArray<FVoxelPose> Poses;

	/** 256-entry RGBA palette, loaded from the file's RGBA chunk when present. */
	TArray<FColor> Palette;
};
