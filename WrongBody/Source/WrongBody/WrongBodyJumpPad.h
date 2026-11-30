#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WrongBodyJumpPad.generated.h"

class UStaticMeshComponent;
class UBoxComponent;
class USoundBase;

UCLASS()
class WRONGBODY_API AWrongBodyJumpPad : public AActor
{
	GENERATED_BODY()

public:
	AWrongBodyJumpPad();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* PadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UBoxComponent* LaunchTrigger;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|JumpPad")
	FVector LaunchVelocity = FVector(0.0f, 0.0f, 980.0f);

	UPROPERTY()
	USoundBase* LaunchSound = nullptr;

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	void OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
