// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "VoxelAnimInstanceManager.h"
#include "VoxelAnimationComponent.generated.h"

class UVoxelAnimGraphInstance;
class UVoxelAnimPlayer;
class UVoxelAnimSequence;
class UVoxelMeshComponent;
struct FVoxelAnimDataSource;
struct FVoxelPose;

UCLASS(ClassGroup = (VoxelAnim), meta = (BlueprintSpawnableComponent, DisplayName = "Voxel Animation"))
class VOXELANIM_API UVoxelAnimationComponent : public UActorComponent, public IVoxelAnimInstanceManager
{
	GENERATED_BODY()

public:
	UVoxelAnimationComponent(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel Animation")
	TSubclassOf<UVoxelAnimGraphInstance> AnimInstanceClass = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel Animation", meta = (DisplayName = "Voxel Mesh Component"))
	TObjectPtr<UVoxelMeshComponent> RenderComponent = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Voxel Animation")
	TObjectPtr<UVoxelAnimGraphInstance> AnimInstance = nullptr;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Voxel Animation")
	TObjectPtr<UVoxelAnimPlayer> Player = nullptr;

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation")
	void SetAnimInstanceClass(TSubclassOf<UVoxelAnimGraphInstance> InClass);

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation")
	void SetRenderComponent(UVoxelMeshComponent* InRenderComponent);

	UFUNCTION(BlueprintPure, Category = "Voxel Animation")
	UVoxelAnimGraphInstance* GetAnimInstance() const { return AnimInstance; }

	UFUNCTION(BlueprintPure, Category = "Voxel Animation")
	UVoxelAnimPlayer* GetPlayer() const { return Player; }

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Playback")
	bool PlayVoxelAnimationSequence(UVoxelAnimSequence* Sequence, bool bLoop = true, float PlayRate = 1.0f, float StartTime = -1.0f);

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Playback")
	void StopVoxelAnimation();

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Playback")
	void PauseVoxelAnimation();

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Playback")
	void ResumeVoxelAnimation();

	UFUNCTION(BlueprintCallable, Category = "Voxel Animation|Playback")
	void SetVoxelAnimationPlayRate(float PlayRate);

	UFUNCTION(BlueprintPure, Category = "Voxel Animation|Playback")
	UVoxelAnimSequence* GetCurrentVoxelSequence() const;

	UFUNCTION(BlueprintPure, Category = "Voxel Animation|Playback")
	int32 GetCurrentFrameIndex() const;

	UFUNCTION(BlueprintPure, Category = "Voxel Animation|Playback")
	float GetPlaybackTime() const;

	UFUNCTION(BlueprintPure, Category = "Voxel Animation|Playback")
	float GetVoxelAnimationProgress() const;

	UFUNCTION(BlueprintPure, Category = "Voxel Animation|Playback")
	float GetVoxelAnimationTimeRemaining() const;

	virtual AActor* GetOwningActor() const override;
	virtual UVoxelMeshComponent* GetVoxelMeshComponent() const override;

	//~ Begin UActorComponent Interface
	virtual void OnRegister() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	//~ End UActorComponent Interface

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

private:
	TWeakObjectPtr<UVoxelMeshComponent> LinkedRenderComponent;
	bool bDirectPlaybackOverride = false;
	bool bPlayerInitialized = false;

	void ResolveRenderComponent();
	void LinkRenderComponent();
	void InitializeRuntime();
	void InitializePlayer(bool bStartDefaultSequence);
	void ApplyCurrentPose();
};
