// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimationComponent.h"

#include "VoxelAnimAssets.h"
#include "VoxelAnimPlayer.h"
#include "VoxelActor.h"
#include "VoxelCharacter.h"
#include "VoxelMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Misc/AutomationTest.h"
#include "UObject/UnrealType.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimationComponentDirectPlaybackTest,
	"VoxelAnim.Runtime.AnimationComponent.DirectPlayback",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimationComponentDirectPlaybackTest::RunTest(const FString& Parameters)
{
	UVoxelAnimSequence* Sequence = NewObject<UVoxelAnimSequence>();
	TArray<FVoxelPose> Frames;
	Frames.AddDefaulted(2);
	Sequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	UVoxelMeshComponent* MeshComponent = NewObject<UVoxelMeshComponent>();
	UVoxelAnimationComponent* AnimationComponent = NewObject<UVoxelAnimationComponent>();
	AnimationComponent->SetRenderComponent(MeshComponent);

	TestTrue(TEXT("Direct sequence playback starts through the animation component"),
		AnimationComponent->PlayVoxelAnimationSequence(Sequence, false));
	TestEqual(TEXT("The component's player owns the directly played sequence"),
		AnimationComponent->GetCurrentVoxelSequence(), Sequence);

	TestNotNull(TEXT("The animation component creates a direct player"), AnimationComponent->GetPlayer());
	if (AnimationComponent->GetPlayer())
	{
		AnimationComponent->GetPlayer()->TickAnimation(0.75f);
	}
	TestEqual(TEXT("The component advances its direct player's frame"),
		AnimationComponent->GetCurrentFrameIndex(), 1);

	AnimationComponent->PauseVoxelAnimation();
	if (AnimationComponent->GetPlayer())
	{
		AnimationComponent->GetPlayer()->TickAnimation(0.1f);
	}
	TestEqual(TEXT("Pausing playback holds the current frame"),
		AnimationComponent->GetCurrentFrameIndex(), 1);

	AnimationComponent->ResumeVoxelAnimation();
	AnimationComponent->StopVoxelAnimation();
	TestNull(TEXT("Stopping playback clears the direct sequence override"),
		AnimationComponent->GetCurrentVoxelSequence());
	return true;
}

#if WITH_EDITOR
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelMeshDefaultSequencePreviewTest,
	"VoxelAnim.Runtime.Mesh.DefaultSequencePreview",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelMeshDefaultSequencePreviewTest::RunTest(const FString& Parameters)
{
	FVoxelPose Pose;
	Pose.SizeX = 1;
	Pose.SizeY = 1;
	Pose.SizeZ = 1;
	Pose.Voxels = { 0, 0, 0, 1 };

	TArray<FVoxelPose> Frames;
	Frames.Add(Pose);

	TArray<FColor> Palette;
	Palette.Add(FColor::Transparent);
	Palette.Add(FColor::Red);

	UVoxelAnimSequence* Sequence = NewObject<UVoxelAnimSequence>();
	Sequence->SetAnimationData(Frames, Palette);

	UVoxelMeshComponent* MeshComponent = NewObject<UVoxelMeshComponent>();
	MeshComponent->AnimationSequence = Sequence;

	FProperty* SequenceProperty = FindFProperty<FProperty>(
		UVoxelMeshComponent::StaticClass(),
		GET_MEMBER_NAME_CHECKED(UVoxelMeshComponent, AnimationSequence));
	if (!SequenceProperty)
	{
		AddError(TEXT("The sequence property is available for editor preview changes."));
		return false;
	}

	FPropertyChangedEvent ChangeEvent(SequenceProperty, EPropertyChangeType::ValueSet);
	MeshComponent->PostEditChangeProperty(ChangeEvent);

	TestTrue(TEXT("The mesh renders frame zero as its sequence preview"), MeshComponent->HasVoxelPose());
	return true;
}
#endif

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelCharacterComponentHierarchyTest,
	"VoxelAnim.Runtime.VoxelCharacter.ComponentHierarchy",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelCharacterComponentHierarchyTest::RunTest(const FString& Parameters)
{
	const AVoxelCharacter* Character = GetDefault<AVoxelCharacter>();
	TestNotNull(TEXT("The character has a voxel mesh component"), Character->GetVoxelMeshComponent());
	TestNotNull(TEXT("The character has a voxel animation component"), Character->GetVoxelAnimationComponent());
	TestNull(TEXT("The native skeletal mesh component is suppressed"), Character->GetMesh());

	if (Character->GetVoxelMeshComponent())
	{
		TestTrue(TEXT("The voxel mesh is attached to the capsule"),
			Character->GetVoxelMeshComponent()->GetAttachParent() == Character->GetCapsuleComponent());
		TestEqual(TEXT("The voxel mesh points back to its animation component"),
			Character->GetVoxelMeshComponent()->GetAnimationComponent(),
			Character->GetVoxelAnimationComponent());
	}

	if (Character->GetVoxelAnimationComponent())
	{
		TestEqual(TEXT("The animation component uses the character's voxel mesh"),
			Character->GetVoxelAnimationComponent()->GetVoxelMeshComponent(),
			Character->GetVoxelMeshComponent());
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelActorComponentHierarchyTest,
	"VoxelAnim.Runtime.VoxelActor.ComponentHierarchy",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelActorComponentHierarchyTest::RunTest(const FString& Parameters)
{
	const AVoxelActor* Actor = GetDefault<AVoxelActor>();
	TestNotNull(TEXT("The voxel actor has a scene root"), Actor->GetRootComponent());
	TestNotNull(TEXT("The voxel actor has a voxel mesh component"), Actor->GetVoxelMeshComponent());
	TestNotNull(TEXT("The voxel actor has a voxel animation component"), Actor->GetVoxelAnimationComponent());

	if (Actor->GetVoxelMeshComponent())
	{
		TestEqual(TEXT("The voxel mesh is attached to the actor's root"),
			Actor->GetVoxelMeshComponent()->GetAttachParent(),
			Actor->GetRootComponent());
		TestEqual(TEXT("The voxel mesh references its animation component"),
			Actor->GetVoxelMeshComponent()->GetAnimationComponent(),
			Actor->GetVoxelAnimationComponent());
	}

	if (Actor->GetVoxelAnimationComponent())
	{
		TestEqual(TEXT("The animation component uses the actor's voxel mesh"),
			Actor->GetVoxelAnimationComponent()->GetVoxelMeshComponent(),
			Actor->GetVoxelMeshComponent());
	}

	return true;
}

#endif
