#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "WrongBodyStageData.generated.h"

UCLASS(BlueprintType)
class WRONGBODY_API UWrongBodyStageData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage")
	int32 StageNumber = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage")
	FText StageTitle = FText::FromString(TEXT("Chaos Kitchen"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage")
	FText StageDescription = FText::FromString(TEXT("Complete 5 restaurant orders while your bodies swap every 30 seconds!"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Stage")
	TSoftObjectPtr<UWorld> StageMap;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "1"))
	int32 TargetOrders = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "5.0"))
	float SwapInterval = 30.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "0.0"))
	float SwapInertiaDuration = 0.70f;

	/** 0 = no round time limit; >0 = countdown timer in seconds */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (ClampMin = "0.0"))
	float StageTimeLimit = 0.0f;

	virtual FPrimaryAssetId GetPrimaryAssetId() const override
	{
		return FPrimaryAssetId(TEXT("WrongBodyStage"), GetFName());
	}
};
