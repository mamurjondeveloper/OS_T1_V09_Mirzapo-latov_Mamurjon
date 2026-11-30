#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WrongBodyLobbyWidget.generated.h"

class UButton;
class UTextBlock;
class UVerticalBox;

UCLASS()
class WRONGBODY_API UWrongBodyLobbyWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Lobby")
	void RefreshLobbyUI();

	void SetLocalStatusMessage(const FString& InMsg);

	UFUNCTION() void OnReadyClicked();
	UFUNCTION() void OnStartMatchClicked();
	UFUNCTION() void OnLeaveLobbyClicked();
	UFUNCTION() void OnPrevStageClicked();
	UFUNCTION() void OnNextStageClicked();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UButton* CreatePillBtn(class UPanelWidget* Parent, const FString& Label, const TCHAR* PillBase, int32 FontSize, float Width, float Height, UTextBlock** OutText = nullptr);

	UPROPERTY() UTextBlock* HeaderSubText = nullptr;
	UPROPERTY() UTextBlock* PlayerCountText = nullptr;
	UPROPERTY() UTextBlock* StageNameText = nullptr;
	UPROPERTY() UTextBlock* StatusText = nullptr;
	UPROPERTY() UVerticalBox* PlayerListBox = nullptr;

	UPROPERTY() UButton* ReadyBtn = nullptr;
	UPROPERTY() UTextBlock* ReadyBtnText = nullptr;
	UPROPERTY() UButton* StartBtn = nullptr;
	UPROPERTY() UButton* PrevStageBtn = nullptr;
	UPROPERTY() UButton* NextStageBtn = nullptr;

	FTimerHandle RefreshTimerHandle;
	bool bLayoutBuilt = false;
};
