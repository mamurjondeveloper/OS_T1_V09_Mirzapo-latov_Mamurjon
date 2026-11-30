#include "WrongBodyPlayerController.h"
#include "WrongBodyPauseMenuWidget.h"
#include "WrongBodyLobbyWidget.h"
#include "WrongBodyLobbyGameMode.h"
#include "WrongBodyLobbyGameState.h"
#include "WrongBodyGameInstance.h"
#include "WrongBodyPlayerState.h"
#include "Camera/CameraActor.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/SizeBox.h"
#include "Components/Image.h"
#include "Engine/Texture2D.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"

void UWrongBodyCursorWidget::SetCursorTexture(const TCHAR* AssetPath)
{
	PendingTexPath = AssetPath;
	if (CursorImg)
	{
		if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, AssetPath))
		{
			CursorImg->SetBrushFromTexture(Tex, false);
		}
	}
}

TSharedRef<SWidget> UWrongBodyCursorWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		Box->SetWidthOverride(42.0f);
		Box->SetHeightOverride(42.0f);
		Box->SetVisibility(ESlateVisibility::HitTestInvisible);

		CursorImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		CursorImg->SetVisibility(ESlateVisibility::HitTestInvisible);
		if (!PendingTexPath.IsEmpty())
		{
			if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *PendingTexPath))
			{
				CursorImg->SetBrushFromTexture(Tex, false);
			}
		}
		Box->AddChild(CursorImg);
		WidgetTree->RootWidget = Box;
	}
	return Super::RebuildWidget();
}

AWrongBodyPlayerController::AWrongBodyPlayerController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AWrongBodyPlayerController::EnsureCursorWidgetsCreated()
{
	if (!IsLocalController())
	{
		return;
	}
	if (!GameCursorWidget)
	{
		GameCursorWidget = CreateWidget<UWrongBodyCursorWidget>(this, UWrongBodyCursorWidget::StaticClass());
		if (GameCursorWidget)
		{
			GameCursorWidget->SetCursorTexture(TEXT("/Game/WrongBody/UI/Elementary/Chrome/Cursor_Game.Cursor_Game"));
		}
	}
	if (!MenuCursorWidget)
	{
		MenuCursorWidget = CreateWidget<UWrongBodyCursorWidget>(this, UWrongBodyCursorWidget::StaticClass());
		if (MenuCursorWidget)
		{
			MenuCursorWidget->SetCursorTexture(TEXT("/Game/WrongBody/UI/Elementary/Chrome/Cursor_Menu.Cursor_Menu"));
		}
	}
}

void AWrongBodyPlayerController::ApplyGameplayMouseState()
{
	if (!IsLocalController())
	{
		return;
	}
	if (PauseMenuInstance && PauseMenuInstance->IsInViewport())
	{
		return;
	}

	bShowMouseCursor = false;
	bEnableClickEvents = false;
	bEnableMouseOverEvents = false;
	SetIgnoreLookInput(false);
	SetIgnoreMoveInput(false);

	if (UWorld* World = GetWorld())
	{
		if (UGameViewportClient* VP = World->GetGameViewport())
		{
			VP->SetHideCursorDuringCapture(true);
			VP->SetMouseLockMode(EMouseLockMode::LockOnCapture);
			VP->SetMouseCaptureMode(EMouseCaptureMode::CapturePermanently);
		}
	}

	FInputModeGameOnly Mode;
	SetInputMode(Mode);
}

void AWrongBodyPlayerController::ApplyUIMouseState(UUserWidget* FocusWidget)
{
	if (!IsLocalController())
	{
		return;
	}

	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
	CurrentMouseCursor = EMouseCursor::Default;

	SetMouseCursorWidget(EMouseCursor::Default, nullptr);
	SetMouseCursorWidget(EMouseCursor::Hand, nullptr);
	SetMouseCursorWidget(EMouseCursor::GrabHand, nullptr);
	SetMouseCursorWidget(EMouseCursor::GrabHandClosed, nullptr);

	if (UWorld* World = GetWorld())
	{
		if (UGameViewportClient* VP = World->GetGameViewport())
		{
			VP->SetHardwareCursor(EMouseCursor::Default, FName(TEXT("WrongBody/UI/Cursors/Cursor_Menu")), FVector2D(0.12f, 0.08f));
			VP->SetHardwareCursor(EMouseCursor::Hand, FName(TEXT("WrongBody/UI/Cursors/Cursor_Menu")), FVector2D(0.12f, 0.08f));
			VP->SetHardwareCursor(EMouseCursor::GrabHand, FName(TEXT("WrongBody/UI/Cursors/Cursor_Menu")), FVector2D(0.12f, 0.08f));
			VP->SetHardwareCursor(EMouseCursor::GrabHandClosed, FName(TEXT("WrongBody/UI/Cursors/Cursor_Menu")), FVector2D(0.12f, 0.08f));
			VP->SetHideCursorDuringCapture(false);
			VP->SetMouseLockMode(EMouseLockMode::DoNotLock);
			VP->SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);
		}
	}

	FInputModeGameAndUI Mode;
	if (FocusWidget)
	{
		Mode.SetWidgetToFocus(FocusWidget->TakeWidget());
	}
	Mode.SetHideCursorDuringCapture(false);
	Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(Mode);
}

void AWrongBodyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (IsLocalController())
	{
		UWorld* World = GetWorld();
		const bool bIsLobbyMap = World && (World->GetMapName().Contains(TEXT("Map_Lobby")) || World->GetGameState<AWrongBodyLobbyGameState>() != nullptr);

		if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			if (AWrongBodyPlayerState* WBPS = GetPlayerState<AWrongBodyPlayerState>())
			{
				WBPS->SetLobbyProfile(GI->PlayerDisplayName, GI->SelectedCharacterId, GI->GetCustomizationForCharacter(GI->SelectedCharacterId));
			}
		}

		if (bIsLobbyMap && World)
		{
			bAutoManageActiveCameraTarget = false;
			TArray<AActor*> Cams;
			UGameplayStatics::GetAllActorsOfClassWithTag(World, ACameraActor::StaticClass(), TEXT("LobbyCamera"), Cams);
			if (Cams.Num() > 0)
			{
				SetViewTarget(Cams[0]);
			}
			if (!LobbyWidgetInstance)
			{
				LobbyWidgetInstance = CreateWidget<UWrongBodyLobbyWidget>(this, UWrongBodyLobbyWidget::StaticClass());
				if (LobbyWidgetInstance)
				{
					LobbyWidgetInstance->AddToViewport(10);
				}
			}
			ApplyUIMouseState(LobbyWidgetInstance);
			return;
		}

		ApplyGameplayMouseState();
		if (World)
		{
			World->GetTimerManager().SetTimerForNextTick(this, &AWrongBodyPlayerController::ApplyGameplayMouseState);
		}

		if (USoundBase* BgMusic = LoadObject<USoundBase>(nullptr, TEXT("/Game/StarterContent/Audio/Starter_Music_Cue.Starter_Music_Cue")))
		{
			UGameplayStatics::SpawnSound2D(this, BgMusic, 0.22f, 1.0f);
		}
	}
}

void AWrongBodyPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	if (IsLocalController())
	{
		if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			if (AWrongBodyPlayerState* WBPS = GetPlayerState<AWrongBodyPlayerState>())
			{
				WBPS->SetLobbyProfile(GI->PlayerDisplayName, GI->SelectedCharacterId, GI->GetCustomizationForCharacter(GI->SelectedCharacterId));
			}
		}
		if (LobbyWidgetInstance)
		{
			LobbyWidgetInstance->RefreshLobbyUI();
		}
	}
}

void AWrongBodyPlayerController::ServerRequestStartMatch_Implementation()
{
	if (AWrongBodyLobbyGameMode* LGM = GetWorld() ? GetWorld()->GetAuthGameMode<AWrongBodyLobbyGameMode>() : nullptr)
	{
		FString Err;
		if (!LGM->TryStartMatch(this, Err))
		{
			ClientReceiveLobbyMessage(Err);
		}
	}
}

void AWrongBodyPlayerController::ServerRequestSetLobbyStage_Implementation(int32 NewStageIndex)
{
	if (!IsLocalController())
	{
		ClientReceiveLobbyMessage(TEXT("Only the Host can change the stage."));
		return;
	}
	if (AWrongBodyLobbyGameMode* LGM = GetWorld() ? GetWorld()->GetAuthGameMode<AWrongBodyLobbyGameMode>() : nullptr)
	{
		LGM->SetSelectedStageIndex(NewStageIndex);
	}
}

void AWrongBodyPlayerController::ClientReceiveLobbyMessage_Implementation(const FString& Message)
{
	if (LobbyWidgetInstance)
	{
		LobbyWidgetInstance->SetLocalStatusMessage(Message);
	}
}

void AWrongBodyPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
}

void AWrongBodyPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsLocalController())
	{
		if (UWorld* World = GetWorld())
		{
			if (UGameViewportClient* VP = World->GetGameViewport())
			{
				VP->SetHideCursorDuringCapture(false);
				VP->SetMouseLockMode(EMouseLockMode::DoNotLock);
				VP->SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);
			}
		}
		bShowMouseCursor = true;
	}
	Super::EndPlay(EndPlayReason);
}

void AWrongBodyPlayerController::AcknowledgePossession(APawn* P)
{
	Super::AcknowledgePossession(P);
	ApplyGameplayMouseState();
}

void AWrongBodyPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		FKey ScoreKey = EKeys::Tab;
		FKey PauseKey = EKeys::Escape;
		if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			ScoreKey = GI->ScoreboardKey;
			PauseKey = GI->PauseKey;
			GI->OnKeybindsChanged.AddWeakLambda(this, [this]()
			{
				if (InputComponent)
				{
					InputComponent->KeyBindings.Empty();
					SetupInputComponent();
				}
			});
		}

		InputComponent->BindKey(ScoreKey, IE_Pressed, this, &AWrongBodyPlayerController::OnScoreboardPressed);
		InputComponent->BindKey(ScoreKey, IE_Released, this, &AWrongBodyPlayerController::OnScoreboardReleased);
		FInputKeyBinding& PauseBinding = InputComponent->BindKey(PauseKey, IE_Pressed, this, &AWrongBodyPlayerController::TogglePauseMenu);
		PauseBinding.bExecuteWhenPaused = true;
		if (PauseKey != EKeys::Escape)
		{
			FInputKeyBinding& EscFallback = InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AWrongBodyPlayerController::TogglePauseMenu);
			EscFallback.bExecuteWhenPaused = true;
		}
		FInputKeyBinding& PBinding = InputComponent->BindKey(EKeys::P, IE_Pressed, this, &AWrongBodyPlayerController::TogglePauseMenu);
		PBinding.bExecuteWhenPaused = true;
	}
}

void AWrongBodyPlayerController::OnScoreboardPressed()
{
	bShowScoreboard = true;
}

void AWrongBodyPlayerController::OnScoreboardReleased()
{
	bShowScoreboard = false;
}

void AWrongBodyPlayerController::TogglePauseMenu()
{
	if (!IsLocalController())
	{
		return;
	}

	if (PauseMenuInstance && PauseMenuInstance->IsInViewport())
	{
		ClosePauseMenu();
		return;
	}

	if (!PauseMenuInstance)
	{
		PauseMenuInstance = CreateWidget<UWrongBodyPauseMenuWidget>(this, UWrongBodyPauseMenuWidget::StaticClass());
	}

	if (PauseMenuInstance)
	{
		PauseMenuInstance->AddToViewport(100);
		if (GetNetMode() == NM_Standalone)
		{
			SetPause(true);
		}
		ApplyUIMouseState(PauseMenuInstance);
	}
}

void AWrongBodyPlayerController::ClosePauseMenu()
{
	if (PauseMenuInstance && PauseMenuInstance->IsInViewport())
	{
		PauseMenuInstance->RemoveFromParent();
	}
	if (GetNetMode() == NM_Standalone && IsPaused())
	{
		SetPause(false);
	}
	ApplyGameplayMouseState();
}
