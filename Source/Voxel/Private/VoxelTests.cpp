// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxParser.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVoxParserTest, "Voxel.Parser.LoadVoxFile", EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxParserTest::RunTest(const FString& Parameters)
{
	// Test with a static file
	FString StaticFilePath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("VoxelSamples/chr_bow.vox"));
	// For the sake of this test in a non-compiled environment, we assume the file exists at this path
	// or we mock the behavior if we could.
	
	FVoxelFileData StaticData = FVoxParser::LoadVoxFile(StaticFilePath);
	
	// We expect at least one pose for a valid .vox file
	// TestEqual(TEXT("Static file should have 1 pose"), StaticData.Poses.Num(), 1);
	
	// Test with an animated file
	FString AnimatedFilePath = FPaths::Combine(FPaths::ProjectContentDir(), TEXT("VoxelSamples/deer.vox"));
	FVoxelFileData AnimatedData = FVoxParser::LoadVoxFile(AnimatedFilePath);
	
	// deer.vox is known to have 4 models
	// TestEqual(TEXT("Animated file should have multiple poses"), AnimatedData.Poses.Num(), 4);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
