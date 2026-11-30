#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WrongBodyCarryItem.generated.h"

class UStaticMeshComponent;
class USphereComponent;

UCLASS()
class WRONGBODY_API AWrongBodyCarryItem : public AActor
{
	GENERATED_BODY()

public:
	AWrongBodyCarryItem();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USphereComponent* PickupSphere;

	UPROPERTY(ReplicatedUsing = OnRep_ItemName, EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Item")
	FString ItemName = TEXT("Cake");

	UPROPERTY(ReplicatedUsing = OnRep_IsHeld, BlueprintReadOnly, Category = "WrongBody|Item")
	bool bIsHeld = false;

	void SetHeldState(bool bNewHeld, USceneComponent* AttachTarget, const FVector& ThrowVelocity = FVector::ZeroVector);
	void RefreshVisualColor();

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnRep_IsHeld();

	UFUNCTION()
	void OnRep_ItemName();
};
