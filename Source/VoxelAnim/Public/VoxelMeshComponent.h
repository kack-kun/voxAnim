// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "Components/PrimitiveComponent.h"
#include "VoxelFile.h"
#include "VoxelMeshComponent.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;
class UVoxelAnimSequence;
class UVoxelAnimationInstance;
class UVoxelAnimGraphInstance;
class UVoxelAnimationComponent;

/**
 * Renders voxel poses in 3D.
 *
 * The component itself has no scene proxy: it acts as a container that owns
 * one UInstancedStaticMeshComponent per palette color. Using one instanced
 * component per color lets every voxel keep its own color while all voxels of
 * the same color are drawn in a single draw call.
 *
 * The component works in a level and can be created transiently for an
 * editor preview world.
 */
UCLASS(ClassGroup = (VoxelAnim))
class VOXELANIM_API UVoxelMeshComponent : public UPrimitiveComponent
{
	GENERATED_BODY()

public:
	UVoxelMeshComponent(const FObjectInitializer& ObjectInitializer);

	/** Size of a single voxel in Unreal units. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel", meta = (ClampMin = "0.01", UIMin = "0.01"))
	float VoxelScale;

	/** If true, centers the model on the X/Y axes (bottom stays at Z = 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
	bool bCenterHorizontally;

	/** Sequence played by this component. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Animation", meta = (DisplayName = "Voxel Animation Sequence"))
	TObjectPtr<UVoxelAnimSequence> AnimationSequence = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Animation")
	bool bLoopAnimation = true;

	/**
	 * Deprecated serialized property retained to load existing assets.
	 * Configure the graph class on UVoxelAnimationComponent instead.
	 */
	UPROPERTY(meta = (DeprecatedProperty, DeprecationMessage = "Set AnimInstanceClass on the Voxel Animation component."))
	TSubclassOf<UVoxelAnimGraphInstance> AnimGraphClass = nullptr;

	/** Optional material override. A sequence material takes precedence when supplied. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel|Material")
	TObjectPtr<UMaterialInterface> MaterialOverride;

	/** Updates the rendered pose. Safe to call every frame. */
	UFUNCTION(BlueprintCallable, Category = "Voxel")
	void SetVoxelPose(
		const FVoxelPose& Pose,
		const TArray<FColor>& Palette,
		float InVoxelScale,
		UMaterialInterface* InMaterial,
		const FTransform& InDataTransform);

	/** Removes the currently rendered pose. */
	UFUNCTION(BlueprintCallable, Category = "Voxel")
	void ClearVoxelPose();

	UFUNCTION(BlueprintPure, Category = "Voxel|Animation")
	UVoxelAnimationInstance* GetAnimationInstance() const;

	UFUNCTION(BlueprintPure, Category = "Voxel|Animation")
	UVoxelAnimGraphInstance* GetAnimGraphInstance() const;

	UFUNCTION(BlueprintCallable, Category = "Voxel|Animation")
	bool PlayVoxelAnimationSequence(
		UVoxelAnimSequence* Sequence,
		bool bLoop = true,
		float PlayRate = 1.0f,
		float StartTime = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Voxel|Animation")
	void SetAnimationComponent(UVoxelAnimationComponent* InAnimationComponent);

	UFUNCTION(BlueprintPure, Category = "Voxel|Animation")
	UVoxelAnimationComponent* GetAnimationComponent() const { return AnimationComponent.Get(); }

	UFUNCTION(BlueprintPure, Category = "Voxel")
	bool HasVoxelPose() const { return bHasPose; }

	//~ Begin UPrimitiveComponent Interface
	virtual FBoxSphereBounds CalcBounds(const FTransform& LocalToWorld) const override;
	//~ End UPrimitiveComponent Interface

	//~ Begin UActorComponent Interface
	virtual void OnRegister() override;
	virtual void OnUnregister() override;
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	//~ End UActorComponent Interface

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	/** Cube mesh used for each individual voxel. */
	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> VoxelMeshAsset;

	/** Default material used when neither the sequence nor component overrides it. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> DefaultVoxelMaterial;

	/** Effective material used to create the per-color dynamic instances. */
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> ActiveVoxelMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UVoxelAnimationInstance> AnimationInstance;

	UPROPERTY(Transient)
	TObjectPtr<UVoxelAnimGraphInstance> AnimGraphInstance;

	TWeakObjectPtr<UVoxelAnimationComponent> AnimationComponent;

	/** Instanced mesh components, one per palette color. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> ColorComponents;

	/** Material instances, one per palette color. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> ColorMaterials;

	/** Pose currently displayed by this component. */
	UPROPERTY()
	FVoxelPose CurrentPose;

	/** Palette used by CurrentPose. */
	UPROPERTY()
	TArray<FColor> CurrentPalette;

	UPROPERTY(Transient)
	FTransform CurrentDataTransform = FTransform::Identity;

	/** True when CurrentPose contains renderable voxels. */
	UPROPERTY()
	bool bHasPose;

	/** Colors currently applied to each material instance, used to avoid redundant updates. */
	TArray<FColor> ColorCache;

	/** Guards against re-entrant rebuilds. */
	bool bRebuilding;

	/** Ensures the cube mesh/material references are loaded. */
	void EnsureResources();

	/** Returns (creating when needed) the instanced component for a palette index. */
	UInstancedStaticMeshComponent* EnsureColorComponent(int32 PaletteIndex, const FColor& Color);

	/** Rebuilds the instanced data from CurrentPose/CurrentPalette. */
	void ApplyCurrentPose();

	/** Registers any color components that were created while the component was not registered. */
	void RegisterColorComponents();

	void InitializeAnimationInstance(bool bStartDefaultSequence = true);

	/** Creates and initializes the runtime graph instance when AnimGraphClass is set. */
	void InitializeAnimGraphInstance();

	/** Applies frame zero of AnimationSequence for the editor and no-graph fallback. */
	void ShowDefaultSequencePose();
};
