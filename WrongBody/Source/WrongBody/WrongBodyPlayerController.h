#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameFramework/PlayerController.h"
#include "WrongBodyPlayerController.generated.h"

class UWrongBodyPauseMenuWidget;
class UWrongBodyLobbyWidget;
class UImage;
class UTexture2D;

UCLASS()
class WRONGBODY_API UWrongBodyCursorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetCursorTexture(const TCHAR* AssetPath);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY()
	UImage* CursorImg = nullptr;

	FString PendingTexPath;
};

UCLASS()
class WRONGBODY_API AWrongBodyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AWrongBodyPlayerController();

	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|UI")
	bool bShowScoreboard = false;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|UI")
	void TogglePauseMenu();

	UFUNCTION(BlueprintCallable, Category = "WrongBody|UI")
	void ClosePauseMenu();

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Input")
	void ApplyGameplayMouseState();

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "WrongBody|Lobby")
	void ServerRequestStartMatch();

	UFUNCTION(Server, Reliable, BlueprintCallable, Category = "WrongBody|Lobby")
	void ServerRequestSetLobbyStage(int32 NewStageIndex);

	UFUNCTION(Client, Reliable)
	void ClientReceiveLobbyMessage(const FString& Message);

	UWrongBodyLobbyWidget* GetLobbyWidget() const { return LobbyWidgetInstance; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void AcknowledgePossession(APawn* P) override;
	virtual void OnRep_PlayerState() override;
	virtual void SetupInputComponent() override;

	void OnScoreboardPressed();
	void OnScoreboardReleased();
	void ApplyUIMouseState(UUserWidget* FocusWidget = nullptr);
	void EnsureCursorWidgetsCreated();

	UPROPERTY()
	UWrongBodyPauseMenuWidget* PauseMenuInstance = nullptr;

	UPROPERTY()
	UWrongBodyLobbyWidget* LobbyWidgetInstance = nullptr;

	UPROPERTY()
	UWrongBodyCursorWidget* GameCursorWidget = nullptr;

	UPROPERTY()
	UWrongBodyCursorWidget* MenuCursorWidget = nullptr;
};
