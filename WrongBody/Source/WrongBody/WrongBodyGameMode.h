// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WrongBodyGameMode.generated.h"

UCLASS(minimalapi)
class AWrongBodyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWrongBodyGameMode();

	virtual void BeginPlay() override;
	virtual void InitGameState() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

	/** Seconds between random body swaps (overridden by StageData if present) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Swap")
	float SwapInterval = 30.0f;

	/** Duration after swap where previous owner's movement direction continues */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Swap")
	float SwapInertiaDuration = 0.70f;

	/** Number of orders required to complete the stage (overridden by StageData if present) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Orders")
	int32 TargetOrders = 5;

	/** Optional round time limit in seconds (0 = unlimited, overridden by StageData) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Stage")
	float StageTimeLimit = 0.0f;

	/** Delay before advancing to next stage after completion */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Stage")
	float NextStageDelay = 5.0f;

	/** If true and only 1 human player is present, spawn a dummy chef body so Swap works solo too */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Swap")
	bool bSpawnDummyBodyIfSolo = true;

	/** When true on Map_TropicalIsland, runs single-character free-roam mode (no swapping, no dummy bot, no Stage 1 kitchen/gas mission leftovers) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Mode")
	bool bIslandFreeRoamMode = true;

	UFUNCTION(BlueprintPure, Category = "WrongBody|Mode")
	bool IsIslandFreeRoamMode() const;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Swap")
	void PerformBodySwap();

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Orders")
	void RegisterOrderCompleted();

	/** Generates a random derangement of [0..Count-1] where OutPerm[i] != i for Count >= 2 */
	static TArray<int32> BuildSwapPermutation(int32 Count);

protected:
	void TryAdvanceStage();
	void RetryCurrentStage();
	void EnsureSoloDummyBody();

	UPROPERTY()
	class AWrongBodyCharacter* SoloDummyBody = nullptr;

	int32 NextBodySlotIndex = 0;
	FTimerHandle StageAdvanceTimer;
};
