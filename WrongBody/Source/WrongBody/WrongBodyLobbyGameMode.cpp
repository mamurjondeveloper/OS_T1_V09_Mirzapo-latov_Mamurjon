#include "WrongBodyLobbyGameMode.h"
#include "WrongBodyLobbyGameState.h"
#include "WrongBodyPlayerState.h"
#include "WrongBodyPlayerController.h"
#include "WrongBodyCharacter.h"
#include "WrongBodyGameInstance.h"
#include "WrongBodyCastV3Catalog.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

AWrongBodyLobbyGameMode::AWrongBodyLobbyGameMode()
{
	DefaultPawnClass = AWrongBodyCharacter::StaticClass();
	PlayerStateClass = AWrongBodyPlayerState::StaticClass();
	GameStateClass = AWrongBodyLobbyGameState::StaticClass();
	PlayerControllerClass = AWrongBodyPlayerController::StaticClass();
	bUseSeamlessTravel = false;
}

void AWrongBodyLobbyGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);

	int32 CmdMin = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("LobbyMinPlayers="), CmdMin) && CmdMin >= 1)
	{
		MinPlayersToStart = FMath::Clamp(CmdMin, 1, 8);
	}
	int32 CmdMax = 0;
	if (FParse::Value(FCommandLine::Get(), TEXT("LobbyMaxPlayers="), CmdMax) && CmdMax >= MinPlayersToStart)
	{
		MaxPlayers = FMath::Clamp(CmdMax, MinPlayersToStart, 8);
	}
}

void AWrongBodyLobbyGameMode::InitGameState()
{
	Super::InitGameState();
	if (AWrongBodyLobbyGameState* LGS = GetGameState<AWrongBodyLobbyGameState>())
	{
		LGS->MinPlayersToStart = MinPlayersToStart;
		LGS->MaxPlayers = MaxPlayers;
		if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			LGS->SelectedStageIndex = GI->CurrentStageIndex;
			LGS->LobbyCode = GI->bPendingIsLAN ? TEXT("LAN-LOBBY") : TEXT("STEAM-LOBBY");
		}
		LGS->LobbyStatusMessage = TEXT("Waiting for players to ready up...");
	}
}

int32 AWrongBodyLobbyGameMode::AllocateLobbySlot() const
{
	for (int32 i = 0; i < 8; ++i)
	{
		if (!UsedSlots.Contains(i))
		{
			return i;
		}
	}
	return 0;
}

FTransform AWrongBodyLobbyGameMode::GetLobbySlotTransform(int32 SlotIndex)
{
	const int32 Clamped = FMath::Clamp(SlotIndex, 0, 7);
	const int32 SignedIdx = (Clamped % 2 == 0) ? -(Clamped / 2) : ((Clamped + 1) / 2);
	const float Y = static_cast<float>(SignedIdx) * 110.0f + 85.0f; // Shifted +Y right of left player-list panel
	const float X = -FMath::Abs(static_cast<float>(SignedIdx)) * 22.0f;
	// Capsule half-height 90 + pedestal top ~25
	return FTransform(FRotator::ZeroRotator, FVector(X, Y, 115.0f));
}

void AWrongBodyLobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (AWrongBodyPlayerState* PS = NewPlayer ? NewPlayer->GetPlayerState<AWrongBodyPlayerState>() : nullptr)
	{
		const int32 Slot = AllocateLobbySlot();
		UsedSlots.Add(Slot);
		PS->LobbySlotIndex = Slot;
		PS->bIsHost = NewPlayer->IsLocalController();
		PS->bIsReadyInLobby = PS->bIsHost;
		if (PS->LobbyDisplayName.IsEmpty())
		{
			PS->LobbyDisplayName = FString::Printf(TEXT("Chef %d"), Slot + 1);
		}
	}

	if (AWrongBodyLobbyGameState* LGS = GetGameState<AWrongBodyLobbyGameState>())
	{
		LGS->NotifyLobbyChanged();
	}
}

void AWrongBodyLobbyGameMode::Logout(AController* Exiting)
{
	if (const AWrongBodyPlayerState* PS = Exiting ? Exiting->GetPlayerState<AWrongBodyPlayerState>() : nullptr)
	{
		UsedSlots.Remove(PS->LobbySlotIndex);
	}

	Super::Logout(Exiting);

	if (AWrongBodyLobbyGameState* LGS = GetGameState<AWrongBodyLobbyGameState>())
	{
		LGS->LobbyStatusMessage = TEXT("A player left the lobby.");
		LGS->NotifyLobbyChanged();
	}
}

void AWrongBodyLobbyGameMode::RestartPlayer(AController* NewPlayer)
{
	if (!NewPlayer) return;

	int32 Slot = 0;
	if (const AWrongBodyPlayerState* PS = NewPlayer->GetPlayerState<AWrongBodyPlayerState>())
	{
		Slot = PS->LobbySlotIndex;
	}

	const FTransform SpawnTF = GetLobbySlotTransform(Slot);
	APawn* NewPawn = SpawnDefaultPawnAtTransform(NewPlayer, SpawnTF);
	if (NewPawn)
	{
		NewPlayer->SetPawn(NewPawn);
		NewPlayer->Possess(NewPawn);

		if (AWrongBodyCharacter* Char = Cast<AWrongBodyCharacter>(NewPawn))
		{
			FName ChosenId = FWrongBodyCastV3Catalog::GetDefaultId();
			FWrongBodyCustomizationData ChosenCustom = FWrongBodyCastV3Catalog::MakeDefaultCustomization(ChosenId);
			if (const AWrongBodyPlayerState* PS = NewPlayer->GetPlayerState<AWrongBodyPlayerState>())
			{
				if (FWrongBodyCastV3Catalog::IsValidId(PS->SelectedCharacterId))
				{
					ChosenId = PS->SelectedCharacterId;
				}
				if (PS->CustomizationData.CharacterId == ChosenId)
				{
					ChosenCustom = PS->CustomizationData;
				}
			}
			Char->SetSelectedCastV3Character(ChosenId);
			Char->SetCastV3Customization(ChosenCustom);
			if (UCharacterMovementComponent* Move = Char->GetCharacterMovement())
			{
				Move->DisableMovement();
				Move->StopMovementImmediately();
			}
		}
	}
}

void AWrongBodyLobbyGameMode::SetSelectedStageIndex(int32 NewStageIndex)
{
	if (AWrongBodyLobbyGameState* LGS = GetGameState<AWrongBodyLobbyGameState>())
	{
		LGS->SelectedStageIndex = FMath::Clamp(NewStageIndex, 0, 3);
		LGS->NotifyLobbyChanged();
	}
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->CurrentStageIndex = FMath::Clamp(NewStageIndex, 0, 3);
	}
}

bool AWrongBodyLobbyGameMode::TryStartMatch(APlayerController* Caller, FString& OutError)
{
	AWrongBodyLobbyGameState* LGS = GetGameState<AWrongBodyLobbyGameState>();
	if (!LGS)
	{
		OutError = TEXT("Lobby state unavailable.");
		return false;
	}

	const AWrongBodyPlayerState* CallerPS = Caller ? Caller->GetPlayerState<AWrongBodyPlayerState>() : nullptr;
	const bool bIsHost = Caller && (Caller->IsLocalController() || (CallerPS && CallerPS->bIsHost));
	if (!bIsHost)
	{
		OutError = TEXT("Only the Host can start the match!");
		LGS->LobbyStatusMessage = OutError;
		LGS->NotifyLobbyChanged();
		return false;
	}

	const int32 NumPlayers = LGS->PlayerArray.Num();
	if (NumPlayers < LGS->MinPlayersToStart)
	{
		OutError = FString::Printf(TEXT("Need at least %d players to start (%d/%d)."), LGS->MinPlayersToStart, NumPlayers, LGS->MinPlayersToStart);
		LGS->LobbyStatusMessage = OutError;
		LGS->NotifyLobbyChanged();
		return false;
	}

	for (APlayerState* BasePS : LGS->PlayerArray)
	{
		const AWrongBodyPlayerState* WBPS = Cast<AWrongBodyPlayerState>(BasePS);
		if (!WBPS || !WBPS->bIsReadyInLobby)
		{
			const FString Name = WBPS ? WBPS->GetLobbyDisplayName() : TEXT("A player");
			OutError = FString::Printf(TEXT("%s is not ready yet!"), *Name);
			LGS->LobbyStatusMessage = OutError;
			LGS->NotifyLobbyChanged();
			return false;
		}
	}

	UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>();
	if (GI && GI->TravelToStage(LGS->SelectedStageIndex))
	{
		LGS->LobbyStatusMessage = TEXT("Starting match...");
		return true;
	}

	const bool bTraveled = GetWorld()->ServerTravel(TEXT("/Game/WrongBody/Maps/Map_Stage1_Kitchen?listen"));
	if (!bTraveled)
	{
		OutError = TEXT("Failed to travel to gameplay map.");
	}
	return bTraveled;
}
