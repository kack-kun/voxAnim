// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxParser.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

static const uint32 DefaultPalette[256] = {
	0x00000000, 0xffffffff, 0xffccffff, 0xff99ffff, 0xff66ffff, 0xff33ffff, 0xff00ffff, 0xffffccff, 0xffccccff, 0xff99ccff, 0xff66ccff, 0xff33ccff, 0xff00ccff, 0xffff99ff, 0xffcc99ff, 0xff9999ff,
	0xff6699ff, 0xff3399ff, 0xff0099ff, 0xffff66ff, 0xffcc66ff, 0xff9966ff, 0xff6666ff, 0xff3366ff, 0xff0066ff, 0xffff33ff, 0xffcc33ff, 0xff9933ff, 0xff6633ff, 0xff3333ff, 0xff0033ff, 0xffff00ff,
	0xffcc00ff, 0xff9900ff, 0xff6600ff, 0xff3300ff, 0xff0000ff, 0xffffffcc, 0xffccffcc, 0xff99ffcc, 0xff66ffcc, 0xff33ffcc, 0xff00ffcc, 0xffffcccc, 0xffcccccc, 0xff99cccc, 0xff66cccc, 0xff33cccc,
	0xff00cccc, 0xffff99cc, 0xffcc99cc, 0xff9999cc, 0xff6699cc, 0xff3399cc, 0xff0099cc, 0xffff66cc, 0xffcc66cc, 0xff9966cc, 0xff6666cc, 0xff3366cc, 0xff0066cc, 0xffff33cc, 0xffcc33cc, 0xff9933cc,
	0xff6633cc, 0xff3333cc, 0xff0033cc, 0xffff00cc, 0xffcc00cc, 0xff9900cc, 0xff6600cc, 0xff3300cc, 0xff0000cc, 0xffffff99, 0xffccff99, 0xff99ff99, 0xff66ff99, 0xff33ff99, 0xff00ff99, 0xffffcc99,
	0xffcccc99, 0xff99cc99, 0xff66cc99, 0xff33cc99, 0xff00cc99, 0xffff9999, 0xffcc9999, 0xff999999, 0xff669999, 0xff339999, 0xff009999, 0xffff6699, 0xffcc6699, 0xff996699, 0xff666699, 0xff336699,
	0xff006699, 0xffff3399, 0xffcc3399, 0xff993399, 0xff663399, 0xff333399, 0xff003399, 0xffff0099, 0xffcc0099, 0xff990099, 0xff660099, 0xff330099, 0xff000099, 0xffffff66, 0xffccff66, 0xff99ff66,
	0xff66ff66, 0xff33ff66, 0xff00ff66, 0xffffcc66, 0xffcccc66, 0xff99cc66, 0xff66cc66, 0xff33cc66, 0xff00cc66, 0xffff9966, 0xffcc9966, 0xff999966, 0xff669966, 0xff339966, 0xff009966, 0xffff6666,
	0xffcc6666, 0xff996666, 0xff666666, 0xff336666, 0xff006666, 0xffff3366, 0xffcc3366, 0xff993366, 0xff663366, 0xff333366, 0xff003366, 0xffff0066, 0xffcc0066, 0xff990066, 0xff660066, 0xff330066,
	0xff000066, 0xffffff33, 0xffccff33, 0xff99ff33, 0xff66ff33, 0xff33ff33, 0xff00ff33, 0xffffcc33, 0xffcccc33, 0xff99cc33, 0xff66cc33, 0xff33cc33, 0xff00cc33, 0xffff9933, 0xffcc9933, 0xff999933,
	0xff669933, 0xff339933, 0xff009933, 0xffff6633, 0xffcc6633, 0xff996633, 0xff666633, 0xff336633, 0xff006633, 0xffff3333, 0xffcc3333, 0xff993333, 0xff663333, 0xff333333, 0xff003333, 0xffff0033,
	0xffcc0033, 0xff990033, 0xff660033, 0xff330033, 0xff000033, 0xffffff00, 0xffccff00, 0xff99ff00, 0xff66ff00, 0xff33ff00, 0xff00ff00, 0xffffcc00, 0xffcccc00, 0xff99cc00, 0xff66cc00, 0xff33cc00,
	0xff00cc00, 0xffff9900, 0xffcc9900, 0xff999900, 0xff669900, 0xff339900, 0xff009900, 0xffff6600, 0xffcc6600, 0xff996600, 0xff666600, 0xff336600, 0xff006600, 0xffff3300, 0xffcc3300, 0xff993300,
	0xff663300, 0xff333300, 0xff003300, 0xffff0000, 0xffcc0000, 0xff990000, 0xff660000, 0xff330000, 0xff0000ee, 0xff0000dd, 0xff0000bb, 0xff0000aa, 0xff000088, 0xff000077, 0xff000055, 0xff000044,
	0xff000022, 0xff000011, 0xff00ee00, 0xff00dd00, 0xff00bb00, 0xff00aa00, 0xff008800, 0xff007700, 0xff005500, 0xff004400, 0xff002200, 0xff001100, 0xffee0000, 0xffdd0000, 0xffbb0000, 0xffaa0000,
	0xff880000, 0xff770000, 0xff550000, 0xff440000, 0xff220000, 0xff110000, 0xffeeeeee, 0xffdddddd, 0xffbbbbbb, 0xffaaaaaa, 0xff888888, 0xff777777, 0xff555555, 0xff444444, 0xff222222, 0xff111111
};

FVoxelFileData FVoxParser::LoadVoxFile(const FString& FilePath)
{
	TArray<uint8> FileData;
	if (!FFileHelper::LoadFileToArray(FileData, *FilePath))
	{
		return FVoxelFileData();
	}

	return LoadVoxData(FileData);
}

FVoxelFileData FVoxParser::LoadVoxData(const TArray<uint8>& FileData)
{
	if (FileData.Num() < 8)
	{
		return FVoxelFileData();
	}

	FParserContext Context(FileData);

	// Check header
	uint32 Magic = Context.Read<uint32>();
	if (Magic != 0x20584F56) // "VOX " in little-endian
	{
		return FVoxelFileData();
	}

	uint32 Version = Context.Read<uint32>();
	if (Version < 150)
	{
		// Older versions might work, but let's stick to the spec
	}

	FVoxelFileData Result;
	// Initialize default palette
	Result.Palette.SetNumUninitialized(256);
	for (int32 i = 0; i < 256; ++i)
	{
		uint32 Color = DefaultPalette[i];
		Result.Palette[i] = FColor(
			(Color >> 0) & 0xFF,
			(Color >> 8) & 0xFF,
			(Color >> 16) & 0xFF,
			(Color >> 24) & 0xFF
		);
	}

	// Read MAIN chunk
	uint32 ChunkId = Context.Read<uint32>();
	if (ChunkId != 0x4E49414D) // "MAIN"
	{
		return FVoxelFileData();
	}

	uint32 ContentSize = Context.Read<uint32>();
	uint32 ChildrenSize = Context.Read<uint32>();

	// Parse children of MAIN. Clamp every size to the real buffer length so a
	// corrupt file can never make the parser read (or loop) out of bounds.
	const int64 MainContentEnd = 8 + 12 + static_cast<int64>(ContentSize);
	const int64 MainEnd = MainContentEnd + static_cast<int64>(ChildrenSize);
	const int64 BufferSize = FileData.Num();

	Context.Current = Context.BufferStart + FMath::Clamp<int64>(MainContentEnd, 0, BufferSize);
	const uint8* MainEndPtr = Context.BufferStart + FMath::Clamp<int64>(MainEnd, 0, BufferSize);

	while (MainEndPtr - Context.Current >= 12)
	{
		if (!ParseChunk(Context, Result))
		{
			break;
		}
	}

	// Apply the optional index remapping (IMAP) once the whole file was read.
	if (Context.IndexMap.Num() == 256 && Result.Palette.Num() == 256)
	{
		TArray<FColor> RemappedPalette;
		RemappedPalette.SetNumUninitialized(256);
		for (int32 Index = 0; Index < 256; ++Index)
		{
			RemappedPalette[Index] = Result.Palette[Context.IndexMap[Index] & 0xFF];
		}

		Result.Palette = MoveTemp(RemappedPalette);
	}

	return Result;
}

bool FVoxParser::ParseChunk(FParserContext& Context, FVoxelFileData& OutData, int32 Depth)
{
	if (Context.Remaining() < 12)
	{
		return false;
	}

	// Bound recursion so a malicious file with deeply nested chunks cannot
	// overflow the stack during import.
	if (Depth > 64)
	{
		return false;
	}

	const uint8* ChunkStart = Context.Current;
	const uint32 ChunkId = Context.Read<uint32>();
	const uint32 ContentSize = Context.Read<uint32>();
	const uint32 ChildrenSize = Context.Read<uint32>();

	const uint8* ContentStart = Context.Current;
	const int64 AvailableContent = FMath::Max<int64>(0, FMath::Min<int64>(ContentSize, Context.BufferEnd - ContentStart));
	const uint8* ContentEnd = ContentStart + AvailableContent;

	// Position of the next sibling chunk, clamped to the buffer. If the chunk
	// does not advance the cursor, abort instead of looping forever.
	const int64 NextOffset = static_cast<int64>(ContentSize) + static_cast<int64>(ChildrenSize);
	const uint8* NextChunk = ContentStart + FMath::Max<int64>(NextOffset, 0);
	if (NextChunk > Context.BufferEnd)
	{
		NextChunk = Context.BufferEnd;
	}
	if (NextChunk <= ChunkStart)
	{
		return false;
	}

	if (ChunkId == 0x4B434150) // "PACK"
	{
		// The PACK chunk only announces how many SIZE/XYZI pairs exist.
		// Each pair is already handled as a frame while walking the chunks.
		if (AvailableContent >= 4)
		{
			Context.Read<uint32>();
		}
	}
	else if (ChunkId == 0x455A4953) // "SIZE"
	{
		if (AvailableContent >= 12)
		{
			FVoxelPose& NewPose = OutData.Poses.AddDefaulted_GetRef();
			NewPose.FrameIndex = OutData.Poses.Num() - 1;
			NewPose.SizeX = Context.Read<uint32>();
			NewPose.SizeY = Context.Read<uint32>();
			NewPose.SizeZ = Context.Read<uint32>();
		}
	}
	else if (ChunkId == 0x495A5958) // "XYZI"
	{
		if (OutData.Poses.Num() > 0 && AvailableContent >= 4)
		{
			FVoxelPose& CurrentPose = OutData.Poses.Last();
			CurrentPose.Voxels.Reset();

			const uint32 NumVoxels = Context.Read<uint32>();
			const int64 RequestedBytes = static_cast<int64>(NumVoxels) * 4;
			const int64 AvailableBytes = FMath::Max<int64>(0, ContentEnd - Context.Current);
			const int64 BytesToCopy64 = FMath::Min<int64>(RequestedBytes, AvailableBytes);
			const int32 BytesToCopy = static_cast<int32>(FMath::Min<int64>(BytesToCopy64, MAX_int32));

			if (BytesToCopy > 0)
			{
				CurrentPose.Voxels.SetNumUninitialized(BytesToCopy);
				FMemory::Memcpy(CurrentPose.Voxels.GetData(), Context.Current, BytesToCopy);
				Context.Current += BytesToCopy;
			}
		}
	}
	else if (ChunkId == 0x41424752) // "RGBA"
	{
		// RGBA entry i maps to palette index i + 1. Entry 255 is unused.
		if (AvailableContent >= 1024)
		{
			for (int32 Index = 0; Index < 255; ++Index)
			{
				const uint8 R = Context.Read<uint8>();
				const uint8 G = Context.Read<uint8>();
				const uint8 B = Context.Read<uint8>();
				const uint8 A = Context.Read<uint8>();
				OutData.Palette[Index + 1] = FColor(R, G, B, A);
			}

			// Ignore the last color entry.
			Context.Current += 4;
		}
	}
	else if (ChunkId == 0x50414D49) // "IMAP"
	{
		if (AvailableContent >= 1024)
		{
			Context.IndexMap.SetNumUninitialized(256);
			for (int32 Index = 0; Index < 256; ++Index)
			{
				Context.IndexMap[Index] = Context.Read<uint32>();
			}
		}
	}

	// Recursively parse this chunk's children. Animated .vox files store each
	// frame's SIZE/XYZI pair inside a nested structure (e.g. MODEL chunks), so
	// walking only the top level would leave every pose empty.
	if (ChildrenSize > 0)
	{
		const uint8* ChildrenStart = ContentStart + AvailableContent;
		const uint8* ChildrenEnd = ChildrenStart + FMath::Min<int64>(ChildrenSize, Context.BufferEnd - ChildrenStart);
		if (ChildrenEnd > ChildrenStart)
		{
			Context.Current = ChildrenStart;
			while (Context.Current < ChildrenEnd)
			{
				const uint8* Before = Context.Current;
				if (!ParseChunk(Context, OutData, Depth + 1))
				{
					break;
				}
				if (Context.Current <= Before)
				{
					break;
				}
			}
			Context.Current = ChildrenEnd;
		}
	}

	// Always jump to the beginning of the next chunk.
	Context.Current = NextChunk;
	return true;
}
