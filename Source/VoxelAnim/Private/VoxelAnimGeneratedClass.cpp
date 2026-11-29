// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimGeneratedClass.h"

#include "VoxelAnimNode_Sink.h"
#include "VoxelAnimNode_StateMachine.h"
#include "UObject/UnrealType.h"

UVoxelAnimGeneratedClass::UVoxelAnimGeneratedClass(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void UVoxelAnimGeneratedClass::Link(FArchive& Ar, bool bRelinkExistingProperties)
{
	Super::Link(Ar, bRelinkExistingProperties);

	AnimNodeProperties.Empty();
	StateMachineNodeProperties.Empty();
	RootNodeProperty = nullptr;

	// The field iterator returns properties in a stable order. The compiler
	// allocates node properties in the same order, so the indices match.
	for (TFieldIterator<FProperty> It(this); It; ++It)
	{
		if (FStructProperty* StructProperty = CastField<FStructProperty>(*It))
		{
			if (StructProperty->Struct && StructProperty->Struct->IsChildOf(FVoxelAnimNode_Base::StaticStruct()))
			{
				AnimNodeProperties.Add(StructProperty);
			}

			if (StructProperty->Struct && StructProperty->Struct->IsChildOf(FVoxelAnimNode_StateMachine::StaticStruct()))
			{
				StateMachineNodeProperties.Add(StructProperty);
			}
		}
	}
}

void UVoxelAnimGeneratedClass::PurgeClass(bool bRecompilingOnLoad)
{
	Super::PurgeClass(bRecompilingOnLoad);

	AnimNodeProperties.Empty();
	StateMachineNodeProperties.Empty();
	RootNodeProperty = nullptr;
}

void UVoxelAnimGeneratedClass::PostLoadDefaultObject(UObject* Object)
{
	Super::PostLoadDefaultObject(Object);

	CacheRequiredNodes(Object);
}

void UVoxelAnimGeneratedClass::CacheRequiredNodes(UObject* DefaultObject)
{
	RootNodeProperty = nullptr;
	if (!DefaultObject)
	{
		return;
	}

	FStructProperty* FirstSinkProperty = nullptr;
	for (FStructProperty* StructProperty : AnimNodeProperties)
	{
		if (!StructProperty || !StructProperty->Struct
			|| !StructProperty->Struct->IsChildOf(FVoxelAnimNode_Sink::StaticStruct()))
		{
			continue;
		}

		FVoxelAnimNode_Sink* Sink = StructProperty->ContainerPtrToValuePtr<FVoxelAnimNode_Sink>(DefaultObject);
		if (!Sink)
		{
			continue;
		}

		if (!FirstSinkProperty)
		{
			FirstSinkProperty = StructProperty;
		}

		if (Sink->IsMainSinkNode())
		{
			RootNodeProperty = StructProperty;
			return;
		}
	}

	// A graph can have a custom name. Phase 1 only has one sink, so fall back
	// to the first one when the standard "AnimGraph" name is not present.
	RootNodeProperty = FirstSinkProperty;
}

FVoxelAnimNode_Sink* UVoxelAnimGeneratedClass::GetRootNode(UObject* AnimInstanceObject) const
{
	if (RootNodeProperty && AnimInstanceObject)
	{
		return RootNodeProperty->ContainerPtrToValuePtr<FVoxelAnimNode_Sink>(AnimInstanceObject);
	}

	return nullptr;
}

FVoxelAnimNode_Base* UVoxelAnimGeneratedClass::GetAnimNodeByLinkID(UObject* AnimInstanceObject, int32 LinkID) const
{
	if (!AnimInstanceObject || !AnimNodeProperties.IsValidIndex(LinkID))
	{
		return nullptr;
	}

	FStructProperty* Property = AnimNodeProperties[LinkID];
	return Property ? Property->ContainerPtrToValuePtr<FVoxelAnimNode_Base>(AnimInstanceObject) : nullptr;
}

TArray<FVoxelAnimNode_StateMachine*> UVoxelAnimGeneratedClass::GetStateMachineNodes(
	UObject* AnimInstanceObject) const
{
	TArray<FVoxelAnimNode_StateMachine*> StateMachineNodes;
	if (!AnimInstanceObject)
	{
		return StateMachineNodes;
	}

	StateMachineNodes.Reserve(StateMachineNodeProperties.Num());
	for (FStructProperty* Property : StateMachineNodeProperties)
	{
		if (Property)
		{
			StateMachineNodes.Add(Property->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(AnimInstanceObject));
		}
	}

	return StateMachineNodes;
}
