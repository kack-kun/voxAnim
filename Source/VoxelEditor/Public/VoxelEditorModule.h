// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "Modules/ModuleManager.h"

/**
 * Editor module for importing and editing Voxel Animation Sequence assets.
 *
 * The sequence editor includes a 3D preview, frame scrubbing, sockets and details.
 */
class FVoxelEditorModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};

