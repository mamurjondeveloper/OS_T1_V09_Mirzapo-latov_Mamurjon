// Copyright Epic Games, Inc. All Rights Reserved.

#include "WrongBodyGameMode.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyCharacter.h"
#include "WrongBodyGameState.h"
#include "WrongBodyPlayerState.h"
#include "WrongBodyPlayerController.h"
#include "WrongBodyGameInstance.h"
#include "WrongBodyStageData.h"
#include "WrongBodyHUD.h"
#include "WrongBodyPrepStation.h"
#include "WrongBodyOrderStation.h"
#include "WrongBodyItemSpawner.h"
#include "WrongBodyCarryItem.h"
#include "UObject/ConstructorHelpers.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/CharacterMovementComponent.h"

AWrongBodyGameMode::AWrongBodyGameMode()
{
	PrimaryActorTick.bCanEverTick = true;

	GameStateClass = AWrongBodyGameState::StaticClass();
	PlayerStateClass = AWrongBodyPlayerState::StaticClass();
	PlayerControllerClass = AWrongBodyPlayerController::StaticClass();
	HUDClass = AWrongBodyHUD::StaticClass();

	static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"));
	if (PlayerPawnBPClass.Class != nullptr)
	{
		DefaultPawnClass = PlayerPawnBPClass.Class;
	}
	else
	{
		DefaultPawnClass = AWrongBodyCharacter::StaticClass();
	}
}

bool AWrongBodyGameMode::IsIslandFreeRoamMode() const
{
	if (!bIslandFreeRoamMode || !GetWorld())
	{
		return false;
	}
	const FString PkgName = GetWorld()->GetOutermost() ? GetWorld()->GetOutermost()->GetName() : FString();
	const FString MapName = GetWorld()->GetMapName();
	return PkgName.Contains(TEXT("Map_TropicalIsland")) || MapName.Contains(TEXT("Map_TropicalIsland"));
}

void AWrongBodyGameMode::InitGameState()
{
	Super::InitGameState();

	if (AWrongBodyGameState* GS = GetGameState<AWrongBodyGameState>())
	{
		const bool bFreeRoam = IsIslandFreeRoamMode();
		GS->bEnableBodySwap = !bFreeRoam;
		GS->bEnableKitchenMissions = !bFreeRoam;
		if (bFreeRoam)
		{
			GS->SwapInterval = 0.0f;
			GS->SwapTimeRemaining = 0.0f;
			GS->TotalSwaps = 0;
			GS->TargetOrders = 0;
			GS->OrdersCompleted = 0;
			GS->bHasStageTimeLimit = false;
			GS->StageTimeRemaining = 0.0f;
		}
	}
}

void AWrongBodyGameMode::BeginPlay()
{
	Super::BeginPlay();

	const bool bFreeRoam = IsIslandFreeRoamMode();
	int32 StageNum = 1;
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		const FString CurrentPkg = GetWorld() ? GetWorld()->GetOutermost()->GetName() : FString();
		for (int32 i = 0; i < GI->StageList.Num(); ++i)
		{
			if (GI->StageList[i] && !GI->StageList[i]->StageMap.IsNull() && GI->StageList[i]->StageMap.GetLongPackageName().Equals(CurrentPkg, ESearchCase::IgnoreCase))
			{
				GI->CurrentStageIndex = i;
				break;
			}
		}

		if (const UWrongBodyStageData* StageData = GI->GetCurrentStageData())
		{
			StageNum = StageData->StageNumber;
			SwapInterval = StageData->SwapInterval;
			SwapInertiaDuration = StageData->SwapInertiaDuration;
			TargetOrders = StageData->TargetOrders;
			StageTimeLimit = StageData->StageTimeLimit;
		}
	}

	if (AWrongBodyGameState* GS = GetGameState<AWrongBodyGameState>())
	{
		GS->CurrentStage = StageNum;
		GS->bEnableBodySwap = !bFreeRoam;
		GS->bEnableKitchenMissions = !bFreeRoam;

		if (bFreeRoam)
		{
			GS->SwapInterval = 0.0f;
			GS->SwapTimeRemaining = 0.0f;
			GS->TotalSwaps = 0;
			GS->TargetOrders = 0;
			GS->OrdersCompleted = 0;
			GS->bHasStageTimeLimit = false;
			GS->StageTimeRemaining = 0.0f;
		}
		else
		{
			SwapInterval = FMath::RandRange(18.0f, 44.0f);
			GS->SwapInterval = SwapInterval;
			GS->SwapTimeRemaining = SwapInterval;
			GS->TargetOrders = TargetOrders;
			GS->bHasStageTimeLimit = (StageTimeLimit > 0.0f);
			GS->StageTimeRemaining = StageTimeLimit;
		}
	}

	if (bFreeRoam && GetWorld())
	{
		for (TActorIterator<AWrongBodyPrepStation> It(GetWorld()); It; ++It)
		{
			if (IsValid(*It)) { It->Destroy(); }
		}
		for (TActorIterator<AWrongBodyOrderStation> It(GetWorld()); It; ++It)
		{
			if (IsValid(*It)) { It->Destroy(); }
		}
		for (TActorIterator<AWrongBodyItemSpawner> It(GetWorld()); It; ++It)
		{
			if (IsValid(*It)) { It->Destroy(); }
		}
		for (TActorIterator<AWrongBodyCarryItem> It(GetWorld()); It; ++It)
		{
			if (IsValid(*It)) { It->Destroy(); }
		}
	}
}

void AWrongBodyGameMode::RestartPlayer(AController* NewPlayer)
{
	Super::RestartPlayer(NewPlayer);

	if (NewPlayer)
	{
		if (AWrongBodyCharacter* Char = Cast<AWrongBodyCharacter>(NewPlayer->GetPawn()))
		{
			FName ChosenId = FWrongBodyCastV3Catalog::GetDefaultId();
			bool bHasPSSelection = false;
			if (const AWrongBodyPlayerState* WBPS = NewPlayer->GetPlayerState<AWrongBodyPlayerState>())
			{
				if (FWrongBodyCastV3Catalog::IsValidId(WBPS->SelectedCharacterId))
				{
					ChosenId = WBPS->SelectedCharacterId;
					bHasPSSelection = true;
				}
			}
			if (!bHasPSSelection && NewPlayer->IsLocalController())
			{
				if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
				{
					if (FWrongBodyCastV3Catalog::IsValidId(GI->SelectedCharacterId))
					{
						ChosenId = GI->SelectedCharacterId;
					}
				}
			}
			Char->SetSelectedCastV3Character(ChosenId);
			FWrongBodyCustomizationData ChosenCustom = FWrongBodyCastV3Catalog::MakeDefaultCustomization(ChosenId);
			if (const AWrongBodyPlayerState* WBPS = NewPlayer->GetPlayerState<AWrongBodyPlayerState>())
			{
				if (WBPS->CustomizationData.CharacterId == ChosenId)
				{
					ChosenCustom = WBPS->CustomizationData;
				}
			}
			else if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
			{
				ChosenCustom = GI->GetCustomizationForCharacter(ChosenId);
			}
			Char->SetCastV3Customization(ChosenCustom);
			Char->SetBodyIdentity(NextBodySlotIndex++);
		}
		if (!IsIslandFreeRoamMode() && bSpawnDummyBodyIfSolo && GetNumPlayers() == 1)
		{
			EnsureSoloDummyBody();
		}
	}
}

void AWrongBodyGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	AWrongBodyGameState* GS = GetGameState<AWrongBodyGameState>();
	if (!GS || GS->bStageCompleted || GS->bStageFailed || IsIslandFreeRoamMode())
	{
		return;
	}

	if (GS->bEnableKitchenMissions && GS->bHasStageTimeLimit)
	{
		GS->StageTimeRemaining -= DeltaSeconds;
		if (GS->StageTimeRemaining <= 0.0f)
		{
			GS->StageTimeRemaining = 0.0f;
			GS->bStageFailed = true;
			GetWorld()->GetTimerManager().SetTimer(StageAdvanceTimer, this, &AWrongBodyGameMode::RetryCurrentStage, 4.0f, false);
			return;
		}
	}

	if (!GS->bEnableBodySwap)
	{
		return;
	}

	// Solo NPC Bot gentle roaming when swap mode is enabled
	if (SoloDummyBody && IsValid(SoloDummyBody) && !Cast<APlayerController>(SoloDummyBody->GetController()))
	{
		const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		const float Angle = FMath::Fmod(T * 0.35f, 2.0f * PI);
		const FVector WanderDir(FMath::Cos(Angle), FMath::Sin(Angle), 0.0f);
		SoloDummyBody->AddMovementInput(WanderDir, 0.45f);
	}

	GS->SwapTimeRemaining -= DeltaSeconds;
	if (GS->SwapTimeRemaining <= 0.0f)
	{
		SwapInterval = FMath::RandRange(18.0f, 44.0f);
		GS->SwapInterval = SwapInterval;
		GS->SwapTimeRemaining = SwapInterval;
		PerformBodySwap();
	}
}

AActor* AWrongBodyGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	if (AActor* Chosen = Super::ChoosePlayerStart_Implementation(Player))
	{
		return Chosen;
	}
	for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
	{
		if (IsValid(*It))
		{
			return *It;
		}
	}
	return nullptr;
}

void AWrongBodyGameMode::EnsureSoloDummyBody()
{
	if (IsIslandFreeRoamMode() || !bSpawnDummyBodyIfSolo || (SoloDummyBody && IsValid(SoloDummyBody)))
	{
		return;
	}

	UClass* CharClass = DefaultPawnClass ? *DefaultPawnClass : AWrongBodyCharacter::StaticClass();
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

	FVector SpawnLoc(7650.0f, 21100.0f, 260.0f);
	AActor* StartSpot = ChoosePlayerStart(nullptr);
	if (!StartSpot)
	{
		for (TActorIterator<APlayerStart> It(GetWorld()); It; ++It)
		{
			if (IsValid(*It))
			{
				StartSpot = *It;
				break;
			}
		}
	}
	if (StartSpot)
	{
		SpawnLoc = StartSpot->GetActorLocation() + FVector(-340.0f, 210.0f, 60.0f);
	}

	if (UWorld* World = GetWorld())
	{
		FHitResult Hit;
		FCollisionQueryParams QParams(SCENE_QUERY_STAT(SoloDummySpawn), false);
		const FVector TraceStart(SpawnLoc.X, SpawnLoc.Y, SpawnLoc.Z + 1200.0f);
		const FVector TraceEnd(SpawnLoc.X, SpawnLoc.Y, SpawnLoc.Z - 1200.0f);
		if (World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECC_WorldStatic, QParams))
		{
			SpawnLoc.Z = FMath::Max(Hit.ImpactPoint.Z + 104.0f, 110.0f);
		}
	}

	if (AWrongBodyCharacter* Dummy = GetWorld()->SpawnActor<AWrongBodyCharacter>(CharClass, SpawnLoc, FRotator::ZeroRotator, Params))
	{
		Dummy->SetBodyIdentity(NextBodySlotIndex++);
		SoloDummyBody = Dummy;
	}
}

void AWrongBodyGameMode::PerformBodySwap()
{
	if (IsIslandFreeRoamMode())
	{
		return;
	}
	if (const AWrongBodyGameState* GS = GetGameState<AWrongBodyGameState>())
	{
		if (!GS->bEnableBodySwap)
		{
			return;
		}
	}

	struct FSwapSnapshot
	{
		APlayerController* Controller = nullptr;
		AWrongBodyCharacter* Character = nullptr;
		FVector Velocity = FVector::ZeroVector;
		EMovementMode MovementMode = MOVE_Walking;
		FVector MoveDir = FVector::ZeroVector;
	};

	TArray<FSwapSnapshot> Participants;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		AWrongBodyCharacter* Char = PC ? Cast<AWrongBodyCharacter>(PC->GetPawn()) : nullptr;
		if (PC && Char)
		{
			FSwapSnapshot Snap;
			Snap.Controller = PC;
			Snap.Character = Char;
			Char->CapturePreSwapState(Snap.Velocity, Snap.MovementMode, Snap.MoveDir);
			Participants.Add(Snap);
		}
	}

	const int32 N = Participants.Num();
	if (N == 1)
	{
		EnsureSoloDummyBody();
		if (SoloDummyBody && IsValid(SoloDummyBody))
		{
			APlayerController* PC = Participants[0].Controller;
			AWrongBodyCharacter* OldBody = Participants[0].Character;

			FVector DummyVel;
			EMovementMode DummyMode;
			FVector DummyDir;
			SoloDummyBody->CapturePreSwapState(DummyVel, DummyMode, DummyDir);

			PC->UnPossess();
			PC->Possess(SoloDummyBody);
			SoloDummyBody->ApplyPostSwapState(DummyVel, DummyMode, DummyDir, SwapInertiaDuration);
			SoloDummyBody->ClientOnBodySwapped(DummyVel, DummyMode, DummyDir, SwapInertiaDuration);

			// Old body becomes the new dummy body waiting at its last position
			OldBody->ApplyPostSwapState(Participants[0].Velocity, Participants[0].MovementMode, Participants[0].MoveDir, SwapInertiaDuration);
			SoloDummyBody = OldBody;

			if (AWrongBodyPlayerState* PS = PC->GetPlayerState<AWrongBodyPlayerState>())
			{
				PS->TimesSwapped++;
			}
			if (AWrongBodyGameState* GS = GetGameState<AWrongBodyGameState>())
			{
				GS->TotalSwaps++;
				GS->LastSwapWorldTime = GetWorld()->GetTimeSeconds();
			}
		}
		return;
	}

	if (N < 2)
	{
		return;
	}

	const TArray<int32> Perm = BuildSwapPermutation(N);

	// Unpossess all first so no controller collisions occur during Possess
	for (const FSwapSnapshot& Snap : Participants)
	{
		Snap.Controller->UnPossess();
	}

	// Possess newly assigned bodies and preserve momentum & ongoing movement
	for (int32 i = 0; i < N; ++i)
	{
		APlayerController* PC = Participants[i].Controller;
		const FSwapSnapshot& TargetSnap = Participants[Perm[i]];

		PC->Possess(TargetSnap.Character);
		TargetSnap.Character->ApplyPostSwapState(TargetSnap.Velocity, TargetSnap.MovementMode, TargetSnap.MoveDir, SwapInertiaDuration);
		TargetSnap.Character->ClientOnBodySwapped(TargetSnap.Velocity, TargetSnap.MovementMode, TargetSnap.MoveDir, SwapInertiaDuration);

		if (AWrongBodyPlayerState* PS = PC->GetPlayerState<AWrongBodyPlayerState>())
		{
			PS->TimesSwapped++;
		}
	}

	if (AWrongBodyGameState* GS = GetGameState<AWrongBodyGameState>())
	{
		GS->TotalSwaps++;
		GS->LastSwapWorldTime = GetWorld()->GetTimeSeconds();
	}
}

void AWrongBodyGameMode::RegisterOrderCompleted()
{
	if (IsIslandFreeRoamMode())
	{
		return;
	}
	if (AWrongBodyGameState* GS = GetGameState<AWrongBodyGameState>())
	{
		if (!GS->bEnableKitchenMissions || GS->bStageCompleted)
		{
			return;
		}

		GS->OrdersCompleted++;
		if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			GI->AddCoins(50);
		}
		if (GS->OrdersCompleted >= GS->TargetOrders)
		{
			GS->bStageCompleted = true;
			if (GetWorld())
			{
				GetWorld()->GetTimerManager().SetTimer(StageAdvanceTimer, this, &AWrongBodyGameMode::TryAdvanceStage, NextStageDelay, false);
			}
		}
	}
}

void AWrongBodyGameMode::TryAdvanceStage()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (GI->AdvanceToNextStage())
		{
			return;
		}
		GI->CurrentStageIndex = 0;
	}
	if (GetWorld())
	{
		GetWorld()->ServerTravel(TEXT("/Game/WrongBody/Maps/Map_MainMenu"));
	}
}

void AWrongBodyGameMode::RetryCurrentStage()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (!GI->TravelToStage(GI->CurrentStageIndex) && GetWorld())
		{
			GetWorld()->ServerTravel(GetWorld()->GetOutermost()->GetName() + TEXT("?listen"));
		}
	}
}

TArray<int32> AWrongBodyGameMode::BuildSwapPermutation(int32 Count)
{
	TArray<int32> Perm;
	if (Count <= 0)
	{
		return Perm;
	}

	Perm.SetNum(Count);
	for (int32 i = 0; i < Count; ++i)
	{
		Perm[i] = i;
	}

	if (Count < 2)
	{
		return Perm;
	}

	for (int32 i = Count - 1; i > 0; --i)
	{
		const int32 j = FMath::RandRange(0, i);
		Swap(Perm[i], Perm[j]);
	}

	for (int32 i = 0; i < Count; ++i)
	{
		if (Perm[i] == i)
		{
			const int32 Other = (i + 1) % Count;
			Swap(Perm[i], Perm[Other]);
		}
	}

	return Perm;
}
