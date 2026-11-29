// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimAssets.h"
#include "VoxelAnimationInstance.h"
#include "VoxelMeshComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimationInstanceSequencePlaybackTest,
	"VoxelAnim.Sequence.Playback",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimationInstanceSequencePlaybackTest::RunTest(const FString& Parameters)
{
	UVoxelAnimSequence* Sequence = NewObject<UVoxelAnimSequence>();
	TArray<FVoxelPose> Frames;
	Frames.AddDefaulted(2);
	Sequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	UVoxelMeshComponent* MeshComponent = NewObject<UVoxelMeshComponent>();
	UVoxelAnimationInstance* Instance = NewObject<UVoxelAnimationInstance>();
	Instance->DefaultSequence = Sequence;
	Instance->bDefaultLoop = false;
	Instance->Initialize(MeshComponent);

	TestEqual(TEXT("Initialization selects the default sequence"), Instance->GetCurrentVoxelSequence(), Sequence);
	TestTrue(TEXT("A valid default sequence starts playing"), Instance->bIsPlaying);
	TestEqual(TEXT("Playback begins at the first frame"), Instance->GetCurrentFrameIndex(), 0);

	Instance->TickAnimation(0.75f);
	TestEqual(TEXT("Playback advances to the second frame"), Instance->GetCurrentFrameIndex(), 1);

	Instance->TickAnimation(0.5f);
	TestFalse(TEXT("Non-looping playback stops at the end"), Instance->bIsPlaying);
	TestEqual(TEXT("Completed playback holds the final frame"), Instance->GetCurrentFrameIndex(), 1);

	TestTrue(TEXT("A sequence can be restarted with a new play rate"),
		Instance->PlayVoxelAnimationSequence(Sequence, true, 2.0f, 0.25f));
	TestTrue(TEXT("Restarting playback resumes the instance"), Instance->bIsPlaying);
	Instance->TickAnimation(0.5f);
	TestTrue(TEXT("Looping playback wraps within the sequence duration"), Instance->PlaybackTime < Sequence->GetTotalDuration());

	TestFalse(TEXT("An empty sequence cannot be played"),
		Instance->PlayVoxelAnimationSequence(NewObject<UVoxelAnimSequence>(), true));
	return true;
}

#endif
