// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelEditorModule.h"

#include "AssetToolsModule.h"
#include "AssetTypeActions_Base.h"
#include "AssetTypeActions_VoxelAnimBlueprint.h"
#include "IAssetTools.h"
#include "IAssetTypeActions.h"
#include "Modules/ModuleManager.h"
#include "VoxelAnimAssets.h"
#include "VoxelAnimBlueprint.h"
#include "VoxelAnimCompilerContext.h"
#include "VoxelAnimSequenceEditor.h"
#include "VoxelActorBlueprintFactory.h"
#include "VoxelCharacterBlueprintFactory.h"
#include "KismetCompiler.h"

#define LOCTEXT_NAMESPACE "FVoxelEditorModule"

namespace
{
	uint32 VoxelAnimAssetCategory = 0;

	class FVoxelAnimSequenceAssetActions final : public FAssetTypeActions_Base
	{
	public:
		virtual FText GetName() const override
		{
			return LOCTEXT("VoxelSequenceAssetName", "Voxel Animation Sequence");
		}

		virtual UClass* GetSupportedClass() const override
		{
			return UVoxelAnimSequence::StaticClass();
		}

		virtual FColor GetTypeColor() const override
		{
			return FColor(80, 170, 210);
		}

		virtual uint32 GetCategories() override
		{
			return VoxelAnimAssetCategory;
		}

		virtual FText GetDisplayNameFromAssetData(const FAssetData& AssetData) const override
		{
			return GetName();
		}

		virtual void OpenAssetEditor(
			const TArray<UObject*>& InObjects,
			TSharedPtr<IToolkitHost> EditWithinLevelEditor) override
		{
			for (UObject* Object : InObjects)
			{
				if (UVoxelAnimSequence* Sequence = Cast<UVoxelAnimSequence>(Object))
				{
					TSharedRef<FVoxelAnimSequenceEditor> Editor = MakeShared<FVoxelAnimSequenceEditor>();
					Editor->Init(Sequence, EditWithinLevelEditor);
				}
			}
		}
	};

	TSharedPtr<IAssetTypeActions> VoxelSequenceAssetActions;
	TSharedPtr<IAssetTypeActions> VoxelBlueprintAssetActions;
}

void FVoxelEditorModule::StartupModule()
{
	// Register the custom compiler before the first Voxel Animation Blueprint
	// is compiled. The compiler map owns the factory function, so the lambda
	// must not capture module state.
	FKismetCompilerContext::RegisterCompilerForBP(
		UVoxelAnimBlueprint::StaticClass(),
		[](UBlueprint* InBlueprint, FCompilerResultsLog& InMessageLog, const FKismetCompilerOptions& InCompileOptions)
		{
			return TSharedPtr<FKismetCompilerContext>(
				MakeShared<FVoxelAnimCompilerContext>(InBlueprint, InMessageLog, InCompileOptions));
		});

	FAssetToolsModule& AssetToolsModule =
		FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));
	VoxelAnimAssetCategory = AssetToolsModule.Get().RegisterAdvancedAssetCategory(
		FName(TEXT("VoxelAnim")),
		LOCTEXT("VoxelAnimAssetCategory", "VoxelAnim"));
	UVoxelActorBlueprintFactory::SetVoxelAnimAssetCategory(VoxelAnimAssetCategory);
	UVoxelCharacterBlueprintFactory::SetVoxelAnimAssetCategory(VoxelAnimAssetCategory);

	VoxelSequenceAssetActions = MakeShared<FVoxelAnimSequenceAssetActions>();
	AssetToolsModule.Get().RegisterAssetTypeActions(VoxelSequenceAssetActions.ToSharedRef());

	VoxelBlueprintAssetActions = MakeShared<FAssetTypeActions_VoxelAnimBlueprint>(VoxelAnimAssetCategory);
	AssetToolsModule.Get().RegisterAssetTypeActions(VoxelBlueprintAssetActions.ToSharedRef());
}

void FVoxelEditorModule::ShutdownModule()
{
	if (FModuleManager::Get().IsModuleLoaded(TEXT("AssetTools")))
	{
		FAssetToolsModule& AssetToolsModule =
			FModuleManager::GetModuleChecked<FAssetToolsModule>(TEXT("AssetTools"));

		if (VoxelSequenceAssetActions.IsValid())
		{
			AssetToolsModule.Get().UnregisterAssetTypeActions(VoxelSequenceAssetActions.ToSharedRef());
		}

		if (VoxelBlueprintAssetActions.IsValid())
		{
			AssetToolsModule.Get().UnregisterAssetTypeActions(VoxelBlueprintAssetActions.ToSharedRef());
		}
	}

	VoxelSequenceAssetActions.Reset();
	VoxelBlueprintAssetActions.Reset();
	UVoxelActorBlueprintFactory::SetVoxelAnimAssetCategory(0);
	UVoxelCharacterBlueprintFactory::SetVoxelAnimAssetCategory(0);
	VoxelAnimAssetCategory = 0;
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FVoxelEditorModule, VoxelEditor)