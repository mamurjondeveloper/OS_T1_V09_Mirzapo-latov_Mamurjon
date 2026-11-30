#include "WrongBodyLobbyGameState.h"
#include "Net/UnrealNetwork.h"

AWrongBodyLobbyGameState::AWrongBodyLobbyGameState()
{
	bReplicates = true;
}

void AWrongBodyLobbyGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AWrongBodyLobbyGameState, MinPlayersToStart);
	DOREPLIFETIME(AWrongBodyLobbyGameState, MaxPlayers);
	DOREPLIFETIME(AWrongBodyLobbyGameState, SelectedStageIndex);
	DOREPLIFETIME(AWrongBodyLobbyGameState, LobbyCode);
	DOREPLIFETIME(AWrongBodyLobbyGameState, LobbyStatusMessage);
}

void AWrongBodyLobbyGameState::AddPlayerState(APlayerState* PlayerState)
{
	Super::AddPlayerState(PlayerState);
	NotifyLobbyChanged();
}

void AWrongBodyLobbyGameState::RemovePlayerState(APlayerState* PlayerState)
{
	Super::RemovePlayerState(PlayerState);
	NotifyLobbyChanged();
}

void AWrongBodyLobbyGameState::NotifyLobbyChanged()
{
	OnLobbyStateChanged.Broadcast();
}

void AWrongBodyLobbyGameState::OnRep_LobbyInfo()
{
	NotifyLobbyChanged();
}

void AWrongBodyLobbyGameState::OnRep_LobbyStatus()
{
	NotifyLobbyChanged();
}
