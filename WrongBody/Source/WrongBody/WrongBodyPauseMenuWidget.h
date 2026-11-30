#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WrongBodyPauseMenuWidget.generated.h"

class UButton;
class UVerticalBox;
class UPanelWidget;
class UTextBlock;
class UWidgetSwitcher;

UCLASS()
class WRONGBODY_API UWrongBodyPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

	UFUNCTION() void OnTabPauseClicked();
	UFUNCTION() void OnTabStagesClicked();
	UFUNCTION() void OnTabSettingsClicked();

	UFUNCTION() void OnResumeClicked();
	UFUNCTION() void OnRestartStageClicked();
	UFUNCTION() void OnStage1Clicked();
	UFUNCTION() void OnStage2Clicked();
	UFUNCTION() void OnStage3Clicked();
	UFUNCTION() void OnStage4Clicked();

	UFUNCTION() void OnSensitivityClicked();
	UFUNCTION() void OnInvertYClicked();
	UFUNCTION() void OnFOVClicked();
	UFUNCTION() void OnGraphicsClicked();
	UFUNCTION() void OnVolumeClicked();
	UFUNCTION() void OnDisplayModeClicked();

	UFUNCTION() void OnRebindInteractClicked();
	UFUNCTION() void OnRebindThrowClicked();
	UFUNCTION() void OnRebindJumpClicked();
	UFUNCTION() void OnRebindScoreboardClicked();
	UFUNCTION() void OnRebindPauseClicked();
	UFUNCTION() void OnResetKeysClicked();

	UFUNCTION() void OnMainMenuClicked();
	UFUNCTION() void OnQuitClicked();

	void BuildPauseLayout();
	void SwitchTab(int32 TabIndex);
	void SyncSettingLabels();
	void BeginKeyRebind(FName ActionName, UTextBlock* TargetLabel);
	UButton* CreatePauseButton(UPanelWidget* Parent, const FString& Label, const FLinearColor& BgColor, int32 FontSize = 13, UTextBlock** OutText = nullptr);

	UPROPERTY() UWidgetSwitcher* TabSwitcher = nullptr;
	UPROPERTY() UButton* TabButtons[3] = { nullptr, nullptr, nullptr };

	UPROPERTY() UTextBlock* SensText = nullptr;
	UPROPERTY() UTextBlock* InvertYText = nullptr;
	UPROPERTY() UTextBlock* FOVText = nullptr;
	UPROPERTY() UTextBlock* GraphicsText = nullptr;
	UPROPERTY() UTextBlock* VolumeText = nullptr;
	UPROPERTY() UTextBlock* DisplayText = nullptr;

	UPROPERTY() UTextBlock* KeyInteractText = nullptr;
	UPROPERTY() UTextBlock* KeyThrowText = nullptr;
	UPROPERTY() UTextBlock* KeyJumpText = nullptr;
	UPROPERTY() UTextBlock* KeyScoreText = nullptr;
	UPROPERTY() UTextBlock* KeyPauseText = nullptr;

	FName PendingRebindAction = NAME_None;
	bool bLayoutBuilt = false;
};
