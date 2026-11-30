#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "WrongBodyGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBodySwappedDelegate, int32, TotalSwaps);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnOrdersChangedDelegate, int32, Completed, int32, Target);

UCLASS()
class WRONGBODY_API AWrongBodyGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AWrongBodyGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Swap")
	float SwapTimeRemaining = 30.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Swap")
	float SwapInterval = 30.0f;

	UPROPERTY(ReplicatedUsing = OnRep_TotalSwaps, BlueprintReadOnly, Category = "WrongBody|Swap")
	int32 TotalSwaps = 0;

	UPROPERTY(ReplicatedUsing = OnRep_OrdersCompleted, BlueprintReadOnly, Category = "WrongBody|Orders")
	int32 OrdersCompleted = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Orders")
	int32 TargetOrders = 5;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Stage")
	int32 CurrentStage = 1;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Stage")
	bool bStageCompleted = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Stage")
	bool bStageFailed = false;

	/** 0 = unlimited; >0 = remaining seconds in stage */
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Stage")
	float StageTimeRemaining = 0.0f;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Stage")
	bool bHasStageTimeLimit = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Mode")
	bool bEnableBodySwap = true;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Mode")
	bool bEnableKitchenMissions = true;

	UPROPERTY(BlueprintAssignable, Category = "WrongBody|Events")
	FOnBodySwappedDelegate OnBodySwapped;

	UPROPERTY(BlueprintAssignable, Category = "WrongBody|Events")
	FOnOrdersChangedDelegate OnOrdersChanged;

	/** Local timestamp of last swap for HUD flash feedback */
	float LastSwapWorldTime = -100.0f;

protected:
	UFUNCTION()
	void OnRep_TotalSwaps();

	UFUNCTION()
	void OnRep_OrdersCompleted();
};
