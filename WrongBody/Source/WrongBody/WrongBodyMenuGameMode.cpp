#include "WrongBodyMenuGameMode.h"
#include "WrongBodyMainMenuWidget.h"
#include "WrongBodyPlayerController.h"
#include "WrongBodyPlayerState.h"
#include "Blueprint/UserWidget.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

AWrongBodyMenuGameMode::AWrongBodyMenuGameMode()
{
	DefaultPawnClass = nullptr;
	PlayerStateClass = AWrongBodyPlayerState::StaticClass();
	MenuWidgetClass = UWrongBodyMainMenuWidget::StaticClass();
}

void AWrongBodyMenuGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UWorld* World = GetWorld())
	{
		if (UGameViewportClient* VP = World->GetGameViewport())
		{
			// Never hide cursor during clicks or hero drags in Menus, and use native Hardware Cursor (zero lag)!
			VP->SetHardwareCursor(EMouseCursor::Default, FName(TEXT("WrongBody/UI/Cursors/Cursor_Menu")), FVector2D(0.12f, 0.08f));
			VP->SetHardwareCursor(EMouseCursor::Hand, FName(TEXT("WrongBody/UI/Cursors/Cursor_Menu")), FVector2D(0.12f, 0.08f));
			VP->SetHardwareCursor(EMouseCursor::GrabHand, FName(TEXT("WrongBody/UI/Cursors/Cursor_Menu")), FVector2D(0.12f, 0.08f));
			VP->SetHardwareCursor(EMouseCursor::GrabHandClosed, FName(TEXT("WrongBody/UI/Cursors/Cursor_Menu")), FVector2D(0.12f, 0.08f));
			VP->SetHideCursorDuringCapture(false);
			VP->SetMouseLockMode(EMouseLockMode::DoNotLock);
			VP->SetMouseCaptureMode(EMouseCaptureMode::CaptureDuringMouseDown);
		}
		if (APlayerController* PC = World->GetFirstPlayerController())
		{
			PC->bShowMouseCursor = true;
			PC->bEnableClickEvents = true;
			PC->bEnableMouseOverEvents = true;
			PC->SetMouseCursorWidget(EMouseCursor::Default, nullptr);
			PC->SetMouseCursorWidget(EMouseCursor::Hand, nullptr);
			PC->SetMouseCursorWidget(EMouseCursor::GrabHand, nullptr);
			PC->SetMouseCursorWidget(EMouseCursor::GrabHandClosed, nullptr);

			UClass* WidgetCls = MenuWidgetClass ? *MenuWidgetClass : UWrongBodyMainMenuWidget::StaticClass();
			if (UUserWidget* Menu = CreateWidget<UUserWidget>(PC, WidgetCls))
			{
				Menu->AddToViewport();
				FInputModeGameAndUI InputMode;
				InputMode.SetHideCursorDuringCapture(false);
				InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
				InputMode.SetWidgetToFocus(Menu->TakeWidget());
				PC->SetInputMode(InputMode);
			}
		}
	}
}
