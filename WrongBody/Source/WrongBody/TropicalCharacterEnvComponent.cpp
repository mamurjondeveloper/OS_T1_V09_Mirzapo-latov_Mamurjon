#include "TropicalCharacterEnvComponent.h"
#include "TropicalEnvironmentManager.h"
#include "TropicalWindController.h"
#include "WrongBodyCharacter.h"
#include "WrongBodyGameInstance.h"
#include "WaterBodyOceanActor.h"
#include "WaterBodyComponent.h"
#include "LandscapeProxy.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "HAL/IConsoleManager.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"
#include "EngineUtils.h"

static TAutoConsoleVariable<int32> CVarDebugFootAndIK(
	TEXT("wb.DebugFootAndIK"),
	0,
	TEXT("Enable debug visualization for character foot bone scales, IK targets, traces, and capsule/bounds."),
	ECVF_Default);

UTropicalCharacterEnvComponent::UTropicalCharacterEnvComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UTropicalCharacterEnvComponent::BeginPlay()
{
	Super::BeginPlay();
	CacheWorldReferences();
	LoadFXAndAudioAssets();
}

void UTropicalCharacterEnvComponent::CacheWorldReferences()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}
	bHasOceanInWorld = false;
	for (TActorIterator<AWaterBodyOcean> It(World); It; ++It)
	{
		if (IsValid(*It) && (*It)->GetWaterBodyComponent())
		{
			CachedOceanComp = (*It)->GetWaterBodyComponent();
			bHasOceanInWorld = true;
			break;
		}
	}
}

void UTropicalCharacterEnvComponent::LoadFXAndAudioAssets()
{
	if (bAssetsLoaded || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	bAssetsLoaded = true;

	NS_SplashWalk = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/WrongBody/VFX/NS_Water_Splash_Walk.NS_Water_Splash_Walk"));
	NS_SplashRun  = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/WrongBody/VFX/NS_Water_Splash_Run.NS_Water_Splash_Run"));
	NS_SplashJump = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/WrongBody/VFX/NS_Water_Splash_Jump.NS_Water_Splash_Jump"));
	NS_Ripples    = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/WrongBody/VFX/NS_Water_Ripples.NS_Water_Ripples"));
	NS_Drip       = LoadObject<UNiagaraSystem>(nullptr, TEXT("/Game/WrongBody/VFX/NS_Water_Drip.NS_Water_Drip"));

	SFX_StepDrySand      = LoadObject<USoundBase>(nullptr, TEXT("/Game/WrongBody/Audio/SFX_Footstep_DrySand.SFX_Footstep_DrySand"));
	SFX_StepWetSand      = LoadObject<USoundBase>(nullptr, TEXT("/Game/WrongBody/Audio/SFX_Footstep_WetSand.SFX_Footstep_WetSand"));
	SFX_StepShallowWater = LoadObject<USoundBase>(nullptr, TEXT("/Game/WrongBody/Audio/SFX_Footstep_ShallowWater.SFX_Footstep_ShallowWater"));
	SFX_SplashJump       = LoadObject<USoundBase>(nullptr, TEXT("/Game/WrongBody/Audio/SFX_Water_Splash_Jump.SFX_Water_Splash_Jump"));
}

void UTropicalCharacterEnvComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (DeltaTime <= 0.0f || !GetOwner())
	{
		return;
	}

	if (!bHasOceanInWorld)
	{
		return;
	}

	SplashCooldown     = FMath::Max(0.0f, SplashCooldown - DeltaTime);
	RippleCooldown     = FMath::Max(0.0f, RippleCooldown - DeltaTime);
	DripCooldown       = FMath::Max(0.0f, DripCooldown - DeltaTime);
	IdleRippleCooldown = FMath::Max(0.0f, IdleRippleCooldown - DeltaTime);
	JumpSplashCooldown = FMath::Max(0.0f, JumpSplashCooldown - DeltaTime);
	LeftFootStepCooldown  = FMath::Max(0.0f, LeftFootStepCooldown - DeltaTime);
	RightFootStepCooldown = FMath::Max(0.0f, RightFootStepCooldown - DeltaTime);

	UpdateWaterInteraction(DeltaTime);
	UpdateWetness(DeltaTime);
	UpdateFootstepsAndDecals(DeltaTime);

	if (CVarDebugFootAndIK.GetValueOnGameThread() != 0)
	{
		if (ACharacter* Ch = Cast<ACharacter>(GetOwner()))
		{
			DrawDebugFootAndIK(Ch);
		}
	}
}

void UTropicalCharacterEnvComponent::UpdateWaterInteraction(float DeltaTime)
{
	ACharacter* Char = Cast<ACharacter>(GetOwner());
	if (!Char)
	{
		return;
	}

	const UCapsuleComponent* Cap = Char->GetCapsuleComponent();
	const float HalfHeight = Cap ? Cap->GetScaledCapsuleHalfHeight() : 96.0f;
	const FVector CharLoc = Char->GetActorLocation();
	const float FootZ = CharLoc.Z - HalfHeight;

	UWaterBodyComponent* Ocean = CachedOceanComp.Get();
	if (Ocean)
	{
		FVector SurfLoc, WaterVel;
		Ocean->GetWaterSurfaceInfoAtLocation(CharLoc, SurfLoc, CurrentWaterNormal, WaterVel, CurrentWaterDepthCm, true);
		CurrentWaterSurfaceZ = SurfLoc.Z;
	}
	else
	{
		CurrentWaterSurfaceZ = 0.0f;
		CurrentWaterNormal = FVector::UpVector;
		CurrentWaterDepthCm = FMath::Max(0.0f, -FootZ);
	}

	CurrentSubmersionCm = CurrentWaterSurfaceZ - FootZ;
	bPrevInWater = bCurrentlyInWater;
	bCurrentlyInWater = (CurrentSubmersionCm > 3.5f);

	UCharacterMovementComponent* MoveComp = Char->GetCharacterMovement();
	const bool bFallingNow = MoveComp ? MoveComp->IsFalling() : false;
	const float Speed2D = Char->GetVelocity().Size2D();
	const float VelZ = Char->GetVelocity().Z;

	// Realistic wading resistance and buoyant water lift (preserves normal walking on dry land)
	if (MoveComp)
	{
		if (CurrentSubmersionCm > 85.0f)
		{
			MoveComp->MaxWalkSpeed = 200.0f;
			const float BuoyancyDepth = FMath::Clamp(CurrentSubmersionCm - 78.0f, 0.0f, 110.0f);
			MoveComp->AddForce(FVector(0.0f, 0.0f, BuoyancyDepth * 3800.0f));
			if (MoveComp->Velocity.Z < -130.0f)
			{
				MoveComp->Velocity.Z *= 0.84f;
			}
		}
		else if (CurrentSubmersionCm > 36.0f)
		{
			MoveComp->MaxWalkSpeed = 295.0f;
		}
		else if (CurrentSubmersionCm > 5.0f)
		{
			MoveComp->MaxWalkSpeed = 395.0f;
		}
		else
		{
			MoveComp->MaxWalkSpeed = 500.0f;
		}
	}

	if (GetNetMode() == NM_DedicatedServer)
	{
		bPrevFalling = bFallingNow;
		return;
	}

	const FVector WaterSurfacePos(CharLoc.X, CharLoc.Y, CurrentWaterSurfaceZ + 1.5f);

	// 1. Jump / Fall entry into water -> heavy multi-directional splash + large expanding ripples
	const bool bJustEnteredFromAir = (!bPrevInWater && bCurrentlyInWater && (bPrevFalling || VelZ < -140.0f));
	const bool bLandedHardInWater = (bPrevFalling && !bFallingNow && bCurrentlyInWater);
	if ((bJustEnteredFromAir || bLandedHardInWater) && JumpSplashCooldown <= 0.0f)
	{
		JumpSplashCooldown = 0.35f;
		const float ImpactFactor = FMath::Clamp(FMath::Abs(VelZ) / 480.0f, 1.10f, 2.2f);
		SpawnPooledSplash(NS_SplashJump ? NS_SplashJump : NS_SplashRun, WaterSurfacePos, FRotator(90.0f, 0.0f, 0.0f), ImpactFactor * 1.25f, ImpactFactor);
		SpawnPooledSplash(NS_Ripples, WaterSurfacePos + FVector(0, 0, 2.5f), FRotator::ZeroRotator, 1.55f * ImpactFactor, 1.0f);
		if (ATropicalEnvironmentManager* EnvMgr = ATropicalEnvironmentManager::Get(this))
		{
			EnvMgr->SpawnRippleRing(WaterSurfacePos + FVector(0, 0, 3.0f), 2.9f * FMath::Clamp(ImpactFactor, 0.9f, 1.5f), 1.35f);
		}

		if (SFX_SplashJump)
		{
			UGameplayStatics::PlaySoundAtLocation(this, SFX_SplashJump, WaterSurfacePos, FMath::Clamp(0.48f * ImpactFactor, 0.3f, 1.0f), FMath::RandRange(0.92f, 1.08f));
		}
	}
	// 2. Active locomotion in water (Walk vs Run scaled splashes & ripples)
	else if (bCurrentlyInWater && Speed2D > 35.0f && CurrentSubmersionCm < 165.0f)
	{
		const bool bIsRunning = (Speed2D > 270.0f);
		const float MinInterval = bIsRunning ? 0.13f : 0.25f;
		const float DepthFactor = FMath::Clamp(CurrentSubmersionCm / 55.0f, 0.45f, 1.35f);
		const float SpeedNorm = FMath::Clamp(Speed2D / 420.0f, 0.35f, 1.4f);

		if (SplashCooldown <= 0.0f)
		{
			SplashCooldown = MinInterval;
			const FVector SideOffset = Char->GetActorRightVector() * (bLeftFootNext ? -12.0f : 12.0f) + Char->GetActorForwardVector() * 10.0f;
			bLeftFootNext = !bLeftFootNext;
			const FVector SplashLoc = WaterSurfacePos + SideOffset;

			UNiagaraSystem* Sys = (bIsRunning && NS_SplashRun) ? NS_SplashRun : NS_SplashWalk;
			if (!Sys)
			{
				Sys = NS_SplashRun ? NS_SplashRun : NS_SplashJump;
			}
			const FRotator SplashRot(72.0f, Char->GetActorRotation().Yaw, 0.0f);
			SpawnPooledSplash(Sys, SplashLoc, SplashRot, (0.75f + 0.60f * SpeedNorm) * DepthFactor, SpeedNorm);
		}

		if (RippleCooldown <= 0.0f)
		{
			RippleCooldown = bIsRunning ? 0.20f : 0.36f;
			SpawnPooledSplash(NS_Ripples, WaterSurfacePos + FVector(0, 0, 2.0f), FRotator::ZeroRotator, 0.85f + 0.65f * SpeedNorm, SpeedNorm);
			if (ATropicalEnvironmentManager* EnvMgr = ATropicalEnvironmentManager::Get(this))
			{
				EnvMgr->SpawnRippleRing(WaterSurfacePos + FVector(0, 0, 3.0f), bIsRunning ? 2.4f : 1.75f, 1.05f);
			}
		}
	}
	// 3. Standing still in waves -> periodic gentle surface ring disturbance
	else if (bCurrentlyInWater && CurrentSubmersionCm > 8.0f && IdleRippleCooldown <= 0.0f)
	{
		IdleRippleCooldown = 0.85f;
		SpawnPooledSplash(NS_Ripples, WaterSurfacePos + FVector(0, 0, 2.0f), FRotator::ZeroRotator, 0.72f, 0.55f);
		if (ATropicalEnvironmentManager* EnvMgr = ATropicalEnvironmentManager::Get(this))
		{
			EnvMgr->SpawnRippleRing(WaterSurfacePos + FVector(0, 0, 3.0f), 1.45f, 0.95f);
		}
	}
	// 4. Exited water while still wet -> subtle downward water dripping droplets around legs
	else if (!bCurrentlyInWater && OverallWetness > 0.30f && DripCooldown <= 0.0f)
	{
		DripCooldown = FMath::Lerp(0.95f, 0.55f, OverallWetness);
		const FVector DripOrigin = FVector(CharLoc.X, CharLoc.Y, FootZ + FMath::RandRange(10.0f, 28.0f))
			+ FVector(FMath::RandRange(-8.0f, 8.0f), FMath::RandRange(-8.0f, 8.0f), 0.0f);
		SpawnPooledSplash(NS_Drip, DripOrigin, FRotator(-90.0f, 0.0f, 0.0f), 0.045f, OverallWetness);
	}

	bPrevFalling = bFallingNow;
}

void UTropicalCharacterEnvComponent::SpawnPooledSplash(UNiagaraSystem* SystemAsset, const FVector& Location, const FRotator& Rotation, float Scale, float IntensityScale)
{
	if (!SystemAsset || !GetWorld())
	{
		return;
	}

	int32 Quality = 2;
	if (const UWrongBodyGameInstance* GI = GetWorld()->GetGameInstance<UWrongBodyGameInstance>())
	{
		Quality = FMath::Clamp(GI->GraphicsQualityLevel, 0, 3);
	}
	// Lightly throttle secondary Niagara spawns at Low preset for stable performance
	if (Quality == 0 && FMath::FRand() > 0.55f)
	{
		return;
	}

	FVector WindVel = FVector::ZeroVector;
	if (const ATropicalWindController* WindCtrl = ATropicalWindController::Get(this))
	{
		WindVel = WindCtrl->GetCurrentWindVelocity() * 0.25f;
	}

	UNiagaraComponent* Comp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(),
		SystemAsset,
		Location,
		Rotation,
		FVector(FMath::Clamp(Scale, 0.35f, 2.5f)),
		true,
		true,
		ENCPoolMethod::AutoRelease,
		true);

	if (Comp)
	{
		Comp->SetVariableFloat(TEXT("SplashIntensity"), FMath::Clamp(IntensityScale, 0.2f, 2.5f));
		Comp->SetVariableFloat(TEXT("User.SplashIntensity"), FMath::Clamp(IntensityScale, 0.2f, 2.5f));
		Comp->SetVariableVec3(TEXT("WindVelocity"), WindVel);
	}
}

void UTropicalCharacterEnvComponent::UpdateWetness(float DeltaTime)
{
	ACharacter* Char = Cast<ACharacter>(GetOwner());
	if (!Char)
	{
		return;
	}

	const UCapsuleComponent* Cap = Char->GetCapsuleComponent();
	const float HalfHeight = Cap ? Cap->GetScaledCapsuleHalfHeight() : 96.0f;
	const float FootZ = Char->GetActorLocation().Z - HalfHeight;

	if (bCurrentlyInWater)
	{
		// Depth-driven targets: shoes wet immediately, lower pants above 14cm, upper body above 78cm
		const float TargetShoes = FMath::Clamp(CurrentSubmersionCm / 12.0f, 0.0f, 1.0f);
		const float TargetLower = FMath::Clamp((CurrentSubmersionCm - 12.0f) / 48.0f, 0.0f, 1.0f);
		const float TargetUpper = FMath::Clamp((CurrentSubmersionCm - 76.0f) / 45.0f, 0.0f, 1.0f);

		ShoesWetness         = FMath::FInterpTo(ShoesWetness, FMath::Max(ShoesWetness, TargetShoes), DeltaTime, 6.5f);
		LowerClothingWetness = FMath::FInterpTo(LowerClothingWetness, FMath::Max(LowerClothingWetness, TargetLower), DeltaTime, 4.5f);
		UpperClothingWetness = FMath::FInterpTo(UpperClothingWetness, FMath::Max(UpperClothingWetness, TargetUpper), DeltaTime, 3.2f);
		WetLineWorldZ        = FMath::Max(WetLineWorldZ, FootZ + CurrentSubmersionCm + 6.0f);
	}
	else
	{
		// Gradual realistic drying out of water
		ShoesWetness         = FMath::FInterpTo(ShoesWetness, 0.0f, DeltaTime, 0.11f);
		LowerClothingWetness = FMath::FInterpTo(LowerClothingWetness, 0.0f, DeltaTime, 0.09f);
		UpperClothingWetness = FMath::FInterpTo(UpperClothingWetness, 0.0f, DeltaTime, 0.13f);
		WetLineWorldZ        = FMath::FInterpTo(WetLineWorldZ, FootZ - 30.0f, DeltaTime, 7.5f);
	}

	OverallWetness = FMath::Max3(ShoesWetness, LowerClothingWetness, UpperClothingWetness);
	SyncMaterialWetnessNow();
}

void UTropicalCharacterEnvComponent::SyncMaterialWetnessNow()
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	ACharacter* Char = Cast<ACharacter>(GetOwner());
	if (!Char)
	{
		return;
	}

	TArray<USkeletalMeshComponent*> SkelComps;
	Char->GetComponents<USkeletalMeshComponent>(SkelComps);
	for (USkeletalMeshComponent* Comp : SkelComps)
	{
		if (!Comp || !Comp->IsVisible())
		{
			continue;
		}
		const int32 NumMats = Comp->GetNumMaterials();
		const TArray<FName> SlotNames = Comp->GetMaterialSlotNames();
		for (int32 i = 0; i < NumMats; ++i)
		{
			const FString SlotStr = SlotNames.IsValidIndex(i) ? SlotNames[i].ToString() : FString();
			// Skip face/eyes/mouth/emissives that should stay crisp (world-Z still shields head during wading)
			if (SlotStr.Contains(TEXT("Face")) || SlotStr.Contains(TEXT("Eye")) || SlotStr.Contains(TEXT("Brow")) ||
				SlotStr.Contains(TEXT("Lash")) || SlotStr.Contains(TEXT("Line")) || SlotStr.Contains(TEXT("Mouth")) ||
				SlotStr.Contains(TEXT("Cyan")) || SlotStr.Contains(TEXT("Magenta")))
			{
				continue;
			}

			float SlotWet = LowerClothingWetness;
			float DryRough = 0.70f;
			float DrySpec = 0.14f;
			float MinWetRough = 0.14f;

			if (SlotStr.Contains(TEXT("Shoe")))
			{
				SlotWet = ShoesWetness;
				DryRough = 0.44f;
				DrySpec = 0.35f;
				MinWetRough = 0.11f;
			}
			else if (SlotStr.Contains(TEXT("Pants")))
			{
				SlotWet = LowerClothingWetness;
				DryRough = 0.72f;
				DrySpec = 0.10f;
				MinWetRough = 0.14f;
			}
			else if (SlotStr.Contains(TEXT("Outfit")) || SlotStr.Contains(TEXT("Tee")) || SlotStr.Contains(TEXT("Top")) || SlotStr.Contains(TEXT("Cape")) || SlotStr.Contains(TEXT("Crimson")))
			{
				SlotWet = UpperClothingWetness;
				DryRough = 0.66f;
				DrySpec = 0.14f;
				MinWetRough = 0.15f;
			}
			else if (SlotStr.Contains(TEXT("DarkAcc")))
			{
				SlotWet = FMath::Max(ShoesWetness * 0.85f, LowerClothingWetness);
				DryRough = 0.38f;
				DrySpec = 0.42f;
				MinWetRough = 0.12f;
			}
			else if (SlotStr.Contains(TEXT("Hair")))
			{
				SlotWet = UpperClothingWetness * 0.55f;
				DryRough = 0.48f;
				DrySpec = 0.40f;
				MinWetRough = 0.22f;
			}
			else if (SlotStr.Contains(TEXT("Skin")))
			{
				SlotWet = FMath::Max(ShoesWetness * 0.75f, UpperClothingWetness);
				DryRough = 0.64f;
				DrySpec = 0.24f;
				MinWetRough = 0.14f;
			}

			UMaterialInterface* Mat = Comp->GetMaterial(i);
			if (!Mat) continue;
			UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mat);
			if (!MID)
			{
				MID = UMaterialInstanceDynamic::Create(Mat, Char);
				if (MID)
				{
					Comp->SetMaterial(i, MID);
				}
			}
			if (MID)
			{
				const float W = FMath::Clamp(SlotWet, 0.0f, 1.0f);
				MID->SetScalarParameterValue(TEXT("Wetness"), W);
				MID->SetScalarParameterValue(TEXT("WetLineZ"), WetLineWorldZ);
				MID->SetScalarParameterValue(TEXT("Roughness"), FMath::Lerp(DryRough, MinWetRough, W));
				MID->SetScalarParameterValue(TEXT("Specular"), FMath::Lerp(DrySpec, 0.72f, W));
			}
		}
	}
}

void UTropicalCharacterEnvComponent::ApplySlotWetness(int32 SlotIndex, float SlotWet, float WetLineZ, float DryRough, float DrySpec, float MinWetRough)
{
	ACharacter* Char = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* MeshComp = Char ? Char->GetMesh() : nullptr;
	if (!MeshComp)
	{
		return;
	}

	UMaterialInterface* Mat = MeshComp->GetMaterial(SlotIndex);
	if (!Mat)
	{
		return;
	}
	UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mat);
	if (!MID)
	{
		MID = UMaterialInstanceDynamic::Create(Mat, Char);
		if (MID)
		{
			MeshComp->SetMaterial(SlotIndex, MID);
		}
	}
	if (MID)
	{
		const float W = FMath::Clamp(SlotWet, 0.0f, 1.0f);
		MID->SetScalarParameterValue(TEXT("Wetness"), W);
		MID->SetScalarParameterValue(TEXT("WetLineZ"), WetLineZ);
		MID->SetScalarParameterValue(TEXT("Roughness"), FMath::Lerp(DryRough, MinWetRough, W));
		MID->SetScalarParameterValue(TEXT("Specular"), FMath::Lerp(DrySpec, 0.65f, W));
	}
}

void UTropicalCharacterEnvComponent::UpdateFootstepsAndDecals(float DeltaTime)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	ACharacter* Char = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* MoveComp = Char ? Char->GetCharacterMovement() : nullptr;
	if (!Char || !MoveComp)
	{
		return;
	}

	const bool bOnGroundNow = MoveComp->IsMovingOnGround();
	const bool bJustLanded = (!bWasOnGroundPrev && bOnGroundNow);
	bWasOnGroundPrev = bOnGroundNow;

	// Never generate ground footprints while airborne
	if (!bOnGroundNow)
	{
		bLeftFootLifted = true;
		bRightFootLifted = true;
		return;
	}

	const float Speed2D = Char->GetVelocity().Size2D();
	// Stationary character does not generate footprints (unless landing contact just occurred)
	if (Speed2D < 32.0f && !bJustLanded)
	{
		StrideDistanceAccum = 0.0f;
		return;
	}

	const USkeletalMeshComponent* MeshComp = Char->GetMesh();
	if (MeshComp && MeshComp->DoesSocketExist(TEXT("foot_l")) && MeshComp->DoesSocketExist(TEXT("foot_r")))
	{
		// Track real left & right foot bone ground contact independently
		TrySpawnFootstepForSide(true,  Char, Speed2D, bJustLanded);
		TrySpawnFootstepForSide(false, Char, Speed2D, bJustLanded);
		return;
	}

	// Fallback if skeleton lacks foot sockets
	StrideDistanceAccum += Speed2D * DeltaTime;
	const float StepThreshold = (Speed2D > 300.0f) ? 62.0f : 52.0f;
	if (bJustLanded || StrideDistanceAccum >= StepThreshold)
	{
		StrideDistanceAccum = 0.0f;
		const bool bIsLeft = bLeftFootNext;
		bLeftFootNext = !bLeftFootNext;
		TrySpawnFootstepForSide(bIsLeft, Char, Speed2D, true);
	}
}

void UTropicalCharacterEnvComponent::TrySpawnFootstepForSide(bool bIsLeft, ACharacter* Char, float Speed2D, bool bForceLandingContact)
{
	const USkeletalMeshComponent* MeshComp = Char->GetMesh();
	const FName FootName = bIsLeft ? TEXT("foot_l") : TEXT("foot_r");
	const FName BallName = bIsLeft ? TEXT("ball_l") : TEXT("ball_r");

	FVector FootLoc = Char->GetActorLocation() + Char->GetActorRightVector() * (bIsLeft ? -11.5f : 11.5f);
	FVector BallLoc = FootLoc + Char->GetActorForwardVector() * 14.0f;
	bool bHasFootBones = false;
	if (MeshComp && MeshComp->DoesSocketExist(FootName))
	{
		FootLoc = MeshComp->GetSocketLocation(FootName);
		BallLoc = MeshComp->DoesSocketExist(BallName) ? MeshComp->GetSocketLocation(BallName) : (FootLoc + Char->GetActorForwardVector() * 13.0f);
		bHasFootBones = true;
	}

	// Center of shoe sole (between heel/ankle and ball of foot)
	const FVector SoleCenter = bHasFootBones ? FMath::Lerp(FootLoc, BallLoc, 0.45f) : FootLoc;
	const UCapsuleComponent* Cap = Char->GetCapsuleComponent();
	const float HalfHeight = Cap ? Cap->GetScaledCapsuleHalfHeight() : 96.0f;

	const FVector TraceStart(SoleCenter.X, SoleCenter.Y, bHasFootBones ? (SoleCenter.Z + 28.0f) : Char->GetActorLocation().Z);
	const FVector TraceEnd(SoleCenter.X, SoleCenter.Y, bHasFootBones ? (SoleCenter.Z - 42.0f) : (Char->GetActorLocation().Z - HalfHeight - 45.0f));

	FHitResult Hit;
	FCollisionQueryParams QParams(SCENE_QUERY_STAT(TropicalFootstep), false, Char);
	if (!GetWorld()->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_Visibility, QParams))
	{
		return;
	}

	bool& bLifted = bIsLeft ? bLeftFootLifted : bRightFootLifted;
	float& Cooldown = bIsLeft ? LeftFootStepCooldown : RightFootStepCooldown;
	FVector& LastPrintPos = bIsLeft ? LastLeftFootPrintPos : LastRightFootPrintPos;

	if (bHasFootBones && !bForceLandingContact)
	{
		// With MeshRelZ = -CapHalfHeight, SoleCenter rests ~4.5-6.0cm above ground at stance and lifts > 9.5cm during swing
		const float GroundClearance = SoleCenter.Z - Hit.ImpactPoint.Z;
		const float LiftThreshold = (Speed2D > 300.0f) ? 10.5f : 8.5f;
		const float PlantThreshold = (Speed2D > 300.0f) ? 8.8f : 7.0f;

		if (GroundClearance > LiftThreshold)
		{
			bLifted = true;
			return;
		}
		if (!bLifted || GroundClearance > PlantThreshold || Cooldown > 0.0f)
		{
			return;
		}
		// Prevent duplicate decal if same foot hasn't moved at least 24cm since its previous step
		if (FVector::DistSquared2D(Hit.ImpactPoint, LastPrintPos) < (24.0f * 24.0f))
		{
			return;
		}
	}
	else if (!bForceLandingContact && Cooldown > 0.0f)
	{
		return;
	}

	bLifted = false;
	Cooldown = (Speed2D > 300.0f) ? 0.14f : 0.19f;
	LastPrintPos = Hit.ImpactPoint;

	const float HitElevAboveWater = Hit.ImpactPoint.Z - CurrentWaterSurfaceZ;
	const bool bInShallowWater = (CurrentSubmersionCm > 3.5f) || (HitElevAboveWater <= 1.5f);

	// 1. Shallow water -> spawn splash/ripples & water SFX only; NO permanent sand decal underwater
	if (bInShallowWater)
	{
		if (SFX_StepShallowWater)
		{
			UGameplayStatics::PlaySoundAtLocation(this, SFX_StepShallowWater, Hit.ImpactPoint, 0.36f, FMath::RandRange(0.90f, 1.12f));
		}
		if (ATropicalEnvironmentManager* EnvMgr = ATropicalEnvironmentManager::Get(this))
		{
			EnvMgr->SpawnRippleRing(FVector(Hit.ImpactPoint.X, Hit.ImpactPoint.Y, CurrentWaterSurfaceZ + 1.5f), 1.85f, 1.0f);
		}
		return;
	}

	// 2. Only spawn footprints on sandy beach Landscape terrain (not wooden docks, rocks, or steep cliffs)
	const bool bIsLandscapeSand = Hit.GetActor() && Hit.GetActor()->IsA(ALandscapeProxy::StaticClass());
	if (bIsLandscapeSand && Hit.ImpactPoint.Z < 328.0f && Hit.ImpactNormal.Z > 0.72f)
	{
		// Near shoreline OR exiting water with wet shoes -> darker compressed wet footprints
		const bool bWetFootprint = (HitElevAboveWater < 92.0f) || (ShoesWetness > 0.22f);

		// Compute movement direction projected onto the ground plane
		const FVector HorizVel(Char->GetVelocity().X, Char->GetVelocity().Y, 0.0f);
		const FVector RawMoveDir = (HorizVel.SizeSquared() > 100.0f) ? HorizVel.GetSafeNormal() : Char->GetActorForwardVector();
		FVector ProjectedMoveDir = FVector::VectorPlaneProject(RawMoveDir, Hit.ImpactNormal).GetSafeNormal();
		if (ProjectedMoveDir.IsNearlyZero())
		{
			ProjectedMoveDir = Char->GetActorForwardVector();
		}

		// Optionally factor subtle foot bone heading (ball - heel) clamped within +/- 18 deg of ProjectedMoveDir
		if (bHasFootBones)
		{
			const FVector FootFwd = FVector::VectorPlaneProject(BallLoc - FootLoc, Hit.ImpactNormal).GetSafeNormal();
			if (!FootFwd.IsNearlyZero())
			{
				const float CosAngle = FVector::DotProduct(ProjectedMoveDir, FootFwd);
				if (CosAngle > 0.951f) // within ~18 deg
				{
					ProjectedMoveDir = (ProjectedMoveDir * 0.65f + FootFwd * 0.35f).GetSafeNormal();
				}
			}
		}

		if (ATropicalEnvironmentManager* EnvMgr = ATropicalEnvironmentManager::Get(this))
		{
			EnvMgr->SpawnFootprintDecal(Hit.ImpactPoint, Hit.ImpactNormal, ProjectedMoveDir.Rotation().Yaw, bIsLeft, bWetFootprint);
		}

		USoundBase* StepSound = bWetFootprint ? SFX_StepWetSand : SFX_StepDrySand;
		if (StepSound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, StepSound, Hit.ImpactPoint, bWetFootprint ? 0.34f : 0.28f, FMath::RandRange(0.92f, 1.09f));
		}
	}
}

void UTropicalCharacterEnvComponent::DrawDebugFootAndIK(ACharacter* Char)
{
#if ENABLE_DRAW_DEBUG
	UWorld* World = GetWorld();
	if (!World || !Char) return;

	if (const UCapsuleComponent* Cap = Char->GetCapsuleComponent())
	{
		DrawDebugCapsule(World, Cap->GetComponentLocation(), Cap->GetScaledCapsuleHalfHeight(), Cap->GetScaledCapsuleRadius(), Cap->GetComponentQuat(), FColor::Cyan, false, -1.0f, 0, 1.5f);
	}

	const USkeletalMeshComponent* MeshComp = Char->GetMesh();
	if (!MeshComp) return;

	DrawDebugBox(World, MeshComp->Bounds.Origin, MeshComp->Bounds.BoxExtent, FColor::Yellow, false, -1.0f, 0, 1.2f);
	if (const AWrongBodyCharacter* WB = Cast<AWrongBodyCharacter>(Char))
	{
		if (const USkeletalMeshComponent* Shoes = WB->GetShoesMesh())
		{
			DrawDebugBox(World, Shoes->Bounds.Origin, Shoes->Bounds.BoxExtent, FColor::Orange, false, -1.0f, 0, 1.4f);
		}
	}

	auto DrawBoneAndTrace = [World, MeshComp, Char](FName BoneName, FName IKName, FColor BoneColor, FColor IKColor)
	{
		if (MeshComp->DoesSocketExist(BoneName))
		{
			const FTransform T = MeshComp->GetSocketTransform(BoneName, RTS_World);
			const FVector S = MeshComp->GetSocketTransform(BoneName, RTS_Component).GetScale3D();
			DrawDebugSphere(World, T.GetLocation(), 4.5f, 10, BoneColor, false, -1.0f, 0, 1.5f);
			FHitResult Hit;
			FCollisionQueryParams QP(SCENE_QUERY_STAT(DebugFootTrace), false, Char);
			const FVector Start = T.GetLocation() + FVector(0, 0, 20.0f);
			const FVector End = T.GetLocation() - FVector(0, 0, 45.0f);
			if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QP))
			{
				DrawDebugLine(World, T.GetLocation(), Hit.ImpactPoint, FColor::Green, false, -1.0f, 0, 1.5f);
				DrawDebugPoint(World, Hit.ImpactPoint, 8.0f, FColor::Green, false, -1.0f);
			}
			DrawDebugString(World, T.GetLocation() + FVector(0, 0, 12.0f),
				FString::Printf(TEXT("%s scale=(%.2f,%.2f,%.2f)"), *BoneName.ToString(), S.X, S.Y, S.Z),
				nullptr, BoneColor, 0.0f, true, 1.0f);
		}
		if (MeshComp->DoesSocketExist(IKName))
		{
			const FVector IKPos = MeshComp->GetSocketLocation(IKName);
			DrawDebugBox(World, IKPos, FVector(4.0f), IKColor, false, -1.0f, 0, 1.8f);
			DrawDebugString(World, IKPos + FVector(0, 0, -10.0f), IKName.ToString(), nullptr, IKColor, 0.0f, true, 0.95f);
		}
	};

	DrawBoneAndTrace(TEXT("foot_l"), TEXT("ik_foot_l"), FColor::Magenta, FColor::Blue);
	DrawBoneAndTrace(TEXT("foot_r"), TEXT("ik_foot_r"), FColor::Red, FColor::Emerald);

	const FVector RootS = MeshComp->GetSocketTransform(TEXT("root"), RTS_Component).GetScale3D();
	const FVector FootLS = MeshComp->GetSocketTransform(TEXT("foot_l"), RTS_Component).GetScale3D();
	const FVector FootRS = MeshComp->GetSocketTransform(TEXT("foot_r"), RTS_Component).GetScale3D();
	const FVector BallLS = MeshComp->GetSocketTransform(TEXT("ball_l"), RTS_Component).GetScale3D();
	const FVector BallRS = MeshComp->GetSocketTransform(TEXT("ball_r"), RTS_Component).GetScale3D();
	const FVector CompS = MeshComp->GetComponentScale();
	DrawDebugString(World, Char->GetActorLocation() + FVector(0, 0, 32.0f),
		FString::Printf(TEXT("CompScale=(%.2f,%.2f,%.2f) Root=(%.2f)\nFootL=(%.2f) FootR=(%.2f) BallL=(%.2f) BallR=(%.2f)"),
			CompS.X, CompS.Y, CompS.Z, RootS.X, FootLS.X, FootRS.X, BallLS.X, BallRS.X),
		nullptr, FColor::White, 0.0f, true, 1.15f);
#endif
}
