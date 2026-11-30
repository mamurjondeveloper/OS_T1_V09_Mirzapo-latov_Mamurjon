#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WrongBodyItemSpawner.generated.h"

class UStaticMeshComponent;
class USceneComponent;
class AWrongBodyCarryItem;

UCLASS()
class WRONGBODY_API AWrongBodyItemSpawner : public AActor
{
	GENERATED_BODY()

public:
	AWrongBodyItemSpawner();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SpawnPoint;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Spawner")
	TSubclassOf<AWrongBodyCarryItem> ItemClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Spawner")
	FString SpawnItemName = TEXT("Cake");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Spawner", meta = (ClampMin = "0.2"))
	float RespawnDelay = 2.0f;

protected:
	virtual void BeginPlay() override;

	void SpawnItem();

	UFUNCTION()
	void OnActiveItemDestroyed(AActor* DestroyedActor);

	UPROPERTY()
	AWrongBodyCarryItem* ActiveItem = nullptr;

	FTimerHandle RespawnTimerHandle;
};
