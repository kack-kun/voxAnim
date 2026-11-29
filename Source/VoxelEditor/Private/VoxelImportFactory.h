// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.
#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "VoxelImportFactory.generated.h"

/**
 * Import factory for MagicaVoxel .vox files.
 *
 * Dropping a .vox file into the Content Browser (or using Import) creates a
 * UVoxelAnimSequence asset containing every pose stored in the file.
 */
UCLASS()
class VOXELEDITOR_API UVoxelImportFactory : public UFactory
{
	GENERATED_BODY()

public:
	UVoxelImportFactory(const FObjectInitializer& ObjectInitializer);

	//~ Begin UFactory Interface
	virtual bool FactoryCanImport(const FString& Filename) override;
	virtual UObject* FactoryCreateBinary(UClass* InClass, UObject* InParent, FName InName, EObjectFlags Flags, UObject* Context, const TCHAR* Type, const uint8*& Buffer, const uint8* BufferEnd, FFeedbackContext* Warn) override;
	//~ End UFactory Interface
};
