// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimAssets.h"
#include "VoxelImportFactory.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	void AppendUInt32(TArray<uint8>& Bytes, uint32 Value)
	{
		Bytes.Add(static_cast<uint8>(Value));
		Bytes.Add(static_cast<uint8>(Value >> 8));
		Bytes.Add(static_cast<uint8>(Value >> 16));
		Bytes.Add(static_cast<uint8>(Value >> 24));
	}

	void AppendChunkHeader(TArray<uint8>& Bytes, uint32 ChunkId, uint32 ContentSize, uint32 ChildrenSize)
	{
		AppendUInt32(Bytes, ChunkId);
		AppendUInt32(Bytes, ContentSize);
		AppendUInt32(Bytes, ChildrenSize);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelImportFactoryCreatesSequenceTest,
	"VoxelEditor.Sequence.ImportVox",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelImportFactoryCreatesSequenceTest::RunTest(const FString& Parameters)
{
	TArray<uint8> VoxBytes;
	AppendUInt32(VoxBytes, 0x20584F56); // VOX
	AppendUInt32(VoxBytes, 150);
	AppendChunkHeader(VoxBytes, 0x4E49414D, 0, 44);
	AppendChunkHeader(VoxBytes, 0x455A4953, 12, 0);
	AppendUInt32(VoxBytes, 1);
	AppendUInt32(VoxBytes, 1);
	AppendUInt32(VoxBytes, 1);
	AppendChunkHeader(VoxBytes, 0x495A5958, 8, 0);
	AppendUInt32(VoxBytes, 1);
	VoxBytes.Add(0);
	VoxBytes.Add(0);
	VoxBytes.Add(0);
	VoxBytes.Add(1);

	UVoxelImportFactory* Factory = NewObject<UVoxelImportFactory>();
	TestTrue(TEXT("Factory accepts .vox files"), Factory->FactoryCanImport(TEXT("Test.VOX")));

	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelImportFactoryTest_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);
	const uint8* Buffer = VoxBytes.GetData();
	const uint8* BufferEnd = Buffer + VoxBytes.Num();
	UObject* ImportedObject = Factory->FactoryCreateBinary(
		UVoxelAnimSequence::StaticClass(),
		Package,
		FName(TEXT("ImportedSequence")),
		RF_Public | RF_Standalone,
		nullptr,
		TEXT("vox"),
		Buffer,
		BufferEnd,
		nullptr);

	UVoxelAnimSequence* Sequence = Cast<UVoxelAnimSequence>(ImportedObject);
	TestNotNull(TEXT("Import creates a Voxel Animation Sequence"), Sequence);
	if (!Sequence)
	{
		return false;
	}

	TestEqual(TEXT("One .vox model becomes one sequence frame"), Sequence->GetNumberOfFrames(), 1);
	const FVoxelPose* Pose = Sequence->GetPoseAtIndex(0);
	TestNotNull(TEXT("The imported frame has a pose"), Pose);
	if (Pose)
	{
		TestEqual(TEXT("The imported pose contains its voxel"), Pose->GetVoxelCount(), 1);
		TestEqual(TEXT("The imported pose preserves its X dimension"), Pose->SizeX, 1);
	}
	const FVoxelAnimDataSource* Data = Sequence->GetVoxelData();
	TestNotNull(TEXT("The imported sequence has voxel data"), Data);
	if (Data)
	{
		TestEqual(TEXT("The imported sequence has a complete palette"), Data->Palette.Num(), 256);
	}
	return true;
}

#endif
