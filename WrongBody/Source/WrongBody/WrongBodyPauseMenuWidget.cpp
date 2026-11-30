#include "WrongBodyPauseMenuWidget.h"
#include "WrongBodyPlayerController.h"
#include "WrongBodyGameInstance.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Border.h"
#include "Engine/Texture2D.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"

TSharedRef<SWidget> UWrongBodyPauseMenuWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget && !bLayoutBuilt)
	{
		BuildPauseLayout();
	}
	return Super::RebuildWidget();
}

void UWrongBodyPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SwitchTab(0);
	SyncSettingLabels();
}

UButton* UWrongBodyPauseMenuWidget::CreatePauseButton(UPanelWidget* Parent, const FString& Label, const FLinearColor& BgColor, int32 FontSize, UTextBlock** OutText)
{
	UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	auto ResolvePill = [&BgColor](const TCHAR* State) -> FString
	{
		if (BgColor.R > 0.72f && BgColor.G > 0.40f && BgColor.B < 0.30f) return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Gold_%s.Pill_Gold_%s"), State, State);
		if (BgColor.R > 0.65f && BgColor.G < 0.38f && BgColor.B < 0.38f) return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Red_%s.Pill_Red_%s"), State, State);
		if (BgColor.G > 0.50f && BgColor.R < 0.30f) return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Green_%s.Pill_Green_%s"), State, State);
		if (BgColor.B > 0.65f && BgColor.R > 0.35f) return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Purple_%s.Pill_Purple_%s"), State, State);
		if (BgColor.B > 0.50f && BgColor.G > 0.30f && BgColor.R < 0.30f) return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Blue_%s.Pill_Blue_%s"), State, State);
		return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Slate_%s.Pill_Slate_%s"), State, State);
	};

	FButtonStyle Style = Btn->GetStyle();
	auto SetPill = [&](FSlateBrush& B, const TCHAR* State)
	{
		if (UTexture2D* T = LoadObject<UTexture2D>(nullptr, *ResolvePill(State)))
		{
			B.SetResourceObject(T);
			B.DrawAs = ESlateBrushDrawType::Box;
			B.Margin = FMargin(0.20f, 0.28f);
			B.ImageSize = FVector2D(220.0f, 64.0f);
			B.TintColor = FSlateColor(FLinearColor::White);
		}
	};
	SetPill(Style.Normal, TEXT("normal"));
	SetPill(Style.Hovered, TEXT("hover"));
	SetPill(Style.Pressed, TEXT("pressed"));
	Style.Disabled = Style.Normal;
	Style.NormalPadding = FMargin(18.0f, 10.0f);
	Style.PressedPadding = FMargin(18.0f, 12.0f, 18.0f, 8.0f);
	Btn->SetStyle(Style);
	Btn->SetBackgroundColor(FLinearColor::White);

	UTextBlock* BtnText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	BtnText->SetText(FText::FromString(Label));
	BtnText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	BtnText->SetShadowOffset(FVector2D(1.5f, 1.5f));
	BtnText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.70f));
	BtnText->SetJustification(ETextJustify::Center);
	BtnText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", FontSize));
	Btn->AddChild(BtnText);
	if (OutText) *OutText = BtnText;

	if (UVerticalBox* VBox = Cast<UVerticalBox>(Parent))
	{
		if (UVerticalBoxSlot* BtnSlot = VBox->AddChildToVerticalBox(Btn)) BtnSlot->SetPadding(FMargin(0.0f, 5.0f));
	}
	else if (UHorizontalBox* HBox = Cast<UHorizontalBox>(Parent))
	{
		if (UHorizontalBoxSlot* BtnSlot = HBox->AddChildToHorizontalBox(Btn))
		{
			BtnSlot->SetPadding(FMargin(6.0f, 0.0f));
			BtnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	}
	return Btn;
}

static void ApplyPausePanel9Slice(UBorder* Border, const TCHAR* AssetPath, const FMargin& Padding)
{
	if (!Border) return;
	Border->SetPadding(Padding);
	Border->SetBrushColor(FLinearColor::White);
	if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, AssetPath))
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(Tex);
		Brush.DrawAs = ESlateBrushDrawType::Box;
		Brush.Margin = FMargin(0.22f);
		Brush.ImageSize = FVector2D(192.0f, 192.0f);
		Brush.TintColor = FSlateColor(FLinearColor::White);
		Border->SetBrush(Brush);
	}
}

void UWrongBodyPauseMenuWidget::BuildPauseLayout()
{
	bLayoutBuilt = true;
	SetIsFocusable(true);

	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PauseRoot"));
	WidgetTree->RootWidget = RootCanvas;

	UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PauseCard"));
	ApplyPausePanel9Slice(Card, TEXT("/Game/WrongBody/UI/Panels/Panel_ModalBg.Panel_ModalBg"), FMargin(32.0f));

	if (UCanvasPanelSlot* CardSlot = RootCanvas->AddChildToCanvas(Card))
	{
		CardSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		CardSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CardSlot->SetSize(FVector2D(820.0f, 600.0f));
	}

	UVerticalBox* MainVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PauseMainVBox"));
	Card->SetContent(MainVBox);

	UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PauseTitle"));
	Title->SetText(FText::FromString(TEXT("PAUSED  |  WRONGBODY")));
	Title->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.86f, 0.22f, 1.0f)));
	Title->SetShadowOffset(FVector2D(2.0f, 2.0f));
	Title->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f));
	Title->SetJustification(ETextJustify::Center);
	Title->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 24));
	if (UVerticalBoxSlot* TitleSlot = MainVBox->AddChildToVerticalBox(Title)) TitleSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));

	UHorizontalBox* TabBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* TabSlot = MainVBox->AddChildToVerticalBox(TabBar)) TabSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));
	if ((TabButtons[0] = CreatePauseButton(TabBar, TEXT("GAME"), FLinearColor(0.18f, 0.52f, 0.92f, 1.0f), 14)))
		TabButtons[0]->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnTabPauseClicked);
	if ((TabButtons[1] = CreatePauseButton(TabBar, TEXT("STAGES"), FLinearColor(0.18f, 0.52f, 0.92f, 1.0f), 14)))
		TabButtons[1]->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnTabStagesClicked);
	if ((TabButtons[2] = CreatePauseButton(TabBar, TEXT("SETTINGS & KEYS"), FLinearColor(0.18f, 0.52f, 0.92f, 1.0f), 14)))
		TabButtons[2]->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnTabSettingsClicked);

	TabSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	if (UVerticalBoxSlot* SwitchSlot = MainVBox->AddChildToVerticalBox(TabSwitcher)) SwitchSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	// TAB 0: GAME (inside InnerCard)
	UBorder* GameCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPausePanel9Slice(GameCard, TEXT("/Game/WrongBody/UI/Panels/Panel_InnerCard.Panel_InnerCard"), FMargin(24.0f));
	TabSwitcher->AddChild(GameCard);
	UVerticalBox* GameTab = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	GameCard->SetContent(GameTab);
	if (UButton* Btn = CreatePauseButton(GameTab, TEXT("RESUME GAME"), FLinearColor(0.14f, 0.65f, 0.35f, 1.0f), 16))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnResumeClicked);
	if (UButton* Btn = CreatePauseButton(GameTab, TEXT("RESTART CURRENT STAGE"), FLinearColor(0.22f, 0.45f, 0.82f, 1.0f), 15))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnRestartStageClicked);
	if (UButton* Btn = CreatePauseButton(GameTab, TEXT("RETURN TO MAIN MENU"), FLinearColor(0.80f, 0.45f, 0.14f, 1.0f), 15))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnMainMenuClicked);
	if (UButton* Btn = CreatePauseButton(GameTab, TEXT("QUIT TO DESKTOP"), FLinearColor(0.75f, 0.18f, 0.18f, 1.0f), 15))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnQuitClicked);

	// TAB 1: STAGES (inside InnerCard)
	UBorder* StagesCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPausePanel9Slice(StagesCard, TEXT("/Game/WrongBody/UI/Panels/Panel_InnerCard.Panel_InnerCard"), FMargin(24.0f));
	TabSwitcher->AddChild(StagesCard);
	UVerticalBox* StagesTab = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	StagesCard->SetContent(StagesTab);
	if (UButton* Btn = CreatePauseButton(StagesTab, TEXT("STAGE 1: TROPICAL ISLAND (Free Roam)"), FLinearColor(0.22f, 0.42f, 0.78f, 1.0f), 14))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnStage1Clicked);
	if (UButton* Btn = CreatePauseButton(StagesTab, TEXT("STAGE 2: VOLCANO FACTORY (20s Swaps | 7 Orders | 4m)"), FLinearColor(0.80f, 0.45f, 0.14f, 1.0f), 14))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnStage2Clicked);
	if (UButton* Btn = CreatePauseButton(StagesTab, TEXT("STAGE 3: UNDERWATER REEF (15s Swaps | 8 Orders | 3m30s)"), FLinearColor(0.14f, 0.65f, 0.35f, 1.0f), 14))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnStage3Clicked);
	if (UButton* Btn = CreatePauseButton(StagesTab, TEXT("STAGE 4: NEON CYBER ARENA (12s Swaps | 10 Orders | 3m)"), FLinearColor(0.58f, 0.24f, 0.86f, 1.0f), 14))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnStage4Clicked);

	// TAB 2: SETTINGS & KEYS (2 InnerCards side-by-side)
	UHorizontalBox* SetTab = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	TabSwitcher->AddChild(SetTab);

	UBorder* LeftCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPausePanel9Slice(LeftCard, TEXT("/Game/WrongBody/UI/Panels/Panel_InnerCard.Panel_InnerCard"), FMargin(16.0f));
	if (UHorizontalBoxSlot* LSlot = SetTab->AddChildToHorizontalBox(LeftCard)) { LSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); LSlot->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f)); }
	UVerticalBox* LeftSet = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	LeftCard->SetContent(LeftSet);
	if (UButton* Btn = CreatePauseButton(LeftSet, TEXT("SENSITIVITY: 1.0x"), FLinearColor(0.24f, 0.30f, 0.42f, 1.0f), 12, &SensText)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnSensitivityClicked);
	if (UButton* Btn = CreatePauseButton(LeftSet, TEXT("INVERT Y-AXIS: OFF"), FLinearColor(0.24f, 0.30f, 0.42f, 1.0f), 12, &InvertYText)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnInvertYClicked);
	if (UButton* Btn = CreatePauseButton(LeftSet, TEXT("CAMERA FOV: 90"), FLinearColor(0.24f, 0.30f, 0.42f, 1.0f), 12, &FOVText)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnFOVClicked);
	if (UButton* Btn = CreatePauseButton(LeftSet, TEXT("VOLUME: 100%"), FLinearColor(0.24f, 0.30f, 0.42f, 1.0f), 12, &VolumeText)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnVolumeClicked);
	if (UButton* Btn = CreatePauseButton(LeftSet, TEXT("GRAPHICS: MEDIUM"), FLinearColor(0.24f, 0.30f, 0.42f, 1.0f), 12, &GraphicsText)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnGraphicsClicked);
	if (UButton* Btn = CreatePauseButton(LeftSet, TEXT("DISPLAY: WINDOWED"), FLinearColor(0.24f, 0.30f, 0.42f, 1.0f), 12, &DisplayText)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnDisplayModeClicked);

	UBorder* RightCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPausePanel9Slice(RightCard, TEXT("/Game/WrongBody/UI/Panels/Panel_InnerCard.Panel_InnerCard"), FMargin(16.0f));
	if (UHorizontalBoxSlot* RSlot = SetTab->AddChildToHorizontalBox(RightCard)) { RSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); RSlot->SetPadding(FMargin(10.0f, 0.0f, 0.0f, 0.0f)); }
	UVerticalBox* RightSet = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	RightCard->SetContent(RightSet);
	if (UButton* Btn = CreatePauseButton(RightSet, TEXT("INTERACT: [E]"), FLinearColor(0.22f, 0.36f, 0.56f, 1.0f), 12, &KeyInteractText)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnRebindInteractClicked);
	if (UButton* Btn = CreatePauseButton(RightSet, TEXT("THROW: [F]"), FLinearColor(0.22f, 0.36f, 0.56f, 1.0f), 12, &KeyThrowText)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnRebindThrowClicked);
	if (UButton* Btn = CreatePauseButton(RightSet, TEXT("JUMP: [SpaceBar]"), FLinearColor(0.22f, 0.36f, 0.56f, 1.0f), 12, &KeyJumpText)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnRebindJumpClicked);
	if (UButton* Btn = CreatePauseButton(RightSet, TEXT("SCOREBOARD: [Tab]"), FLinearColor(0.22f, 0.36f, 0.56f, 1.0f), 12, &KeyScoreText)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnRebindScoreboardClicked);
	if (UButton* Btn = CreatePauseButton(RightSet, TEXT("PAUSE: [Escape]"), FLinearColor(0.22f, 0.36f, 0.56f, 1.0f), 12, &KeyPauseText)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnRebindPauseClicked);
	if (UButton* Btn = CreatePauseButton(RightSet, TEXT("RESET DEFAULT KEYS"), FLinearColor(0.75f, 0.18f, 0.18f, 1.0f), 12)) Btn->OnClicked.AddDynamic(this, &UWrongBodyPauseMenuWidget::OnResetKeysClicked);
}

void UWrongBodyPauseMenuWidget::SwitchTab(int32 TabIndex)
{
	PendingRebindAction = NAME_None;
	if (TabSwitcher) TabSwitcher->SetActiveWidgetIndex(TabIndex);
	for (int32 i = 0; i < 3; ++i)
	{
		if (TabButtons[i])
		{
			TabButtons[i]->SetBackgroundColor(i == TabIndex ? FLinearColor::White : FLinearColor(0.55f, 0.62f, 0.78f, 1.0f));
		}
	}
	SyncSettingLabels();
}

void UWrongBodyPauseMenuWidget::BeginKeyRebind(FName ActionName, UTextBlock* TargetLabel)
{
	PendingRebindAction = ActionName;
	if (TargetLabel) TargetLabel->SetText(FText::FromString(TEXT(">> PRESS ANY KEY <<")));
	SetKeyboardFocus();
}

FReply UWrongBodyPauseMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!PendingRebindAction.IsNone())
	{
		const FKey Pressed = InKeyEvent.GetKey();
		if (Pressed == EKeys::Escape && PendingRebindAction != TEXT("Pause"))
		{
			PendingRebindAction = NAME_None;
			SyncSettingLabels();
			return FReply::Handled();
		}
		if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			GI->RebindActionKey(PendingRebindAction, Pressed);
		}
		PendingRebindAction = NAME_None;
		SyncSettingLabels();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UWrongBodyPauseMenuWidget::SyncSettingLabels()
{
	if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (SensText) SensText->SetText(FText::FromString(FString::Printf(TEXT("SENSITIVITY: %.1fx"), GI->MouseSensitivity)));
		if (InvertYText) InvertYText->SetText(FText::FromString(GI->bInvertY ? TEXT("INVERT Y-AXIS: ON") : TEXT("INVERT Y-AXIS: OFF")));
		if (FOVText) FOVText->SetText(FText::FromString(FString::Printf(TEXT("CAMERA FOV: %d"), FMath::RoundToInt(GI->CameraFOV))));
		static const TCHAR* Names[] = { TEXT("LOW"), TEXT("MEDIUM"), TEXT("HIGH"), TEXT("ULTRA") };
		if (GraphicsText) GraphicsText->SetText(FText::FromString(FString::Printf(TEXT("GRAPHICS: %s"), Names[FMath::Clamp(GI->GraphicsQualityLevel, 0, 3)])));
		if (VolumeText) VolumeText->SetText(FText::FromString(FString::Printf(TEXT("VOLUME: %d%%"), FMath::RoundToInt(GI->MasterVolume * 100.0f))));
		if (DisplayText) DisplayText->SetText(FText::FromString(GI->bFullscreen ? TEXT("DISPLAY: FULLSCREEN") : TEXT("DISPLAY: WINDOWED")));

		if (KeyInteractText) KeyInteractText->SetText(FText::FromString(FString::Printf(TEXT("INTERACT: [%s]"), *GI->InteractKey.GetDisplayName(false).ToString())));
		if (KeyThrowText) KeyThrowText->SetText(FText::FromString(FString::Printf(TEXT("THROW: [%s]"), *GI->ThrowKey.GetDisplayName(false).ToString())));
		if (KeyJumpText) KeyJumpText->SetText(FText::FromString(FString::Printf(TEXT("JUMP: [%s]"), *GI->JumpKey.GetDisplayName(false).ToString())));
		if (KeyScoreText) KeyScoreText->SetText(FText::FromString(FString::Printf(TEXT("SCOREBOARD: [%s]"), *GI->ScoreboardKey.GetDisplayName(false).ToString())));
		if (KeyPauseText) KeyPauseText->SetText(FText::FromString(FString::Printf(TEXT("PAUSE: [%s]"), *GI->PauseKey.GetDisplayName(false).ToString())));
	}
}

void UWrongBodyPauseMenuWidget::OnTabPauseClicked() { SwitchTab(0); }
void UWrongBodyPauseMenuWidget::OnTabStagesClicked() { SwitchTab(1); }
void UWrongBodyPauseMenuWidget::OnTabSettingsClicked() { SwitchTab(2); }

void UWrongBodyPauseMenuWidget::OnSensitivityClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (GI->MouseSensitivity < 0.8f) GI->MouseSensitivity = 1.0f;
		else if (GI->MouseSensitivity < 1.2f) GI->MouseSensitivity = 1.4f;
		else if (GI->MouseSensitivity < 1.6f) GI->MouseSensitivity = 1.8f;
		else GI->MouseSensitivity = 0.6f;
		GI->SavePlayerSettings();
		SyncSettingLabels();
	}
}

void UWrongBodyPauseMenuWidget::OnInvertYClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->bInvertY = !GI->bInvertY;
		GI->SavePlayerSettings();
		SyncSettingLabels();
	}
}

void UWrongBodyPauseMenuWidget::OnFOVClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (GI->CameraFOV < 85.0f) GI->CameraFOV = 90.0f;
		else if (GI->CameraFOV < 95.0f) GI->CameraFOV = 100.0f;
		else if (GI->CameraFOV < 105.0f) GI->CameraFOV = 110.0f;
		else GI->CameraFOV = 80.0f;
		GI->SavePlayerSettings();
		SyncSettingLabels();
	}
}

void UWrongBodyPauseMenuWidget::OnGraphicsClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->ApplyGraphicsQuality((GI->GraphicsQualityLevel + 1) % 4);
		SyncSettingLabels();
	}
}

void UWrongBodyPauseMenuWidget::OnVolumeClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (GI->MasterVolume > 0.8f) GI->MasterVolume = 0.6f;
		else if (GI->MasterVolume > 0.4f) GI->MasterVolume = 0.3f;
		else if (GI->MasterVolume > 0.1f) GI->MasterVolume = 0.0f;
		else GI->MasterVolume = 1.0f;
		FApp::SetVolumeMultiplier(GI->MasterVolume);
		GI->SavePlayerSettings();
		SyncSettingLabels();
	}
}

void UWrongBodyPauseMenuWidget::OnDisplayModeClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->ApplyDisplayMode(!GI->bFullscreen);
		SyncSettingLabels();
	}
}

void UWrongBodyPauseMenuWidget::OnRebindInteractClicked() { BeginKeyRebind(TEXT("Interact"), KeyInteractText); }
void UWrongBodyPauseMenuWidget::OnRebindThrowClicked() { BeginKeyRebind(TEXT("Throw"), KeyThrowText); }
void UWrongBodyPauseMenuWidget::OnRebindJumpClicked() { BeginKeyRebind(TEXT("Jump"), KeyJumpText); }
void UWrongBodyPauseMenuWidget::OnRebindScoreboardClicked() { BeginKeyRebind(TEXT("Scoreboard"), KeyScoreText); }
void UWrongBodyPauseMenuWidget::OnRebindPauseClicked() { BeginKeyRebind(TEXT("Pause"), KeyPauseText); }

void UWrongBodyPauseMenuWidget::OnResetKeysClicked()
{
	PendingRebindAction = NAME_None;
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>()) GI->ResetDefaultKeybinds();
	SyncSettingLabels();
}

void UWrongBodyPauseMenuWidget::OnResumeClicked()
{
	if (AWrongBodyPlayerController* PC = Cast<AWrongBodyPlayerController>(GetOwningPlayer()))
	{
		PC->ClosePauseMenu();
	}
}

void UWrongBodyPauseMenuWidget::OnRestartStageClicked()
{
	OnResumeClicked();
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->TravelToStage(GI->CurrentStageIndex);
	}
}

void UWrongBodyPauseMenuWidget::OnStage1Clicked()
{
	OnResumeClicked();
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>()) GI->TravelToStage(0);
}

void UWrongBodyPauseMenuWidget::OnStage2Clicked()
{
	OnResumeClicked();
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>()) GI->TravelToStage(1);
}

void UWrongBodyPauseMenuWidget::OnStage3Clicked()
{
	OnResumeClicked();
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>()) GI->TravelToStage(2);
}

void UWrongBodyPauseMenuWidget::OnStage4Clicked()
{
	OnResumeClicked();
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>()) GI->TravelToStage(3);
}

void UWrongBodyPauseMenuWidget::OnMainMenuClicked()
{
	OnResumeClicked();
	UGameplayStatics::OpenLevel(GetWorld(), FName(TEXT("/Game/WrongBody/Maps/Map_MainMenu")));
}

void UWrongBodyPauseMenuWidget::OnQuitClicked()
{
	UKismetSystemLibrary::QuitGame(GetWorld(), GetOwningPlayer(), EQuitPreference::Quit, false);
}
