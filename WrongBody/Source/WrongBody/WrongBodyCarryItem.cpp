#include "WrongBodyCarryItem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

AWrongBodyCarryItem::AWrongBodyCarryItem()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	bReplicates = true;
	SetReplicateMovement(true);

	MeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComp"));
	RootComponent = MeshComp;
	MeshComp->SetSimulatePhysics(true);
	MeshComp->SetCollisionProfileName(TEXT("PhysicsActor"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMesh.Succeeded())
	{
		MeshComp->SetStaticMesh(CubeMesh.Object);
		MeshComp->SetWorldScale3D(FVector(0.45f, 0.45f, 0.35f));
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat.Succeeded())
	{
		MeshComp->SetMaterial(0, BaseMat.Object);
	}

	PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	PickupSphere->SetupAttachment(RootComponent);
	PickupSphere->SetAbsolute(false, false, true);
	PickupSphere->InitSphereRadius(110.0f);
	PickupSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AWrongBodyCarryItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWrongBodyCarryItem, bIsHeld);
	DOREPLIFETIME(AWrongBodyCarryItem, ItemName);
}

void AWrongBodyCarryItem::BeginPlay()
{
	Super::BeginPlay();
	RefreshVisualColor();
}

void AWrongBodyCarryItem::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	// Destroy item if it falls off a sky/rooftop stage so ItemSpawner respawns a fresh one
	if (HasAuthority() && !bIsHeld && GetActorLocation().Z < -600.0f)
	{
		Destroy();
	}
}

void AWrongBodyCarryItem::OnRep_ItemName()
{
	RefreshVisualColor();
}

void AWrongBodyCarryItem::RefreshVisualColor()
{
	if (!MeshComp)
	{
		return;
	}

	auto ApplyCleanSlots = [this](const FLinearColor& Primary, const FLinearColor& Secondary)
	{
		UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
		if (!BaseMat) return;
		for (int32 i = 0; i < MeshComp->GetNumMaterials(); ++i)
		{
			if (UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this))
			{
				MID->SetVectorParameterValue(TEXT("Color"), (i == 0) ? Primary : Secondary);
				MeshComp->SetMaterial(i, MID);
			}
		}
	};

	if (ItemName.Equals(TEXT("Cake"), ESearchCase::IgnoreCase))
	{
		if (UStaticMesh* CakeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/WrongBody/Meshes/Food/SM_Cake.SM_Cake")))
		{
			MeshComp->SetStaticMesh(CakeMesh);
			MeshComp->SetWorldScale3D(FVector(0.0065f));
			ApplyCleanSlots(FLinearColor(0.98f, 0.55f, 0.72f, 1.0f), FLinearColor(0.96f, 0.88f, 0.65f, 1.0f));
			return;
		}
	}
	else if (ItemName.Equals(TEXT("RawDough"), ESearchCase::IgnoreCase))
	{
		if (UStaticMesh* BowlMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/WrongBody/Meshes/Food/SM_Bowl.SM_Bowl")))
		{
			MeshComp->SetStaticMesh(BowlMesh);
			MeshComp->SetWorldScale3D(FVector(0.007f));
			ApplyCleanSlots(FLinearColor(0.96f, 0.94f, 0.88f, 1.0f), FLinearColor(0.95f, 0.78f, 0.42f, 1.0f));
			return;
		}
	}
	else if (ItemName.Equals(TEXT("Crate"), ESearchCase::IgnoreCase) || ItemName.Equals(TEXT("RawPart"), ESearchCase::IgnoreCase))
	{
		if (UStaticMesh* BoxMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/WrongBody/Meshes/Food/SM_PizzaBox.SM_PizzaBox")))
		{
			MeshComp->SetStaticMesh(BoxMesh);
			MeshComp->SetWorldScale3D(FVector(0.0045f));
			ApplyCleanSlots(FLinearColor(0.90f, 0.72f, 0.45f, 1.0f), FLinearColor(0.85f, 0.22f, 0.18f, 1.0f));
			return;
		}
	}

	FLinearColor Color(0.15f, 0.92f, 0.98f, 1.0f); // Cyan Gem/Diamond fallback
	if (ItemName.Contains(TEXT("Raw"), ESearchCase::IgnoreCase))
	{
		Color = FLinearColor(0.96f, 0.84f, 0.55f, 1.0f);
	}

	if (UMaterialInstanceDynamic* MID = MeshComp->CreateAndSetMaterialInstanceDynamic(0))
	{
		MID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void AWrongBodyCarryItem::SetHeldState(bool bNewHeld, USceneComponent* AttachTarget, const FVector& ThrowVelocity)
{
	if (!HasAuthority())
	{
		return;
	}

	bIsHeld = bNewHeld;

	if (bIsHeld && AttachTarget)
	{
		MeshComp->SetSimulatePhysics(false);
		MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		AttachToComponent(AttachTarget, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		SetActorRelativeLocation(FVector::ZeroVector);
		SetActorRelativeRotation(FRotator::ZeroRotator);
	}
	else
	{
		DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
		MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComp->SetSimulatePhysics(true);
		if (!ThrowVelocity.IsNearlyZero())
		{
			MeshComp->SetPhysicsLinearVelocity(ThrowVelocity);
		}
	}

	if (GetNetMode() != NM_DedicatedServer && GetWorld() && GetWorld()->HasBegunPlay())
	{
		if (USoundBase* ActionSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/StarterContent/Audio/Light01_Cue.Light01_Cue")))
		{
			UGameplayStatics::PlaySoundAtLocation(this, ActionSfx, GetActorLocation(), 0.35f, bIsHeld ? 1.75f : 1.15f);
		}
	}
}

void AWrongBodyCarryItem::OnRep_IsHeld()
{
	if (bIsHeld)
	{
		MeshComp->SetSimulatePhysics(false);
		MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	else
	{
		MeshComp->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		MeshComp->SetSimulatePhysics(true);
	}

	if (GetNetMode() != NM_DedicatedServer && GetWorld() && GetWorld()->HasBegunPlay())
	{
		if (USoundBase* ActionSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/StarterContent/Audio/Light01_Cue.Light01_Cue")))
		{
			UGameplayStatics::PlaySoundAtLocation(this, ActionSfx, GetActorLocation(), 0.35f, bIsHeld ? 1.75f : 1.15f);
		}
	}
}
