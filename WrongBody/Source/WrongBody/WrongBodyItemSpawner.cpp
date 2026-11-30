#include "WrongBodyItemSpawner.h"
#include "WrongBodyCarryItem.h"
#include "WrongBodyGameState.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

AWrongBodyItemSpawner::AWrongBodyItemSpawner()
{
	bReplicates = false;

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	RootComponent = PadMesh;
	PadMesh->SetCollisionProfileName(TEXT("BlockAll"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		PadMesh->SetStaticMesh(CylinderMesh.Object);
		PadMesh->SetWorldScale3D(FVector(1.0f, 1.0f, 0.12f));
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat.Succeeded())
	{
		PadMesh->SetMaterial(0, BaseMat.Object);
	}

	SpawnPoint = CreateDefaultSubobject<USceneComponent>(TEXT("SpawnPoint"));
	SpawnPoint->SetupAttachment(RootComponent);
	SpawnPoint->SetAbsolute(false, false, true);
	SpawnPoint->SetRelativeLocation(FVector(0.0f, 0.0f, 500.0f));
}

void AWrongBodyItemSpawner::BeginPlay()
{
	Super::BeginPlay();

	if (const AWrongBodyGameState* GS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyGameState>() : nullptr)
	{
		if (!GS->bEnableKitchenMissions)
		{
			SetActorHiddenInGame(true);
			SetActorEnableCollision(false);
			return;
		}
	}

	if (PadMesh)
	{
		if (UMaterialInstanceDynamic* MID = PadMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.98f, 0.78f, 0.12f, 1.0f));
		}
	}

	if (HasAuthority())
	{
		SpawnItem();
	}
}

void AWrongBodyItemSpawner::SpawnItem()
{
	if (const AWrongBodyGameState* GS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyGameState>() : nullptr)
	{
		if (!GS->bEnableKitchenMissions)
		{
			return;
		}
	}
	if (!HasAuthority() || !GetWorld())
	{
		return;
	}

	if (ActiveItem && IsValid(ActiveItem))
	{
		return;
	}

	UClass* ClassToSpawn = ItemClass ? *ItemClass : AWrongBodyCarryItem::StaticClass();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	ActiveItem = GetWorld()->SpawnActor<AWrongBodyCarryItem>(
		ClassToSpawn,
		SpawnPoint->GetComponentLocation(),
		SpawnPoint->GetComponentRotation(),
		Params
	);

	if (ActiveItem)
	{
		ActiveItem->ItemName = SpawnItemName;
		ActiveItem->RefreshVisualColor();
		ActiveItem->OnDestroyed.AddDynamic(this, &AWrongBodyItemSpawner::OnActiveItemDestroyed);
	}
}

void AWrongBodyItemSpawner::OnActiveItemDestroyed(AActor* DestroyedActor)
{
	if (DestroyedActor == ActiveItem)
	{
		ActiveItem = nullptr;
		if (GetWorld())
		{
			GetWorld()->GetTimerManager().SetTimer(RespawnTimerHandle, this, &AWrongBodyItemSpawner::SpawnItem, RespawnDelay, false);
		}
	}
}
