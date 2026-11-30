#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "WrongBodyLobbyGameState.generated.h"

UCLASS()
class WRONGBODY_API AWrongBodyLobbyGameState : public AGameStateBase
{
	GENERATED_BODY()

public:
	AWrongBodyLobbyGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void AddPlayerState(APlayerState* PlayerState) override;
	virtual void RemovePlayerState(APlayerState* PlayerState) override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Lobby")
	int32 MinPlayersToStart = 2;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Lobby")
	int32 MaxPlayers = 8;

	UPROPERTY(ReplicatedUsing = OnRep_LobbyInfo, BlueprintReadOnly, Category = "WrongBody|Lobby")
	int32 SelectedStageIndex = 0;

	UPROPERTY(ReplicatedUsing = OnRep_LobbyInfo, BlueprintReadOnly, Category = "WrongBody|Lobby")
	FString LobbyCode = TEXT("WB-LAN");

	UPROPERTY(ReplicatedUsing = OnRep_LobbyStatus, BlueprintReadOnly, Category = "WrongBody|Lobby")
	FString LobbyStatusMessage;

	FSimpleMulticastDelegate OnLobbyStateChanged;
	void NotifyLobbyChanged();

protected:
	UFUNCTION()
	void OnRep_LobbyInfo();

	UFUNCTION()
	void OnRep_LobbyStatus();
};
