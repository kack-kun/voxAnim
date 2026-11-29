// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "VoxelAnimGraphTypes.h"
#include "VoxelAnimNode_Base.generated.h"

class UVoxelAnimGeneratedClass;
class UVoxelAnimGraphInstance;

struct FVoxelAnimNode_Base;
struct FVoxelAnimNodeInitContext;
struct FVoxelAnimNodeUpdateContext;

/**
 * Link between two runtime animation nodes.
 *
 * LinkID is the index of the linked node in the generated class node list.
 * The editor compiler patches it on the class default object.
 */
USTRUCT()
struct VOXELANIM_API FVoxelAnimNodeLink
{
	GENERATED_BODY()

	UPROPERTY()
	int32 LinkID = INDEX_NONE;

#if WITH_EDITORONLY_DATA
	UPROPERTY()
	int32 SourceLinkID = INDEX_NONE;
#endif

	/** Resolved at runtime during Initialize. Never serialized. */
	FVoxelAnimNode_Base* AnimNode = nullptr;

	void Initialize(const FVoxelAnimNodeInitContext& Context);
	void Update(const FVoxelAnimNodeUpdateContext& Context);
	void Evaluate(FVoxelAnimPlaybackData& OutData);
};

/**
 * Base runtime node stored as a struct property on the generated class.
 */
USTRUCT()
struct VOXELANIM_API FVoxelAnimNode_Base
{
	GENERATED_BODY()

	UPROPERTY()
	int32 LinkID = INDEX_NONE;

	virtual ~FVoxelAnimNode_Base() = default;

	void Initialize(const FVoxelAnimNodeInitContext& Context);
	void Update(const FVoxelAnimNodeUpdateContext& Context);
	void Evaluate(FVoxelAnimPlaybackData& OutData);

protected:
	virtual void OnInitialize(const FVoxelAnimNodeInitContext& Context) {}
	virtual void OnUpdate(const FVoxelAnimNodeUpdateContext& Context) {}
	virtual void OnEvaluate(FVoxelAnimPlaybackData& OutData) {}
};

/** Data passed to nodes once, when the graph instance is initialized. */
struct FVoxelAnimNodeInitContext
{
	UVoxelAnimGraphInstance* Instance = nullptr;
	UVoxelAnimGeneratedClass* AnimClass = nullptr;
};

/** Data passed to nodes every tick. */
struct FVoxelAnimNodeUpdateContext
{
	UVoxelAnimGraphInstance* Instance = nullptr;
	float DeltaTime = 0.0f;
	float Weight = 1.0f;

	FVoxelAnimNodeUpdateContext FractionalWeight(float Multiplier) const
	{
		FVoxelAnimNodeUpdateContext Result = *this;
		Result.Weight *= Multiplier;
		return Result;
	}
};
