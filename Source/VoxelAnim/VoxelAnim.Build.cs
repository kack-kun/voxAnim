// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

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
