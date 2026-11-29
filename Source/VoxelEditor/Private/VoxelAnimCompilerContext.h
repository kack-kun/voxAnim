// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "KismetCompiler.h"

class UVoxelAnimBlueprint;
class UVoxelAnimGeneratedClass;
class UVoxelAnimGraphNode_Base;
class FStructProperty;
struct FVoxelAnimNodeLink;

/** Pending pose link, patched after the class default object is built. */
struct FVoxelAnimCompilerLinkRecord
{
	UVoxelAnimGraphNode_Base* LinkingNode = nullptr;
	UVoxelAnimGraphNode_Base* LinkedNode = nullptr;
	FVoxelAnimNodeLink* Link = nullptr;

	/**
	 * State index when the link belongs to a state machine state. State links
	 * live inside a TArray, so they are patched by index instead of by offset.
	 */
	int32 StateIndex = INDEX_NONE;
};

/**
 * Minimal Kismet compiler for Voxel Animation Blueprints.
 *
 * It allocates one struct property per visual animation node, copies the node
 * templates into the class default object and patches pose LinkIDs using the
 * same property order used by UVoxelAnimGeneratedClass::Link.
 */
class FVoxelAnimCompilerContext : public FKismetCompilerContext
{
public:
	typedef FKismetCompilerContext Super;

	FVoxelAnimCompilerContext(
		UBlueprint* Blueprint,
		FCompilerResultsLog& InMessageLog,
		const FKismetCompilerOptions& InCompileOptions);

protected:
	//~ Begin FKismetCompilerContext Interface
	virtual void SpawnNewClass(const FString& NewClassName) override;
	virtual void OnNewClassSet(UBlueprintGeneratedClass* ClassToUse) override;
	virtual void OnPostCDOCompiled(const UObject::FPostCDOCompiledContext& Context) override;
	virtual void CopyTermDefaultsToDefaultObject(UObject* DefaultObject) override;
	virtual void MergeUbergraphPagesIn(UEdGraph* Ubergraph) override;
	virtual void EnsureProperGeneratedClass(UClass*& InOutTargetClass) override;
	//~ End FKismetCompilerContext Interface

private:
	void ProcessAnimGraph();

	/** Validates authored transition condition functions against the Blueprint parent class. */
	void ValidateStateMachineConditions(UEdGraph* Graph);

	/** Validates state entry/exit callback functions against the Blueprint parent class. */
	void ValidateStateMachineCallbacks(UEdGraph* Graph);

	UVoxelAnimBlueprint* AnimBP = nullptr;
	UVoxelAnimGeneratedClass* NewAnimBlueprintClass = nullptr;

	TMap<UVoxelAnimGraphNode_Base*, FStructProperty*> AllocatedAnimNodes;
	TMap<FProperty*, UVoxelAnimGraphNode_Base*> AllocatedNodePropertiesToNodes;
	TArray<FVoxelAnimCompilerLinkRecord> LinkRecords;
};
