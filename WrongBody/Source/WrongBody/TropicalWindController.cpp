#include "TropicalWindController.h"
#include "Engine/WindDirectionalSource.h"
#include "Components/WindDirectionalSourceComponent.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "WrongBodyGameInstance.h"

ATropicalWindController::ATropicalWindController()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(false);

	TargetDirection = BaseWindDirection.GetSafeNormal();
	CurrentDirection = TargetDirection;
	TargetRegimeIntensity = WindIntensity;
	TargetBaseSpeed = BaseWindSpeed;
	CurrentIntensity = WindIntensity;
	CurrentSpeed = BaseWindSpeed;
}

ATropicalWindController* ATropicalWindController::Get(const UObject* WorldContextObject)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<ATropicalWindController> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			return *It;
		}
	}
	return nullptr;
}

void ATropicalWindController::BeginPlay()
{
	Super::BeginPlay();

	if (!WindMPC)
	{
		WindMPC = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/WrongBody/Materials/MPC_TropicalWind.MPC_TropicalWind"));
	}
	if (WindMPC && GetWorld())
	{
		CachedMPCInstance = GetWorld()->GetParameterCollectionInstance(WindMPC);
	}
	for (TActorIterator<AWindDirectionalSource> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It))
		{
			CachedWindSource = *It;
			break;
		}
	}

	if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		const int32 Q = FMath::Clamp(GI->GraphicsQualityLevel, 0, 3);
		FoliageSwayQualityScale = (Q == 0) ? 0.55f : (Q == 1 ? 0.85f : 1.0f);
	}

	TargetDirection = BaseWindDirection.GetSafeNormal();
	if (TargetDirection.IsNearlyZero())
	{
		TargetDirection = FVector2D(-0.78f, 0.62f);
	}
	CurrentDirection = TargetDirection;
	PushMaterialParameters();
	SyncWindDirectionalSource();
}

void ATropicalWindController::SetTargetWindState(FVector2D NewDirection, float NewIntensity, float NewSpeed)
{
	const FVector2D SafeDir = NewDirection.GetSafeNormal();
	if (!SafeDir.IsNearlyZero())
	{
		TargetDirection = SafeDir;
	}
	TargetRegimeIntensity = FMath::Clamp(NewIntensity, 0.1f, 3.0f);
	TargetBaseSpeed = FMath::Clamp(NewSpeed, 20.0f, 1800.0f);
}

void ATropicalWindController::AdvanceWindStateMachine(float DeltaSeconds, float WorldTime)
{
	// Deterministic pseudo-random helper for network-consistent non-periodic wind timing
	auto DetRand01 = [this](int32 Salt) -> float
	{
		const float S = FMath::Sin(static_cast<float>(DeterministicStep * 127 + Salt * 311) * 12.9898f) * 43758.5453f;
		return S - FMath::FloorToFloat(S);
	};

	RegimeTimer -= DeltaSeconds;
	if (RegimeTimer <= 0.0f)
	{
		++DeterministicStep;
		const float R = DetRand01(1);
		const float R2 = DetRand01(2);

		switch (CurrentWindState)
		{
		case ETropicalWindState::Calm:
			// Transition out of calm into Light Breeze (or occasionally Moderate)
			CurrentWindState = (R < 0.78f) ? ETropicalWindState::LightBreeze : ETropicalWindState::ModerateWind;
			RegimeTimer = 12.0f + 10.0f * R2;
			break;
		case ETropicalWindState::LightBreeze:
			if (R < 0.35f)
			{
				CurrentWindState = ETropicalWindState::Calm;
				RegimeTimer = 10.0f + 8.0f * R2;
			}
			else if (R < 0.85f)
			{
				CurrentWindState = ETropicalWindState::ModerateWind;
				RegimeTimer = 14.0f + 10.0f * R2;
			}
			else
			{
				CurrentWindState = ETropicalWindState::StrongGust;
				RegimeTimer = 6.0f + 5.0f * R2;
			}
			break;
		case ETropicalWindState::ModerateWind:
			if (R < 0.45f)
			{
				CurrentWindState = ETropicalWindState::StrongGust;
				RegimeTimer = 6.0f + 5.0f * R2;
			}
			else if (R < 0.80f)
			{
				CurrentWindState = ETropicalWindState::WindReduction;
				RegimeTimer = 7.0f + 4.0f * R2;
			}
			else
			{
				CurrentWindState = ETropicalWindState::LightBreeze;
				RegimeTimer = 12.0f + 8.0f * R2;
			}
			break;
		case ETropicalWindState::StrongGust:
			// Always step down through WindReduction so gusts never snap abruptly to calm
			CurrentWindState = ETropicalWindState::WindReduction;
			RegimeTimer = 7.0f + 4.0f * R2;
			break;
		case ETropicalWindState::WindReduction:
		default:
			CurrentWindState = (R < 0.65f) ? ETropicalWindState::Calm : ETropicalWindState::LightBreeze;
			RegimeTimer = 10.0f + 8.0f * R2;
			break;
		}
	}

	// Target intensity and speed per state
	switch (CurrentWindState)
	{
	case ETropicalWindState::Calm:
		TargetRegimeIntensity = 0.16f;
		TargetBaseSpeed = 95.0f;
		break;
	case ETropicalWindState::LightBreeze:
		TargetRegimeIntensity = 0.48f;
		TargetBaseSpeed = 240.0f;
		break;
	case ETropicalWindState::ModerateWind:
		TargetRegimeIntensity = 0.88f;
		TargetBaseSpeed = 410.0f;
		break;
	case ETropicalWindState::StrongGust:
		TargetRegimeIntensity = 1.38f;
		TargetBaseSpeed = 620.0f;
		break;
	case ETropicalWindState::WindReduction:
		TargetRegimeIntensity = 0.30f;
		TargetBaseSpeed = 165.0f;
		break;
	}

	// Non-periodic gust envelope with randomized intervals (suppressed during Calm)
	if (GustEnvelopeTimer > 0.0f)
	{
		GustEnvelopeTimer = FMath::Max(0.0f, GustEnvelopeTimer - DeltaSeconds);
		const float Norm = 1.0f - (GustEnvelopeTimer / FMath::Max(0.5f, GustEnvelopeDuration));
		// Smooth skewed bell curve (fast rise, gentle decay)
		const float Env = FMath::Sin(FMath::Pow(Norm, 0.72f) * UE_PI);
		CurrentGustAlpha = FMath::FInterpTo(CurrentGustAlpha, FMath::Clamp(Env * TargetGustPeak, 0.0f, 1.0f), DeltaSeconds, 3.2f);
	}
	else
	{
		CurrentGustAlpha = FMath::FInterpTo(CurrentGustAlpha, 0.0f, DeltaSeconds, 1.4f);
		NextGustDelay -= DeltaSeconds;
		if (NextGustDelay <= 0.0f)
		{
			++DeterministicStep;
			const float R1 = DetRand01(3);
			const float R2 = DetRand01(4);
			if (CurrentWindState == ETropicalWindState::Calm)
			{
				NextGustDelay = 7.0f + 6.0f * R1;
				TargetGustPeak = 0.08f;
				GustEnvelopeDuration = 2.5f;
				GustEnvelopeTimer = GustEnvelopeDuration;
			}
			else if (CurrentWindState == ETropicalWindState::StrongGust)
			{
				NextGustDelay = 2.0f + 3.0f * R1;
				TargetGustPeak = 0.78f + 0.22f * R2;
				GustEnvelopeDuration = 3.2f + 2.4f * R2;
				GustEnvelopeTimer = GustEnvelopeDuration;
			}
			else if (CurrentWindState == ETropicalWindState::WindReduction)
			{
				NextGustDelay = 5.0f + 4.0f * R1;
				TargetGustPeak = 0.12f;
				GustEnvelopeDuration = 2.8f;
				GustEnvelopeTimer = GustEnvelopeDuration;
			}
			else
			{
				NextGustDelay = 5.5f + 7.5f * R1;
				TargetGustPeak = (CurrentWindState == ETropicalWindState::ModerateWind) ? (0.42f + 0.35f * R2) : (0.18f + 0.24f * R2);
				GustEnvelopeDuration = 3.0f + 3.0f * R2;
				GustEnvelopeTimer = GustEnvelopeDuration;
			}
		}
	}
}

void ATropicalWindController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (DeltaSeconds <= 0.0f || !GetWorld())
	{
		return;
	}

	const float Time = GetWorld()->GetTimeSeconds();

	if (bDynamicWeatherRegimes)
	{
		AdvanceWindStateMachine(DeltaSeconds, Time);
	}
	else
	{
		// Deterministic gentle pulse when manually pinned via QA WIND command
		const float Noise = 0.5f + 0.5f * FMath::PerlinNoise1D(Time * GustFrequency * 1.4f);
		CurrentGustAlpha = FMath::FInterpTo(CurrentGustAlpha, Noise, DeltaSeconds, 2.2f);
	}

	// Layered low-frequency directional wander (+/- 24 deg) using Perlin noise so direction drifts naturally
	const float WanderRad = 0.36f * FMath::PerlinNoise1D(Time * 0.042f) + 0.12f * FMath::PerlinNoise1D(Time * 0.13f + 17.3f);
	const float CosW = FMath::Cos(WanderRad);
	const float SinW = FMath::Sin(WanderRad);
	const FVector2D DesiredDir(
		TargetDirection.X * CosW - TargetDirection.Y * SinW,
		TargetDirection.X * SinW + TargetDirection.Y * CosW);
	CurrentDirection = FMath::Vector2DInterpTo(CurrentDirection, DesiredDir.GetSafeNormal(), DeltaSeconds, TransitionSpeed * 0.65f).GetSafeNormal();

	// Layered low-frequency environmental variation + higher-frequency turbulence
	const float LowFreqEnv = 0.86f + 0.28f * FMath::PerlinNoise1D(Time * 0.09f + 5.1f);
	const float HighFreqTurb = 1.0f + 0.14f * FMath::PerlinNoise1D(Time * 0.65f + 31.7f);
	const float DesiredIntensity = TargetRegimeIntensity * LowFreqEnv * (1.0f + GustStrength * CurrentGustAlpha * HighFreqTurb);

	// Smooth acceleration / deceleration (slower decay during WindReduction for natural recovery)
	const float InterpRate = (DesiredIntensity < CurrentIntensity) ? (TransitionSpeed * 0.70f) : (TransitionSpeed * 1.25f);
	CurrentIntensity = FMath::FInterpTo(CurrentIntensity, DesiredIntensity, DeltaSeconds, InterpRate);
	CurrentSpeed = FMath::FInterpTo(CurrentSpeed, TargetBaseSpeed * (0.68f + 0.52f * CurrentIntensity), DeltaSeconds, InterpRate);

	// Continuous phase integration eliminates foliage phase jumps during calm/gust transitions
	AccumulatedWindTime += DeltaSeconds * (0.45f + 0.90f * CurrentIntensity);
	AccumulatedCloudOffset += CurrentDirection * (CurrentIntensity * CloudScrollSpeed * DeltaSeconds);

	PushMaterialParameters();
	SyncWindDirectionalSource();
}

void ATropicalWindController::PushMaterialParameters()
{
	if (!CachedMPCInstance.IsValid() && WindMPC && GetWorld())
	{
		CachedMPCInstance = GetWorld()->GetParameterCollectionInstance(WindMPC);
	}
	if (UMaterialParameterCollectionInstance* Inst = CachedMPCInstance.Get())
	{
		Inst->SetVectorParameterValue(TEXT("WindDirAndStrength"), FLinearColor(CurrentDirection.X, CurrentDirection.Y, CurrentIntensity, CurrentGustAlpha));
		Inst->SetVectorParameterValue(TEXT("WindCloudOffset"), FLinearColor(AccumulatedCloudOffset.X, AccumulatedCloudOffset.Y, AccumulatedWindTime, FoliageSwayQualityScale));
		Inst->SetScalarParameterValue(TEXT("WindTime"), AccumulatedWindTime);
		Inst->SetScalarParameterValue(TEXT("WindIntensity"), CurrentIntensity);
		Inst->SetScalarParameterValue(TEXT("WindGust"), CurrentGustAlpha);
		Inst->SetScalarParameterValue(TEXT("FoliageSwayScale"), FoliageSwayQualityScale);
	}
}

void ATropicalWindController::SyncWindDirectionalSource()
{
	if (AWindDirectionalSource* WindActor = CachedWindSource.Get())
	{
		const float YawDeg = FMath::RadiansToDegrees(FMath::Atan2(CurrentDirection.Y, CurrentDirection.X));
		WindActor->SetActorRotation(FRotator(0.0f, YawDeg, 0.0f));
		if (UWindDirectionalSourceComponent* Comp = WindActor->GetComponent())
		{
			Comp->SetSpeed(2.2f + 2.8f * CurrentIntensity);
			Comp->SetStrength(0.35f + 0.55f * CurrentIntensity);
		}
	}
}
