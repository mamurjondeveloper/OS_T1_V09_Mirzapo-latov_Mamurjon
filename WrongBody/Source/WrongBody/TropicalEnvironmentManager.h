#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TropicalEnvironmentManager.generated.h"

class UDecalComponent;
class UStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UAudioComponent;
class USoundBase;
class UWaterBodyComponent;

USTRUCT()
struct FPooledFootprintSlot
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UDecalComponent> Decal = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MID = nullptr;

	float SpawnTime = -100.0f;
	float Lifetime = 10.0f;
	bool bActive = false;
};

USTRUCT()
struct FPooledRippleSlot
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Mesh = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> MID = nullptr;

	float SpawnTime = 0.0f;
	float Duration = 1.15f;
	float MaxScale = 2.6f;
	bool bActive = false;
};

UCLASS(Blueprintable)
class WRONGBODY_API ATropicalEnvironmentManager : public AActor
{
	GENERATED_BODY()

public:
	ATropicalEnvironmentManager();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "WrongBody|Environment", meta = (WorldContext = "WorldContextObject"))
	static ATropicalEnvironmentManager* Get(const UObject* WorldContextObject);

	/** Spawns or recycles a decaying wet or dry sand footprint decal on the beach */
	void SpawnFootprintDecal(const FVector& WorldPos, const FVector& SurfaceNormal, float ForwardYawDeg, bool bLeftFoot, bool bIsWet);

	/** Spawns or recycles an expanding horizontal water ripple ring on the ocean surface */
	void SpawnRippleRing(const FVector& WorldPos, float MaxScale, float Duration);

	void SetEnvironmentScalability(int32 QualityLevel);

protected:
	void InitFootprintPool();
	void UpdateFootprints(float CurrentTime);
	void InitRipplePool();
	void UpdateRipples(float CurrentTime);
	void InitEnvironmentalAudio();
	void UpdateEnvironmentalAudio(float DeltaSeconds);

	static constexpr int32 FootprintPoolSize = 48;
	static constexpr int32 RipplePoolSize = 16;

	UPROPERTY(Transient)
	TArray<FPooledFootprintSlot> FootprintPool;
	int32 NextFootprintIndex = 0;

	UPROPERTY(Transient)
	TArray<FPooledRippleSlot> RipplePool;
	int32 NextRippleIndex = 0;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> FootprintMaterial = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> RippleMaterial = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> OceanAudio = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ShoreSurfAudio = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> WindAudio = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> PalmRustleAudio = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> BirdsAudio = nullptr;

	UPROPERTY(Transient)
	TWeakObjectPtr<UWaterBodyComponent> CachedOceanComp;

	bool bDecalsEnabledForQuality = true;

	// QA automation state (only active when driven via wb.TestDrive console command)
	float AutoDriveRemaining = 0.0f;
	float AutoDriveFwd = 0.0f;
	float AutoDriveRight = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<class ACameraActor> QACamera = nullptr;
};
