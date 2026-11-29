// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelFile.h"

/**
 * Parser for MagicaVoxel .vox files.
 */
class VOXEL_API FVoxParser
{
public:
	/**
	 * Loads voxel poses and palette from a .vox file.
	 *
	 * @param FilePath The absolute path to the .vox file.
	 * @return The parsed file data, or empty if loading failed.
	 */
	static FVoxelFileData LoadVoxFile(const FString& FilePath);

	/**
	 * Parses voxel poses and palette from an in-memory .vox buffer.
	 * Used by the editor import factory, which receives the file contents
	 * from the editor instead of a path.
	 *
	 * @param FileData Raw bytes of a .vox file.
	 * @return The parsed file data, or empty if parsing failed.
	 */
	static FVoxelFileData LoadVoxData(const TArray<uint8>& FileData);

	/**
	 * Matches the planned interface for Task 2.
	 */
	static TArray<FVoxelPose> LoadVoxPoses(const FString& FilePath)
	{
		return LoadVoxFile(FilePath).Poses;
	}

private:
	/** Internal parser state. */
	struct FParserContext
	{
		const uint8* BufferStart;
		const uint8* BufferEnd;
		const uint8* Current;

		/** Optional palette remapping stored in an IMAP chunk. */
		TArray<uint32> IndexMap;

		FParserContext(const TArray<uint8>& Data)
			: BufferStart(Data.GetData())
			, BufferEnd(Data.GetData() + Data.Num())
			, Current(Data.GetData())
		{}

		bool IsEOF() const { return Current >= BufferEnd; }
		int32 Remaining() const { return BufferEnd - Current; }

		template<typename T>
		T Read()
		{
			if (Remaining() < (int32)sizeof(T)) return T();
			T Value;
			FMemory::Memcpy(&Value, Current, sizeof(T));
			Current += sizeof(T);
			return Value;
		}

		void Skip(int32 Bytes)
		{
			Current = FMath::Min(BufferEnd, Current + Bytes);
		}
	};

	static bool ParseChunk(FParserContext& Context, FVoxelFileData& OutData, int32 Depth = 0);
};
