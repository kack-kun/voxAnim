// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "VoxelAnimNode_Base.h"
#include "VoxelAnimGeneratedClass.generated.h"

class FStructProperty;
struct FVoxelAnimNode_Sink;
struct FVoxelAnimNode_StateMachine;

/**
 * Generated class of a Voxel Animation Blueprint.
 *
 * Animation node structs live as properties on this class, exactly like the
 * variables of a regular Blueprint. Their discovery order defines the LinkID
 * used by FVoxelAnimNodeLink at runtime.
 */
UCLASS()
class VOXELANIM_API UVoxelAnimGeneratedClass : public UBlueprintGeneratedClass
{
	GENERATED_BODY()

public:
	UVoxelAnimGeneratedClass(const FObjectInitializer& ObjectInitializer);

	//~ Begin UStruct Interface
	virtual void Link(FArchive& Ar, bool bRelinkExistingProperties) override;
	//~ End UStruct Interface

	//~ Begin UClass Interface
	virtual void PurgeClass(bool bRecompilingOnLoad) override;
	virtual void PostLoadDefaultObject(UObject* Object) override;
	//~ End UClass Interface

	/** Caches the sink property on the class default object. */
	void CacheRequiredNodes(UObject* DefaultObject);

	/** Returns the graph output sink for the given instance object. */
	FVoxelAnimNode_Sink* GetRootNode(UObject* AnimInstanceObject) const;

	/** Returns the node linked by LinkID for the given instance object. */
	FVoxelAnimNode_Base* GetAnimNodeByLinkID(UObject* AnimInstanceObject, int32 LinkID) const;

	/** Returns all compiled state machine nodes on the given instance object. */
	TArray<FVoxelAnimNode_StateMachine*> GetStateMachineNodes(UObject* AnimInstanceObject) const;

	/** Node properties in the same order used by LinkID. */
	const TArray<FStructProperty*>& GetAnimNodeProperties() const { return AnimNodeProperties; }

private:
	/** Transient linkage data rebuilt by Link(). */
	TArray<FStructProperty*> AnimNodeProperties;
	TArray<FStructProperty*> StateMachineNodeProperties;

	/** Property of the main sink node. */
	FStructProperty* RootNodeProperty = nullptr;
};
