#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WrongBodyOrderStation.generated.h"

class UStaticMeshComponent;
class UBoxComponent;
class UTextRenderComponent;
class USoundBase;
class AWrongBodyCarryItem;

UCLASS()
class WRONGBODY_API AWrongBodyOrderStation : public AActor
{
	GENERATED_BODY()

public:
	AWrongBodyOrderStation();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* StationMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* DeliveryBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UTextRenderComponent* StationLabel;

	UPROPERTY()
	USoundBase* DeliverSound = nullptr;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnDeliveryOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayDeliverSound();

public:

	/** Optional filter: if non-empty, only items matching this name count */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Orders")
	FString RequiredItemName;

	/** Server-side delivery handler */
	bool DeliverItem(AWrongBodyCarryItem* Item);
};
