// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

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

