#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "WrongBodyLobbyGameMode.generated.h"

UCLASS(Config = Game)
class WRONGBODY_API AWrongBodyLobbyGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AWrongBodyLobbyGameMode();

	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void InitGameState() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;
	virtual void RestartPlayer(AController* NewPlayer) override;

	UPROPERTY(Config, EditDefaultsOnly, BlueprintReadWrite, Category = "WrongBody|Lobby")
	int32 MinPlayersToStart = 2;

	UPROPERTY(Config, EditDefaultsOnly, BlueprintReadWrite, Category = "WrongBody|Lobby")
	int32 MaxPlayers = 8;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Lobby")
	bool TryStartMatch(APlayerController* Caller, FString& OutError);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Lobby")
	void SetSelectedStageIndex(int32 NewStageIndex);

	static FTransform GetLobbySlotTransform(int32 SlotIndex);

private:
	int32 AllocateLobbySlot() const;
	TSet<int32> UsedSlots;
};
