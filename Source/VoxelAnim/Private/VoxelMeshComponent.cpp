// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelMeshComponent.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "VoxelAnimAssets.h"
#include "VoxelAnimGraphInstance.h"
#include "VoxelAnimationComponent.h"
#include "VoxelAnimationInstance.h"

UVoxelMeshComponent::UVoxelMeshComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, VoxelScale(4.0f)
	, bCenterHorizontally(true)
	, bHasPose(false)
	, bRebuilding(false)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetMobility(EComponentMobility::Movable);

	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);

	ColorCache.SetNumZeroed(256);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		VoxelMeshAsset = CubeFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (MaterialFinder.Succeeded())
	{
		DefaultVoxelMaterial = MaterialFinder.Object;
	}
}

void UVoxelMeshComponent::EnsureResources()
{
	if (!VoxelMeshAsset)
	{
		VoxelMeshAsset = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	}

	if (!DefaultVoxelMaterial)
	{
		DefaultVoxelMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	}
}

void UVoxelMeshComponent::SetVoxelPose(
	const FVoxelPose& Pose,
	const TArray<FColor>& Palette,
	float InVoxelScale,
	UMaterialInterface* InMaterial,
	const FTransform& InDataTransform)
{
	EnsureResources();

	const float NewScale = FMath::Max(InVoxelScale, 0.01f);
	UMaterialInterface* NewMaterial = InMaterial ? InMaterial : (MaterialOverride ? MaterialOverride.Get() : DefaultVoxelMaterial.Get());
	const bool bMaterialChanged = ActiveVoxelMaterial != NewMaterial;
	if (bMaterialChanged)
	{
		ActiveVoxelMaterial = NewMaterial;
		ColorMaterials.Reset();
		ColorCache.SetNumZeroed(256);
		for (UInstancedStaticMeshComponent* Component : ColorComponents)
		{
			if (Component)
			{
				Component->SetMaterial(0, nullptr);
			}
		}
	}

	// Avoid rebuilding the instances when the same pose is requested again.
	if (!bMaterialChanged
		&& bHasPose
		&& VoxelScale == NewScale
		&& CurrentPose.SizeX == Pose.SizeX
		&& CurrentPose.SizeY == Pose.SizeY
		&& CurrentPose.SizeZ == Pose.SizeZ
		&& CurrentPose.Voxels == Pose.Voxels
		&& CurrentPalette == Palette
		&& CurrentDataTransform.Equals(InDataTransform))
	{
		return;
	}

	VoxelScale = NewScale;
	CurrentPose = Pose;
	CurrentPalette = Palette;
	CurrentDataTransform = InDataTransform;
	bHasPose = CurrentPose.Voxels.Num() >= 4;

	ApplyCurrentPose();
}

void UVoxelMeshComponent::ClearVoxelPose()
{
	if (!bHasPose && ColorComponents.Num() == 0)
	{
		return;
	}

	CurrentPose = FVoxelPose();
	CurrentPalette.Empty();
	CurrentDataTransform = FTransform::Identity;
	bHasPose = false;

	for (UInstancedStaticMeshComponent* Component : ColorComponents)
	{
		if (Component)
		{
			Component->ClearInstances();
		}
	}

	UpdateBounds();
}

UVoxelAnimationInstance* UVoxelMeshComponent::GetAnimationInstance() const
{
	if (AnimationComponent.IsValid())
	{
		return AnimationComponent->GetPlayer();
	}

	return AnimationInstance;
}

UVoxelAnimGraphInstance* UVoxelMeshComponent::GetAnimGraphInstance() const
{
	if (AnimationComponent.IsValid())
	{
		return AnimationComponent->GetAnimInstance();
	}

	return AnimGraphInstance;
}

bool UVoxelMeshComponent::PlayVoxelAnimationSequence(
	UVoxelAnimSequence* Sequence,
	bool bLoop,
	float PlayRate,
	float StartTime)
{
	if (!Sequence)
	{
		return false;
	}

	if (AnimationComponent.IsValid())
	{
		return AnimationComponent->PlayVoxelAnimationSequence(Sequence, bLoop, PlayRate, StartTime);
	}

	if (AnimGraphClass)
	{
		if (!AnimGraphInstance || AnimGraphInstance->GetClass() != AnimGraphClass.Get())
		{
			InitializeAnimGraphInstance();
		}

		if (!AnimGraphInstance)
		{
			return false;
		}

		AnimGraphInstance->DefaultSequence = Sequence;
		AnimGraphInstance->bDefaultLoop = bLoop;
		AnimGraphInstance->DefaultPlayRate = PlayRate;
		AnimGraphInstance->Initialize(this);
		SetComponentTickEnabled(true);
		return true;
	}

	if (!AnimationInstance)
	{
		AnimationSequence = Sequence;
		bLoopAnimation = bLoop;
		InitializeAnimationInstance(false);
	}

	if (!AnimationInstance || !AnimationInstance->PlayVoxelAnimationSequence(Sequence, bLoop, PlayRate, StartTime))
	{
		return false;
	}

	SetComponentTickEnabled(true);
	return true;
}

void UVoxelMeshComponent::SetAnimationComponent(UVoxelAnimationComponent* InAnimationComponent)
{
	if (AnimationComponent.Get() == InAnimationComponent)
	{
		return;
	}

	if (UVoxelAnimationComponent* PreviousComponent = AnimationComponent.Get())
	{
		RemoveTickPrerequisiteComponent(PreviousComponent);
	}

	AnimationComponent = InAnimationComponent;
	if (InAnimationComponent)
	{
		AddTickPrerequisiteComponent(InAnimationComponent);
	}

	SetComponentTickEnabled(InAnimationComponent != nullptr || AnimationSequence != nullptr || AnimGraphClass != nullptr);
}

FBoxSphereBounds UVoxelMeshComponent::CalcBounds(const FTransform& LocalToWorld) const
{
	if (!bHasPose || CurrentPose.SizeX <= 0 || CurrentPose.SizeY <= 0 || CurrentPose.SizeZ <= 0)
	{
		return FBoxSphereBounds(LocalToWorld.GetLocation(), FVector::ZeroVector, 0.0f);
	}

	const float Scale = FMath::Max(VoxelScale, 0.01f);
	const float ExtentX = CurrentPose.SizeX * Scale;
	const float ExtentY = CurrentPose.SizeY * Scale;
	const float ExtentZ = CurrentPose.SizeZ * Scale;
	const float OffsetX = bCenterHorizontally ? -ExtentX * 0.5f : 0.0f;
	const float OffsetY = bCenterHorizontally ? -ExtentY * 0.5f : 0.0f;

	const FBox LocalBox(
		FVector(OffsetX, OffsetY, 0.0f),
		FVector(OffsetX + ExtentX, OffsetY + ExtentY, ExtentZ));

	return FBoxSphereBounds(LocalBox).TransformBy(CurrentDataTransform).TransformBy(LocalToWorld);
}

void UVoxelMeshComponent::OnRegister()
{
	Super::OnRegister();

	if (!AnimationComponent.IsValid() && GetOwner())
	{
		if (UVoxelAnimationComponent* OwnerAnimationComponent = GetOwner()->FindComponentByClass<UVoxelAnimationComponent>())
		{
			if (OwnerAnimationComponent->GetVoxelMeshComponent() == this)
			{
				SetAnimationComponent(OwnerAnimationComponent);
			}
		}
	}

	SetComponentTickEnabled(AnimationComponent.IsValid() || AnimationSequence != nullptr || AnimGraphClass != nullptr);

	if (bHasPose)
	{
		ApplyCurrentPose();
	}
	else if (AnimationSequence)
	{
		ShowDefaultSequencePose();
	}
	else
	{
		RegisterColorComponents();
	}
}

void UVoxelMeshComponent::OnUnregister()
{
	for (UInstancedStaticMeshComponent* Component : ColorComponents)
	{
		if (Component && Component->IsRegistered())
		{
			Component->UnregisterComponent();
		}
	}

	Super::OnUnregister();
}

void UVoxelMeshComponent::BeginPlay()
{
	Super::BeginPlay();

	if (!AnimationComponent.IsValid() && GetOwner())
	{
		if (UVoxelAnimationComponent* OwnerAnimationComponent = GetOwner()->FindComponentByClass<UVoxelAnimationComponent>())
		{
			if (!OwnerAnimationComponent->GetVoxelMeshComponent()
				|| OwnerAnimationComponent->GetVoxelMeshComponent() == this)
			{
				OwnerAnimationComponent->SetRenderComponent(this);
			}
		}
	}

	if (AnimationComponent.IsValid())
	{
		return;
	}

	if (AnimGraphClass)
	{
		InitializeAnimGraphInstance();
	}
	else
	{
		InitializeAnimationInstance();
	}
}

void UVoxelMeshComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (AnimationComponent.IsValid())
	{
		return;
	}

	if (AnimGraphClass)
	{
		if (!AnimGraphInstance || AnimGraphInstance->GetClass() != AnimGraphClass.Get())
		{
			InitializeAnimGraphInstance();
		}
		if (!AnimGraphInstance)
		{
			SetComponentTickEnabled(false);
			return;
		}

		AnimGraphInstance->TickAnimation(DeltaTime);

		const FVoxelPose* Pose = nullptr;
		const FVoxelAnimDataSource* Data = nullptr;
		if (AnimGraphInstance->GetCurrentPose(Pose, Data) && Data)
		{
			const UVoxelAnimSequence* Sequence = AnimGraphInstance->GetCurrentSequence();
			SetVoxelPose(
				*Pose,
				Data->Palette,
				VoxelScale,
				nullptr,
				Sequence ? Sequence->AnimDataTransform : FTransform::Identity);
		}
		else
		{
			ClearVoxelPose();
		}

		// Render integration: the pose is applied before notifies fire and the
		// event dispatch happens after the render pass, so custom notifies observe
		// fresh pose/socket context.
		AnimGraphInstance->UpdateActiveSockets(AnimGraphInstance->GetPlaybackData());
		AnimGraphInstance->DispatchSequenceEvents(AnimGraphInstance->GetPlaybackData());
		AnimGraphInstance->DispatchDurationEvents(AnimGraphInstance->GetPlaybackData());
		return;
	}

	AnimGraphInstance = nullptr;

	if (!AnimationSequence)
	{
		if (AnimationInstance)
		{
			AnimationInstance->StopVoxelAnimation();
		}
		ClearVoxelPose();
		SetComponentTickEnabled(false);
		return;
	}

	if (!AnimationInstance
		|| AnimationInstance->DefaultSequence != AnimationSequence
		|| AnimationInstance->bDefaultLoop != bLoopAnimation)
	{
		InitializeAnimationInstance();
	}
	if (!AnimationInstance)
	{
		SetComponentTickEnabled(false);
		return;
	}

	AnimationInstance->TickAnimation(DeltaTime);
	const FVoxelPose* Pose = nullptr;
	const FVoxelAnimDataSource* Data = nullptr;
	if (AnimationInstance->GetCurrentPose(Pose, Data))
	{
		const UVoxelAnimSequence* Sequence = AnimationInstance->GetCurrentVoxelSequence();
		if (Sequence)
		{
			SetVoxelPose(*Pose, Data->Palette, VoxelScale, nullptr, Sequence->AnimDataTransform);
		}
	}
}

#if WITH_EDITOR
void UVoxelMeshComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.Property)
	{
		const FName PropertyName = PropertyChangedEvent.Property->GetFName();
		const bool bHasConfiguredAnimGraph = AnimGraphClass != nullptr
			|| (AnimationComponent.IsValid() && AnimationComponent->AnimInstanceClass != nullptr);
		if (PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelMeshComponent, AnimGraphClass))
		{
			AnimGraphInstance = nullptr;
			AnimationInstance = nullptr;
			SetComponentTickEnabled(AnimGraphClass != nullptr || AnimationSequence != nullptr);
			if (!bHasConfiguredAnimGraph && !AnimationSequence)
			{
				ClearVoxelPose();
			}
		}
		else if (PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelMeshComponent, AnimationSequence)
			|| PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelMeshComponent, bLoopAnimation))
		{
			AnimationInstance = nullptr;
			SetComponentTickEnabled(AnimationComponent.IsValid() || AnimationSequence != nullptr || AnimGraphClass != nullptr);
			if (!AnimationSequence && !bHasConfiguredAnimGraph)
			{
				ClearVoxelPose();
			}
			else if (AnimationSequence && (!GetWorld() || !GetWorld()->IsGameWorld()))
			{
				ShowDefaultSequencePose();
			}
		}
		else if (bHasPose
			&& (PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelMeshComponent, VoxelScale)
				|| PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelMeshComponent, bCenterHorizontally)
				|| PropertyName == GET_MEMBER_NAME_CHECKED(UVoxelMeshComponent, MaterialOverride)))
		{
			SetVoxelPose(CurrentPose, CurrentPalette, VoxelScale, nullptr, CurrentDataTransform);
		}
	}
}
#endif

void UVoxelMeshComponent::ShowDefaultSequencePose()
{
	if (!AnimationSequence)
	{
		return;
	}

	const FVoxelAnimDataSource* Data = AnimationSequence->GetVoxelData();
	const FVoxelPose* Pose = AnimationSequence->GetPoseAtIndex(0);
	if (!Data || !Pose)
	{
		ClearVoxelPose();
		UE_LOG(LogTemp, Warning,
			TEXT("Voxel sequence '%s' has no first pose to preview on mesh '%s'."),
			*AnimationSequence->GetName(),
			*GetName());
		return;
	}

	SetVoxelPose(
		*Pose,
		Data->Palette,
		VoxelScale,
		nullptr,
		AnimationSequence->AnimDataTransform);
}

void UVoxelMeshComponent::InitializeAnimationInstance(bool bStartDefaultSequence)
{
	AnimationInstance = nullptr;
	if (!AnimationSequence)
	{
		return;
	}

	AnimationInstance = NewObject<UVoxelAnimationInstance>(this);
	if (!AnimationInstance)
	{
		UE_LOG(LogTemp, Error, TEXT("Voxel mesh '%s' could not create a sequence playback instance."), *GetName());
		return;
	}

	AnimationInstance->bDefaultLoop = bLoopAnimation;
	if (bStartDefaultSequence)
	{
		AnimationInstance->DefaultSequence = AnimationSequence;
	}
	AnimationInstance->Initialize(this);
	if (!bStartDefaultSequence)
	{
		AnimationInstance->DefaultSequence = AnimationSequence;
	}
	SetComponentTickEnabled(true);
}

void UVoxelMeshComponent::InitializeAnimGraphInstance()
{
	AnimGraphInstance = nullptr;
	AnimationInstance = nullptr;

	if (!AnimGraphClass)
	{
		return;
	}

	UClass* GraphClass = AnimGraphClass.Get();
	if (!GraphClass || !GraphClass->IsChildOf(UVoxelAnimGraphInstance::StaticClass()))
	{
		UE_LOG(LogTemp, Error, TEXT("Voxel mesh '%s' has an invalid animation graph class."), *GetName());
		return;
	}

	AnimGraphInstance = NewObject<UVoxelAnimGraphInstance>(this, GraphClass);
	if (!AnimGraphInstance)
	{
		UE_LOG(LogTemp, Error, TEXT("Voxel mesh '%s' could not create a graph instance."), *GetName());
		return;
	}

	AnimGraphInstance->Initialize(this);
	SetComponentTickEnabled(true);
}

UInstancedStaticMeshComponent* UVoxelMeshComponent::EnsureColorComponent(int32 PaletteIndex, const FColor& Color)
{
	if (PaletteIndex <= 0 || PaletteIndex >= 256)
	{
		return nullptr;
	}

	EnsureResources();
	if (!VoxelMeshAsset || !ActiveVoxelMaterial)
	{
		return nullptr;
	}

	if (ColorComponents.Num() <= PaletteIndex)
	{
		ColorComponents.SetNum(PaletteIndex + 1);
	}

	if (ColorMaterials.Num() <= PaletteIndex)
	{
		ColorMaterials.SetNum(PaletteIndex + 1);
	}

	if (ColorCache.Num() <= PaletteIndex)
	{
		ColorCache.SetNumZeroed(256);
	}

	UInstancedStaticMeshComponent* Component = ColorComponents[PaletteIndex];
	if (!Component)
	{
		Component = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transient);
		if (!Component)
		{
			return nullptr;
		}

		Component->SetMobility(EComponentMobility::Movable);
		Component->SetupAttachment(this);
		Component->SetStaticMesh(VoxelMeshAsset);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetGenerateOverlapEvents(false);
		Component->SetCanEverAffectNavigation(false);

		ColorComponents[PaletteIndex] = Component;
	}

	UMaterialInstanceDynamic* Material = ColorMaterials[PaletteIndex];
	if (!Material)
	{
		Material = UMaterialInstanceDynamic::Create(ActiveVoxelMaterial, this);
		if (Material)
		{
			ColorMaterials[PaletteIndex] = Material;
			Component->SetMaterial(0, Material);
			Material->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Color));
			ColorCache[PaletteIndex] = Color;
		}
	}

	if (Material && ColorCache[PaletteIndex] != Color)
	{
		Material->SetVectorParameterValue(TEXT("Color"), FLinearColor::FromSRGBColor(Color));
		ColorCache[PaletteIndex] = Color;
	}

	if (IsRegistered() && !Component->IsRegistered())
	{
		Component->RegisterComponentWithWorld(GetWorld());
	}

	return Component;
}

void UVoxelMeshComponent::ApplyCurrentPose()
{
	if (bRebuilding)
	{
		return;
	}

	TGuardValue<bool> RebuildGuard(bRebuilding, true);

	EnsureResources();
	if (!VoxelMeshAsset || !ActiveVoxelMaterial)
	{
		return;
	}

	for (UInstancedStaticMeshComponent* Component : ColorComponents)
	{
		if (Component)
		{
			Component->ClearInstances();
		}
	}

	const int32 NumVoxels = CurrentPose.Voxels.Num() / 4;
	if (!bHasPose || NumVoxels <= 0 || CurrentPose.SizeX <= 0 || CurrentPose.SizeY <= 0 || CurrentPose.SizeZ <= 0)
	{
		UpdateBounds();
		return;
	}

	const float Scale = FMath::Max(VoxelScale, 0.01f);
	const float OffsetX = bCenterHorizontally ? -(CurrentPose.SizeX * Scale) * 0.5f : 0.0f;
	const float OffsetY = bCenterHorizontally ? -(CurrentPose.SizeY * Scale) * 0.5f : 0.0f;
	const FVector InstanceScale(Scale / 100.0f);

	// Collect the occupied cells so fully surrounded (invisible) voxels can be skipped.
	TSet<int64> Occupied;
	Occupied.Reserve(NumVoxels);

	auto MakeKey = [](int32 X, int32 Y, int32 Z) -> int64
	{
		return (static_cast<int64>(X) & 0x1FFFFF)
			| ((static_cast<int64>(Y) & 0x1FFFFF) << 21)
			| ((static_cast<int64>(Z) & 0x1FFFFF) << 42);
	};

	for (int32 Index = 0; Index < NumVoxels; ++Index)
	{
		const uint8* Voxel = CurrentPose.Voxels.GetData() + Index * 4;
		Occupied.Add(MakeKey(Voxel[0], Voxel[1], Voxel[2]));
	}

	TMap<int32, TArray<FTransform>> InstancesByColor;
	InstancesByColor.Reserve(32);

	for (int32 Index = 0; Index < NumVoxels; ++Index)
	{
		const uint8* Voxel = CurrentPose.Voxels.GetData() + Index * 4;
		const int32 X = Voxel[0];
		const int32 Y = Voxel[1];
		const int32 Z = Voxel[2];
		const int32 ColorIndex = Voxel[3];

		// Palette entry 0 is reserved/transparent in MagicaVoxel files.
		if (ColorIndex == 0)
		{
			continue;
		}

		const bool bFullySurrounded =
			Occupied.Contains(MakeKey(X + 1, Y, Z))
			&& Occupied.Contains(MakeKey(X - 1, Y, Z))
			&& Occupied.Contains(MakeKey(X, Y + 1, Z))
			&& Occupied.Contains(MakeKey(X, Y - 1, Z))
			&& Occupied.Contains(MakeKey(X, Y, Z + 1))
			&& Occupied.Contains(MakeKey(X, Y, Z - 1));

		if (bFullySurrounded)
		{
			continue;
		}

		const FVector Location(
			OffsetX + (X + 0.5f) * Scale,
			OffsetY + (Y + 0.5f) * Scale,
			(Z + 0.5f) * Scale);

		const FVector TransformedLocation = CurrentDataTransform.TransformPosition(Location);
		const FVector TransformedScale = InstanceScale * CurrentDataTransform.GetScale3D();
		InstancesByColor.FindOrAdd(ColorIndex).Add(FTransform(
			CurrentDataTransform.GetRotation(),
			TransformedLocation,
			TransformedScale));
	}

	for (const TPair<int32, TArray<FTransform>>& Entry : InstancesByColor)
	{
		const FColor Color = CurrentPalette.IsValidIndex(Entry.Key) ? CurrentPalette[Entry.Key] : FColor::White;
		if (UInstancedStaticMeshComponent* Component = EnsureColorComponent(Entry.Key, Color))
		{
			Component->AddInstances(Entry.Value, false, false);
		}
	}

	UpdateBounds();
}

void UVoxelMeshComponent::RegisterColorComponents()
{
	if (!IsRegistered())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (UInstancedStaticMeshComponent* Component : ColorComponents)
	{
		if (Component && !Component->IsRegistered())
		{
			Component->RegisterComponentWithWorld(World);
		}
	}
}
