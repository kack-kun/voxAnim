// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

using UnrealBuildTool;
using System.IO;

public class VoxelAnim : ModuleRules
{
	public VoxelAnim(ReadOnlyTargetRules TargetRules) : base(TargetRules)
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
				"Engine",
				"Voxel",
				"Niagara",
			}
			);

		PrivateDependencyModuleNames.AddRange(
			new string[] {
				"CoreUObject",
				"Engine",
				"Voxel",
				"Niagara",
			}
			);

		DynamicallyLoadedModuleNames.AddRange(
			new string[] {
			}
			);
	}
}
