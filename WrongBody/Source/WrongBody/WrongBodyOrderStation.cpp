#include "WrongBodyOrderStation.h"
#include "WrongBodyCarryItem.h"
#include "WrongBodyGameMode.h"
#include "WrongBodyGameState.h"
#include "WrongBodyPlayerState.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/TextRenderComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "UObject/ConstructorHelpers.h"

AWrongBodyOrderStation::AWrongBodyOrderStation()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	StationMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StationMesh"));
	RootComponent = StationMesh;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> TableMesh(TEXT("/Game/WrongBody/Meshes/Kitchen/SM_TableCloth.SM_TableCloth"));
	if (TableMesh.Succeeded())
	{
		StationMesh->SetStaticMesh(TableMesh.Object);
		StationMesh->SetWorldScale3D(FVector(0.22f));
	}
	else
	{
		static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
		if (CubeMesh.Succeeded())
		{
			StationMesh->SetStaticMesh(CubeMesh.Object);
			StationMesh->SetWorldScale3D(FVector(1.5f, 1.5f, 1.0f));
		}
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat.Succeeded())
	{
		StationMesh->SetMaterial(0, BaseMat.Object);
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> SoundFinder(TEXT("/Game/StarterContent/Audio/Light02_Cue.Light02_Cue"));
	if (SoundFinder.Succeeded())
	{
		DeliverSound = SoundFinder.Object;
	}

	DeliveryBox = CreateDefaultSubobject<UBoxComponent>(TEXT("DeliveryBox"));
	DeliveryBox->SetupAttachment(RootComponent);
	DeliveryBox->SetAbsolute(false, false, true);
	DeliveryBox->SetBoxExtent(FVector(120.0f, 120.0f, 110.0f));
	DeliveryBox->SetRelativeLocation(FVector(0.0f, 0.0f, 250.0f));
	DeliveryBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	DeliveryBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	DeliveryBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	DeliveryBox->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Overlap);

	StationLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("StationLabel"));
	StationLabel->SetupAttachment(RootComponent);
	StationLabel->SetAbsolute(false, false, true);
	StationLabel->SetRelativeLocation(FVector(0.0f, 0.0f, 550.0f));
	StationLabel->SetHorizontalAlignment(EHTA_Center);
	StationLabel->SetWorldSize(24.0f);
	StationLabel->SetTextRenderColor(FColor(40, 240, 110));
	StationLabel->SetText(FText::FromString(TEXT("DELIVER [E]")));
}

void AWrongBodyOrderStation::BeginPlay()
{
	Super::BeginPlay();
	if (const AWrongBodyGameState* GS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyGameState>() : nullptr)
	{
		if (!GS->bEnableKitchenMissions)
		{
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
						? FLinearColor(0.14f, 0.82f, 0.38f, 1.0f)
						: FLinearColor(0.92f, 0.92f, 0.94f, 1.0f);
					SlotMID->SetVectorParameterValue(TEXT("Color"), SlotColor);
					StationMesh->SetMaterial(i, SlotMID);
				}
			}
		}
	}
	if (HasAuthority() && DeliveryBox)
	{
		DeliveryBox->OnComponentBeginOverlap.AddDynamic(this, &AWrongBodyOrderStation::OnDeliveryOverlap);
	}
}

void AWrongBodyOrderStation::OnDeliveryOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!HasAuthority())
	{
		return;
	}
	if (AWrongBodyCarryItem* ThrownItem = Cast<AWrongBodyCarryItem>(OtherActor))
	{
		if (!ThrownItem->bIsHeld)
		{
			DeliverItem(ThrownItem);
		}
	}
}

void AWrongBodyOrderStation::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (StationLabel && GetNetMode() != NM_DedicatedServer)
	{
		if (const APlayerCameraManager* CamMgr = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			const FVector ToCam = CamMgr->GetCameraLocation() - StationLabel->GetComponentLocation();
			StationLabel->SetWorldRotation(ToCam.Rotation());
		}
	}
}

void AWrongBodyOrderStation::MulticastPlayDeliverSound_Implementation()
{
	if (DeliverSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, DeliverSound, GetActorLocation(), 1.0f, 1.4f);
	}
	if (UParticleSystem* SparkVfx = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/StarterContent/Particles/P_Sparks.P_Sparks")))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), SparkVfx, GetActorLocation() + FVector(0, 0, 80.0f), FRotator::ZeroRotator, FVector(0.32f));
	}
}

bool AWrongBodyOrderStation::DeliverItem(AWrongBodyCarryItem* Item)
{
	if (const AWrongBodyGameState* GS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyGameState>() : nullptr)
	{
		if (!GS->bEnableKitchenMissions)
		{
			return false;
		}
	}
	if (!HasAuthority() || !Item)
	{
		return false;
	}

	if (!RequiredItemName.IsEmpty() && !Item->ItemName.Equals(RequiredItemName, ESearchCase::IgnoreCase))
	{
		return false;
	}

	if (const APawn* Carrier = Cast<APawn>(Item->GetAttachParentActor()))
	{
		if (AWrongBodyPlayerState* PS = Carrier->GetPlayerState<AWrongBodyPlayerState>())
		{
			PS->OrdersDeliveredCount++;
		}
	}

	if (AWrongBodyGameMode* GM = GetWorld()->GetAuthGameMode<AWrongBodyGameMode>())
	{
		GM->RegisterOrderCompleted();
	}

	MulticastPlayDeliverSound();
	Item->Destroy();
	return true;
}
