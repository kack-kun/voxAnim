// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.
#include "VoxelAnimAssets.h"

#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimSequenceSocketTest,
	"VoxelAnim.Sequence.Sockets",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimSequenceSocketTest::RunTest(const FString& Parameters)
{
	UVoxelAnimSequence* Sequence = NewObject<UVoxelAnimSequence>();
	const FTransform FirstTransform(FRotator(0.0f, 90.0f, 0.0f), FVector(1.0f, 2.0f, 3.0f));
	const FTransform UpdatedTransform(FRotator::ZeroRotator, FVector(4.0f, 5.0f, 6.0f));
	FTransform RetrievedTransform;

	TestTrue(TEXT("A named socket can be added"), Sequence->AddSocket(TEXT("Socket_0"), FirstTransform));
	TestFalse(TEXT("Duplicate socket names are rejected"), Sequence->AddSocket(TEXT("Socket_0"), UpdatedTransform));
	TestFalse(TEXT("Empty socket names are rejected"), Sequence->AddSocket(NAME_None, FirstTransform));

	Sequence->AnimData.SetNum(1);
	Sequence->AnimData[0].Frames.SetNum(4);
	TestEqual(TEXT("Socket start frame defaults to one"), Sequence->Sockets[0].StartFrame, 1);
	TestTrue(TEXT("Start Frame 1 is active on displayed frame 1"), Sequence->GetSocketTransformAtFrame(TEXT("Socket_0"), 0, RetrievedTransform));
	TestTrue(TEXT("Frame-one transform matches"), RetrievedTransform.Equals(FirstTransform));
	Sequence->Sockets[0].StartFrame = 3;
	TestFalse(TEXT("Socket is inactive before displayed frame 3"), Sequence->GetSocketTransformAtFrame(TEXT("Socket_0"), 1, RetrievedTransform));
	TestTrue(TEXT("Socket is active on displayed frame 3"), Sequence->GetSocketTransformAtFrame(TEXT("Socket_0"), 2, RetrievedTransform));
	TestFalse(TEXT("Negative frame indices are invalid"), Sequence->GetSocketTransformAtFrame(TEXT("Socket_0"), -1, RetrievedTransform));

	TestTrue(TEXT("Socket transform can be read"), Sequence->GetSocketTransform(TEXT("Socket_0"), RetrievedTransform));
	TestTrue(TEXT("Read socket transform matches"), RetrievedTransform.Equals(FirstTransform));

	TestTrue(TEXT("Socket transform can be updated"), Sequence->SetSocketTransform(TEXT("Socket_0"), UpdatedTransform));
	TestTrue(TEXT("Updated socket transform can be read"), Sequence->GetSocketTransform(TEXT("Socket_0"), RetrievedTransform));
	TestTrue(TEXT("Updated transform matches"), RetrievedTransform.Equals(UpdatedTransform));

	TestTrue(TEXT("Socket can be removed"), Sequence->RemoveSocket(TEXT("Socket_0")));
	TestFalse(TEXT("Removed socket cannot be found"), Sequence->GetSocketTransform(TEXT("Socket_0"), RetrievedTransform));
	return true;
}

#endif
