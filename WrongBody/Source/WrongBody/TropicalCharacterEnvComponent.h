#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "TropicalCharacterEnvComponent.generated.h"

class UNiagaraSystem;
class USoundBase;
class UWaterBodyComponent;
class UMaterialInstanceDynamic;

UCLASS(ClassGroup = (WrongBody), meta = (BlueprintSpawnableComponent))
class WRONGBODY_API UTropicalCharacterEnvComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UTropicalCharacterEnvComponent();

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Forces wetness parameters to refresh across all skeletal mesh slots (safe after body swap / outfit change) */
	void SyncMaterialWetnessNow();

	UFUNCTION(BlueprintPure, Category = "WrongBody|Environment")
	float GetOverallWetness() const { return OverallWetness; }

	UFUNCTION(BlueprintPure, Category = "WrongBody|Environment")
	float GetShoesWetness() const { return ShoesWetness; }

	UFUNCTION(BlueprintPure, Category = "WrongBody|Environment")
	float GetSubmersionDepth() const { return CurrentSubmersionCm; }

	UFUNCTION(BlueprintPure, Category = "WrongBody|Environment")
	bool IsInWater() const { return bCurrentlyInWater; }

protected:
	void CacheWorldReferences();
	void LoadFXAndAudioAssets();
	void UpdateWaterInteraction(float DeltaTime);
	void UpdateWetness(float DeltaTime);
	void UpdateFootstepsAndDecals(float DeltaTime);
	void TrySpawnFootstepForSide(bool bIsLeft, class ACharacter* Char, float Speed2D, bool bForceLandingContact);
	void DrawDebugFootAndIK(class ACharacter* Char);
	void SpawnPooledSplash(UNiagaraSystem* SystemAsset, const FVector& Location, const FRotator& Rotation, float Scale, float IntensityScale);
	void ApplySlotWetness(int32 SlotIndex, float SlotWet, float WetLineZ, float DryRough, float DrySpec, float MinWetRough = 0.14f);

	UPROPERTY(Transient)
	TWeakObjectPtr<UWaterBodyComponent> CachedOceanComp;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> NS_SplashWalk = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> NS_SplashRun = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> NS_SplashJump = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> NS_Ripples = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraSystem> NS_Drip = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> SFX_StepDrySand = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> SFX_StepWetSand = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> SFX_StepShallowWater = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> SFX_SplashJump = nullptr;

	bool bAssetsLoaded = false;
	bool bHasOceanInWorld = false;
	bool bCurrentlyInWater = false;
	bool bPrevInWater = false;
	bool bPrevFalling = false;
	bool bLeftFootNext = true;

	float CurrentWaterSurfaceZ = 0.0f;
	float CurrentWaterDepthCm = 0.0f;
	float CurrentSubmersionCm = 0.0f;
	FVector CurrentWaterNormal = FVector::UpVector;

	// Dynamic reusable wetness state (0 = dry, 1 = soaked)
	float ShoesWetness = 0.0f;
	float LowerClothingWetness = 0.0f;
	float UpperClothingWetness = 0.0f;
	float OverallWetness = 0.0f;
	float WetLineWorldZ = -10000.0f;

	// Pooled cooldowns & per-foot contact tracking
	float SplashCooldown = 0.0f;
	float RippleCooldown = 0.0f;
	float DripCooldown = 0.0f;
	float IdleRippleCooldown = 0.0f;
	float JumpSplashCooldown = 0.0f;
	float StrideDistanceAccum = 0.0f;
	bool bWasOnGroundPrev = true;
	bool bLeftFootLifted = true;
	bool bRightFootLifted = true;
	float LeftFootStepCooldown = 0.0f;
	float RightFootStepCooldown = 0.0f;
	FVector LastLeftFootPrintPos = FVector(1e9f, 1e9f, 1e9f);
	FVector LastRightFootPrintPos = FVector(1e9f, 1e9f, 1e9f);
};
