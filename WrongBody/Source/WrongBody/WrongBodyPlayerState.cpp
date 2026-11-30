#include "WrongBodyPlayerState.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyCharacter.h"
#include "WrongBodyLobbyGameState.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"

AWrongBodyPlayerState::AWrongBodyPlayerState()
{
	bReplicates = true;
}

void AWrongBodyPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AWrongBodyPlayerState, OrdersDeliveredCount);
	DOREPLIFETIME(AWrongBodyPlayerState, TimesSwapped);
	DOREPLIFETIME(AWrongBodyPlayerState, bIsReadyInLobby);
	DOREPLIFETIME(AWrongBodyPlayerState, bIsHost);
	DOREPLIFETIME(AWrongBodyPlayerState, LobbySlotIndex);
	DOREPLIFETIME(AWrongBodyPlayerState, LobbyDisplayName);
	DOREPLIFETIME(AWrongBodyPlayerState, SelectedCharacterId);
	DOREPLIFETIME(AWrongBodyPlayerState, CustomizationData);
}

void AWrongBodyPlayerState::SetReadyInLobby(bool bNewReady)
{
	if (HasAuthority())
	{
		ServerSetReadyInLobby_Implementation(bNewReady);
	}
	else
	{
		bIsReadyInLobby = bNewReady;
		ServerSetReadyInLobby(bNewReady);
	}
}

void AWrongBodyPlayerState::ServerSetReadyInLobby_Implementation(bool bNewReady)
{
	bIsReadyInLobby = bNewReady;
	OnRep_IsReadyInLobby();
}

void AWrongBodyPlayerState::OnRep_IsReadyInLobby()
{
	if (AWrongBodyLobbyGameState* LGS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyLobbyGameState>() : nullptr)
	{
		LGS->NotifyLobbyChanged();
	}
}

void AWrongBodyPlayerState::OnRep_LobbyInfo()
{
	if (AWrongBodyLobbyGameState* LGS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyLobbyGameState>() : nullptr)
	{
		LGS->NotifyLobbyChanged();
	}
}

FString AWrongBodyPlayerState::GetLobbyDisplayName() const
{
	if (!LobbyDisplayName.IsEmpty())
	{
		return LobbyDisplayName;
	}
	return GetPlayerName();
}

void AWrongBodyPlayerState::SetLobbyProfile(const FString& InDisplayName, FName InCharacterId, const FWrongBodyCustomizationData& InCustomization)
{
	FWrongBodyCustomizationData CleanCustom = InCustomization;
	CleanCustom.CharacterId = FWrongBodyCastV3Catalog::IsValidId(InCharacterId) ? InCharacterId : FWrongBodyCastV3Catalog::GetDefaultId();
	FWrongBodyCastV3Catalog::SanitizeCustomization(CleanCustom);
	const FString CleanName = InDisplayName.TrimStartAndEnd().Left(16);

	if (HasAuthority())
	{
		ServerSetLobbyProfile_Implementation(CleanName, CleanCustom.CharacterId, CleanCustom);
	}
	else
	{
		LobbyDisplayName = CleanName;
		SelectedCharacterId = CleanCustom.CharacterId;
		CustomizationData = CleanCustom;
		ServerSetLobbyProfile(CleanName, CleanCustom.CharacterId, CleanCustom);
	}
}

void AWrongBodyPlayerState::ServerSetLobbyProfile_Implementation(const FString& InDisplayName, FName InCharacterId, const FWrongBodyCustomizationData& InCustomization)
{
	FWrongBodyCustomizationData CleanCustom = InCustomization;
	CleanCustom.CharacterId = FWrongBodyCastV3Catalog::IsValidId(InCharacterId) ? InCharacterId : FWrongBodyCastV3Catalog::GetDefaultId();
	FWrongBodyCastV3Catalog::SanitizeCustomization(CleanCustom);

	const FString CleanName = InDisplayName.TrimStartAndEnd().Left(16);
	if (!CleanName.IsEmpty())
	{
		LobbyDisplayName = CleanName;
		SetPlayerName(CleanName);
	}
	SelectedCharacterId = CleanCustom.CharacterId;
	CustomizationData = CleanCustom;

	OnRep_LobbyInfo();
	OnRep_SelectedCharacterId();
	OnRep_CustomizationData();
}

void AWrongBodyPlayerState::SetSelectedCharacterId(FName NewCharacterId)
{
	if (!FWrongBodyCastV3Catalog::IsValidId(NewCharacterId))
	{
		return;
	}
	SelectedCharacterId = NewCharacterId;
	ServerSetSelectedCharacterId(NewCharacterId);
}

void AWrongBodyPlayerState::ServerSetSelectedCharacterId_Implementation(FName NewCharacterId)
{
	if (!FWrongBodyCastV3Catalog::IsValidId(NewCharacterId))
	{
		return;
	}
	SelectedCharacterId = NewCharacterId;
	OnRep_SelectedCharacterId();
}

void AWrongBodyPlayerState::OnRep_SelectedCharacterId()
{
	if (AWrongBodyCharacter* Char = Cast<AWrongBodyCharacter>(GetPawn()))
	{
		Char->SetSelectedCastV3Character(SelectedCharacterId);
	}
	if (AWrongBodyLobbyGameState* LGS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyLobbyGameState>() : nullptr)
	{
		LGS->NotifyLobbyChanged();
	}
}

void AWrongBodyPlayerState::SetCustomizationData(const FWrongBodyCustomizationData& NewData)
{
	FWrongBodyCustomizationData Clean = NewData;
	FWrongBodyCastV3Catalog::SanitizeCustomization(Clean);
	CustomizationData = Clean;
	if (HasAuthority())
	{
		OnRep_CustomizationData();
	}
	else
	{
		ServerSetCustomizationData(Clean);
	}
}

void AWrongBodyPlayerState::ServerSetCustomizationData_Implementation(const FWrongBodyCustomizationData& NewData)
{
	// Server-authoritative validation: clamp/sanitize every ID and never trust client asset paths
	FWrongBodyCustomizationData Clean = NewData;
	FWrongBodyCastV3Catalog::SanitizeCustomization(Clean);
	SelectedCharacterId = Clean.CharacterId;
	CustomizationData = Clean;
	OnRep_SelectedCharacterId();
	OnRep_CustomizationData();
}

void AWrongBodyPlayerState::OnRep_CustomizationData()
{
	if (AWrongBodyCharacter* Char = Cast<AWrongBodyCharacter>(GetPawn()))
	{
		Char->SetCastV3Customization(CustomizationData);
	}
	if (AWrongBodyLobbyGameState* LGS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyLobbyGameState>() : nullptr)
	{
		LGS->NotifyLobbyChanged();
	}
}
