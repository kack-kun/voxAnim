// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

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

