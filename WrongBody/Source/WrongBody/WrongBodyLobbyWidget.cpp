#include "WrongBodyLobbyWidget.h"
#include "WrongBodyLobbyGameState.h"
#include "WrongBodyPlayerState.h"
#include "WrongBodyPlayerController.h"
#include "WrongBodyGameInstance.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyStageData.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"

namespace
{
	void ApplyLobby9Slice(UBorder* Border, const TCHAR* TexPath, const FLinearColor& Tint = FLinearColor::White, const FMargin& Pad = FMargin(14.0f, 10.0f))
	{
		if (!Border) return;
		Border->SetPadding(Pad);
		if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, TexPath))
		{
			FSlateBrush B;
			B.SetResourceObject(Tex);
			B.DrawAs = ESlateBrushDrawType::Box;
			B.Margin = FMargin(0.18f);
			B.ImageSize = FVector2D(64.0f, 64.0f);
			B.TintColor = FSlateColor(Tint);
			Border->SetBrush(B);
			Border->SetBrushColor(Tint);
		}
		else
		{
			Border->SetBrushColor(Tint);
		}
	}

	UTextBlock* MakeLobbyText(UWidgetTree* Tree, const FString& Text, int32 Size, const FLinearColor& Color, ETextJustify::Type Justify = ETextJustify::Left, bool bWrap = false)
	{
		UTextBlock* T = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Text));
		T->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", Size));
		T->SetColorAndOpacity(FSlateColor(Color));
		T->SetJustification(Justify);
		T->SetAutoWrapText(bWrap);
		T->SetShadowOffset(FVector2D(1.5f, 1.5f));
		T->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f));
		return T;
	}
}

UButton* UWrongBodyLobbyWidget::CreatePillBtn(UPanelWidget* Parent, const FString& Label, const TCHAR* PillBase, int32 FontSize, float Width, float Height, UTextBlock** OutText)
{
	UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	FButtonStyle Style = Btn->GetStyle();
	auto SetState = [&](FSlateBrush& Brush, const TCHAR* State)
	{
		const FString Path = FString::Printf(TEXT("/Game/WrongBody/UI/Panels/%s_%s.%s_%s"), PillBase, State, PillBase, State);
		if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, *Path))
		{
			Brush.SetResourceObject(Tex);
			Brush.DrawAs = ESlateBrushDrawType::Box;
			Brush.Margin = FMargin(0.20f, 0.28f);
			Brush.ImageSize = FVector2D(Width, Height);
			Brush.TintColor = FSlateColor(FLinearColor::White);
		}
	};
	SetState(Style.Normal, TEXT("normal"));
	SetState(Style.Hovered, TEXT("hover"));
	SetState(Style.Pressed, TEXT("pressed"));
	Style.Disabled = Style.Normal;
	Style.NormalPadding = FMargin(12.0f, 6.0f);
	Style.PressedPadding = FMargin(12.0f, 8.0f, 12.0f, 4.0f);
	Btn->SetStyle(Style);
	Btn->SetBackgroundColor(FLinearColor::White);

	UTextBlock* Txt = MakeLobbyText(WidgetTree, Label, FontSize, FLinearColor::White, ETextJustify::Center, false);
	Btn->AddChild(Txt);
	if (OutText) *OutText = Txt;

	USizeBox* SBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SBox->SetWidthOverride(Width);
	SBox->SetHeightOverride(Height);
	SBox->AddChild(Btn);

	if (UHorizontalBox* HBox = Cast<UHorizontalBox>(Parent))
	{
		if (UHorizontalBoxSlot* S = HBox->AddChildToHorizontalBox(SBox))
		{
			S->SetPadding(FMargin(6.0f, 0.0f));
			S->SetVerticalAlignment(VAlign_Center);
		}
	}
	return Btn;
}

TSharedRef<SWidget> UWrongBodyLobbyWidget::RebuildWidget()
{
	if (!WidgetTree) return Super::RebuildWidget();
	if (bLayoutBuilt && WidgetTree->RootWidget) return Super::RebuildWidget();
	bLayoutBuilt = true;

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	WidgetTree->RootWidget = Root;

	// === TOP BAR ===
	UHorizontalBox* TopBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(TopBar))
	{
		S->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 0.0f));
		S->SetOffsets(FMargin(24.0f, 16.0f, 24.0f, 64.0f));
	}

	if (UButton* LeaveBtn = CreatePillBtn(TopBar, TEXT("LEAVE LOBBY"), TEXT("Pill_Red"), 13, 150.0f, 48.0f))
	{
		LeaveBtn->OnClicked.AddDynamic(this, &UWrongBodyLobbyWidget::OnLeaveLobbyClicked);
	}

	UBorder* TitleCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyLobby9Slice(TitleCard, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.08f, 0.12f, 0.24f, 0.92f), FMargin(20.0f, 8.0f));
	UVerticalBox* TitleVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	TitleVBox->AddChildToVerticalBox(MakeLobbyText(WidgetTree, TEXT("MULTIPLAYER LOBBY"), 20, FLinearColor(1.0f, 0.88f, 0.25f), ETextJustify::Center));
	HeaderSubText = MakeLobbyText(WidgetTree, TEXT("LAN-LOBBY  •  WAITING FOR PLAYERS"), 11, FLinearColor(0.76f, 0.92f, 1.0f), ETextJustify::Center);
	TitleVBox->AddChildToVerticalBox(HeaderSubText);
	TitleCard->SetContent(TitleVBox);
	if (UHorizontalBoxSlot* S = TopBar->AddChildToHorizontalBox(TitleCard))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetPadding(FMargin(14.0f, 0.0f));
		S->SetVerticalAlignment(VAlign_Center);
	}

	UBorder* CountCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyLobby9Slice(CountCard, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.10f, 0.16f, 0.30f, 0.94f), FMargin(16.0f, 10.0f));
	PlayerCountText = MakeLobbyText(WidgetTree, TEXT("PLAYERS: 1 / 8"), 14, FLinearColor(0.36f, 1.0f, 0.72f), ETextJustify::Center);
	CountCard->SetContent(PlayerCountText);
	if (UHorizontalBoxSlot* S = TopBar->AddChildToHorizontalBox(CountCard))
	{
		S->SetVerticalAlignment(VAlign_Center);
	}

	// === LEFT PLAYER LIST PANEL (leaves center/right open for live 3D lobby characters!) ===
	UBorder* LeftPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyLobby9Slice(LeftPanel, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.06f, 0.09f, 0.20f, 0.88f), FMargin(14.0f, 12.0f));
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(LeftPanel))
	{
		S->SetAnchors(FAnchors(0.0f, 0.0f, 0.0f, 1.0f));
		S->SetOffsets(FMargin(24.0f, 92.0f, 380.0f, 94.0f));
	}

	UVerticalBox* LeftVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	LeftPanel->SetContent(LeftVBox);

	UBorder* ListHdr = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ListHdr->SetBrushColor(FLinearColor(0.14f, 0.48f, 0.92f, 0.88f));
	ListHdr->SetPadding(FMargin(10.0f, 6.0f));
	ListHdr->SetContent(MakeLobbyText(WidgetTree, TEXT("CONNECTED RUNNERS"), 13, FLinearColor::White));
	if (UVerticalBoxSlot* S = LeftVBox->AddChildToVerticalBox(ListHdr))
	{
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	}

	UScrollBox* PlayerScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	if (UVerticalBoxSlot* S = LeftVBox->AddChildToVerticalBox(PlayerScroll))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	PlayerListBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	PlayerScroll->AddChild(PlayerListBox);

	// === BOTTOM ACTION BAR ===
	UBorder* FooterCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyLobby9Slice(FooterCard, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.06f, 0.09f, 0.20f, 0.92f), FMargin(16.0f, 10.0f));
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(FooterCard))
	{
		S->SetAnchors(FAnchors(0.0f, 1.0f, 1.0f, 1.0f));
		S->SetOffsets(FMargin(24.0f, -84.0f, 24.0f, 70.0f));
	}

	UHorizontalBox* FooterRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	FooterCard->SetContent(FooterRow);

	PrevStageBtn = CreatePillBtn(FooterRow, TEXT("<"), TEXT("Pill_Blue"), 16, 44.0f, 44.0f);
	if (PrevStageBtn) PrevStageBtn->OnClicked.AddDynamic(this, &UWrongBodyLobbyWidget::OnPrevStageClicked);

	StageNameText = MakeLobbyText(WidgetTree, TEXT("STAGE 1: KITCHEN"), 13, FLinearColor(1.0f, 0.92f, 0.65f), ETextJustify::Center);
	if (UHorizontalBoxSlot* S = FooterRow->AddChildToHorizontalBox(StageNameText))
	{
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(8.0f, 0.0f));
	}

	NextStageBtn = CreatePillBtn(FooterRow, TEXT(">"), TEXT("Pill_Blue"), 16, 44.0f, 44.0f);
	if (NextStageBtn) NextStageBtn->OnClicked.AddDynamic(this, &UWrongBodyLobbyWidget::OnNextStageClicked);

	StatusText = MakeLobbyText(WidgetTree, TEXT("Waiting for players..."), 13, FLinearColor(0.84f, 0.94f, 1.0f), ETextJustify::Left, true);
	if (UHorizontalBoxSlot* S = FooterRow->AddChildToHorizontalBox(StatusText))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(14.0f, 0.0f));
	}

	ReadyBtn = CreatePillBtn(FooterRow, TEXT("READY UP"), TEXT("Pill_Green"), 14, 165.0f, 48.0f, &ReadyBtnText);
	if (ReadyBtn) ReadyBtn->OnClicked.AddDynamic(this, &UWrongBodyLobbyWidget::OnReadyClicked);

	StartBtn = CreatePillBtn(FooterRow, TEXT("START MATCH"), TEXT("Pill_Gold"), 15, 195.0f, 48.0f);
	if (StartBtn) StartBtn->OnClicked.AddDynamic(this, &UWrongBodyLobbyWidget::OnStartMatchClicked);

	return Super::RebuildWidget();
}

void UWrongBodyLobbyWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UWorld* W = GetWorld())
	{
		if (AWrongBodyLobbyGameState* LGS = W->GetGameState<AWrongBodyLobbyGameState>())
		{
			LGS->OnLobbyStateChanged.AddUObject(this, &UWrongBodyLobbyWidget::RefreshLobbyUI);
		}
		W->GetTimerManager().SetTimer(RefreshTimerHandle, this, &UWrongBodyLobbyWidget::RefreshLobbyUI, 0.5f, true);
	}
	RefreshLobbyUI();
}

void UWrongBodyLobbyWidget::NativeDestruct()
{
	if (UWorld* W = GetWorld())
	{
		W->GetTimerManager().ClearTimer(RefreshTimerHandle);
	}
	Super::NativeDestruct();
}

void UWrongBodyLobbyWidget::SetLocalStatusMessage(const FString& InMsg)
{
	if (StatusText)
	{
		StatusText->SetText(FText::FromString(InMsg));
	}
}

void UWrongBodyLobbyWidget::RefreshLobbyUI()
{
	UWorld* W = GetWorld();
	if (!W) return;

	AWrongBodyLobbyGameState* LGS = W->GetGameState<AWrongBodyLobbyGameState>();
	APlayerController* LocalPC = GetOwningPlayer();
	AWrongBodyPlayerState* LocalPS = LocalPC ? LocalPC->GetPlayerState<AWrongBodyPlayerState>() : nullptr;
	const bool bLocalIsHost = LocalPC && (LocalPC->HasAuthority() || (LocalPS && LocalPS->bIsHost));

	if (LGS)
	{
		const int32 NumPlayers = LGS->PlayerArray.Num();
		if (PlayerCountText)
		{
			PlayerCountText->SetText(FText::FromString(FString::Printf(TEXT("PLAYERS: %d / %d (MIN %d)"), NumPlayers, LGS->MaxPlayers, LGS->MinPlayersToStart)));
		}
		if (HeaderSubText)
		{
			HeaderSubText->SetText(FText::FromString(FString::Printf(TEXT("%s  •  CAST_V3 MULTIPLAYER LOBBY"), *LGS->LobbyCode)));
		}
		if (StatusText && !LGS->LobbyStatusMessage.IsEmpty())
		{
			StatusText->SetText(FText::FromString(LGS->LobbyStatusMessage));
		}
		if (StageNameText)
		{
			static const TCHAR* StageLabels[4] = { TEXT("STAGE 1: KITCHEN"), TEXT("STAGE 2: SKY FACTORY"), TEXT("STAGE 3: ROOFTOP"), TEXT("STAGE 4: NEON ARENA") };
			StageNameText->SetText(FText::FromString(StageLabels[FMath::Clamp(LGS->SelectedStageIndex, 0, 3)]));
		}
	}

	if (StartBtn)
	{
		StartBtn->SetVisibility(bLocalIsHost ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (PrevStageBtn) PrevStageBtn->SetVisibility(bLocalIsHost ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (NextStageBtn) NextStageBtn->SetVisibility(bLocalIsHost ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	if (ReadyBtnText && LocalPS)
	{
		ReadyBtnText->SetText(FText::FromString(LocalPS->bIsReadyInLobby ? TEXT("UNREADY") : TEXT("READY UP")));
	}

	if (PlayerListBox && LGS && WidgetTree)
	{
		PlayerListBox->ClearChildren();
		for (APlayerState* BasePS : LGS->PlayerArray)
		{
			const AWrongBodyPlayerState* PS = Cast<AWrongBodyPlayerState>(BasePS);
			if (!PS) continue;

			const FWrongBodyCastV3Info* CharInfo = FWrongBodyCastV3Catalog::FindById(PS->SelectedCharacterId);
			const FLinearColor Accent = CharInfo ? CharInfo->AccentColor : FLinearColor(0.3f, 0.7f, 1.0f);
			const FString CharName = CharInfo ? CharInfo->DisplayName.ToString() : PS->SelectedCharacterId.ToString();

			UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			ApplyLobby9Slice(Card, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.12f, 0.17f, 0.32f, 0.95f), FMargin(12.0f, 8.0f));
			if (UVerticalBoxSlot* CS = PlayerListBox->AddChildToVerticalBox(Card))
			{
				CS->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
			}

			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
			Card->SetContent(Row);

			UBorder* Swatch = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			Swatch->SetBrushColor(Accent);
			USizeBox* SwatchBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			SwatchBox->SetWidthOverride(10.0f);
			SwatchBox->SetHeightOverride(34.0f);
			SwatchBox->AddChild(Swatch);
			if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(SwatchBox))
			{
				S->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));
				S->SetVerticalAlignment(VAlign_Center);
			}

			UVerticalBox* InfoCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
			InfoCol->AddChildToVerticalBox(MakeLobbyText(WidgetTree, PS->GetLobbyDisplayName(), 14, FLinearColor::White));
			InfoCol->AddChildToVerticalBox(MakeLobbyText(WidgetTree, FString::Printf(TEXT("%s  •  SLOT %d"), *CharName, PS->LobbySlotIndex + 1), 11, FLinearColor(0.75f, 0.88f, 1.0f)));
			if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(InfoCol))
			{
				S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
				S->SetVerticalAlignment(VAlign_Center);
			}

			if (PS->bIsHost)
			{
				UBorder* HostBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
				HostBadge->SetBrushColor(FLinearColor(0.98f, 0.72f, 0.12f, 1.0f));
				HostBadge->SetPadding(FMargin(7.0f, 3.0f));
				HostBadge->SetContent(MakeLobbyText(WidgetTree, TEXT("HOST"), 10, FLinearColor(0.10f, 0.06f, 0.02f)));
				if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(HostBadge))
				{
					S->SetVerticalAlignment(VAlign_Center);
					S->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f));
				}
			}

			UBorder* ReadyBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			ReadyBadge->SetBrushColor(PS->bIsReadyInLobby ? FLinearColor(0.14f, 0.78f, 0.36f, 1.0f) : FLinearColor(0.78f, 0.36f, 0.14f, 1.0f));
			ReadyBadge->SetPadding(FMargin(8.0f, 3.0f));
			ReadyBadge->SetContent(MakeLobbyText(WidgetTree, PS->bIsReadyInLobby ? TEXT("READY") : TEXT("WAIT"), 10, FLinearColor::White));
			if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(ReadyBadge))
			{
				S->SetVerticalAlignment(VAlign_Center);
			}
		}
	}
}

void UWrongBodyLobbyWidget::OnReadyClicked()
{
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (AWrongBodyPlayerState* PS = PC->GetPlayerState<AWrongBodyPlayerState>())
		{
			PS->SetReadyInLobby(!PS->bIsReadyInLobby);
			RefreshLobbyUI();
		}
	}
}

void UWrongBodyLobbyWidget::OnStartMatchClicked()
{
	if (AWrongBodyPlayerController* PC = Cast<AWrongBodyPlayerController>(GetOwningPlayer()))
	{
		PC->ServerRequestStartMatch();
	}
}

void UWrongBodyLobbyWidget::OnLeaveLobbyClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->LeaveLobby();
	}
}

void UWrongBodyLobbyWidget::OnPrevStageClicked()
{
	if (AWrongBodyPlayerController* PC = Cast<AWrongBodyPlayerController>(GetOwningPlayer()))
	{
		if (AWrongBodyLobbyGameState* LGS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyLobbyGameState>() : nullptr)
		{
			PC->ServerRequestSetLobbyStage((LGS->SelectedStageIndex + 3) % 4);
		}
	}
}

void UWrongBodyLobbyWidget::OnNextStageClicked()
{
	if (AWrongBodyPlayerController* PC = Cast<AWrongBodyPlayerController>(GetOwningPlayer()))
	{
		if (AWrongBodyLobbyGameState* LGS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyLobbyGameState>() : nullptr)
		{
			PC->ServerRequestSetLobbyStage((LGS->SelectedStageIndex + 1) % 4);
		}
	}
}
