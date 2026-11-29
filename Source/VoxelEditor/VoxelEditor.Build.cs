// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

using UnrealBuildTool;
using System.IO;

public class VoxelEditor : ModuleRules
{
	public VoxelEditor(ReadOnlyTargetRules TargetRules) : base(TargetRules)
	{
		PrecompileForTargets = PrecompileTargetsType.Any;
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicIncludePaths.AddRange(
			new string[] {
				Path.Combine(ModuleDirectory, "Public"),
			}
			);

		PrivateIncludePaths.AddRange(
			new string[] {
				Path.Combine(ModuleDirectory, "Private"),
			}
			);

		PublicDependencyModuleNames.AddRange(
			new string[] {
				"Core",
				"CoreUObject",
				"Engine"
			}
			);

		PrivateDependencyModuleNames.AddRange(
			new string[] {
				"CoreUObject",
				"Engine",
				"UnrealEd",
				"AssetRegistry",
				"AssetTools",
				"AssetDefinition",
				"AdvancedPreviewScene",
				"PropertyEditor",
				"Slate",
				"SlateCore",
				"InputCore",
				"Kismet",
				"KismetCompiler",
				"BlueprintGraph",
				"GraphEditor",
				"ToolMenus",
				"Voxel",
				"VoxelAnim",
			}
			);

		DynamicallyLoadedModuleNames.AddRange(
			new string[] {
			}
			);
	}
}
