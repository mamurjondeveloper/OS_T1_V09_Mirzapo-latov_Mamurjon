#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TropicalWindController.generated.h"

class UMaterialParameterCollection;
class UMaterialParameterCollectionInstance;
class AWindDirectionalSource;

UENUM(BlueprintType)
enum class ETropicalWindState : uint8
{
	Calm          UMETA(DisplayName = "Calm"),
	LightBreeze   UMETA(DisplayName = "Light Breeze"),
	ModerateWind  UMETA(DisplayName = "Moderate Wind"),
	StrongGust    UMETA(DisplayName = "Strong Gust"),
	WindReduction UMETA(DisplayName = "Wind Reduction")
};

UCLASS(Blueprintable)
class WRONGBODY_API ATropicalWindController : public AActor
{
	GENERATED_BODY()

public:
	ATropicalWindController();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "WrongBody|Wind", meta = (WorldContext = "WorldContextObject"))
	static ATropicalWindController* Get(const UObject* WorldContextObject);

	/** Normalized 2D horizontal wind direction */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind")
	FVector2D BaseWindDirection = FVector2D(-0.78f, 0.62f);

	/** Base wind speed in cm/s */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind", meta = (ClampMin = "0.0"))
	float BaseWindSpeed = 420.0f;

	/** Base wind intensity multiplier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind", meta = (ClampMin = "0.0", ClampMax = "3.0"))
	float WindIntensity = 1.0f;

	/** Dominant gust modulation frequency in Hz */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind", meta = (ClampMin = "0.01", ClampMax = "2.0"))
	float GustFrequency = 0.16f;

	/** Additional intensity added at peak wind gusts */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float GustStrength = 0.60f;

	/** Smoothing speed between calm, breeze, and gust regimes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind", meta = (ClampMin = "0.1"))
	float TransitionSpeed = 0.85f;

	/** Cloud UV scrolling multiplier */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind")
	float CloudScrollSpeed = 0.0068f;

	/** Enables smooth periodic weather wind regime changes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind")
	bool bDynamicWeatherRegimes = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wind")
	TObjectPtr<UMaterialParameterCollection> WindMPC = nullptr;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Wind")
	void SetTargetWindState(FVector2D NewDirection, float NewIntensity, float NewSpeed);

	UFUNCTION(BlueprintPure, Category = "WrongBody|Wind")
	FVector2D GetCurrentWindDirection() const { return CurrentDirection; }

	UFUNCTION(BlueprintPure, Category = "WrongBody|Wind")
	float GetCurrentWindIntensity() const { return CurrentIntensity; }

	UFUNCTION(BlueprintPure, Category = "WrongBody|Wind")
	float GetCurrentGustAlpha() const { return CurrentGustAlpha; }

	UFUNCTION(BlueprintPure, Category = "WrongBody|Wind")
	ETropicalWindState GetCurrentWindState() const { return CurrentWindState; }

	UFUNCTION(BlueprintPure, Category = "WrongBody|Wind")
	FVector GetCurrentWindVelocity() const { return FVector(CurrentDirection.X, CurrentDirection.Y, 0.0f) * CurrentSpeed; }

	void SetFoliageSwayQualityScale(float NewScale) { FoliageSwayQualityScale = FMath::Clamp(NewScale, 0.0f, 1.5f); }

protected:
	void PushMaterialParameters();
	void SyncWindDirectionalSource();
	void AdvanceWindStateMachine(float DeltaSeconds, float WorldTime);

	ETropicalWindState CurrentWindState = ETropicalWindState::LightBreeze;
	FVector2D TargetDirection = FVector2D(-0.78f, 0.62f);
	FVector2D CurrentDirection = FVector2D(-0.78f, 0.62f);
	float TargetRegimeIntensity = 0.45f;
	float TargetBaseSpeed = 240.0f;
	float CurrentIntensity = 0.45f;
	float CurrentSpeed = 240.0f;
	float CurrentGustAlpha = 0.0f;
	float TargetGustPeak = 0.0f;
	float GustEnvelopeTimer = 0.0f;
	float GustEnvelopeDuration = 4.0f;
	float NextGustDelay = 6.0f;
	float AccumulatedWindTime = 0.0f;
	FVector2D AccumulatedCloudOffset = FVector2D::ZeroVector;
	float RegimeTimer = 14.0f;
	int32 DeterministicStep = 1;
	float FoliageSwayQualityScale = 1.0f;

	UPROPERTY(Transient)
	TWeakObjectPtr<AWindDirectionalSource> CachedWindSource;

	UPROPERTY(Transient)
	TWeakObjectPtr<UMaterialParameterCollectionInstance> CachedMPCInstance;
};
