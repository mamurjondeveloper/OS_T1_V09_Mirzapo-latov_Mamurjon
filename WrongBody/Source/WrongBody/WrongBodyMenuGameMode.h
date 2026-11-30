#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WrongBodyMenuGameMode.generated.h"

class UWrongBodyMainMenuWidget;

UCLASS()
class WRONGBODY_API AWrongBodyMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWrongBodyMenuGameMode();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|UI")
	TSubclassOf<UWrongBodyMainMenuWidget> MenuWidgetClass;

protected:
	virtual void BeginPlay() override;
};
