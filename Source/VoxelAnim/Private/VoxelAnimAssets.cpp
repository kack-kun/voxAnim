// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimAssets.h"

UVoxelAnimSequence::UVoxelAnimSequence(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, FrameRate(12.0f)
{
}

float UVoxelAnimSequence::GetTotalDuration() const
{
	const int32 NumFrames = GetNumberOfFrames();
	return NumFrames > 0 ? static_cast<float>(NumFrames) / GetFramesPerSecond() : 0.0f;
}

float UVoxelAnimSequence::GetFramesPerSecond() const
{
	return FMath::Max(FrameRate, 1.0f);
}

int32 UVoxelAnimSequence::GetNumberOfFrames() const
{
	const FVoxelAnimDataSource* Data = GetVoxelData(0);
	return Data ? Data->Frames.Num() : 0;
}

const FVoxelAnimDataSource* UVoxelAnimSequence::GetVoxelData(int32 DirectionalIndex) const
{
	if (AnimData.Num() == 0)
	{
		return nullptr;
	}

	const int32 Index = FMath::Clamp(DirectionalIndex, 0, AnimData.Num() - 1);

	return &AnimData[Index];
}

const FVoxelPose* UVoxelAnimSequence::GetPoseAtIndex(int32 FrameIndex) const
{
	const FVoxelAnimDataSource* Data = GetVoxelData(0);
	if (!Data || !Data->Frames.IsValidIndex(FrameIndex))
	{
		return nullptr;
	}

	return &Data->Frames[FrameIndex];
}

int32 UVoxelAnimSequence::GetFrameIndexAtTime(float Time) const
{
	const FVoxelAnimDataSource* Data = GetVoxelData(0);
	const int32 NumFrames = Data ? Data->Frames.Num() : 0;
	if (NumFrames <= 0)
	{
		return INDEX_NONE;
	}

	const int32 Frame = FMath::FloorToInt(FMath::Max(Time, 0.0f) * GetFramesPerSecond());
	return ((Frame % NumFrames) + NumFrames) % NumFrames;
}

bool UVoxelAnimSequence::AddSocket(FName SocketName, const FTransform& LocalTransform)
{
	if (SocketName.IsNone() || Sockets.ContainsByPredicate([SocketName](const FVoxelSequenceSocket& Socket)
		{
			return Socket.SocketName == SocketName;
		}))
	{
		return false;
	}

	FVoxelSequenceSocket& Socket = Sockets.AddDefaulted_GetRef();
	Socket.SocketName = SocketName;
	Socket.LocalTransform = LocalTransform;
	return true;
}

bool UVoxelAnimSequence::SetSocketTransform(FName SocketName, const FTransform& LocalTransform)
{
	for (FVoxelSequenceSocket& Socket : Sockets)
	{
		if (Socket.SocketName == SocketName)
		{
			Socket.LocalTransform = LocalTransform;
			return true;
		}
	}

	return false;
}

bool UVoxelAnimSequence::GetSocketTransform(FName SocketName, FTransform& OutLocalTransform) const
{
	for (const FVoxelSequenceSocket& Socket : Sockets)
	{
		if (Socket.SocketName == SocketName)
		{
			OutLocalTransform = Socket.LocalTransform;
			return true;
		}
	}

	OutLocalTransform = FTransform::Identity;
	return false;
}

bool UVoxelAnimSequence::GetSocketTransformAtFrame(FName SocketName, int32 FrameIndex, FTransform& OutLocalTransform) const
{
	OutLocalTransform = FTransform::Identity;
	if (!AnimData.IsValidIndex(0) || !AnimData[0].Frames.IsValidIndex(FrameIndex))
	{
		return false;
	}

	for (const FVoxelSequenceSocket& Socket : Sockets)
	{
		if (Socket.SocketName == SocketName)
		{
			if (FrameIndex + 1 < FMath::Max(Socket.StartFrame, 1))
			{
				return false;
			}

			OutLocalTransform = Socket.LocalTransform;
			return true;
		}
	}

	return false;
}

bool UVoxelAnimSequence::RemoveSocket(FName SocketName)
{
	const int32 SocketIndex = Sockets.IndexOfByPredicate([SocketName](const FVoxelSequenceSocket& Socket)
		{
			return Socket.SocketName == SocketName;
		});
	if (SocketIndex == INDEX_NONE)
	{
		return false;
	}

	Sockets.RemoveAt(SocketIndex);
	return true;
}

const FVoxelPose* UVoxelAnimSequence::GetPoseAtTime(float Time) const
{
	const int32 FrameIndex = GetFrameIndexAtTime(Time);
	return FrameIndex != INDEX_NONE ? GetPoseAtIndex(FrameIndex) : nullptr;
}

void UVoxelAnimSequence::SetAnimationData(const TArray<FVoxelPose>& InFrames, const TArray<FColor>& InPalette, float InFrameRate)
{
	if (AnimData.Num() == 0)
	{
		AnimData.AddDefaulted();
	}

	FVoxelAnimDataSource& Data = AnimData[0];
	Data.Frames = InFrames;
	Data.Palette = InPalette;

	// Always store a full 256 entry palette so voxel color indices are safe
	// to use even when the file did not contain a RGBA chunk.
	if (Data.Palette.Num() < 256)
	{
		const int32 PreviousNum = Data.Palette.Num();
		Data.Palette.SetNum(256);
		for (int32 Index = PreviousNum; Index < 256; ++Index)
		{
			Data.Palette[Index] = FColor::White;
		}
	}

	FrameRate = InFrameRate > 0.0f ? InFrameRate : 12.0f;

}

