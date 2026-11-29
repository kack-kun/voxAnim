// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.
#include "VoxelImportFactory.h"

#include "UObject/UObjectGlobals.h"
#include "VoxelAnimAssets.h"
#include "VoxParser.h"

UVoxelImportFactory::UVoxelImportFactory(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SupportedClass = UVoxelAnimSequence::StaticClass();
	bCreateNew = false;
	bEditorImport = true;
	bText = false;

	Formats.Add(TEXT("vox;MagicaVoxel Voxel Animation"));
}

bool UVoxelImportFactory::FactoryCanImport(const FString& Filename)
{
	return FPaths::GetExtension(Filename).Equals(TEXT("vox"), ESearchCase::IgnoreCase);
}

UObject* UVoxelImportFactory::FactoryCreateBinary(UClass* InClass, UObject* InParent, FName InName, EObjectFlags Flags, UObject* Context, const TCHAR* Type, const uint8*& Buffer, const uint8* BufferEnd, FFeedbackContext* Warn)
{
	const int32 BufferSize = static_cast<int32>(BufferEnd - Buffer);
	if (BufferSize <= 0)
	{
		if (Warn)
		{
			Warn->Logf(ELogVerbosity::Warning, TEXT("Voxel import failed: empty file buffer."));
		}
		return nullptr;
	}

	TArray<uint8> FileData;
	FileData.Append(Buffer, BufferSize);

	const FVoxelFileData ParsedData = FVoxParser::LoadVoxData(FileData);

	// Drop incomplete entries (e.g. a SIZE chunk without a matching XYZI)
	// and re-index the remaining poses so the sequence has contiguous frames.
	TArray<FVoxelPose> Frames;
	Frames.Reserve(ParsedData.Poses.Num());
	for (const FVoxelPose& Pose : ParsedData.Poses)
	{
		if (Pose.Voxels.Num() >= 4 && Pose.SizeX > 0 && Pose.SizeY > 0 && Pose.SizeZ > 0)
		{
			FVoxelPose& Frame = Frames.AddDefaulted_GetRef();
			Frame = Pose;
			Frame.FrameIndex = Frames.Num() - 1;
		}
	}

	if (Frames.Num() == 0)
	{
		if (Warn)
		{
			Warn->Logf(ELogVerbosity::Warning, TEXT("Voxel import failed: no voxel frames could be parsed from %s."), *InName.ToString());
		}
		return nullptr;
	}

	UClass* SequenceClass = (InClass && InClass->IsChildOf(UVoxelAnimSequence::StaticClass()))
		? InClass
		: UVoxelAnimSequence::StaticClass();

	UVoxelAnimSequence* Sequence = NewObject<UVoxelAnimSequence>(InParent, SequenceClass, InName, Flags);
	if (!Sequence)
	{
		if (Warn)
		{
			Warn->Logf(ELogVerbosity::Warning, TEXT("Voxel import failed: could not create the animation sequence asset."));
		}
		return nullptr;
	}

	Sequence->SetAnimationData(Frames, ParsedData.Palette, 12.0f);

	Sequence->MarkPackageDirty();

	if (Warn)
	{
		Warn->Logf(
			ELogVerbosity::Log,
			TEXT("Voxel import: created '%s' with %d frame(s)."),
			*Sequence->GetName(),
			Frames.Num());
	}

	return Sequence;
}
