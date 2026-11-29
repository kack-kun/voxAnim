// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "Modules/ModuleManager.h"

/**
 * Runtime module for voxel animation sequences and playback.
 *
 * The editor module handles .vox importing and the sequence asset viewer.
 */
class FVoxelAnimModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};

