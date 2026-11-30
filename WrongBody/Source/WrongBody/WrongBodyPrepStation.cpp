#include "WrongBodyPrepStation.h"
#include "WrongBodyCarryItem.h"
#include "WrongBodyGameState.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AWrongBodyPrepStation::AWrongBodyPrepStation()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	StationMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StationMesh"));
	RootComponent = StationMesh;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> StoveMesh(TEXT("/Game/WrongBody/Meshes/Kitchen/SM_KitchenStove.SM_KitchenStove"));
	if (StoveMesh.Succeeded())
	{
		StationMesh->SetStaticMesh(StoveMesh.Object);
		StationMesh->SetWorldScale3D(FVector(0.18f));
	}
	else
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (CubeMesh.Succeeded())
		{
			StationMesh->SetStaticMesh(CubeMesh.Object);
			StationMesh->SetWorldScale3D(FVector(1.3f, 1.3f, 0.9f));
		}
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat.Succeeded())
	{
		StationMesh->SetMaterial(0, BaseMat.Object);
	}

	InteractBox = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractBox"));
	InteractBox->SetupAttachment(RootComponent);
	InteractBox->SetAbsolute(false, false, true);
	InteractBox->SetBoxExtent(FVector(110.0f, 110.0f, 110.0f));
	InteractBox->SetRelativeLocation(FVector(0.0f, 0.0f, 300.0f));
	InteractBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	InteractBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	InteractBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	InteractBox->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);

	StatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StatusText"));
	StatusText->SetupAttachment(RootComponent);
	StatusText->SetAbsolute(false, false, true);
	StatusText->SetRelativeLocation(FVector(0.0f, 0.0f, 680.0f));
	StatusText->SetHorizontalAlignment(EHTA_Center);
	StatusText->SetWorldSize(22.0f);
	StatusText->SetText(FText::FromString(TEXT("OVEN")));

	BurnerLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BurnerLight"));
	BurnerLight->SetupAttachment(RootComponent);
	BurnerLight->SetAbsolute(false, false, true);
	BurnerLight->SetRelativeLocation(FVector(0.0f, 0.0f, 520.0f));
	BurnerLight->SetLightColor(FLinearColor(1.0f, 0.45f, 0.08f, 1.0f));
	BurnerLight->SetAttenuationRadius(320.0f);
	BurnerLight->SetIntensity(0.0f);
	BurnerLight->SetMobility(EComponentMobility::Movable);
}

void AWrongBodyPrepStation::BeginPlay()
{
	Super::BeginPlay();
	if (const AWrongBodyGameState* GS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyGameState>() : nullptr)
	{
		if (!GS->bEnableKitchenMissions)
		{
			if (BurnerLight) { BurnerLight->SetIntensity(0.0f); }
			SetActorHiddenInGame(true);
			SetActorEnableCollision(false);
			SetActorTickEnabled(false);
			return;
		}
	}
	if (StationMesh)
	{
		UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		for (int32 i = 0; i < StationMesh->GetNumMaterials(); ++i)
		{
			if (BaseMat)
			{
				if (UMaterialInstanceDynamic* SlotMID = UMaterialInstanceDynamic::Create(BaseMat, this))
				{
					const FLinearColor SlotColor = (i == 0)
						? FLinearColor(0.92f, 0.30f, 0.14f, 1.0f)
						: FLinearColor(0.20f, 0.22f, 0.26f, 1.0f);
					SlotMID->SetVectorParameterValue(TEXT("Color"), SlotColor);
					StationMesh->SetMaterial(i, SlotMID);
					if (i == 0)
					{
						CachedMID = SlotMID;
					}
				}
			}
		}
	}
	if (HasAuthority() && InteractBox)
	{
		InteractBox->OnComponentBeginOverlap.AddDynamic(this, &AWrongBodyPrepStation::OnPrepOverlap);
	}
}

void AWrongBodyPrepStation::OnPrepOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority() || bIsPrepping)
	{
		return;
	}
	if (AWrongBodyCarryItem* ThrownItem = Cast<AWrongBodyCarryItem>(OtherActor))
	{
		if (!ThrownItem->bIsHeld)
		{
			StartPrep(ThrownItem);
		}
	}
}

void AWrongBodyPrepStation::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWrongBodyPrepStation, bIsPrepping);
	DOREPLIFETIME(AWrongBodyPrepStation, PrepProgress);
}

bool AWrongBodyPrepStation::StartPrep(AWrongBodyCarryItem* InputItem)
{
	if (const AWrongBodyGameState* GS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyGameState>() : nullptr)
	{
		if (!GS->bEnableKitchenMissions)
		{
			return false;
		}
	}
	if (!HasAuthority() || bIsPrepping || !InputItem)
	{
		return false;
	}

	if (!InputItemName.IsEmpty() && !InputItem->ItemName.Equals(InputItemName, ESearchCase::IgnoreCase))
	{
		return false;
	}

	bIsPrepping = true;
	PrepProgress = 0.0f;
	InputItem->Destroy();
	return true;
}

void AWrongBodyPrepStation::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HasAuthority() && bIsPrepping)
	{
		PrepProgress += DeltaSeconds / FMath::Max(0.1f, PrepDuration);
		if (PrepProgress >= 1.0f)
		{
			FinishPrep();
		}
	}

	if (CachedMID && bLastPreppingVisual != bIsPrepping)
	{
		bLastPreppingVisual = bIsPrepping;
		const FLinearColor OvenColor = bIsPrepping ? FLinearColor(1.0f, 0.65f, 0.10f, 1.0f) : FLinearColor(0.92f, 0.30f, 0.14f, 1.0f);
		CachedMID->SetVectorParameterValue(TEXT("Color"), OvenColor);
	}

	if (BurnerLight)
	{
		if (bIsPrepping && GetWorld())
		{
			const float Glow = 2600.0f + 1200.0f * FMath::Abs(FMath::Sin(GetWorld()->GetTimeSeconds() * 6.0f));
			BurnerLight->SetIntensity(Glow);
		}
		else
		{
			BurnerLight->SetIntensity(0.0f);
		}
	}

	if (StatusText)
	{
		if (bIsPrepping)
		{
			const int32 Pct = FMath::Clamp(FMath::RoundToInt(PrepProgress * 100.0f), 0, 100);
			StatusText->SetText(FText::FromString(FString::Printf(TEXT("COOKING %d%%"), Pct)));
		}
		else
		{
			StatusText->SetText(FText::FromString(TEXT("OVEN [E]")));
		}

		if (GetNetMode() != NM_DedicatedServer)
		{
			if (const APlayerCameraManager* CamMgr = UGameplayStatics::GetPlayerCameraManager(this, 0))
			{
				const FVector ToCam = CamMgr->GetCameraLocation() - StatusText->GetComponentLocation();
				StatusText->SetWorldRotation(ToCam.Rotation());
			}
		}
	}
}

void AWrongBodyPrepStation::FinishPrep()
{
	bIsPrepping = false;
	PrepProgress = 0.0f;

	if (!GetWorld())
	{
		return;
	}

	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	const FVector SpawnLoc = GetActorLocation() + FVector(0.0f, 0.0f, 100.0f);
	if (AWrongBodyCarryItem* Finished = GetWorld()->SpawnActor<AWrongBodyCarryItem>(AWrongBodyCarryItem::StaticClass(), SpawnLoc, FRotator::ZeroRotator, Params))
	{
		Finished->ItemName = OutputItemName;
		Finished->RefreshVisualColor();
	}

	if (UParticleSystem* SteamVfx = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/StarterContent/Particles/P_Steam_Lit.P_Steam_Lit")))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), SteamVfx, GetActorLocation() + FVector(0, 0, 95.0f), FRotator::ZeroRotator, FVector(0.35f));
	}
	if (USoundBase* DoneSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/StarterContent/Audio/Light02_Cue.Light02_Cue")))
	{
		UGameplayStatics::PlaySoundAtLocation(this, DoneSfx, GetActorLocation(), 0.8f, 1.8f);
	}
}
