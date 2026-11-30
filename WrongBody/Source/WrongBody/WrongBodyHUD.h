#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "WrongBodyHUD.generated.h"

UCLASS()
class WRONGBODY_API AWrongBodyHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;

private:
	int32 LastWarnSecond = -1;
};
