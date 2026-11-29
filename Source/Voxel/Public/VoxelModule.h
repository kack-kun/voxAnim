// Copyright 2026 Critical Failure Studio Ltd. All rights reserved.

#pragma once

#include "Modules/ModuleManager.h"

/** Runtime module for voxel file parsing used by the animation sequence pipeline. */
class FVoxelModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};

