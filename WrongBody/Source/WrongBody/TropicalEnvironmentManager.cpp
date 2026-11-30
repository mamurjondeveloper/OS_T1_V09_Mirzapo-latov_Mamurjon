#include "TropicalEnvironmentManager.h"
#include "WrongBodyCharacter.h"
#include "WrongBodyCarryItem.h"
#include "TropicalWindController.h"
#include "TropicalCharacterEnvComponent.h"
#include "WrongBodyGameInstance.h"
#include "WrongBodyGameState.h"
#include "Components/DecalComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"
#include "WaterBodyOceanActor.h"
#include "WaterBodyComponent.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"
#include "Engine/GameViewportClient.h"
#include "RenderTimer.h"
#include "RHIStats.h"
#include "DynamicRHI.h"
#include "ProfilingDebugging/CsvProfiler.h"
#include "Engine/World.h"
#include "EngineUtils.h"

ATropicalEnvironmentManager::ATropicalEnvironmentManager()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = false;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
}

ATropicalEnvironmentManager* ATropicalEnvironmentManager::Get(const UObject* WorldContextObject)
{
	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	if (!World)
	{
		return nullptr;
	}
	for (TActorIterator<ATropicalEnvironmentManager> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			return *It;
		}
	}
	return nullptr;
}

void ATropicalEnvironmentManager::BeginPlay()
{
	Super::BeginPlay();

	if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		SetEnvironmentScalability(GI->GraphicsQualityLevel);
	}

	if (GetWorld())
	{
		for (TActorIterator<AWaterBodyOcean> It(GetWorld()); It; ++It)
		{
			if (IsValid(*It) && (*It)->GetWaterBodyComponent())
			{
				CachedOceanComp = (*It)->GetWaterBodyComponent();
				break;
			}
		}
	}

	FootprintMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/WrongBody/Materials/Island/M_Sand_Footprint_Decal.M_Sand_Footprint_Decal"));
	RippleMaterial = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/WrongBody/VFX/Mats/M_WaterRipple_Ring.M_WaterRipple_Ring"));
	InitFootprintPool();
	InitRipplePool();
	if (GetNetMode() != NM_DedicatedServer)
	{
		InitEnvironmentalAudio();
	}

#if !UE_BUILD_SHIPPING
	static FAutoConsoleCommand CmdSetQuality(
		TEXT("wb.Quality"),
		TEXT("Set graphics scalability level 0=Low,1=Medium,2=High,3=Ultra"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			if (Args.Num() > 0 && GEngine)
			{
				const int32 Lvl = FCString::Atoi(*Args[0]);
				for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
				{
					if (UWorld* W = Ctx.World())
					{
						if (UWrongBodyGameInstance* GI = W->GetGameInstance<UWrongBodyGameInstance>())
						{
							GI->ApplyGraphicsQuality(Lvl);
						}
					}
				}
			}
		}));

	static FAutoConsoleCommand CmdTestDrive(
		TEXT("wb.TestDrive"),
		TEXT("Drive player character for QA: wb.TestDrive <Fwd> <Right> <Jump(0/1)> <Duration>"),
		FConsoleCommandWithArgsDelegate::CreateLambda([](const TArray<FString>& Args)
		{
			if (Args.Num() < 4 || !GEngine)
			{
				return;
			}
			const float Fwd = FCString::Atof(*Args[0]);
			const float Rgt = FCString::Atof(*Args[1]);
			const int32 bJmp = FCString::Atoi(*Args[2]);
			const float Dur = FCString::Atof(*Args[3]);
			for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
			{
				if (UWorld* W = Ctx.World(); W && W->IsGameWorld())
				{
					if (ATropicalEnvironmentManager* Mgr = ATropicalEnvironmentManager::Get(W))
					{
						Mgr->AutoDriveFwd = Fwd;
						Mgr->AutoDriveRight = Rgt;
						Mgr->AutoDriveRemaining = Dur;
					}
					if (bJmp != 0)
					{
						if (ACharacter* Ch = UGameplayStatics::GetPlayerCharacter(W, 0))
						{
							Ch->Jump();
						}
					}
				}
			}
		}));
#endif
}

void ATropicalEnvironmentManager::SetEnvironmentScalability(int32 QualityLevel)
{
	const int32 Q = FMath::Clamp(QualityLevel, 0, 3);
	bDecalsEnabledForQuality = (Q >= 1);
	if (!bDecalsEnabledForQuality)
	{
		for (FPooledFootprintSlot& Slot : FootprintPool)
		{
			if (Slot.Decal)
			{
				Slot.Decal->SetVisibility(false);
			}
			Slot.bActive = false;
		}
	}
}

void ATropicalEnvironmentManager::InitFootprintPool()
{
	FootprintPool.Reserve(FootprintPoolSize);
	for (int32 i = 0; i < FootprintPoolSize; ++i)
	{
		FPooledFootprintSlot Slot;
		UDecalComponent* Decal = NewObject<UDecalComponent>(this);
		if (Decal)
		{
			Decal->SetupAttachment(RootComponent);
			// X=projection depth (12cm), Y=half-width (12.5cm -> 25cm box -> ~10.3cm sole width), Z=half-length (15.5cm -> ~24.8cm sole length)
			Decal->DecalSize = FVector(12.0f, 12.5f, 15.5f);
			Decal->SetVisibility(false);
			Decal->SetFadeScreenSize(0.0005f);
			Decal->SortOrder = 2;
			if (FootprintMaterial)
			{
				Slot.MID = UMaterialInstanceDynamic::Create(FootprintMaterial, this);
				Decal->SetDecalMaterial(Slot.MID);
			}
			Decal->RegisterComponent();
			Slot.Decal = Decal;
		}
		FootprintPool.Add(Slot);
	}
}

void ATropicalEnvironmentManager::SpawnFootprintDecal(const FVector& WorldPos, const FVector& SurfaceNormal, float ForwardYawDeg, bool bLeftFoot, bool bIsWet)
{
	if (!bDecalsEnabledForQuality || FootprintPool.Num() == 0 || !GetWorld())
	{
		return;
	}

	FPooledFootprintSlot& Slot = FootprintPool[NextFootprintIndex];
	NextFootprintIndex = (NextFootprintIndex + 1) % FootprintPool.Num();

	if (!Slot.Decal)
	{
		return;
	}

	// Decal projection axis in UE points along local +X -> rotate so local +X points INTO the ground (-SurfaceNormal)
	// and local +Z (DecalSize.Z = 19cm foot length) aligns with the ground-projected movement direction.
	const FVector GroundDir = (-SurfaceNormal).GetSafeNormal();
	const FVector RawFwd = FRotator(0.0f, ForwardYawDeg, 0.0f).Vector();
	FVector ProjectedFwd = FVector::VectorPlaneProject(RawFwd, SurfaceNormal).GetSafeNormal();
	if (ProjectedFwd.IsNearlyZero())
	{
		ProjectedFwd = FVector::VectorPlaneProject(FVector::ForwardVector, SurfaceNormal).GetSafeNormal();
	}
	const FRotator ProjRot = FRotationMatrix::MakeFromXZ(GroundDir, ProjectedFwd).Rotator();

	Slot.Decal->SetWorldLocationAndRotation(WorldPos + SurfaceNormal * 2.0f, ProjRot);
	Slot.Decal->SetRelativeScale3D(FVector(1.0f, bLeftFoot ? 1.0f : -1.0f, 1.0f));
	Slot.Decal->SetVisibility(true);
	Slot.SpawnTime = GetWorld()->GetTimeSeconds();
	Slot.Lifetime = bIsWet ? 18.0f : 12.0f;
	Slot.bActive = true;

	if (Slot.MID)
	{
		Slot.MID->SetScalarParameterValue(TEXT("FadeAlpha"), 1.0f);
		Slot.MID->SetScalarParameterValue(TEXT("IsWet"), bIsWet ? 1.0f : 0.0f);
	}
}

void ATropicalEnvironmentManager::UpdateFootprints(float CurrentTime)
{
	for (FPooledFootprintSlot& Slot : FootprintPool)
	{
		if (!Slot.bActive || !Slot.Decal)
		{
			continue;
		}
		const float Age = CurrentTime - Slot.SpawnTime;
		if (Age >= Slot.Lifetime)
		{
			Slot.bActive = false;
			Slot.Decal->SetVisibility(false);
		}
		else if (Slot.MID)
		{
			const float Remaining = 1.0f - FMath::Clamp(Age / Slot.Lifetime, 0.0f, 1.0f);
			// Stay crisp initially then smoothly fade out
			const float Fade = FMath::SmoothStep(0.0f, 0.45f, Remaining);
			Slot.MID->SetScalarParameterValue(TEXT("FadeAlpha"), Fade);
		}
	}
}

void ATropicalEnvironmentManager::InitRipplePool()
{
	UStaticMesh* PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (!PlaneMesh || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	RipplePool.Reserve(RipplePoolSize);
	for (int32 i = 0; i < RipplePoolSize; ++i)
	{
		FPooledRippleSlot Slot;
		UStaticMeshComponent* MeshComp = NewObject<UStaticMeshComponent>(this);
		if (MeshComp)
		{
			MeshComp->SetupAttachment(RootComponent);
			MeshComp->SetStaticMesh(PlaneMesh);
			MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			MeshComp->SetCastShadow(false);
			MeshComp->SetVisibility(false);
			if (RippleMaterial)
			{
				Slot.MID = UMaterialInstanceDynamic::Create(RippleMaterial, this);
				MeshComp->SetMaterial(0, Slot.MID);
			}
			MeshComp->RegisterComponent();
			Slot.Mesh = MeshComp;
		}
		RipplePool.Add(Slot);
	}
}

void ATropicalEnvironmentManager::SpawnRippleRing(const FVector& WorldPos, float MaxScale, float Duration)
{
	if (RipplePool.Num() == 0 || !GetWorld())
	{
		return;
	}
	FPooledRippleSlot& Slot = RipplePool[NextRippleIndex];
	NextRippleIndex = (NextRippleIndex + 1) % RipplePool.Num();
	if (!Slot.Mesh)
	{
		return;
	}
	Slot.Mesh->SetWorldLocationAndRotation(WorldPos, FRotator::ZeroRotator);
	Slot.Mesh->SetWorldScale3D(FVector(0.55f, 0.55f, 1.0f));
	Slot.Mesh->SetVisibility(true);
	Slot.SpawnTime = GetWorld()->GetTimeSeconds();
	Slot.Duration = FMath::Max(0.4f, Duration);
	Slot.MaxScale = FMath::Clamp(MaxScale, 0.8f, 4.5f);
	Slot.bActive = true;
	if (Slot.MID)
	{
		Slot.MID->SetScalarParameterValue(TEXT("RingAlpha"), 0.92f);
	}
}

void ATropicalEnvironmentManager::UpdateRipples(float CurrentTime)
{
	for (FPooledRippleSlot& Slot : RipplePool)
	{
		if (!Slot.bActive || !Slot.Mesh)
		{
			continue;
		}
		const float Age = CurrentTime - Slot.SpawnTime;
		if (Age >= Slot.Duration)
		{
			Slot.bActive = false;
			Slot.Mesh->SetVisibility(false);
		}
		else
		{
			const float T = FMath::Clamp(Age / Slot.Duration, 0.0f, 1.0f);
			const float Ease = 1.0f - FMath::Pow(1.0f - T, 2.0f);
			const float Sc = FMath::Lerp(0.55f, Slot.MaxScale, Ease);
			Slot.Mesh->SetWorldScale3D(FVector(Sc, Sc, 1.0f));
			if (Slot.MID)
			{
				const float Alpha = (1.0f - T) * 0.92f;
				Slot.MID->SetScalarParameterValue(TEXT("RingAlpha"), Alpha);
			}
		}
	}
}

void ATropicalEnvironmentManager::InitEnvironmentalAudio()
{
	auto CreateLoopAudio = [this](const TCHAR* AssetPath, float InitialVol) -> UAudioComponent*
	{
		if (USoundBase* Snd = LoadObject<USoundBase>(nullptr, AssetPath))
		{
			if (UAudioComponent* AC = UGameplayStatics::SpawnSoundAttached(Snd, RootComponent, NAME_None, FVector::ZeroVector, EAttachLocation::KeepRelativeOffset, false, InitialVol, 1.0f, 0.0f, nullptr, nullptr, false))
			{
				AC->bIsUISound = false;
				AC->bAllowSpatialization = false;
				AC->Play();
				return AC;
			}
		}
		return nullptr;
	};

	OceanAudio      = CreateLoopAudio(TEXT("/Game/WrongBody/Audio/SFX_OceanWaves_Loop.SFX_OceanWaves_Loop"), 0.28f);
	ShoreSurfAudio  = CreateLoopAudio(TEXT("/Game/WrongBody/Audio/SFX_ShoreSurf_Loop.SFX_ShoreSurf_Loop"), 0.35f);
	WindAudio       = CreateLoopAudio(TEXT("/Game/StarterContent/Audio/Starter_Wind05.Starter_Wind05"), 0.25f);
	PalmRustleAudio = CreateLoopAudio(TEXT("/Game/WrongBody/Audio/SFX_PalmRustle_Loop.SFX_PalmRustle_Loop"), 0.20f);
	BirdsAudio      = CreateLoopAudio(TEXT("/Game/StarterContent/Audio/Starter_Birds01.Starter_Birds01"), 0.14f);
}

void ATropicalEnvironmentManager::UpdateEnvironmentalAudio(float DeltaSeconds)
{
	if (GetNetMode() == NM_DedicatedServer || !GetWorld())
	{
		return;
	}

	const APawn* ListenerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0);
	const FVector ListenerLoc = ListenerPawn ? ListenerPawn->GetActorLocation() : FVector(8500.0f, 21200.0f, 160.0f);

	// Distance to mean ocean waterline at Z = 0
	const float ElevAboveWater = ListenerLoc.Z;
	float ShoreProximity = 1.0f - FMath::Clamp(FMath::Abs(ElevAboveWater - 40.0f) / 700.0f, 0.0f, 1.0f);
	float InlandAlpha = FMath::Clamp((ElevAboveWater - 120.0f) / 450.0f, 0.0f, 1.0f);

	if (UWaterBodyComponent* Ocean = CachedOceanComp.Get())
	{
		FVector SurfLoc, SurfNorm, WaterVel;
		float WaterDepth = 0.0f;
		Ocean->GetWaterSurfaceInfoAtLocation(ListenerLoc, SurfLoc, SurfNorm, WaterVel, WaterDepth, true);
		ShoreProximity = 1.0f - FMath::Clamp(FMath::Abs(ListenerLoc.Z - SurfLoc.Z) / 650.0f, 0.0f, 1.0f);
	}

	float WindInt = 1.0f;
	float GustAlpha = 0.2f;
	if (const ATropicalWindController* WindCtrl = ATropicalWindController::Get(this))
	{
		WindInt = WindCtrl->GetCurrentWindIntensity();
		GustAlpha = WindCtrl->GetCurrentGustAlpha();
	}

	if (OceanAudio)
	{
		OceanAudio->SetVolumeMultiplier(FMath::Clamp(0.24f + 0.26f * ShoreProximity + 0.14f * GustAlpha, 0.08f, 0.65f));
	}
	if (ShoreSurfAudio)
	{
		ShoreSurfAudio->SetVolumeMultiplier(FMath::Clamp(0.55f * ShoreProximity + 0.15f * GustAlpha, 0.04f, 0.72f));
	}
	if (WindAudio)
	{
		WindAudio->SetVolumeMultiplier(FMath::Clamp(0.14f + 0.22f * WindInt + 0.18f * GustAlpha, 0.06f, 0.58f));
	}
	if (PalmRustleAudio)
	{
		PalmRustleAudio->SetVolumeMultiplier(FMath::Clamp((0.12f + 0.34f * GustAlpha) * (0.35f + 0.65f * InlandAlpha), 0.04f, 0.55f));
	}
	if (BirdsAudio)
	{
		BirdsAudio->SetVolumeMultiplier(FMath::Clamp(0.22f * InlandAlpha * (1.0f - 0.55f * GustAlpha), 0.02f, 0.28f));
	}
}

void ATropicalEnvironmentManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!GetWorld())
	{
		return;
	}
	UpdateFootprints(GetWorld()->GetTimeSeconds());
	UpdateRipples(GetWorld()->GetTimeSeconds());
	UpdateEnvironmentalAudio(DeltaSeconds);

#if !UE_BUILD_SHIPPING
	if (FParse::Param(FCommandLine::Get(), TEXT("QATest")))
	{
		FString CmdStr;
		const FString CmdFile = TEXT("/tmp/wb_qa_cmd.txt");
		if (FFileHelper::LoadFileToString(CmdStr, *CmdFile) && !CmdStr.TrimStartAndEnd().IsEmpty())
		{
			FFileHelper::SaveStringToFile(TEXT(""), *CmdFile);
			TArray<FString> Parts;
			CmdStr.TrimStartAndEnd().ParseIntoArrayWS(Parts);
			if (Parts.Num() > 0)
			{
				const FString Op = Parts[0].ToUpper();
				if (Op == TEXT("DRIVE") && Parts.Num() >= 5)
				{
					AutoDriveFwd = FCString::Atof(*Parts[1]);
					AutoDriveRight = FCString::Atof(*Parts[2]);
					AutoDriveRemaining = FCString::Atof(*Parts[4]);
					if (FCString::Atoi(*Parts[3]) != 0)
					{
						if (ACharacter* Ch = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0))
						{
							Ch->Jump();
						}
					}
				}
				else if (Op == TEXT("QUALITY") && Parts.Num() >= 2)
				{
					if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
					{
						GI->ApplyGraphicsQuality(FCString::Atoi(*Parts[1]));
					}
				}
				else if (Op == TEXT("WIND") && Parts.Num() >= 4)
				{
					if (ATropicalWindController* Wind = ATropicalWindController::Get(this))
					{
						Wind->bDynamicWeatherRegimes = false;
						Wind->SetTargetWindState(FVector2D(-0.78f, 0.62f), FCString::Atof(*Parts[1]), FCString::Atof(*Parts[2]));
						Wind->GustStrength = FCString::Atof(*Parts[3]);
					}
				}
				else if (Op == TEXT("TELEPORT") && Parts.Num() >= 4)
				{
					if (ACharacter* Ch = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0))
					{
						Ch->SetActorLocationAndRotation(
							FVector(FCString::Atof(*Parts[1]), FCString::Atof(*Parts[2]), FCString::Atof(*Parts[3])),
							FRotator(0.0f, (Parts.Num() >= 5) ? FCString::Atof(*Parts[4]) : 90.0f, 0.0f),
							false, nullptr, ETeleportType::TeleportPhysics);
					}
				}
				else if (Op == TEXT("LOOK") && Parts.Num() >= 3)
				{
					if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
					{
						PC->SetControlRotation(FRotator(FCString::Atof(*Parts[2]), FCString::Atof(*Parts[1]), 0.0f));
					}
				}
				else if (Op == TEXT("LOGSTATE"))
				{
					if (ACharacter* Ch = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0))
					{
						const UTropicalCharacterEnvComponent* EnvC = Ch->FindComponentByClass<UTropicalCharacterEnvComponent>();
						const ATropicalWindController* WC = ATropicalWindController::Get(this);
						const AWrongBodyGameState* GS = GetWorld()->GetGameState<AWrongBodyGameState>();
						int32 CharCount = 0;
						for (TActorIterator<ACharacter> CIt(GetWorld()); CIt; ++CIt) { if (IsValid(*CIt)) { ++CharCount; } }
						const FPlatformMemoryStats MemStats = FPlatformMemory::GetStats();
						extern ENGINE_API float GAverageFPS;
						extern ENGINE_API float GAverageMS;
						const float GameMS = FPlatformTime::ToMilliseconds(GGameThreadTime);
						const float RenderMS = FPlatformTime::ToMilliseconds(GRenderThreadTime);
						const float RHIMS = FPlatformTime::ToMilliseconds(GRHIThreadTime);
						const float GPUMS = GDynamicRHI ? FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles(0)) : 0.0f;
						const int32 DrawCalls = GNumDrawCallsRHI[0];
						const int32 Primitives = GNumPrimitivesDrawnRHI[0];
						const FVector ActorScale = Ch->GetActorScale3D();
						const USkeletalMeshComponent* MeshC = Ch->GetMesh();
						const FVector MeshScale = MeshC ? MeshC->GetRelativeScale3D() : FVector::OneVector;
						const FVector MeshWorldScale = MeshC ? MeshC->GetComponentScale() : FVector::OneVector;
						const FVector RootBoneScale = MeshC ? MeshC->GetSocketTransform(TEXT("root"), RTS_Component).GetScale3D() : FVector::OneVector;
						const FVector PelvisBoneScale = MeshC ? MeshC->GetSocketTransform(TEXT("pelvis"), RTS_Component).GetScale3D() : FVector::OneVector;
						const FVector FootLScale = MeshC ? MeshC->GetSocketTransform(TEXT("foot_l"), RTS_Component).GetScale3D() : FVector::OneVector;
						const FVector FootRScale = MeshC ? MeshC->GetSocketTransform(TEXT("foot_r"), RTS_Component).GetScale3D() : FVector::OneVector;
						const FVector BallLScale = MeshC ? MeshC->GetSocketTransform(TEXT("ball_l"), RTS_Component).GetScale3D() : FVector::OneVector;
						const FVector BallRScale = MeshC ? MeshC->GetSocketTransform(TEXT("ball_r"), RTS_Component).GetScale3D() : FVector::OneVector;
						const FVector IKFootL = MeshC ? MeshC->GetSocketTransform(TEXT("ik_foot_l"), RTS_Component).GetLocation() : FVector::ZeroVector;
						const FVector IKFootR = MeshC ? MeshC->GetSocketTransform(TEXT("ik_foot_r"), RTS_Component).GetLocation() : FVector::ZeroVector;
						const float HeadZ = MeshC ? MeshC->GetSocketTransform(TEXT("head"), RTS_Actor).GetLocation().Z : 0.0f;
						const float MeshExtentZ = MeshC ? MeshC->Bounds.BoxExtent.Z : 0.0f;
						const AWrongBodyCharacter* WBChar = Cast<AWrongBodyCharacter>(Ch);
						const USkeletalMeshComponent* ShoesC = WBChar ? WBChar->GetShoesMesh() : nullptr;
						const float ShoesExtentZ = ShoesC ? ShoesC->Bounds.BoxExtent.Z : 0.0f;
						const UCharacterMovementComponent* MC = Ch->GetCharacterMovement();
						const float Speed2D = Ch->GetVelocity().Size2D();
						const UCapsuleComponent* CapC = Ch->GetCapsuleComponent();
						UE_LOG(LogTemp, Display, TEXT("WB_QA_STATE Frame=%llu FPS=%.2f FrameMS=%.2f GameMS=%.2f RenderMS=%.2f RHIMS=%.2f GPUMS=%.2f Draws=%d Prims=%d PhysMemMB=%.1f PeakMemMB=%.1f Loc=(%.1f,%.1f,%.1f) ActorScale=(%.3f,%.3f,%.3f) MeshScale=(%.3f,%.3f,%.3f) MeshWScale=(%.3f,%.3f,%.3f) RootBoneScale=(%.3f,%.3f,%.3f) PelvisScale=(%.3f,%.3f,%.3f) FootLScale=(%.3f,%.3f,%.3f) FootRScale=(%.3f,%.3f,%.3f) BallLScale=(%.3f,%.3f,%.3f) BallRScale=(%.3f,%.3f,%.3f) IKFootL=(%.1f,%.1f,%.1f) IKFootR=(%.1f,%.1f,%.1f) HeadZ=%.1f BoundsZ=%.1f ShoesBoundsZ=%.1f Speed2D=%.1f MoveMode=%d Cap=(%.1f,%.1f) MeshRelZ=%.1f InWater=%d Submerge=%.1f ShoesWet=%.2f OverallWet=%.2f WindInt=%.2f Gust=%.2f Chars=%d BodySwap=%d Kitchen=%d"),
							static_cast<uint64>(GFrameCounter),
							GAverageFPS,
							GAverageMS,
							GameMS,
							RenderMS,
							RHIMS,
							GPUMS,
							DrawCalls,
							Primitives,
							static_cast<float>(MemStats.UsedPhysical) / (1024.0f * 1024.0f),
							static_cast<float>(MemStats.PeakUsedPhysical) / (1024.0f * 1024.0f),
							Ch->GetActorLocation().X, Ch->GetActorLocation().Y, Ch->GetActorLocation().Z,
							ActorScale.X, ActorScale.Y, ActorScale.Z,
							MeshScale.X, MeshScale.Y, MeshScale.Z,
							MeshWorldScale.X, MeshWorldScale.Y, MeshWorldScale.Z,
							RootBoneScale.X, RootBoneScale.Y, RootBoneScale.Z,
							PelvisBoneScale.X, PelvisBoneScale.Y, PelvisBoneScale.Z,
							FootLScale.X, FootLScale.Y, FootLScale.Z,
							FootRScale.X, FootRScale.Y, FootRScale.Z,
							BallLScale.X, BallLScale.Y, BallLScale.Z,
							BallRScale.X, BallRScale.Y, BallRScale.Z,
							IKFootL.X, IKFootL.Y, IKFootL.Z,
							IKFootR.X, IKFootR.Y, IKFootR.Z,
							HeadZ,
							MeshExtentZ,
							ShoesExtentZ,
							Speed2D,
							MC ? static_cast<int32>(MC->MovementMode) : -1,
							CapC ? CapC->GetScaledCapsuleRadius() : 0.0f,
							CapC ? CapC->GetScaledCapsuleHalfHeight() : 0.0f,
							MeshC ? MeshC->GetRelativeLocation().Z : 0.0f,
							EnvC ? (EnvC->IsInWater() ? 1 : 0) : 0,
							EnvC ? EnvC->GetSubmersionDepth() : 0.0f,
							EnvC ? EnvC->GetShoesWetness() : 0.0f,
							EnvC ? EnvC->GetOverallWetness() : 0.0f,
							WC ? WC->GetCurrentWindIntensity() : 0.0f,
							WC ? WC->GetCurrentGustAlpha() : 0.0f,
							CharCount,
							GS ? (GS->bEnableBodySwap ? 1 : 0) : -1,
							GS ? (GS->bEnableKitchenMissions ? 1 : 0) : -1);
					}
				}
				else if (Op == TEXT("CSVSTART"))
				{
#if CSV_PROFILER
					const FString CsvName = (Parts.Num() >= 2) ? Parts[1] : TEXT("profile.csv");
					if (FCsvProfiler* Csv = FCsvProfiler::Get())
					{
						Csv->BeginCapture(-1, FPaths::ProjectSavedDir() / TEXT("Profiling/CSV"), CsvName);
					}
#endif
				}
				else if (Op == TEXT("EXPR") && Parts.Num() >= 2)
				{
					const FString Ex = Parts[1].TrimStartAndEnd();
					if (AWrongBodyCharacter* Ch = Cast<AWrongBodyCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
					{
						if (Ex.Equals(TEXT("Blink"), ESearchCase::IgnoreCase))
						{
							Ch->SetFacialExpressionOverride(true, EWrongBodyFacialExpression::Neutral, true);
						}
						else if (Ex.Equals(TEXT("Auto"), ESearchCase::IgnoreCase))
						{
							Ch->SetFacialExpressionOverride(false, EWrongBodyFacialExpression::Neutral, false);
						}
						else
						{
							struct FExprEntry { const TCHAR* Name; EWrongBodyFacialExpression Value; };
							static const FExprEntry Table[] = {
								{ TEXT("Happy"),      EWrongBodyFacialExpression::Happy },
								{ TEXT("Smiling"),    EWrongBodyFacialExpression::Smiling },
								{ TEXT("Laughing"),   EWrongBodyFacialExpression::Laughing },
								{ TEXT("Surprised"),  EWrongBodyFacialExpression::Surprised },
								{ TEXT("Angry"),      EWrongBodyFacialExpression::Angry },
								{ TEXT("Sad"),        EWrongBodyFacialExpression::Sad },
								{ TEXT("Confused"),   EWrongBodyFacialExpression::Confused },
								{ TEXT("Determined"), EWrongBodyFacialExpression::Determined },
								{ TEXT("Winking"),    EWrongBodyFacialExpression::Winking },
							};
							EWrongBodyFacialExpression Chosen = EWrongBodyFacialExpression::Neutral;
							for (const FExprEntry& Entry : Table)
							{
								if (Ex.Equals(Entry.Name, ESearchCase::IgnoreCase))
								{
									Chosen = Entry.Value;
									break;
								}
							}
							Ch->SetFacialExpressionOverride(true, Chosen, false);
						}
					}
				}
				else if (Op == TEXT("CAM") && Parts.Num() >= 6)
				{
					const float CX = FCString::Atof(*Parts[1]);
					const float CY = FCString::Atof(*Parts[2]);
					const float CZ = FCString::Atof(*Parts[3]);
					const float Pitch = FCString::Atof(*Parts[4]);
					const float Yaw   = FCString::Atof(*Parts[5]);
					const float FOV   = (Parts.Num() >= 7) ? FCString::Atof(*Parts[6]) : 72.0f;
					if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
					{
						if (!QACamera)
						{
							QACamera = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FVector(CX, CY, CZ), FRotator(Pitch, Yaw, 0.0f));
						}
						if (QACamera)
						{
							QACamera->SetActorLocationAndRotation(FVector(CX, CY, CZ), FRotator(Pitch, Yaw, 0.0f));
							if (UCameraComponent* CC = QACamera->GetCameraComponent())
							{
								CC->SetFieldOfView(FOV);
								CC->PostProcessSettings.bOverride_AutoExposureMethod = true;
								CC->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
							}
							PC->SetViewTarget(QACamera);
						}
					}
				}
				else if (Op == TEXT("FACECAM") && Parts.Num() >= 4)
				{
					const float Dist    = FCString::Atof(*Parts[1]);
					const float ZOff    = FCString::Atof(*Parts[2]);
					const float YawOff  = FCString::Atof(*Parts[3]);
					const float FOV     = (Parts.Num() >= 5) ? FCString::Atof(*Parts[4]) : 36.0f;
					APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
					ACharacter* Ch = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
					if (PC && Ch)
					{
						FVector LookTarget = Ch->GetActorLocation() + FVector(0.0f, 0.0f, 64.0f + ZOff);
						if (USkeletalMeshComponent* Sk = Ch->GetMesh(); Sk && Sk->DoesSocketExist(TEXT("head")))
						{
							LookTarget = Sk->GetSocketLocation(TEXT("head")) + FVector(0.0f, 0.0f, ZOff);
						}
						const FRotator CamDirRot(0.0f, Ch->GetActorRotation().Yaw + YawOff, 0.0f);
						const FVector CamPos = LookTarget - CamDirRot.Vector() * Dist + FVector(0.0f, 0.0f, -2.0f);
						const FRotator LookRot = (LookTarget - CamPos).Rotation();
						if (!QACamera)
						{
							QACamera = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), CamPos, LookRot);
						}
						if (QACamera)
						{
							QACamera->SetActorLocationAndRotation(CamPos, LookRot);
							if (UCameraComponent* CC = QACamera->GetCameraComponent())
							{
								CC->SetFieldOfView(FOV);
								CC->PostProcessSettings.bOverride_AutoExposureMethod = true;
								CC->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
								CC->PostProcessSettings.bOverride_AutoExposureBias = true;
								CC->PostProcessSettings.AutoExposureBias = -0.15f;
							}
							PC->SetViewTarget(QACamera);
						}
					}
				}
				else if (Op == TEXT("SHOECAM") && Parts.Num() >= 4)
				{
					const float Dist   = FCString::Atof(*Parts[1]);
					const float ZOff   = FCString::Atof(*Parts[2]);
					const float YawOff = FCString::Atof(*Parts[3]);
					const float FOV    = (Parts.Num() >= 5) ? FCString::Atof(*Parts[4]) : 42.0f;
					APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
					ACharacter* Ch = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
					if (PC && Ch)
					{
						FVector LookTarget = Ch->GetActorLocation() + FVector(0.0f, 0.0f, -72.0f);
						if (USkeletalMeshComponent* Sk = Ch->GetMesh())
						{
							if (Sk->DoesSocketExist(TEXT("foot_l")) && Sk->DoesSocketExist(TEXT("foot_r")))
							{
								LookTarget = 0.5f * (Sk->GetSocketLocation(TEXT("foot_l")) + Sk->GetSocketLocation(TEXT("foot_r")));
							}
						}
						const FRotator CamDirRot(0.0f, Ch->GetActorRotation().Yaw + YawOff, 0.0f);
						const FVector CamPos = LookTarget - CamDirRot.Vector() * Dist + FVector(0.0f, 0.0f, ZOff);
						const FRotator LookRot = (LookTarget - CamPos).Rotation();
						if (!QACamera)
						{
							QACamera = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), CamPos, LookRot);
						}
						if (QACamera)
						{
							QACamera->SetActorLocationAndRotation(CamPos, LookRot);
							if (UCameraComponent* CC = QACamera->GetCameraComponent())
							{
								CC->SetFieldOfView(FOV);
								CC->PostProcessSettings.bOverride_AutoExposureMethod = true;
								CC->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
							}
							PC->SetViewTarget(QACamera);
						}
					}
				}
				else if (Op == TEXT("DEBUGFOOT") && Parts.Num() >= 2)
				{
					if (IConsoleVariable* Var = IConsoleManager::Get().FindConsoleVariable(TEXT("wb.DebugFootAndIK")))
					{
						Var->Set(FCString::Atoi(*Parts[1]), ECVF_SetByCode);
					}
				}
				else if (Op == TEXT("GENDER") && Parts.Num() >= 2)
				{
					const bool bFemale = (FCString::Atoi(*Parts[1]) != 0);
					if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
					{
						GI->bIsFemale = bFemale;
					}
					if (AWrongBodyCharacter* Ch = Cast<AWrongBodyCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
					{
						Ch->RefreshModularHeroAppearance();
					}
				}
				else if (Op == TEXT("HEROV2") && Parts.Num() >= 2)
				{
					const bool bV2 = (FCString::Atoi(*Parts[1]) != 0);
					if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
					{
						GI->bUseHeroV2Preview = bV2;
					}
					if (AWrongBodyCharacter* Ch = Cast<AWrongBodyCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
					{
						Ch->bUseHeroV2Assets = bV2;
						Ch->RefreshModularHeroAppearance();
					}
				}
				else if (Op == TEXT("RESETCAM"))
				{
					if (APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0))
					{
						if (APawn* P = PC->GetPawn())
						{
							PC->SetViewTarget(P);
						}
					}
				}
				else if (Op == TEXT("TESTCARRY"))
				{
					if (AWrongBodyCharacter* Ch = Cast<AWrongBodyCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
					{
						if (!Ch->HeldItem && Ch->GetCarryAnchor())
						{
							FActorSpawnParameters SP;
							SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
							if (AWrongBodyCarryItem* Item = GetWorld()->SpawnActor<AWrongBodyCarryItem>(AWrongBodyCarryItem::StaticClass(), Ch->GetCarryAnchor()->GetComponentTransform(), SP))
							{
								Item->SetHeldState(true, Ch->GetCarryAnchor());
								Ch->HeldItem = Item;
							}
						}
					}
				}
				else if (Op == TEXT("TESTTHROW"))
				{
					if (AWrongBodyCharacter* Ch = Cast<AWrongBodyCharacter>(UGameplayStatics::GetPlayerCharacter(GetWorld(), 0)))
					{
						if (Ch->HeldItem)
						{
							const FVector LaunchVel = Ch->GetActorForwardVector() * 880.0f + FVector(0.0f, 0.0f, 290.0f);
							Ch->HeldItem->SetHeldState(false, nullptr, LaunchVel);
							Ch->HeldItem = nullptr;
						}
					}
				}
				else if (Op == TEXT("CSVSTOP"))
				{
#if CSV_PROFILER
					if (FCsvProfiler* Csv = FCsvProfiler::Get())
					{
						Csv->EndCapture();
					}
#endif
				}
				else if (Op == TEXT("SHOT") && Parts.Num() >= 2)
				{
					const bool bShowUI = (Parts.Num() >= 3) ? (FCString::Atoi(*Parts[2]) != 0) : false;
					FScreenshotRequest::RequestScreenshot(Parts[1], bShowUI, false);
				}
				else if (Op == TEXT("EXEC") && Parts.Num() >= 2)
				{
					FString FullCmd = CmdStr.TrimStartAndEnd();
					FullCmd.RemoveFromStart(TEXT("EXEC"));
					FullCmd = FullCmd.TrimStartAndEnd();
					if (GEngine && GetWorld())
					{
						if (!GEngine->GameViewport || !GEngine->GameViewport->Exec(GetWorld(), *FullCmd, *GLog))
						{
							GEngine->Exec(GetWorld(), *FullCmd);
						}
					}
				}
				else if (Op == TEXT("QUIT"))
				{
					UKismetSystemLibrary::QuitGame(GetWorld(), UGameplayStatics::GetPlayerController(GetWorld(), 0), EQuitPreference::Quit, false);
				}
			}
		}
	}

	if (AutoDriveRemaining > 0.0f)
	{
		AutoDriveRemaining = FMath::Max(0.0f, AutoDriveRemaining - DeltaSeconds);
		if (ACharacter* Ch = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0))
		{
			if (const AController* Ctrl = Ch->GetController())
			{
				const FRotator YawRot(0.0f, Ctrl->GetControlRotation().Yaw, 0.0f);
				const FVector FwdDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::X);
				const FVector RgtDir = FRotationMatrix(YawRot).GetUnitAxis(EAxis::Y);
				if (!FMath::IsNearlyZero(AutoDriveFwd))
				{
					Ch->AddMovementInput(FwdDir, AutoDriveFwd);
				}
				if (!FMath::IsNearlyZero(AutoDriveRight))
				{
					Ch->AddMovementInput(RgtDir, AutoDriveRight);
				}
			}
		}
	}
#endif
}
