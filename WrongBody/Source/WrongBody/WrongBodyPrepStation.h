#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WrongBodyPrepStation.generated.h"

class UStaticMeshComponent;
class UBoxComponent;
class UTextRenderComponent;
class UPointLightComponent;
class AWrongBodyCarryItem;

UCLASS()
class WRONGBODY_API AWrongBodyPrepStation : public AActor
{
	GENERATED_BODY()

public:
	AWrongBodyPrepStation();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* StationMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* InteractBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UTextRenderComponent* StatusText;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UPointLightComponent* BurnerLight;

	/** Item name accepted for cooking/prepping (empty = any item) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Prep")
	FString InputItemName = TEXT("RawDough");

	/** Resulting item name after prep completes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Prep")
	FString OutputItemName = TEXT("Cake");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Prep", meta = (ClampMin = "0.5"))
	float PrepDuration = 3.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Prep")
	bool bIsPrepping = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Prep")
	float PrepProgress = 0.0f;

	/** Server-side: starts prepping the given item and destroys the input item */
	bool StartPrep(AWrongBodyCarryItem* InputItem);

protected:
	virtual void BeginPlay() override;
	void FinishPrep();

	UFUNCTION()
	void OnPrepOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UPROPERTY()
	class UMaterialInstanceDynamic* CachedMID = nullptr;

	bool bLastPreppingVisual = false;
};
