#include "WrongBodyMainMenuWidget.h"
#include "WrongBodyCharacter.h"
#include "WrongBodyCharSelectWidget.h"
#include "WrongBodyCharCustomWidget.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyShowcaseActor.h"
#include "WrongBodyStageData.h"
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
#include "Components/ScrollBox.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/EditableTextBox.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Styling/CoreStyle.h"

namespace
{
	struct FElemItemMeta
	{
		const TCHAR* Name;
		int32 Rarity; // 0=Common, 1=Rare, 2=Epic, 3=Legendary
		int32 Cost;
		const TCHAR* ThumbName;
	};

	const TArray<FElemItemMeta>& GetCatalogForCategory(int32 CatIdx)
	{
		static const TArray<FElemItemMeta> Cat0 = {
			{ TEXT("Urban Explorer"),   2,   0, TEXT("Thumb_Outfits_0") },
			{ TEXT("Crimson Striker"),  0, 150, TEXT("Thumb_Outfits_1") },
			{ TEXT("Lagoon Runner"),    1, 200, TEXT("Thumb_Outfits_2") },
			{ TEXT("Neon Phantom"),     2, 250, TEXT("Thumb_Outfits_3") },
			{ TEXT("Glacier Parka"),    0, 300, TEXT("Thumb_Outfits_4") },
			{ TEXT("Stealth Raider"),   1, 350, TEXT("Thumb_Outfits_5") },
			{ TEXT("Emerald Ranger"),   0, 400, TEXT("Thumb_Outfits_6") },
			{ TEXT("Varsity Captain"),  1, 450, TEXT("Thumb_Outfits_7") },
			{ TEXT("Royal Sovereign"),  3, 600, TEXT("Thumb_Outfits_8") },
			{ TEXT("Celestial Archon"), 3, 750, TEXT("Thumb_Outfits_9") },
		};
		static const TArray<FElemItemMeta> Cat1 = {
			{ TEXT("Clean Head"),       0,   0, TEXT("Thumb_Head_0") },
			{ TEXT("Master Chef Hat"),  1,  60, TEXT("Thumb_Head_1") },
			{ TEXT("Royal Crown"),      3, 180, TEXT("Thumb_Head_2") },
			{ TEXT("Cyber Cat Ears"),   2, 160, TEXT("Thumb_Head_3") },
			{ TEXT("Pirate Bandana"),   1, 100, TEXT("Thumb_Head_4") },
			{ TEXT("Neon Beats"),       2, 140, TEXT("Thumb_Head_5") },
		};
		static const TArray<FElemItemMeta> Cat2 = {
			{ TEXT("Chestnut Classic"), 0,   0, TEXT("Thumb_Hair_0") },
			{ TEXT("Frost Silver"),     1,   0, TEXT("Thumb_Hair_1") },
			{ TEXT("Inferno Crimson"),  1,  90, TEXT("Thumb_Hair_2") },
			{ TEXT("Neon Cyan"),        2, 120, TEXT("Thumb_Hair_3") },
			{ TEXT("Solar Blonde"),     1,  80, TEXT("Thumb_Hair_4") },
			{ TEXT("Mystic Violet"),    3, 150, TEXT("Thumb_Hair_5") },
		};
		static const TArray<FElemItemMeta> Cat3 = {
			{ TEXT("Warm Amber"),       0,   0, TEXT("Thumb_Eyes_0") },
			{ TEXT("Sapphire Ocean"),   1,   0, TEXT("Thumb_Eyes_1") },
			{ TEXT("Emerald Mint"),     1,  80, TEXT("Thumb_Eyes_2") },
			{ TEXT("Crimson Blaze"),    2, 110, TEXT("Thumb_Eyes_3") },
			{ TEXT("Violet Mystic"),    2, 130, TEXT("Thumb_Eyes_4") },
			{ TEXT("Golden Star"),      3, 160, TEXT("Thumb_Eyes_5") },
		};
		static const TArray<FElemItemMeta> Cat4 = {
			{ TEXT("Clean Face"),       0,   0, TEXT("Thumb_Face_0") },
			{ TEXT("Gold Aviators"),    1,  90, TEXT("Thumb_Face_1") },
			{ TEXT("Cyber Visor"),      2, 140, TEXT("Thumb_Face_2") },
			{ TEXT("Scholar Rounds"),   0,  70, TEXT("Thumb_Face_3") },
			{ TEXT("Starry Cheek"),     1,  80, TEXT("Thumb_Face_4") },
			{ TEXT("Magenta Shades"),   3, 170, TEXT("Thumb_Face_5") },
		};
		static const TArray<FElemItemMeta> Cat5 = {
			{ TEXT("No Back Gear"),     0,   0, TEXT("Thumb_Back_0") },
			{ TEXT("Explorer Pack"),    1, 100, TEXT("Thumb_Back_1") },
			{ TEXT("Celestial Wings"),  3, 320, TEXT("Thumb_Back_2") },
			{ TEXT("Turbo Jetpack"),    2, 240, TEXT("Thumb_Back_3") },
			{ TEXT("Cyber Wings"),      3, 280, TEXT("Thumb_Back_4") },
			{ TEXT("Hero Cape"),        2, 200, TEXT("Thumb_Back_5") },
		};
		static const TArray<FElemItemMeta> Cat6 = {
			{ TEXT("Bare Hands"),       0,   0, TEXT("Thumb_Hands_0") },
			{ TEXT("Striker Wraps"),    0,  60, TEXT("Thumb_Hands_1") },
			{ TEXT("Gold Gauntlets"),   3, 150, TEXT("Thumb_Hands_2") },
			{ TEXT("Cyber Cuffs"),      2, 120, TEXT("Thumb_Hands_3") },
			{ TEXT("Flame Wraps"),      1,  90, TEXT("Thumb_Hands_4") },
			{ TEXT("Frost Bracers"),    2, 110, TEXT("Thumb_Hands_5") },
		};
		static const TArray<FElemItemMeta> Cat7 = {
			{ TEXT("Classic Whites"),   0,   0, TEXT("Thumb_Feet_0") },
			{ TEXT("Urban Golds"),      1,  80, TEXT("Thumb_Feet_1") },
			{ TEXT("Crimson Highs"),    1,  90, TEXT("Thumb_Feet_2") },
			{ TEXT("Aqua Aero"),        2, 120, TEXT("Thumb_Feet_3") },
			{ TEXT("Cosmic Boots"),     2, 140, TEXT("Thumb_Feet_4") },
			{ TEXT("Sovereign Kicks"),  3, 180, TEXT("Thumb_Feet_5") },
		};
		static const TArray<FElemItemMeta> Cat8 = {
			{ TEXT("Flame Red Suit"),   0,   0, TEXT("Thumb_Colors_0") },
			{ TEXT("Ocean Blue Suit"),  0,  50, TEXT("Thumb_Colors_1") },
			{ TEXT("Solar Gold Suit"),  1,  75, TEXT("Thumb_Colors_2") },
			{ TEXT("Cyber Mint Suit"),  1, 100, TEXT("Thumb_Colors_3") },
			{ TEXT("Neon Purple Suit"), 2, 120, TEXT("Thumb_Colors_4") },
			{ TEXT("Lava Orange Suit"), 2, 150, TEXT("Thumb_Colors_5") },
			{ TEXT("Aqua Cyan Suit"),   2, 180, TEXT("Thumb_Colors_6") },
			{ TEXT("Bubblegum Pink"),   3, 200, TEXT("Thumb_Colors_7") },
		};
		static const TArray<FElemItemMeta> Cat9 = {
			{ TEXT("Champion Wave"),    0,   0, TEXT("Thumb_Emotes_0") },
			{ TEXT("Neon Breakdance"),  2, 140, TEXT("Thumb_Emotes_1") },
			{ TEXT("Victory Backflip"), 2, 160, TEXT("Thumb_Emotes_2") },
			{ TEXT("Chef Stir Cheer"),  1, 100, TEXT("Thumb_Emotes_3") },
			{ TEXT("Cosmic Levitate"),  3, 220, TEXT("Thumb_Emotes_4") },
			{ TEXT("Flame Salute"),     1, 110, TEXT("Thumb_Emotes_5") },
		};
		static const TArray<FElemItemMeta> Cat10 = {
			{ TEXT("No Aura Effect"),   0,   0, TEXT("Thumb_Effects_0") },
			{ TEXT("Cyber Plasma"),     2, 160, TEXT("Thumb_Effects_1") },
			{ TEXT("Volcano Ember"),    2, 180, TEXT("Thumb_Effects_2") },
			{ TEXT("Arcane Halo"),      3, 240, TEXT("Thumb_Effects_3") },
			{ TEXT("Emerald Breeze"),   1, 120, TEXT("Thumb_Effects_4") },
			{ TEXT("Golden Nova"),      3, 300, TEXT("Thumb_Effects_5") },
		};

		static const TArray<FElemItemMeta>* Table[] = { &Cat0, &Cat1, &Cat2, &Cat3, &Cat4, &Cat5, &Cat6, &Cat7, &Cat8, &Cat9, &Cat10 };
		return *Table[FMath::Clamp(CatIdx, 0, 10)];
	}

	UTexture2D* LoadUITex(const FString& AssetPath)
	{
		return LoadObject<UTexture2D>(nullptr, *AssetPath);
	}

	void SetButtonTexStyle(UButton* Btn, const FString& NormalPath, const FString& HoverPath, const FString& PressedPath, const FVector2D& Size, bool bBox = false, const FMargin& BoxMargin = FMargin(0.22f))
	{
		if (!Btn) return;
		FButtonStyle Style = Btn->GetStyle();
		auto FillBrush = [&](FSlateBrush& B, const FString& Path, const FLinearColor& Tint)
		{
			if (UTexture2D* T = LoadUITex(Path))
			{
				B.SetResourceObject(T);
				B.ImageSize = Size;
				B.DrawAs = bBox ? ESlateBrushDrawType::Box : ESlateBrushDrawType::Image;
				B.Margin = BoxMargin;
				B.TintColor = FSlateColor(Tint);
			}
		};
		FillBrush(Style.Normal, NormalPath, FLinearColor::White);
		FillBrush(Style.Hovered, HoverPath.IsEmpty() ? NormalPath : HoverPath, HoverPath.IsEmpty() ? FLinearColor(1.12f, 1.12f, 1.12f, 1.0f) : FLinearColor::White);
		FillBrush(Style.Pressed, PressedPath.IsEmpty() ? NormalPath : PressedPath, PressedPath.IsEmpty() ? FLinearColor(0.86f, 0.86f, 0.86f, 1.0f) : FLinearColor::White);
		Style.Disabled = Style.Normal;
		Style.NormalPadding = FMargin(0.0f);
		Style.PressedPadding = FMargin(0.0f);
		Btn->SetStyle(Style);
		Btn->SetBackgroundColor(FLinearColor::White);
		Btn->SetColorAndOpacity(FLinearColor::White);
	}
}

void UWrongBodySessionRowButton::OnJoinClicked()
{
	if (GameInstance && SessionIndex >= 0)
	{
		GameInstance->JoinGameByIndex(SessionIndex);
	}
}

void UWrongBodyShopSkinButton::OnSkinClicked()
{
	if (!GameInstance) return;
	const bool bChanged = bIsHat
		? GameInstance->BuyOrEquipHat(SkinIndex, Cost)
		: GameInstance->BuyOrEquipSkin(SkinIndex, Cost);
	if (bChanged && OwnerMenu)
	{
		OwnerMenu->RefreshAfterShop();
	}
}

void UWrongBodyElemActionButton::OnActionClicked()
{
	if (OwnerMenu)
	{
		OwnerMenu->HandleElemAction(ActionType, ActionArg);
	}
}

void UWrongBodyMainMenuWidget::RefreshAfterShop()
{
	RebuildElemGrid();
	SyncAllLabels();
}

TSharedRef<SWidget> UWrongBodyMainMenuWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget && !bLayoutBuilt)
	{
		BuildDefaultLayout();
	}
	return Super::RebuildWidget();
}

static FString ResolvePillPath(const FLinearColor& C, const TCHAR* State)
{
	if (C.R > 0.75f && C.G > 0.40f && C.B < 0.30f) return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Gold_%s.Pill_Gold_%s"), State, State);
	if (C.R > 0.65f && C.G < 0.38f && C.B < 0.38f) return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Red_%s.Pill_Red_%s"), State, State);
	if (C.G > 0.50f && C.R < 0.30f) return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Green_%s.Pill_Green_%s"), State, State);
	if (C.B > 0.65f && C.R > 0.35f) return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Purple_%s.Pill_Purple_%s"), State, State);
	if (C.B > 0.50f && C.G > 0.30f && C.R < 0.30f) return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Blue_%s.Pill_Blue_%s"), State, State);
	return FString::Printf(TEXT("/Game/WrongBody/UI/Panels/Pill_Slate_%s.Pill_Slate_%s"), State, State);
}

void UWrongBodyMainMenuWidget::ApplyPanel9Slice(UBorder* Border, const TCHAR* AssetPath, const FMargin& Padding, float BoxMargin)
{
	if (!Border) return;
	Border->SetPadding(Padding);
	Border->SetBrushColor(FLinearColor::White);
	if (UTexture2D* Tex = LoadObject<UTexture2D>(nullptr, AssetPath))
	{
		FSlateBrush Brush;
		Brush.SetResourceObject(Tex);
		Brush.DrawAs = ESlateBrushDrawType::Box;
		Brush.Margin = FMargin(BoxMargin);
		Brush.ImageSize = FVector2D(192.0f, 192.0f);
		Brush.TintColor = FSlateColor(FLinearColor::White);
		Border->SetBrush(Brush);
	}
}

UButton* UWrongBodyMainMenuWidget::CreateStyledButton(UPanelWidget* Parent, const FString& Label, const FLinearColor& BgColor, int32 FontSize, UTextBlock** OutText, float PadV, const TCHAR* PillOverride)
{
	UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	FButtonStyle Style = Btn->GetStyle();
	auto SetPill = [&](FSlateBrush& B, const TCHAR* State)
	{
		const FString Path = PillOverride
			? FString::Printf(TEXT("/Game/WrongBody/UI/Panels/%s_%s.%s_%s"), PillOverride, State, PillOverride, State)
			: ResolvePillPath(BgColor, State);
		if (UTexture2D* T = LoadObject<UTexture2D>(nullptr, *Path))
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
		if (UVerticalBoxSlot* BtnSlot = VBox->AddChildToVerticalBox(Btn))
		{
			BtnSlot->SetPadding(FMargin(0.0f, PadV));
		}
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

UButton* UWrongBodyMainMenuWidget::CreateMockupHomeButton(UPanelWidget* Parent, const FString& Label, const FString& StylePrefix, const FString& IconName, int32 FontSize, float Width, float Height)
{
	USizeBox* SBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	SBox->SetWidthOverride(Width);
	SBox->SetHeightOverride(Height);

	UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	SetButtonTexStyle(
		Btn,
		FString::Printf(TEXT("/Game/WrongBody/UI/Buttons/%s_normal.%s_normal"), *StylePrefix, *StylePrefix),
		FString::Printf(TEXT("/Game/WrongBody/UI/Buttons/%s_hover.%s_hover"), *StylePrefix, *StylePrefix),
		FString::Printf(TEXT("/Game/WrongBody/UI/Buttons/%s_pressed.%s_pressed"), *StylePrefix, *StylePrefix),
		FVector2D(Width, Height));

	SBox->AddChild(Btn);
	if (UVerticalBox* VBox = Cast<UVerticalBox>(Parent))
	{
		if (UVerticalBoxSlot* VSlot = VBox->AddChildToVerticalBox(SBox))
		{
			VSlot->SetHorizontalAlignment(HAlign_Center);
			VSlot->SetPadding(FMargin(0.0f, 4.0f));
		}
	}
	return Btn;
}

UTextBlock* UWrongBodyMainMenuWidget::CreateLabel(UPanelWidget* Parent, const FString& Text, int32 FontSize, const FLinearColor& Color, ETextJustify::Type Justify, float PadV)
{
	UTextBlock* Txt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Txt->SetText(FText::FromString(Text));
	Txt->SetColorAndOpacity(FSlateColor(Color));
	Txt->SetJustification(Justify);
	Txt->SetAutoWrapText(true);
	Txt->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", FontSize));

	if (UVerticalBox* VBox = Cast<UVerticalBox>(Parent))
	{
		if (UVerticalBoxSlot* TxtSlot = VBox->AddChildToVerticalBox(Txt))
		{
			TxtSlot->SetPadding(FMargin(0.0f, PadV));
		}
	}
	return Txt;
}

void UWrongBodyMainMenuWidget::BuildDefaultLayout()
{
	bLayoutBuilt = true;
	SetIsFocusable(true);
	PersistentHandlers.Reset();
	DynamicGridHandlers.Reset();
	SessionHandlers.Reset();

	MainViewSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("MainViewSwitcher"));
	WidgetTree->RootWidget = MainViewSwitcher;

	// =========================================================================
	// VIEW 0: HOME PAGE (Mockup 4 Stages + Modals for Play & Settings)
	// =========================================================================
	UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RootCanvas"));
	MainViewSwitcher->AddChild(RootCanvas);

	HomeBackdrop = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("HomeBackdrop"));
	if (UCanvasPanelSlot* BgSlot = RootCanvas->AddChildToCanvas(HomeBackdrop))
	{
		BgSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		BgSlot->SetOffsets(FMargin(0.0f));
	}

	// Top-right glossy pill bar
	UBorder* TopBar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TopBar"));
	ApplyPanel9Slice(TopBar, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FMargin(18.0f, 10.0f));
	if (UCanvasPanelSlot* TopSlot = RootCanvas->AddChildToCanvas(TopBar))
	{
		TopSlot->SetAnchors(FAnchors(1.0f, 0.0f, 1.0f, 0.0f));
		TopSlot->SetAlignment(FVector2D(1.0f, 0.0f));
		TopSlot->SetPosition(FVector2D(-24.0f, 18.0f));
		TopSlot->SetAutoSize(true);
	}
	UHorizontalBox* TopHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	TopBar->SetContent(TopHBox);
	TopPlayerText = CreateLabel(nullptr, TEXT("CHEF"), 14, FLinearColor(0.88f, 0.96f, 1.0f, 1.0f));
	if (TopPlayerText) TopPlayerText->SetAutoWrapText(false);
	if (UHorizontalBoxSlot* S1 = TopHBox->AddChildToHorizontalBox(TopPlayerText)) { S1->SetVerticalAlignment(VAlign_Center); S1->SetPadding(FMargin(6.0f, 0.0f)); }
	TopCoinsText = CreateLabel(nullptr, TEXT("COINS: 600"), 14, FLinearColor(1.0f, 0.86f, 0.22f, 1.0f));
	if (TopCoinsText) TopCoinsText->SetAutoWrapText(false);
	if (UHorizontalBoxSlot* S2 = TopHBox->AddChildToHorizontalBox(TopCoinsText)) { S2->SetVerticalAlignment(VAlign_Center); S2->SetPadding(FMargin(14.0f, 0.0f, 10.0f, 0.0f)); }
	TopSelectedCharText = CreateLabel(nullptr, TEXT("RUNNER: SPARK"), 13, FLinearColor(0.38f, 1.0f, 0.78f, 1.0f));
	if (TopSelectedCharText) TopSelectedCharText->SetAutoWrapText(false);
	if (UHorizontalBoxSlot* S3 = TopHBox->AddChildToHorizontalBox(TopSelectedCharText)) { S3->SetVerticalAlignment(VAlign_Center); S3->SetPadding(FMargin(4.0f, 0.0f, 10.0f, 0.0f)); }
	if (UButton* CharBtn = CreateStyledButton(TopHBox, TEXT("CHARACTERS"), FLinearColor(0.95f, 0.72f, 0.12f, 1.0f), 12, nullptr, 0.0f, TEXT("Pill_Gold")))
	{
		CharBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnCharactersMenuClicked);
	}
	if (UButton* ElemShortcutBtn = CreateStyledButton(TopHBox, TEXT("ELEMENTARY"), FLinearColor(0.55f, 0.28f, 0.85f, 1.0f), 12, nullptr, 0.0f, TEXT("Pill_Purple")))
	{
		ElemShortcutBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnShopMenuClicked);
	}
	if (UButton* InvBtn = CreateStyledButton(TopHBox, TEXT("INVITE FRIENDS"), FLinearColor(0.16f, 0.56f, 0.92f, 1.0f), 12, nullptr, 0.0f, TEXT("Pill_Blue")))
	{
		InvBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnInviteFriendsClicked);
	}

	// Center Home Stack
	UVerticalBox* CenterStack = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CenterStack"));
	if (UCanvasPanelSlot* CenterSlot = RootCanvas->AddChildToCanvas(CenterStack))
	{
		CenterSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		CenterSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CenterSlot->SetAutoSize(true);
	}

	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* TRSlot = CenterStack->AddChildToVerticalBox(TitleRow))
	{
		TRSlot->SetHorizontalAlignment(HAlign_Center);
		TRSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 2.0f));
	}

	auto MakeArrowBtn = [this](const TCHAR* TexPrefix) -> UButton*
	{
		UButton* ArrowBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		SetButtonTexStyle(
			ArrowBtn,
			FString::Printf(TEXT("/Game/WrongBody/UI/Buttons/%s_normal.%s_normal"), TexPrefix, TexPrefix),
			FString::Printf(TEXT("/Game/WrongBody/UI/Buttons/%s_hover.%s_hover"), TexPrefix, TexPrefix),
			FString::Printf(TEXT("/Game/WrongBody/UI/Buttons/%s_pressed.%s_pressed"), TexPrefix, TexPrefix),
			FVector2D(76.0f, 76.0f));
		return ArrowBtn;
	};

	if (UButton* PrevBtn = MakeArrowBtn(TEXT("Btn_ArrowL")))
	{
		PrevBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnPrevStageClicked);
		USizeBox* ASBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		ASBox->SetWidthOverride(76.0f);
		ASBox->SetHeightOverride(76.0f);
		ASBox->AddChild(PrevBtn);
		if (UHorizontalBoxSlot* PS = TitleRow->AddChildToHorizontalBox(ASBox)) { PS->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f)); PS->SetVerticalAlignment(VAlign_Center); }
	}

	USizeBox* LogoBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	LogoBox->SetWidthOverride(780.0f);
	LogoBox->SetHeightOverride(205.0f);
	LogoImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("LogoImage"));
	LogoBox->AddChild(LogoImage);
	if (UHorizontalBoxSlot* TSlot = TitleRow->AddChildToHorizontalBox(LogoBox))
	{
		TSlot->SetVerticalAlignment(VAlign_Center);
	}

	if (UButton* NextBtn = MakeArrowBtn(TEXT("Btn_ArrowR")))
	{
		NextBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnNextStageClicked);
		USizeBox* ASBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		ASBox->SetWidthOverride(76.0f);
		ASBox->SetHeightOverride(76.0f);
		ASBox->AddChild(NextBtn);
		if (UHorizontalBoxSlot* NS = TitleRow->AddChildToHorizontalBox(ASBox)) { NS->SetPadding(FMargin(10.0f, 0.0f, 0.0f, 0.0f)); NS->SetVerticalAlignment(VAlign_Center); }
	}

	UBorder* StageBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPanel9Slice(StageBadge, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FMargin(24.0f, 10.0f));
	if (UVerticalBoxSlot* SBSlot = CenterStack->AddChildToVerticalBox(StageBadge))
	{
		SBSlot->SetHorizontalAlignment(HAlign_Center);
		SBSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}
	StageBadgeText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	StageBadgeText->SetJustification(ETextJustify::Center);
	StageBadgeText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 14));
	StageBadgeText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.98f, 1.0f, 1.0f)));
	StageBadge->SetContent(StageBadgeText);

	if (UButton* Btn = CreateMockupHomeButton(CenterStack, TEXT("PLAY"), TEXT("Btn_Gold"), TEXT("Icon_Play"), 30, 560.0f, 114.0f))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnPlayMenuClicked);
	if (UButton* Btn = CreateMockupHomeButton(CenterStack, TEXT("SETTINGS"), TEXT("Btn_Blue"), TEXT("Icon_Settings"), 20, 440.0f, 78.0f))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnSettingsMenuClicked);
	if (UButton* Btn = CreateMockupHomeButton(CenterStack, TEXT("SHOP"), TEXT("Btn_Purple"), TEXT("Icon_Shop"), 20, 440.0f, 78.0f))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnShopMenuClicked);
	if (UButton* Btn = CreateMockupHomeButton(CenterStack, TEXT("PROFILE"), TEXT("Btn_Teal"), TEXT("Icon_Profile"), 20, 440.0f, 78.0f))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnProfileMenuClicked);
	if (UButton* Btn = CreateMockupHomeButton(CenterStack, TEXT("EXIT"), TEXT("Btn_Red"), TEXT("Icon_Exit"), 20, 440.0f, 78.0f))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnQuitClicked);

	// Home Modal Overlay (Modal 0 = Play & Lobbies, Modal 1 = Settings & Keybinds)
	ModalOverlay = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("ModalOverlay"));
	ModalOverlay->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.07f, 0.82f));
	ModalOverlay->SetVisibility(ESlateVisibility::Collapsed);
	if (UCanvasPanelSlot* MSlot = RootCanvas->AddChildToCanvas(ModalOverlay))
	{
		MSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		MSlot->SetOffsets(FMargin(0.0f));
	}

	UCanvasPanel* ModalCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	ModalOverlay->SetContent(ModalCanvas);

	UBorder* ModalCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPanel9Slice(ModalCard, TEXT("/Game/WrongBody/UI/Panels/Panel_ModalBg.Panel_ModalBg"), FMargin(34.0f));
	if (UCanvasPanelSlot* MCSlot = ModalCanvas->AddChildToCanvas(ModalCard))
	{
		MCSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
		MCSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		MCSlot->SetSize(FVector2D(920.0f, 640.0f));
	}

	UVerticalBox* ModalVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ModalCard->SetContent(ModalVBox);

	UHorizontalBox* ModalHeader = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* MHSlot = ModalVBox->AddChildToVerticalBox(ModalHeader)) { MHSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f)); }
	ModalTitleText = CreateLabel(nullptr, TEXT("PLAY"), 26, FLinearColor(1.0f, 0.86f, 0.22f, 1.0f));
	ModalTitleText->SetShadowOffset(FVector2D(2.0f, 2.0f));
	ModalTitleText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f));
	if (UHorizontalBoxSlot* MTSlot = ModalHeader->AddChildToHorizontalBox(ModalTitleText)) { MTSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); MTSlot->SetVerticalAlignment(VAlign_Center); }
	if (UButton* CloseBtn = CreateStyledButton(ModalHeader, TEXT("X  BACK"), FLinearColor(0.75f, 0.18f, 0.18f, 1.0f), 14, nullptr, 0.0f, TEXT("Pill_Red")))
		CloseBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnCloseModalClicked);

	ModalSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	if (UVerticalBoxSlot* SWS = ModalVBox->AddChildToVerticalBox(ModalSwitcher)) { SWS->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }

	// MODAL 0: PLAY & FRIENDS
	UVerticalBox* PlayModal = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ModalSwitcher->AddChild(PlayModal);

	UBorder* StagePreviewCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPanel9Slice(StagePreviewCard, TEXT("/Game/WrongBody/UI/Panels/Panel_InnerCard.Panel_InnerCard"), FMargin(18.0f));
	if (UVerticalBoxSlot* SPCSlot = PlayModal->AddChildToVerticalBox(StagePreviewCard)) { SPCSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f)); }
	UHorizontalBox* StageHeroRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	StagePreviewCard->SetContent(StageHeroRow);

	USizeBox* ThumbBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ThumbBox->SetWidthOverride(220.0f);
	ThumbBox->SetHeightOverride(124.0f);
	ModalStageThumb = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	ThumbBox->AddChild(ModalStageThumb);
	if (UHorizontalBoxSlot* ThSlot = StageHeroRow->AddChildToHorizontalBox(ThumbBox)) { ThSlot->SetPadding(FMargin(0.0f, 0.0f, 18.0f, 0.0f)); }

	UVerticalBox* HeroRight = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* HRSlot = StageHeroRow->AddChildToHorizontalBox(HeroRight)) { HRSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); HRSlot->SetVerticalAlignment(VAlign_Center); }
	PlayStageSummaryText = CreateLabel(HeroRight, TEXT(""), 16, FLinearColor(1.0f, 0.94f, 0.80f, 1.0f), ETextJustify::Left, 4.0f);
	UHorizontalBox* LaunchRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* LRSlot = HeroRight->AddChildToVerticalBox(LaunchRow)) { LRSlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f)); }
	if (UButton* Btn = CreateStyledButton(LaunchRow, TEXT("PLAY SOLO"), FLinearColor(0.92f, 0.52f, 0.10f, 1.0f), 16, nullptr, 0.0f, TEXT("Pill_Gold")))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnPlaySoloClicked);
	if (UButton* Btn = CreateStyledButton(LaunchRow, TEXT("HOST STEAM"), FLinearColor(0.14f, 0.55f, 0.95f, 1.0f), 14, nullptr, 0.0f, TEXT("Pill_Blue")))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnHostSteamClicked);
	if (UButton* Btn = CreateStyledButton(LaunchRow, TEXT("HOST LAN"), FLinearColor(0.15f, 0.65f, 0.45f, 1.0f), 14, nullptr, 0.0f, TEXT("Pill_Green")))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnHostLANClicked);

	UBorder* LobbyCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPanel9Slice(LobbyCard, TEXT("/Game/WrongBody/UI/Panels/Panel_InnerCard.Panel_InnerCard"), FMargin(18.0f));
	if (UVerticalBoxSlot* LCSlot = PlayModal->AddChildToVerticalBox(LobbyCard)) { LCSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
	UVerticalBox* LobbyVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	LobbyCard->SetContent(LobbyVBox);
	UHorizontalBox* FindRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* FRSlot = LobbyVBox->AddChildToVerticalBox(FindRow)) { FRSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f)); }
	if (UButton* Btn = CreateStyledButton(FindRow, TEXT("FIND STEAM LOBBIES"), FLinearColor(0.24f, 0.36f, 0.60f, 1.0f), 13, nullptr, 0.0f, TEXT("Pill_Blue")))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnFindSteamClicked);
	if (UButton* Btn = CreateStyledButton(FindRow, TEXT("FIND LAN LOBBIES"), FLinearColor(0.15f, 0.65f, 0.45f, 1.0f), 13, nullptr, 0.0f, TEXT("Pill_Green")))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnFindLANClicked);
	if (UButton* Btn = CreateStyledButton(FindRow, TEXT("INVITE FRIENDS"), FLinearColor(0.45f, 0.28f, 0.78f, 1.0f), 13, nullptr, 0.0f, TEXT("Pill_Purple")))
		Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnInviteFriendsClicked);
	StatusText = CreateLabel(LobbyVBox, TEXT("Host a lobby, invite Steam friends, or search LAN/Steam games."), 13, FLinearColor(0.84f, 0.90f, 0.98f, 1.0f), ETextJustify::Left, 6.0f);
	ServerListBox = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	if (UVerticalBoxSlot* SLSlot = LobbyVBox->AddChildToVerticalBox(ServerListBox)) { SLSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }

	// MODAL 1: SETTINGS & KEYBINDS
	UHorizontalBox* SetModal = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	ModalSwitcher->AddChild(SetModal);
	UBorder* LeftSetCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPanel9Slice(LeftSetCard, TEXT("/Game/WrongBody/UI/Panels/Panel_InnerCard.Panel_InnerCard"), FMargin(18.0f));
	if (UHorizontalBoxSlot* LSS = SetModal->AddChildToHorizontalBox(LeftSetCard)) { LSS->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); LSS->SetPadding(FMargin(0, 0, 10, 0)); }
	UVerticalBox* LeftSet = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	LeftSetCard->SetContent(LeftSet);
	CreateLabel(LeftSet, TEXT("AUDIO, VIDEO & CAMERA"), 15, FLinearColor(1.0f, 0.86f, 0.22f, 1.0f), ETextJustify::Center, 6.0f);
	if (UButton* Btn = CreateStyledButton(LeftSet, TEXT("SENSITIVITY"), FLinearColor::Black, 13, &SensText, 5.0f, TEXT("Pill_Slate"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnSensitivityClicked);
	if (UButton* Btn = CreateStyledButton(LeftSet, TEXT("INVERT Y"), FLinearColor::Black, 13, &InvertYText, 5.0f, TEXT("Pill_Slate"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnInvertYClicked);
	if (UButton* Btn = CreateStyledButton(LeftSet, TEXT("FOV"), FLinearColor::Black, 13, &FOVText, 5.0f, TEXT("Pill_Slate"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnFOVClicked);
	if (UButton* Btn = CreateStyledButton(LeftSet, TEXT("VOLUME"), FLinearColor::Black, 13, &VolumeText, 5.0f, TEXT("Pill_Slate"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnVolumeClicked);
	if (UButton* Btn = CreateStyledButton(LeftSet, TEXT("GRAPHICS"), FLinearColor::Black, 13, &GraphicsText, 5.0f, TEXT("Pill_Slate"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnGraphicsClicked);
	if (UButton* Btn = CreateStyledButton(LeftSet, TEXT("DISPLAY"), FLinearColor::Black, 13, &DisplayText, 5.0f, TEXT("Pill_Slate"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnDisplayModeClicked);

	UBorder* RightSetCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPanel9Slice(RightSetCard, TEXT("/Game/WrongBody/UI/Panels/Panel_InnerCard.Panel_InnerCard"), FMargin(18.0f));
	if (UHorizontalBoxSlot* RSS = SetModal->AddChildToHorizontalBox(RightSetCard)) { RSS->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); RSS->SetPadding(FMargin(10, 0, 0, 0)); }
	UVerticalBox* RightSet = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	RightSetCard->SetContent(RightSet);
	CreateLabel(RightSet, TEXT("KEYBINDINGS (CLICK -> PRESS KEY)"), 15, FLinearColor(1.0f, 0.86f, 0.22f, 1.0f), ETextJustify::Center, 6.0f);
	if (UButton* Btn = CreateStyledButton(RightSet, TEXT("INTERACT"), FLinearColor::Black, 13, &KeyInteractText, 5.0f, TEXT("Pill_Blue"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnRebindInteractClicked);
	if (UButton* Btn = CreateStyledButton(RightSet, TEXT("THROW"), FLinearColor::Black, 13, &KeyThrowText, 5.0f, TEXT("Pill_Blue"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnRebindThrowClicked);
	if (UButton* Btn = CreateStyledButton(RightSet, TEXT("JUMP"), FLinearColor::Black, 13, &KeyJumpText, 5.0f, TEXT("Pill_Blue"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnRebindJumpClicked);
	if (UButton* Btn = CreateStyledButton(RightSet, TEXT("SCOREBOARD"), FLinearColor::Black, 13, &KeyScoreText, 5.0f, TEXT("Pill_Blue"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnRebindScoreboardClicked);
	if (UButton* Btn = CreateStyledButton(RightSet, TEXT("PAUSE"), FLinearColor::Black, 13, &KeyPauseText, 5.0f, TEXT("Pill_Blue"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnRebindPauseClicked);
	if (UButton* Btn = CreateStyledButton(RightSet, TEXT("RESET DEFAULT KEYS"), FLinearColor::Black, 13, nullptr, 6.0f, TEXT("Pill_Red"))) Btn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnResetKeysClicked);

	// =========================================================================
	// VIEW 1: WRONGBODY ELEMENTARY STUDIO SCREEN (Matches User Reference!)
	// =========================================================================
	UCanvasPanel* ElemCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ElemRootCanvas"));
	MainViewSwitcher->AddChild(ElemCanvas);
	BuildElementaryScreen(ElemCanvas);

	// =========================================================================
	// VIEW 2: CAST_V3 CHARACTER SELECTION SCREEN
	// =========================================================================
	CharSelectWidget = WidgetTree->ConstructWidget<UWrongBodyCharSelectWidget>(UWrongBodyCharSelectWidget::StaticClass(), TEXT("CharSelectWidget"));
	if (CharSelectWidget)
	{
		MainViewSwitcher->AddChild(CharSelectWidget);
		CharSelectWidget->OnConfirmed.AddUObject(this, &UWrongBodyMainMenuWidget::CloseCharacterSelect);
		CharSelectWidget->OnBack.AddUObject(this, &UWrongBodyMainMenuWidget::CloseCharacterSelect);
		CharSelectWidget->OnCustomize.AddLambda([this]()
		{
			if (CharSelectWidget)
			{
				OpenCharacterCustomize(CharSelectWidget->GetPreviewCharacterId());
			}
		});
	}

	// =========================================================================
	// VIEW 3: CAST_V3 CHARACTER CUSTOMIZATION STUDIO
	// =========================================================================
	CharCustomWidget = WidgetTree->ConstructWidget<UWrongBodyCharCustomWidget>(UWrongBodyCharCustomWidget::StaticClass(), TEXT("CharCustomWidget"));
	if (CharCustomWidget)
	{
		MainViewSwitcher->AddChild(CharCustomWidget);
		CharCustomWidget->OnSaved.AddUObject(this, &UWrongBodyMainMenuWidget::CloseCharacterCustomize);
		CharCustomWidget->OnBack.AddUObject(this, &UWrongBodyMainMenuWidget::CloseCharacterCustomize);
	}
}

void UWrongBodyMainMenuWidget::BuildElementaryScreen(UCanvasPanel* ElemRootCanvas)
{
	auto AddActionBinding = [this](UButton* Btn, int32 Type, int32 Arg)
	{
		UWrongBodyElemActionButton* Handler = NewObject<UWrongBodyElemActionButton>(this);
		Handler->ActionType = Type;
		Handler->ActionArg = Arg;
		Handler->OwnerMenu = this;
		PersistentHandlers.Add(Handler);
		Btn->OnClicked.AddDynamic(Handler, &UWrongBodyElemActionButton::OnActionClicked);
	};

	// 1. Dynamic Fullscreen Section Backdrop
	ElemBackdropImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	if (UCanvasPanelSlot* BgSlot = ElemRootCanvas->AddChildToCanvas(ElemBackdropImg))
	{
		BgSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		BgSlot->SetOffsets(FMargin(0.0f));
	}

	// Main Fullscreen VBox (Header Bar + 3-Column Body)
	UVerticalBox* MasterVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UCanvasPanelSlot* MVSlot = ElemRootCanvas->AddChildToCanvas(MasterVBox))
	{
		MVSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		MVSlot->SetOffsets(FMargin(22.0f, 16.0f, 22.0f, 18.0f));
	}

	// -------------------------------------------------------------------------
	// HEADER BAR: [<- Back] [WRONGBODY ELEMENTARY Logo] [4 Top Tabs] [Coins & Gems]
	// -------------------------------------------------------------------------
	UHorizontalBox* HeaderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* HRSlot = MasterVBox->AddChildToVerticalBox(HeaderRow))
	{
		HRSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}

	// Back circle button
	USizeBox* BackBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	BackBox->SetWidthOverride(64.0f);
	BackBox->SetHeightOverride(64.0f);
	UButton* ElemBackBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	SetButtonTexStyle(
		ElemBackBtn,
		TEXT("/Game/WrongBody/UI/Elementary/Chrome/Btn_Elem_Back_normal.Btn_Elem_Back_normal"),
		TEXT("/Game/WrongBody/UI/Elementary/Chrome/Btn_Elem_Back_hover.Btn_Elem_Back_hover"),
		TEXT("/Game/WrongBody/UI/Elementary/Chrome/Btn_Elem_Back_pressed.Btn_Elem_Back_pressed"),
		FVector2D(64.0f, 64.0f));
	ElemBackBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnElemBackClicked);
	BackBox->AddChild(ElemBackBtn);
	if (UHorizontalBoxSlot* BSlot = HeaderRow->AddChildToHorizontalBox(BackBox))
	{
		BSlot->SetVerticalAlignment(VAlign_Center);
		BSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
	}

	// Arched WRONGBODY ELEMENTARY logo
	USizeBox* ElemLogoBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ElemLogoBox->SetWidthOverride(250.0f);
	ElemLogoBox->SetHeightOverride(86.0f);
	UImage* ElemLogoImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	if (UTexture2D* LT = LoadUITex(TEXT("/Game/WrongBody/UI/Elementary/Chrome/Logo_Elementary.Logo_Elementary")))
	{
		ElemLogoImg->SetBrushFromTexture(LT, false);
	}
	ElemLogoBox->AddChild(ElemLogoImg);
	if (UHorizontalBoxSlot* LSlot = HeaderRow->AddChildToHorizontalBox(ElemLogoBox))
	{
		LSlot->SetVerticalAlignment(VAlign_Center);
		LSlot->SetPadding(FMargin(0.0f, 0.0f, 22.0f, 0.0f));
	}

	// 4 Top Navigation Tabs
	static const TCHAR* TopTabLabels[] = { TEXT("Customize"), TEXT("Emotes"), TEXT("Effects"), TEXT("Profile") };
	static const TCHAR* TopTabIcons[] = { TEXT("Icon_Cat_Outfits"), TEXT("Thumb_Emotes_0"), TEXT("Thumb_Effects_1"), TEXT("Thumb_Eyes_1") };
	UHorizontalBox* TabsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UHorizontalBoxSlot* TRSlot = HeaderRow->AddChildToHorizontalBox(TabsRow))
	{
		TRSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		TRSlot->SetVerticalAlignment(VAlign_Center);
	}
	for (int32 t = 0; t < 4; ++t)
	{
		USizeBox* TabSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		TabSize->SetWidthOverride(152.0f);
		TabSize->SetHeightOverride(60.0f);
		UButton* TabBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		UHorizontalBox* TabIn = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* IcoSz = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		IcoSz->SetWidthOverride(24.0f);
		IcoSz->SetHeightOverride(24.0f);
		UImage* TabIco = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		const FString IcoFolder = (t == 0) ? TEXT("Chrome") : TEXT("Thumbs");
		if (UTexture2D* IT = LoadUITex(FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/%s/%s.%s"), *IcoFolder, TopTabIcons[t], TopTabIcons[t])))
		{
			TabIco->SetBrushFromTexture(IT, false);
		}
		IcoSz->AddChild(TabIco);
		if (UHorizontalBoxSlot* IS = TabIn->AddChildToHorizontalBox(IcoSz)) { IS->SetVerticalAlignment(VAlign_Center); IS->SetPadding(FMargin(8.0f, 0.0f, 6.0f, 0.0f)); }
		UTextBlock* TabTxt = CreateLabel(nullptr, TopTabLabels[t], 14, FLinearColor::White, ETextJustify::Center, 0.0f);
		TabTxt->SetShadowOffset(FVector2D(1.5f, 1.5f));
		TabTxt->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f));
		if (UHorizontalBoxSlot* TS = TabIn->AddChildToHorizontalBox(TabTxt)) { TS->SetVerticalAlignment(VAlign_Center); TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		TabBtn->AddChild(TabIn);
		AddActionBinding(TabBtn, 1, t);
		ElemTopTabBtns[t] = TabBtn;
		TabSize->AddChild(TabBtn);
		if (UHorizontalBoxSlot* TBSlot = TabsRow->AddChildToHorizontalBox(TabSize))
		{
			TBSlot->SetPadding(FMargin(4.0f, 0.0f));
			TBSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	// Top-Right Currency Capsules (Coins + Gems)
	auto MakeCurrencyPill = [&](const TCHAR* IconAsset, const FLinearColor& NumCol, UTextBlock** OutVal)
	{
		UBorder* Pill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		ApplyPanel9Slice(Pill, TEXT("/Game/WrongBody/UI/Elementary/Chrome/Panel_Currency.Panel_Currency"), FMargin(14.0f, 8.0f), 0.35f);
		UHorizontalBox* HBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Pill->SetContent(HBox);
		USizeBox* ISz = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		ISz->SetWidthOverride(32.0f);
		ISz->SetHeightOverride(32.0f);
		UImage* IImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		if (UTexture2D* IT = LoadUITex(IconAsset)) IImg->SetBrushFromTexture(IT, false);
		ISz->AddChild(IImg);
		if (UHorizontalBoxSlot* IS = HBox->AddChildToHorizontalBox(ISz)) { IS->SetVerticalAlignment(VAlign_Center); IS->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f)); }
		UTextBlock* ValTxt = CreateLabel(nullptr, TEXT("600"), 17, NumCol, ETextJustify::Right, 0.0f);
		ValTxt->SetShadowOffset(FVector2D(1.5f, 1.5f));
		ValTxt->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
		if (UHorizontalBoxSlot* VS = HBox->AddChildToHorizontalBox(ValTxt)) { VS->SetVerticalAlignment(VAlign_Center); VS->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 0.0f)); }
		if (OutVal) *OutVal = ValTxt;
		if (UHorizontalBoxSlot* PSlot = HeaderRow->AddChildToHorizontalBox(Pill))
		{
			PSlot->SetVerticalAlignment(VAlign_Center);
			PSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
		}
	};
	MakeCurrencyPill(TEXT("/Game/WrongBody/UI/Elementary/Chrome/Icon_Coin.Icon_Coin"), FLinearColor(1.0f, 0.90f, 0.35f, 1.0f), &ElemCoinsText);
	MakeCurrencyPill(TEXT("/Game/WrongBody/UI/Elementary/Chrome/Icon_Gem.Icon_Gem"), FLinearColor(0.95f, 0.72f, 1.0f, 1.0f), &ElemGemsText);

	// -------------------------------------------------------------------------
	// MAIN 3-COLUMN BODY: [Left Sidebar] + [Center Hero Showcase] + [Right Catalog/Profile]
	// -------------------------------------------------------------------------
	UHorizontalBox* BodyRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* BRSlot = MasterVBox->AddChildToVerticalBox(BodyRow))
	{
		BRSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	// LEFT COLUMN: Category Rail inside Frosted Sapphire Glass Card
	USizeBox* LeftColSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	LeftColSize->SetWidthOverride(226.0f);
	if (UHorizontalBoxSlot* LSlot = BodyRow->AddChildToHorizontalBox(LeftColSize))
	{
		LSlot->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));
	}
	ElemLeftSidebarCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPanel9Slice(ElemLeftSidebarCard, TEXT("/Game/WrongBody/UI/Elementary/Chrome/Panel_Elem_Sidebar.Panel_Elem_Sidebar"), FMargin(12.0f, 14.0f), 0.22f);
	LeftColSize->AddChild(ElemLeftSidebarCard);

	UVerticalBox* LeftWrapVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ElemLeftSidebarCard->SetContent(LeftWrapVBox);
	ElemLeftCategoryBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	LeftWrapVBox->AddChildToVerticalBox(ElemLeftCategoryBox);

	static const TCHAR* CatNames[9] = { TEXT("Outfits"), TEXT("Head"), TEXT("Hair"), TEXT("Eyes"), TEXT("Face"), TEXT("Back"), TEXT("Hands"), TEXT("Feet"), TEXT("Colors") };
	static const TCHAR* CatIcons[9] = { TEXT("Icon_Cat_Outfits"), TEXT("Icon_Cat_Head"), TEXT("Icon_Cat_Hair"), TEXT("Icon_Cat_Eyes"), TEXT("Icon_Cat_Face"), TEXT("Icon_Cat_Back"), TEXT("Icon_Cat_Hands"), TEXT("Icon_Cat_Feet"), TEXT("Icon_Cat_Colors") };
	for (int32 c = 0; c < 9; ++c)
	{
		USizeBox* CBtnSz = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CBtnSz->SetHeightOverride(50.0f);
		UButton* CBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		UHorizontalBox* CHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		USizeBox* CIcoSz = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CIcoSz->SetWidthOverride(26.0f);
		CIcoSz->SetHeightOverride(26.0f);
		UImage* CIco = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		if (UTexture2D* CT = LoadUITex(FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Chrome/%s.%s"), CatIcons[c], CatIcons[c])))
		{
			CIco->SetBrushFromTexture(CT, false);
		}
		CIcoSz->AddChild(CIco);
		if (UHorizontalBoxSlot* IS = CHBox->AddChildToHorizontalBox(CIcoSz)) { IS->SetVerticalAlignment(VAlign_Center); IS->SetPadding(FMargin(14.0f, 0.0f, 12.0f, 0.0f)); }
		UTextBlock* CTxt = CreateLabel(nullptr, CatNames[c], 15, FLinearColor::White, ETextJustify::Left, 0.0f);
		CTxt->SetShadowOffset(FVector2D(1.5f, 1.5f));
		CTxt->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f));
		if (UHorizontalBoxSlot* TS = CHBox->AddChildToHorizontalBox(CTxt)) { TS->SetVerticalAlignment(VAlign_Center); TS->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); }
		CBtn->AddChild(CHBox);
		AddActionBinding(CBtn, 2, c);
		ElemCategoryBtns[c] = CBtn;
		CBtnSz->AddChild(CBtn);
		if (UVerticalBoxSlot* VSlot = ElemLeftCategoryBox->AddChildToVerticalBox(CBtnSz))
		{
			VSlot->SetPadding(FMargin(0.0f, 4.0f));
		}
	}

	ElemSidebarInfoText = CreateLabel(LeftWrapVBox, TEXT(""), 12, FLinearColor(0.84f, 0.92f, 1.0f, 1.0f), ETextJustify::Center, 10.0f);

	// CENTER COLUMN: Gender Toggle + 4-Stage Variant Switcher + Layered 3D Hero Showcase
	UVerticalBox* CenterStageCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* CSlot = BodyRow->AddChildToHorizontalBox(CenterStageCol))
	{
		CSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		CSlot->SetPadding(FMargin(6.0f, 0.0f, 12.0f, 0.0f));
	}

	// Gender Selector Row: [ BOY ]  [ GIRL ]
	UHorizontalBox* GenderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* GRSlot = CenterStageCol->AddChildToVerticalBox(GenderRow))
	{
		GRSlot->SetHorizontalAlignment(HAlign_Center);
		GRSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 4.0f));
	}
	auto MakeTogglePill = [&](const FString& Label, int32 Type, int32 Arg, float W, float H) -> UButton*
	{
		USizeBox* S = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		S->SetWidthOverride(W);
		S->SetHeightOverride(H);
		UButton* B = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		UTextBlock* T = CreateLabel(nullptr, Label, 13, FLinearColor::White, ETextJustify::Center, 0.0f);
		T->SetShadowOffset(FVector2D(1.0f, 1.0f));
		T->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f));
		B->AddChild(T);
		AddActionBinding(B, Type, Arg);
		S->AddChild(B);
		if (UHorizontalBoxSlot* HS = GenderRow->AddChildToHorizontalBox(S)) { HS->SetPadding(FMargin(5.0f, 0.0f)); }
		return B;
	};
	ElemBoyBtn = MakeTogglePill(TEXT("BOY"), 5, 0, 116.0f, 38.0f);
	ElemGirlBtn = MakeTogglePill(TEXT("GIRL"), 5, 1, 116.0f, 38.0f);

	// 4 Stage Variant Selector Row: [1:TROPICAL] [2:VOLCANO] [3:OCEAN] [4:CYBER]
	UHorizontalBox* StageVarRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* SVSlot = CenterStageCol->AddChildToVerticalBox(StageVarRow))
	{
		SVSlot->SetHorizontalAlignment(HAlign_Center);
		SVSlot->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 4.0f));
	}
	static const TCHAR* StageVarNames[4] = { TEXT("1: TROPICAL"), TEXT("2: VOLCANO"), TEXT("3: OCEAN"), TEXT("4: CYBER") };
	for (int32 v = 0; v < 4; ++v)
	{
		USizeBox* VS = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		VS->SetWidthOverride(102.0f);
		VS->SetHeightOverride(32.0f);
		UButton* VB = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		UTextBlock* VT = CreateLabel(nullptr, StageVarNames[v], 11, FLinearColor::White, ETextJustify::Center, 0.0f);
		VT->SetShadowOffset(FVector2D(1.0f, 1.0f));
		VT->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f));
		VB->AddChild(VT);
		AddActionBinding(VB, 6, v);
		ElemStageVarBtns[v] = VB;
		VS->AddChild(VB);
		if (UHorizontalBoxSlot* HS = StageVarRow->AddChildToHorizontalBox(VS)) { HS->SetPadding(FMargin(3.0f, 0.0f)); }
	}

	// True 3D Real-Time Character Showcase on 3D Neon Pedestal (Hold LMB + Drag mouse to rotate 360° in real 3D!)
	USizeBox* HeroStageBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	HeroStageBox->SetWidthOverride(438.0f);
	HeroStageBox->SetHeightOverride(545.0f);
	if (UVerticalBoxSlot* HSlot = CenterStageCol->AddChildToVerticalBox(HeroStageBox))
	{
		HSlot->SetHorizontalAlignment(HAlign_Center);
		HSlot->SetVerticalAlignment(VAlign_Center);
		HSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	HeroHitTarget = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("HeroHitTarget"));
	HeroHitTarget->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	HeroHitTarget->SetPadding(FMargin(0.0f));
	HeroHitTarget->SetCursor(EMouseCursor::Default);
	HeroHitTarget->SetVisibility(ESlateVisibility::Visible);
	HeroStageBox->AddChild(HeroHitTarget);

	UOverlay* HeroRootOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	HeroRootOverlay->SetVisibility(ESlateVisibility::HitTestInvisible);
	HeroHitTarget->SetContent(HeroRootOverlay);

	USizeBox* ShowcaseSz = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ShowcaseSz->SetWidthOverride(438.0f);
	ShowcaseSz->SetHeightOverride(545.0f);
	HeroShowcaseRTImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("HeroShowcaseRTImg"));
	HeroShowcaseRTImg->SetVisibility(ESlateVisibility::HitTestInvisible);
	ShowcaseSz->AddChild(HeroShowcaseRTImg);
	if (UOverlaySlot* SSlot = HeroRootOverlay->AddChildToOverlay(ShowcaseSz))
	{
		SSlot->SetHorizontalAlignment(HAlign_Fill);
		SSlot->SetVerticalAlignment(VAlign_Fill);
	}

	ElemVariantNoteText = CreateLabel(CenterStageCol, TEXT("3D STUDIO: DRAG TO ORBIT 360°  |  FRONT (0°)  |  4 Stage Versions + Boy/Girl"), 12, FLinearColor(0.75f, 0.96f, 1.0f, 1.0f), ETextJustify::Center, 2.0f);

	// RIGHT COLUMN: Item Grid + Bottom Strip (0) / Profile Card (1)
	USizeBox* RightColSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	RightColSize->SetWidthOverride(670.0f);
	if (UHorizontalBoxSlot* RSlot = BodyRow->AddChildToHorizontalBox(RightColSize))
	{
		RSlot->SetPadding(FMargin(0.0f));
	}

	ElemRightSwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	RightColSize->AddChild(ElemRightSwitcher);

	// RIGHT PAGE 0: Catalog Grid + Rarity Filters + Bottom Action Bar
	UVerticalBox* RightCatalogVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ElemRightSwitcher->AddChild(RightCatalogVBox);

	UBorder* GridPanelCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPanel9Slice(GridPanelCard, TEXT("/Game/WrongBody/UI/Elementary/Chrome/Panel_Elem_GridBg.Panel_Elem_GridBg"), FMargin(16.0f, 14.0f), 0.22f);
	if (UVerticalBoxSlot* GPSlot = RightCatalogVBox->AddChildToVerticalBox(GridPanelCard))
	{
		GPSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		GPSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}
	UVerticalBox* GridInnerVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	GridPanelCard->SetContent(GridInnerVBox);

	// Rarity Filter Pills Row
	UHorizontalBox* FilterRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* FRSlot = GridInnerVBox->AddChildToVerticalBox(FilterRow))
	{
		FRSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}
	static const TCHAR* RarityLabels[5] = { TEXT("All"), TEXT("Common"), TEXT("Rare"), TEXT("Epic"), TEXT("Legendary") };
	for (int32 r = 0; r < 5; ++r)
	{
		USizeBox* FS = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		FS->SetHeightOverride(38.0f);
		UButton* FB = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		UTextBlock* FT = CreateLabel(nullptr, RarityLabels[r], 13, FLinearColor::White, ETextJustify::Center, 0.0f);
		FT->SetShadowOffset(FVector2D(1.0f, 1.0f));
		FT->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.7f));
		FB->AddChild(FT);
		AddActionBinding(FB, 3, r - 1); // -1..3
		ElemRarityBtns[r] = FB;
		FS->AddChild(FB);
		if (UHorizontalBoxSlot* HS = FilterRow->AddChildToHorizontalBox(FS))
		{
			HS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			HS->SetPadding(FMargin(4.0f, 0.0f));
		}
	}

	// Uniform Grid inside ScrollBox
	UScrollBox* GridScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	if (UVerticalBoxSlot* GSSlot = GridInnerVBox->AddChildToVerticalBox(GridScroll))
	{
		GSSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	ElemItemGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
	ElemItemGrid->SetSlotPadding(FMargin(6.0f));
	GridScroll->AddChild(ElemItemGrid);

	// Bottom Action Bar
	UHorizontalBox* BottomStrip = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	RightCatalogVBox->AddChildToVerticalBox(BottomStrip);

	ElemSelectedRarityBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass()); // Banner holding Selected Name + Rarity pill
	ApplyPanel9Slice(ElemSelectedRarityBadge, TEXT("/Game/WrongBody/UI/Elementary/Chrome/Panel_ItemBanner.Panel_ItemBanner"), FMargin(18.0f, 10.0f), 0.25f);
	if (UHorizontalBoxSlot* BNSlot = BottomStrip->AddChildToHorizontalBox(ElemSelectedRarityBadge))
	{
		BNSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		BNSlot->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
	}
	UVerticalBox* BannerVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	ElemSelectedRarityBadge->SetContent(BannerVBox);
	ElemSelectedNameText = CreateLabel(BannerVBox, TEXT("Urban Explorer"), 19, FLinearColor::White, ETextJustify::Left, 0.0f);
	ElemSelectedNameText->SetShadowOffset(FVector2D(1.5f, 1.5f));
	ElemSelectedNameText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));

	UHorizontalBox* RaritySubRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	BannerVBox->AddChildToVerticalBox(RaritySubRow);
	ElemSelectedRarityText = CreateLabel(nullptr, TEXT("EPIC"), 12, FLinearColor(0.84f, 0.56f, 1.0f, 1.0f), ETextJustify::Left, 0.0f);
	if (UHorizontalBoxSlot* RS1 = RaritySubRow->AddChildToHorizontalBox(ElemSelectedRarityText)) { RS1->SetPadding(FMargin(0.0f, 2.0f, 10.0f, 0.0f)); }
	ElemSelectedSubText = CreateLabel(nullptr, TEXT("4 Stage Versions + Boy/Girl"), 12, FLinearColor(0.76f, 0.88f, 1.0f, 1.0f), ETextJustify::Left, 0.0f);
	if (UHorizontalBoxSlot* RS2 = RaritySubRow->AddChildToHorizontalBox(ElemSelectedSubText)) { RS2->SetPadding(FMargin(0.0f, 2.0f, 0.0f, 0.0f)); }

	// Green Equip / Gold Buy pill button
	USizeBox* ActSz = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ActSz->SetWidthOverride(205.0f);
	ActSz->SetHeightOverride(64.0f);
	ElemPrimaryActionBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	ElemPrimaryActionText = CreateLabel(nullptr, TEXT("EQUIP"), 18, FLinearColor::White, ETextJustify::Center, 0.0f);
	ElemPrimaryActionText->SetShadowOffset(FVector2D(1.5f, 1.5f));
	ElemPrimaryActionText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.75f));
	ElemPrimaryActionBtn->AddChild(ElemPrimaryActionText);
	ElemPrimaryActionBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnElemPrimaryActionClicked);
	ActSz->AddChild(ElemPrimaryActionBtn);
	if (UHorizontalBoxSlot* ASlot = BottomStrip->AddChildToHorizontalBox(ActSz))
	{
		ASlot->SetVerticalAlignment(VAlign_Center);
		ASlot->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
	}

	auto MakeSquareIconBtn = [&](const TCHAR* IconAsset, UButton** OutBtn)
	{
		USizeBox* S = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		S->SetWidthOverride(62.0f);
		S->SetHeightOverride(62.0f);
		UButton* B = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		SetButtonTexStyle(
			B,
			TEXT("/Game/WrongBody/UI/Elementary/Chrome/Btn_IconSquare_normal.Btn_IconSquare_normal"),
			TEXT("/Game/WrongBody/UI/Elementary/Chrome/Btn_IconSquare_hover.Btn_IconSquare_hover"),
			TEXT("/Game/WrongBody/UI/Elementary/Chrome/Btn_IconSquare_pressed.Btn_IconSquare_pressed"),
			FVector2D(62.0f, 62.0f));
		USizeBox* IS = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		IS->SetWidthOverride(30.0f);
		IS->SetHeightOverride(30.0f);
		UImage* I = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		if (UTexture2D* IT = LoadUITex(IconAsset)) I->SetBrushFromTexture(IT, false);
		IS->AddChild(I);
		B->AddChild(IS);
		S->AddChild(B);
		if (UHorizontalBoxSlot* HS = BottomStrip->AddChildToHorizontalBox(S))
		{
			HS->SetVerticalAlignment(VAlign_Center);
			HS->SetPadding(FMargin(4.0f, 0.0f));
		}
		*OutBtn = B;
	};
	MakeSquareIconBtn(TEXT("/Game/WrongBody/UI/Elementary/Chrome/Icon_Bookmark.Icon_Bookmark"), &ElemBookmarkBtn);
	ElemBookmarkBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnElemBookmarkClicked);
	UButton* RandBtn = nullptr;
	MakeSquareIconBtn(TEXT("/Game/WrongBody/UI/Elementary/Chrome/Icon_Random.Icon_Random"), &RandBtn);
	RandBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnElemRandomizeClicked);

	// RIGHT PAGE 1: PROFILE TAB VIEW (Hero Portrait + Nickname Box + Career Summary)
	UBorder* ProfPanelCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPanel9Slice(ProfPanelCard, TEXT("/Game/WrongBody/UI/Elementary/Chrome/Panel_Elem_GridBg.Panel_Elem_GridBg"), FMargin(24.0f, 22.0f), 0.22f);
	ElemRightSwitcher->AddChild(ProfPanelCard);

	UHorizontalBox* ProfTopRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	ProfPanelCard->SetContent(ProfTopRow);

	// --- LEFT: Hero Portrait (render-target capture of the showcase actor, same as center column) ---
	USizeBox* ProfPortraitBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	ProfPortraitBox->SetWidthOverride(240.0f);
	ProfPortraitBox->SetMinDesiredHeight(360.0f);
	if (UHorizontalBoxSlot* PPSlot = ProfTopRow->AddChildToHorizontalBox(ProfPortraitBox))
	{
		PPSlot->SetVerticalAlignment(VAlign_Fill);
		PPSlot->SetPadding(FMargin(0.0f, 0.0f, 18.0f, 0.0f));
	}

	UOverlay* PortraitOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	ProfPortraitBox->AddChild(PortraitOverlay);

	// Frosted-glass avatar frame
	UBorder* AvatarFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPanel9Slice(AvatarFrame, TEXT("/Game/WrongBody/UI/Elementary/Chrome/Panel_Elem_Sidebar.Panel_Elem_Sidebar"), FMargin(10.0f), 0.22f);
	AvatarFrame->SetPadding(FMargin(4.0f));
	if (UOverlaySlot* AFSlot = PortraitOverlay->AddChildToOverlay(AvatarFrame))
	{
		AFSlot->SetHorizontalAlignment(HAlign_Fill);
		AFSlot->SetVerticalAlignment(VAlign_Fill);
	}

	// Hero showcase render-target image (same RT that the center column uses, so profile shows live 3D portrait)
	ProfHeroRTImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("ProfHeroRTImg"));
	ProfHeroRTImg->SetVisibility(ESlateVisibility::HitTestInvisible);
	AvatarFrame->SetContent(ProfHeroRTImg);

	// Gender badge chip at the bottom of the portrait
	UBorder* GenderBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	GenderBadge->SetBrushColor(FLinearColor(0.08f, 0.12f, 0.26f, 0.88f));
	GenderBadge->SetPadding(FMargin(10.0f, 4.0f));
	ProfGenderBadgeText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	ProfGenderBadgeText->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 13));
	ProfGenderBadgeText->SetColorAndOpacity(FSlateColor(FLinearColor(0.55f, 0.95f, 1.0f, 1.0f)));
	ProfGenderBadgeText->SetJustification(ETextJustify::Center);
	GenderBadge->SetContent(ProfGenderBadgeText);
	if (UOverlaySlot* GBSlot = PortraitOverlay->AddChildToOverlay(GenderBadge))
	{
		GBSlot->SetHorizontalAlignment(HAlign_Center);
		GBSlot->SetVerticalAlignment(VAlign_Bottom);
		GBSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	}

	// --- RIGHT: Profile editor (name box + stats card + action buttons) ---
	UVerticalBox* ProfVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* PVSlot = ProfTopRow->AddChildToHorizontalBox(ProfVBox))
	{
		PVSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		PVSlot->SetVerticalAlignment(VAlign_Fill);
	}
	CreateLabel(ProfVBox, TEXT("CHEF PROFILE & NICKNAME"), 20, FLinearColor(1.0f, 0.88f, 0.30f, 1.0f), ETextJustify::Left, 4.0f);

	// Name input row: input fills available width, then Save button
	UHorizontalBox* NameEditRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* NRSlot = ProfVBox->AddChildToVerticalBox(NameEditRow))
	{
		NRSlot->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 14.0f));
	}

	// Input box: fixed height 48px, fills available width (no arbitrary 330px override)
	USizeBox* InputSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	InputSizeBox->SetHeightOverride(48.0f);
	ElemProfileNameBox = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass());
	FEditableTextBoxStyle InStyle = ElemProfileNameBox->WidgetStyle;
	if (UTexture2D* InpTex = LoadUITex(TEXT("/Game/WrongBody/UI/Profile/Panel_InputBox.Panel_InputBox")))
	{
		auto SetInpBrush = [InpTex](FSlateBrush& B)
		{
			B.SetResourceObject(InpTex);
			B.DrawAs = ESlateBrushDrawType::Box;
			B.Margin = FMargin(0.16f);
			B.ImageSize = FVector2D(360.0f, 56.0f);
			B.TintColor = FSlateColor(FLinearColor::White);
		};
		SetInpBrush(InStyle.BackgroundImageNormal);
		SetInpBrush(InStyle.BackgroundImageHovered);
		SetInpBrush(InStyle.BackgroundImageFocused);
		SetInpBrush(InStyle.BackgroundImageReadOnly);
	}
	InStyle.ForegroundColor = FSlateColor(FLinearColor::White);
	InStyle.FocusedForegroundColor = FSlateColor(FLinearColor::White);
	InStyle.TextStyle.SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 15));
	InStyle.Padding = FMargin(14.0f, 10.0f); // balanced vertical padding – no excess dead space
	ElemProfileNameBox->WidgetStyle = InStyle;
	InputSizeBox->AddChild(ElemProfileNameBox);
	if (UHorizontalBoxSlot* InSlot = NameEditRow->AddChildToHorizontalBox(InputSizeBox))
	{
		InSlot->SetVerticalAlignment(VAlign_Center);
		InSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); // fill width, no fixed override
		InSlot->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));
	}
	if (UButton* SaveBtn = CreateStyledButton(NameEditRow, TEXT("SAVE"), FLinearColor::Black, 14, nullptr, 0.0f, TEXT("Pill_Green")))
	{
		SaveBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnElemSaveProfileClicked);
		if (UHorizontalBoxSlot* SSlot = Cast<UHorizontalBoxSlot>(SaveBtn->GetParent() ? SaveBtn->GetParent()->GetSlots().Last() : nullptr))
		{
			SSlot->SetVerticalAlignment(VAlign_Center);
		}
	}

	// Stats card fills remaining vertical space
	UBorder* StatsInner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyPanel9Slice(StatsInner, TEXT("/Game/WrongBody/UI/Panels/Panel_InnerCard.Panel_InnerCard"), FMargin(20.0f), 0.22f);
	if (UVerticalBoxSlot* StSlot = ProfVBox->AddChildToVerticalBox(StatsInner))
	{
		StSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		StSlot->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));
	}
	ElemProfileStatsText = CreateLabel(nullptr, TEXT(""), 14, FLinearColor(0.92f, 0.96f, 1.0f, 1.0f), ETextJustify::Left, 3.0f);
	StatsInner->SetContent(ElemProfileStatsText);

	// Action buttons row
	UHorizontalBox* ProfActionRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	ProfVBox->AddChildToVerticalBox(ProfActionRow);
	if (UButton* CustomBtn = CreateStyledButton(ProfActionRow, TEXT("CUSTOMIZE LOOK"), FLinearColor::Black, 14, nullptr, 0.0f, TEXT("Pill_Blue")))
	{
		AddActionBinding(CustomBtn, 1, 0); // Switch to Customize tab
	}
	if (UButton* PlayNowBtn = CreateStyledButton(ProfActionRow, TEXT("PLAY STAGE"), FLinearColor::Black, 14, nullptr, 0.0f, TEXT("Pill_Gold")))
	{
		PlayNowBtn->OnClicked.AddDynamic(this, &UWrongBodyMainMenuWidget::OnPlaySoloClicked);
	}
}

void UWrongBodyMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	static const TCHAR* TexPaths[4] = {
		TEXT("/Game/WrongBody/UI/Home/T_Home_Stage1.T_Home_Stage1"),
		TEXT("/Game/WrongBody/UI/Home/T_Home_Stage2.T_Home_Stage2"),
		TEXT("/Game/WrongBody/UI/Home/T_Home_Stage3.T_Home_Stage3"),
		TEXT("/Game/WrongBody/UI/Home/T_Home_Stage4.T_Home_Stage4")
	};
	UTexture2D* SharedLogo = LoadUITex(TEXT("/Game/WrongBody/UI/Buttons/Logo_WrongBody.Logo_WrongBody"));
	for (int32 i = 0; i < 4; ++i)
	{
		StageTextures[i] = LoadUITex(TexPaths[i]);
		LogoTextures[i] = SharedLogo;
	}

	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->OnSessionsFound.AddUniqueDynamic(this, &UWrongBodyMainMenuWidget::HandleSessionsFound);
		GI->OnHostComplete.AddUniqueDynamic(this, &UWrongBodyMainMenuWidget::HandleHostComplete);
		GI->OnJoinComplete.AddUniqueDynamic(this, &UWrongBodyMainMenuWidget::HandleJoinComplete);
		if (ElemProfileNameBox) ElemProfileNameBox->SetText(FText::FromString(GI->PlayerDisplayName));
		ElemPreviewItemIdx = GI->GetElementarySelectedItem(ElemCategory);
	}
	if (!ShowcaseActor)
	{
		if (UWorld* World = GetWorld())
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			ShowcaseActor = World->SpawnActor<AWrongBodyShowcaseActor>(FVector(0.0f, 0.0f, 5000.0f), FRotator::ZeroRotator, Params);
			if (ShowcaseActor)
			{
				ShowcaseActor->InitializeStudio();
				ShowcaseActor->SetCaptureEnabled(false);
				if (CharSelectWidget)
				{
					CharSelectWidget->BindShowcaseActor(ShowcaseActor);
				}
				if (CharCustomWidget)
				{
					CharCustomWidget->BindShowcaseActor(ShowcaseActor);
				}
				if (HeroShowcaseRTImg)
				{
					if (UMaterialInstanceDynamic* UIMat = ShowcaseActor->GetShowcaseUIMaterial())
					{
						HeroShowcaseRTImg->SetBrushFromMaterial(UIMat);
					}
				}
			}
		}
	}

	RebuildElemGrid();
	SyncAllLabels();
}

void UWrongBodyMainMenuWidget::NativeDestruct()
{
	if (ShowcaseActor)
	{
		ShowcaseActor->SetCaptureEnabled(false);
		ShowcaseActor->Destroy();
		ShowcaseActor = nullptr;
	}
	Super::NativeDestruct();
}

void UWrongBodyMainMenuWidget::OpenModal(int32 ModalIndex)
{
	PendingRebindAction = NAME_None;
	static const TCHAR* ModalTitles[] = { TEXT("PLAY & LOBBIES"), TEXT("SETTINGS & KEYBINDS") };
	if (ModalTitleText) ModalTitleText->SetText(FText::FromString(ModalTitles[FMath::Clamp(ModalIndex, 0, 1)]));
	if (ModalSwitcher) ModalSwitcher->SetActiveWidgetIndex(FMath::Clamp(ModalIndex, 0, 1));
	if (ModalOverlay) ModalOverlay->SetVisibility(ESlateVisibility::Visible);
	SyncAllLabels();
}

void UWrongBodyMainMenuWidget::OpenElementaryScreen(int32 TopTabIndex)
{
	if (ModalOverlay) ModalOverlay->SetVisibility(ESlateVisibility::Collapsed);
	ElemTopTab = FMath::Clamp(TopTabIndex, 0, 3);
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		const int32 ActiveSlotCat = (ElemTopTab == 1) ? 9 : ((ElemTopTab == 2) ? 10 : ElemCategory);
		ElemPreviewItemIdx = GI->GetElementarySelectedItem(ActiveSlotCat);
		if (ElemProfileNameBox) ElemProfileNameBox->SetText(FText::FromString(GI->PlayerDisplayName));
	}
	if (MainViewSwitcher) MainViewSwitcher->SetActiveWidgetIndex(1);
	if (ShowcaseActor)
	{
		ShowcaseActor->SetCaptureEnabled(true);
	}
	RebuildElemGrid();
	SyncAllLabels();
}

void UWrongBodyMainMenuWidget::HandleElemAction(int32 ActionType, int32 ActionArg)
{
	UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>();
	if (!GI) return;

	if (ActionType == 0) // Open Elementary Screen directly
	{
		OpenElementaryScreen(ActionArg);
		return;
	}
	else if (ActionType == 1) // Top Tab: Customize, Emotes, Effects, Profile
	{
		ElemTopTab = FMath::Clamp(ActionArg, 0, 3);
		const int32 SlotCat = (ElemTopTab == 1) ? 9 : ((ElemTopTab == 2) ? 10 : ElemCategory);
		ElemPreviewItemIdx = GI->GetElementarySelectedItem(SlotCat);
		ElemRarityFilter = -1;
		RebuildElemGrid();
	}
	else if (ActionType == 2) // Left Customize Category (0..8)
	{
		ElemTopTab = 0;
		ElemCategory = FMath::Clamp(ActionArg, 0, 8);
		ElemPreviewItemIdx = GI->GetElementarySelectedItem(ElemCategory);
		ElemRarityFilter = -1;
		RebuildElemGrid();
	}
	else if (ActionType == 3) // Rarity Filter (-1..3)
	{
		ElemRarityFilter = ActionArg;
		RebuildElemGrid();
	}
	else if (ActionType == 4) // Clicked item card in grid -> live preview immediately!
	{
		ElemPreviewItemIdx = ActionArg;
		const int32 SlotCat = (ElemTopTab == 1) ? 9 : ((ElemTopTab == 2) ? 10 : ElemCategory);
		if (GI->IsElementaryItemUnlocked(SlotCat, ElemPreviewItemIdx))
		{
			GI->BuyOrEquipElementaryItem(SlotCat, ElemPreviewItemIdx, 0);
		}
		RebuildElemGrid();
	}
	else if (ActionType == 5) // Gender switch: 0=Boy, 1=Girl
	{
		GI->SetCharacterGender(ActionArg != 0);
	}
	else if (ActionType == 6) // Stage Variant switch (0..3: Tropical, Volcano, Ocean, Cyber)
	{
		GI->SetPreviewStageVariant(ActionArg);
		GI->CurrentStageIndex = FMath::Clamp(ActionArg, 0, 3);
	}
	SyncAllLabels();
}

void UWrongBodyMainMenuWidget::RebuildElemGrid()
{
	if (!ElemItemGrid) return;
	ElemItemGrid->ClearChildren();
	DynamicGridHandlers.Reset();

	UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>();
	if (!GI) return;

	const int32 ActiveCat = (ElemTopTab == 1) ? 9 : ((ElemTopTab == 2) ? 10 : ElemCategory);
	const TArray<FElemItemMeta>& Items = GetCatalogForCategory(ActiveCat);

	static const TCHAR* CardTexNames[4] = { TEXT("Card_Common"), TEXT("Card_Rare"), TEXT("Card_Epic"), TEXT("Card_Legendary") };
	const int32 EquippedIdx = GI->GetElementarySelectedItem(ActiveCat);

	int32 GridColIdx = 0;
	for (int32 i = 0; i < Items.Num(); ++i)
	{
		const FElemItemMeta& Meta = Items[i];
		if (ElemRarityFilter >= 0 && Meta.Rarity != ElemRarityFilter)
		{
			continue;
		}

		const bool bUnlocked = GI->IsElementaryItemUnlocked(ActiveCat, i);
		const bool bEquipped = (EquippedIdx == i);
		const bool bSelected = (ElemPreviewItemIdx == i);

		USizeBox* CardSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CardSize->SetWidthOverride(112.0f);
		CardSize->SetHeightOverride(112.0f);

		UButton* CardBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		CardBtn->SetCursor(EMouseCursor::Hand);
		const FString CardTex = FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Chrome/%s.%s"), CardTexNames[Meta.Rarity], CardTexNames[Meta.Rarity]);
		SetButtonTexStyle(CardBtn, CardTex, TEXT(""), TEXT(""), FVector2D(112.0f, 112.0f));

		UOverlay* CardOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
		CardOverlay->SetVisibility(ESlateVisibility::HitTestInvisible);
		CardBtn->AddChild(CardOverlay);

		// Thumbnail artwork centered inside card
		UImage* ThumbImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
		if (UTexture2D* TT = LoadUITex(FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Thumbs/%s.%s"), Meta.ThumbName, Meta.ThumbName)))
		{
			ThumbImg->SetBrushFromTexture(TT, false);
		}
		if (UOverlaySlot* TSlot = CardOverlay->AddChildToOverlay(ThumbImg))
		{
			TSlot->SetHorizontalAlignment(HAlign_Fill);
			TSlot->SetVerticalAlignment(VAlign_Fill);
			TSlot->SetPadding(FMargin(14.0f));
		}

		// Golden Selection Outline
		if (bSelected)
		{
			UImage* SelImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			if (UTexture2D* ST = LoadUITex(TEXT("/Game/WrongBody/UI/Elementary/Chrome/Card_Selected.Card_Selected")))
			{
				SelImg->SetBrushFromTexture(ST, false);
			}
			if (UOverlaySlot* SSlot = CardOverlay->AddChildToOverlay(SelImg))
			{
				SSlot->SetHorizontalAlignment(HAlign_Fill);
				SSlot->SetVerticalAlignment(VAlign_Fill);
			}
		}

		// Equipped Checkmark OR Coin Cost Tag
		if (bEquipped)
		{
			USizeBox* ChkSz = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			ChkSz->SetWidthOverride(26.0f);
			ChkSz->SetHeightOverride(26.0f);
			UImage* ChkImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			if (UTexture2D* CT = LoadUITex(TEXT("/Game/WrongBody/UI/Elementary/Chrome/Icon_Check.Icon_Check")))
			{
				ChkImg->SetBrushFromTexture(CT, false);
			}
			ChkSz->AddChild(ChkImg);
			if (UOverlaySlot* CSlot = CardOverlay->AddChildToOverlay(ChkSz))
			{
				CSlot->SetHorizontalAlignment(HAlign_Right);
				CSlot->SetVerticalAlignment(VAlign_Bottom);
				CSlot->SetPadding(FMargin(0.0f, 0.0f, 6.0f, 6.0f));
			}
		}
		else if (!bUnlocked && Meta.Cost > 0)
		{
			UBorder* PriceTag = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
			PriceTag->SetBrushColor(FLinearColor(0.05f, 0.07f, 0.16f, 0.85f));
			PriceTag->SetPadding(FMargin(5.0f, 2.0f));
			UTextBlock* CostTxt = CreateLabel(nullptr, FString::Printf(TEXT("%dC"), Meta.Cost), 10, FLinearColor(1.0f, 0.86f, 0.25f, 1.0f), ETextJustify::Center, 0.0f);
			PriceTag->SetContent(CostTxt);
			if (UOverlaySlot* PSlot = CardOverlay->AddChildToOverlay(PriceTag))
			{
				PSlot->SetHorizontalAlignment(HAlign_Right);
				PSlot->SetVerticalAlignment(VAlign_Bottom);
				PSlot->SetPadding(FMargin(0.0f, 0.0f, 5.0f, 5.0f));
			}
		}

		UWrongBodyElemActionButton* Handler = NewObject<UWrongBodyElemActionButton>(this);
		Handler->ActionType = 4;
		Handler->ActionArg = i;
		Handler->OwnerMenu = this;
		DynamicGridHandlers.Add(Handler);
		CardBtn->OnClicked.AddDynamic(Handler, &UWrongBodyElemActionButton::OnActionClicked);

		CardSize->AddChild(CardBtn);
		const int32 Row = GridColIdx / 5;
		const int32 Col = GridColIdx % 5;
		ElemItemGrid->AddChildToUniformGrid(CardSize, Row, Col);
		++GridColIdx;
	}
}

void UWrongBodyMainMenuWidget::SyncElementaryUI()
{
	const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>();
	if (!GI) return;

	if (ElemCoinsText) ElemCoinsText->SetText(FText::FromString(FString::Printf(TEXT("%d"), GI->Coins)));
	if (ElemGemsText) ElemGemsText->SetText(FText::FromString(FString::Printf(TEXT("%d"), GI->Gems)));

	// 1. Distinct Dynamic Background PER Section & Category & Stage Variant!
	if (ElemBackdropImg)
	{
		FString BgName;
		if (ElemTopTab == 1) BgName = TEXT("Bg_Elem_Emotes");
		else if (ElemTopTab == 2) BgName = TEXT("Bg_Elem_Effects");
		else if (ElemTopTab == 3) BgName = TEXT("Bg_Elem_Profile");
		else
		{
			if (ElemCategory == 0) BgName = FString::Printf(TEXT("Bg_Elem_Stage%d"), FMath::Clamp(GI->PreviewStageVariant, 0, 3));
			else if (ElemCategory == 2 || ElemCategory == 3 || ElemCategory == 4) BgName = TEXT("Bg_Elem_Salon");
			else BgName = TEXT("Bg_Elem_Armory");
		}
		if (UTexture2D* BgTex = LoadUITex(FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Bgs/%s.%s"), *BgName, *BgName)))
		{
			ElemBackdropImg->SetBrushFromTexture(BgTex, false);
		}
	}

	// 2. Highlight Top Tabs (Cyan active vs Dark Slate inactive)
	for (int32 t = 0; t < 4; ++t)
	{
		const TCHAR* Prefix = (t == ElemTopTab) ? TEXT("Tab_Top_Active") : TEXT("Tab_Top_Inactive");
		SetButtonTexStyle(
			ElemTopTabBtns[t],
			FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Chrome/%s_normal.%s_normal"), Prefix, Prefix),
			FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Chrome/%s_hover.%s_hover"), Prefix, Prefix),
			TEXT(""),
			FVector2D(152.0f, 60.0f));
	}

	// 3. Left Sidebar Category Highlights + Visibility
	if (ElemLeftCategoryBox)
	{
		ElemLeftCategoryBox->SetVisibility((ElemTopTab == 0) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	for (int32 c = 0; c < 9; ++c)
	{
		const TCHAR* Prefix = (ElemTopTab == 0 && c == ElemCategory) ? TEXT("CatBtn_Active") : TEXT("CatBtn_Inactive");
		SetButtonTexStyle(
			ElemCategoryBtns[c],
			FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Chrome/%s_normal.%s_normal"), Prefix, Prefix),
			FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Chrome/%s_hover.%s_hover"), Prefix, Prefix),
			TEXT(""),
			FVector2D(196.0f, 50.0f));
	}
	if (ElemSidebarInfoText)
	{
		static const TCHAR* StageLabels[4] = { TEXT("Tropical"), TEXT("Volcano"), TEXT("Ocean"), TEXT("Cyber") };
		const int32 VIdx = FMath::Clamp(GI->PreviewStageVariant, 0, 3);
		ElemSidebarInfoText->SetText(FText::FromString(FString::Printf(
			TEXT("%s Hero\nStage Variant:\n%s\n\nEvery Outfit unlocks\nall 4 Stage Versions\nfor Boy & Girl!"),
			GI->bIsFemale ? TEXT("Girl") : TEXT("Boy"),
			StageLabels[VIdx])));
	}

	// 4. Right Panel Switcher (0 = Catalog Grid for Customize/Emotes/Effects; 1 = Profile)
	if (ElemRightSwitcher)
	{
		ElemRightSwitcher->SetActiveWidgetIndex((ElemTopTab == 3) ? 1 : 0);
	}

	// 5. Gender & Stage Variant Toggles
	auto StyleToggle = [](UButton* Btn, const TCHAR* TexName, float W, float H)
	{
		const FString P = FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Chrome/%s.%s"), TexName, TexName);
		SetButtonTexStyle(Btn, P, TEXT(""), TEXT(""), FVector2D(W, H));
	};
	StyleToggle(ElemBoyBtn, !GI->bIsFemale ? TEXT("Toggle_Boy_Active") : TEXT("Toggle_Inactive"), 116.0f, 38.0f);
	StyleToggle(ElemGirlBtn, GI->bIsFemale ? TEXT("Toggle_Girl_Active") : TEXT("Toggle_Inactive"), 116.0f, 38.0f);
	for (int32 v = 0; v < 4; ++v)
	{
		const TCHAR* ActiveTex = GI->bIsFemale ? TEXT("Toggle_Girl_Active") : TEXT("Toggle_Boy_Active");
		StyleToggle(ElemStageVarBtns[v], (v == GI->PreviewStageVariant) ? ActiveTex : TEXT("Toggle_Inactive"), 102.0f, 32.0f);
	}

	// 6. Rarity Filter Pills
	static const TCHAR* FilterPrefixes[5] = { TEXT("Filter_All"), TEXT("Filter_Common"), TEXT("Filter_Rare"), TEXT("Filter_Epic"), TEXT("Filter_Legendary") };
	for (int32 r = 0; r < 5; ++r)
	{
		const bool bAct = ((r - 1) == ElemRarityFilter);
		const FString P = FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Chrome/%s_%s.%s_%s"), FilterPrefixes[r], bAct ? TEXT("active") : TEXT("inactive"), FilterPrefixes[r], bAct ? TEXT("active") : TEXT("inactive"));
		SetButtonTexStyle(ElemRarityBtns[r], P, TEXT(""), TEXT(""), FVector2D(110.0f, 38.0f));
	}

	// 7. True 3D Hero Character Showcase + 360° Turntable View
	const int32 ActiveCat = (ElemTopTab == 1) ? 9 : ((ElemTopTab == 2) ? 10 : ElemCategory);
	const float Yaw = FMath::Fmod(FMath::Fmod(HeroOrbitYawDeg, 360.0f) + 360.0f, 360.0f);
	const TCHAR* AngleName = TEXT("FRONT");
	if (Yaw >= 50.0f && Yaw < 130.0f) AngleName = TEXT("SIDE RIGHT");
	else if (Yaw >= 130.0f && Yaw < 230.0f) AngleName = TEXT("BACK");
	else if (Yaw >= 230.0f && Yaw < 310.0f) AngleName = TEXT("SIDE LEFT");

	if (ShowcaseActor)
	{
		if (UMaterialInstanceDynamic* UIMat = ShowcaseActor->GetShowcaseUIMaterial())
		{
			// Feed the same render-target once without resetting the Slate brush every click
			if (HeroShowcaseRTImg && HeroShowcaseRTImg->GetBrush().GetResourceObject() != UIMat)
			{
				HeroShowcaseRTImg->SetBrushFromMaterial(UIMat);
			}
			if (ProfHeroRTImg && ProfHeroRTImg->GetBrush().GetResourceObject() != UIMat)
			{
				ProfHeroRTImg->SetBrushFromMaterial(UIMat);
			}
		}
		ShowcaseActor->ApplyLoadout(GI, (ElemTopTab != 3) ? ActiveCat : -1, ElemPreviewItemIdx);
		ShowcaseActor->SetTurntableRotation(Yaw, HeroOrbitPitchDeg);
	}

	// Update Profile portrait gender badge
	if (ProfGenderBadgeText)
	{
		ProfGenderBadgeText->SetText(FText::FromString(GI->bIsFemale ? TEXT("♀  GIRL") : TEXT("♂  BOY")));
	}
	if (ElemVariantNoteText)
	{
		ElemVariantNoteText->SetText(FText::FromString(FString::Printf(
			TEXT("3D STUDIO: DRAG TO ORBIT 360°  |  %s (%d°)  |  4 Stage Versions + Boy/Girl"),
			AngleName, FMath::RoundToInt(Yaw))));
		ElemVariantNoteText->SetColorAndOpacity(FSlateColor(
			bDraggingHero ? FLinearColor(1.0f, 0.88f, 0.25f, 1.0f) : FLinearColor(0.75f, 0.96f, 1.0f, 1.0f)));
	}

	// 8. Bottom Banner + Equip/Buy Button Text & Style
	const TArray<FElemItemMeta>& CurItems = GetCatalogForCategory(ActiveCat);
	const int32 ClampedPrev = FMath::Clamp(ElemPreviewItemIdx, 0, CurItems.Num() - 1);
	const FElemItemMeta& SelMeta = CurItems[ClampedPrev];
	const bool bIsOwned = GI->IsElementaryItemUnlocked(ActiveCat, ClampedPrev);
	const bool bIsEquipped = (GI->GetElementarySelectedItem(ActiveCat) == ClampedPrev);

	if (ElemSelectedNameText) ElemSelectedNameText->SetText(FText::FromString(SelMeta.Name));
	static const TCHAR* RarityTitles[4] = { TEXT("COMMON"), TEXT("RARE"), TEXT("EPIC"), TEXT("LEGENDARY") };
	static const FLinearColor RarityColors[4] = {
		FLinearColor(0.75f, 0.82f, 0.94f, 1.0f),
		FLinearColor(0.32f, 0.74f, 1.00f, 1.0f),
		FLinearColor(0.84f, 0.46f, 1.00f, 1.0f),
		FLinearColor(1.00f, 0.82f, 0.24f, 1.0f)
	};
	if (ElemSelectedRarityText)
	{
		ElemSelectedRarityText->SetText(FText::FromString(RarityTitles[SelMeta.Rarity]));
		ElemSelectedRarityText->SetColorAndOpacity(FSlateColor(RarityColors[SelMeta.Rarity]));
	}
	if (ElemSelectedSubText)
	{
		ElemSelectedSubText->SetText(FText::FromString(
			(ActiveCat == 0) ? TEXT("Includes 4 Stage Versions + Boy & Girl") :
			(ActiveCat == 2 || ActiveCat == 3) ? TEXT("Compatible with Both Boy & Girl") : TEXT("Cosmetic Wardrobe Item")));
	}

	if (ElemPrimaryActionBtn && ElemPrimaryActionText)
	{
		const TCHAR* BtnTex = bIsOwned ? TEXT("Btn_Equip_Green") : TEXT("Btn_Buy_Gold");
		SetButtonTexStyle(
			ElemPrimaryActionBtn,
			FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Chrome/%s_normal.%s_normal"), BtnTex, BtnTex),
			FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Chrome/%s_hover.%s_hover"), BtnTex, BtnTex),
			FString::Printf(TEXT("/Game/WrongBody/UI/Elementary/Chrome/%s_pressed.%s_pressed"), BtnTex, BtnTex),
			FVector2D(205.0f, 64.0f));
		const FString BtnLabel = bIsEquipped
			? TEXT("EQUIPPED")
			: (bIsOwned ? TEXT("EQUIP") : FString::Printf(TEXT("BUY • %dC"), SelMeta.Cost));
		ElemPrimaryActionText->SetText(FText::FromString(BtnLabel));
	}

	// 9. Profile Stats Page
	if (ElemProfileStatsText)
	{
		int32 OwnedOutfits = 0;
		for (int32 o = 0; o < 10; ++o) { if (GI->IsElementaryItemUnlocked(0, o)) ++OwnedOutfits; }
		const TArray<FElemItemMeta>& HairCat = GetCatalogForCategory(2);
		const TArray<FElemItemMeta>& EyeCat = GetCatalogForCategory(3);
		const TArray<FElemItemMeta>& OutfitCat = GetCatalogForCategory(0);
		ElemProfileStatsText->SetText(FText::FromString(FString::Printf(
			TEXT("PLAYER: %s\nGENDER: %s\nCOINS: %d   |   GEMS: %d\n\nACTIVE OUTFIT: %s (4 Stage Versions Unlocked)\nHAIR STYLE: %s\nEYE STYLE: %s\nOUTFITS COLLECTED: %d / 10 (%d Total Variants)"),
			*GI->PlayerDisplayName.ToUpper(),
			GI->bIsFemale ? TEXT("Girl") : TEXT("Boy"),
			GI->Coins,
			GI->Gems,
			OutfitCat[FMath::Clamp(GI->SelectedOutfitIndex, 0, 9)].Name,
			HairCat[FMath::Clamp(GI->SelectedHairIndex, 0, 5)].Name,
			EyeCat[FMath::Clamp(GI->SelectedEyeIndex, 0, 5)].Name,
			OwnedOutfits,
			OwnedOutfits * 4)));
	}
}

void UWrongBodyMainMenuWidget::SyncAllLabels()
{
	const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>();
	if (!GI) return;

	const int32 StageIdx = FMath::Clamp(GI->CurrentStageIndex, 0, 3);
	if (HomeBackdrop && StageTextures[StageIdx]) HomeBackdrop->SetBrushFromTexture(StageTextures[StageIdx], false);
	if (ModalStageThumb && StageTextures[StageIdx]) ModalStageThumb->SetBrushFromTexture(StageTextures[StageIdx], false);
	if (LogoImage && LogoTextures[StageIdx]) LogoImage->SetBrushFromTexture(LogoTextures[StageIdx], false);

	static const TCHAR* StageNames[] = {
		TEXT("STAGE 1: TROPICAL ISLAND  |  Single Player  |  Free Roam"),
		TEXT("STAGE 2: VOLCANO FACTORY  |  20s Swaps  |  7 Orders"),
		TEXT("STAGE 3: UNDERWATER REEF  |  15s Swaps  |  8 Orders"),
		TEXT("STAGE 4: NEON CYBER ARENA  |  12s Swaps  |  10 Orders")
	};
	if (StageBadgeText) StageBadgeText->SetText(FText::FromString(StageNames[StageIdx]));
	if (PlayStageSummaryText) PlayStageSummaryText->SetText(FText::FromString(FString::Printf(TEXT("SELECTED: %s"), StageNames[StageIdx])));
	if (TopCoinsText) TopCoinsText->SetText(FText::FromString(FString::Printf(TEXT("COINS: %d"), GI->Coins)));
	if (TopPlayerText) TopPlayerText->SetText(FText::FromString(GI->PlayerDisplayName.ToUpper()));

	if (SensText) SensText->SetText(FText::FromString(FString::Printf(TEXT("SENSITIVITY: %.1fx"), GI->MouseSensitivity)));
	if (InvertYText) InvertYText->SetText(FText::FromString(GI->bInvertY ? TEXT("INVERT Y-AXIS: ON") : TEXT("INVERT Y-AXIS: OFF")));
	if (FOVText) FOVText->SetText(FText::FromString(FString::Printf(TEXT("CAMERA FOV: %d"), FMath::RoundToInt(GI->CameraFOV))));
	if (VolumeText) VolumeText->SetText(FText::FromString(FString::Printf(TEXT("MASTER VOLUME: %d%%"), FMath::RoundToInt(GI->MasterVolume * 100.0f))));
	static const TCHAR* GfxNames[] = { TEXT("LOW"), TEXT("MEDIUM"), TEXT("HIGH"), TEXT("ULTRA") };
	if (GraphicsText) GraphicsText->SetText(FText::FromString(FString::Printf(TEXT("GRAPHICS: %s"), GfxNames[FMath::Clamp(GI->GraphicsQualityLevel, 0, 3)])));
	if (DisplayText) DisplayText->SetText(FText::FromString(GI->bFullscreen ? TEXT("DISPLAY: FULLSCREEN") : TEXT("DISPLAY: WINDOWED")));

	if (KeyInteractText) KeyInteractText->SetText(FText::FromString(FString::Printf(TEXT("INTERACT: [%s]"), *GI->InteractKey.GetDisplayName(false).ToString())));
	if (KeyThrowText) KeyThrowText->SetText(FText::FromString(FString::Printf(TEXT("THROW: [%s]"), *GI->ThrowKey.GetDisplayName(false).ToString())));
	if (KeyJumpText) KeyJumpText->SetText(FText::FromString(FString::Printf(TEXT("JUMP: [%s]"), *GI->JumpKey.GetDisplayName(false).ToString())));
	if (KeyScoreText) KeyScoreText->SetText(FText::FromString(FString::Printf(TEXT("SCOREBOARD: [%s]"), *GI->ScoreboardKey.GetDisplayName(false).ToString())));
	if (KeyPauseText) KeyPauseText->SetText(FText::FromString(FString::Printf(TEXT("PAUSE: [%s]"), *GI->PauseKey.GetDisplayName(false).ToString())));

	SyncElementaryUI();
}

void UWrongBodyMainMenuWidget::OnElemBackClicked()
{
	bDraggingHero = false;
	if (ShowcaseActor)
	{
		ShowcaseActor->SetCaptureEnabled(false);
	}
	if (MainViewSwitcher) MainViewSwitcher->SetActiveWidgetIndex(0);
	SyncAllLabels();
}

FReply UWrongBodyMainMenuWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (MainViewSwitcher && MainViewSwitcher->GetActiveWidgetIndex() == 1 && HeroHitTarget &&
		InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton &&
		HeroHitTarget->GetCachedGeometry().IsUnderLocation(InMouseEvent.GetScreenSpacePosition()))
	{
		bDraggingHero = true;
		LastDragScreenX = InMouseEvent.GetScreenSpacePosition().X;
		LastDragScreenY = InMouseEvent.GetScreenSpacePosition().Y;
		HeroHitTarget->SetCursor(EMouseCursor::Default);
		if (UWorld* World = GetWorld())
		{
			if (UGameViewportClient* VP = World->GetGameViewport())
			{
				VP->SetHideCursorDuringCapture(false);
			}
			if (APlayerController* PC = World->GetFirstPlayerController())
			{
				PC->bShowMouseCursor = true;
				PC->CurrentMouseCursor = EMouseCursor::Default;
			}
		}
		if (TSharedPtr<SWidget> SafeWidget = GetCachedWidget())
		{
			return FReply::Handled().CaptureMouse(SafeWidget.ToSharedRef());
		}
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UWrongBodyMainMenuWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDraggingHero)
	{
		if (!InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
		{
			bDraggingHero = false;
			if (HeroHitTarget) HeroHitTarget->SetCursor(EMouseCursor::Default);
			return FReply::Handled().ReleaseMouseCapture();
		}
		const FVector2D CurPos = InMouseEvent.GetScreenSpacePosition();
		const float DeltaX = static_cast<float>(CurPos.X - LastDragScreenX);
		const float DeltaY = static_cast<float>(CurPos.Y - LastDragScreenY);
		LastDragScreenX = CurPos.X;
		LastDragScreenY = CurPos.Y;
		// Natural turntable direction: drag right -> front turns right (-Yaw in UE5 left-handed Z-up)
		HeroOrbitYawDeg = FMath::Fmod(FMath::Fmod(HeroOrbitYawDeg - DeltaX * 1.2f, 360.0f) + 360.0f, 360.0f);
		HeroOrbitPitchDeg = FMath::Clamp(HeroOrbitPitchDeg + DeltaY * 0.5f, -18.0f, 18.0f);

		if (ShowcaseActor)
		{
			ShowcaseActor->SetTurntableRotation(HeroOrbitYawDeg, HeroOrbitPitchDeg);
		}
		if (ElemVariantNoteText)
		{
			const TCHAR* AngleName = TEXT("FRONT");
			if (HeroOrbitYawDeg >= 50.0f && HeroOrbitYawDeg < 130.0f) AngleName = TEXT("SIDE RIGHT");
			else if (HeroOrbitYawDeg >= 130.0f && HeroOrbitYawDeg < 230.0f) AngleName = TEXT("BACK");
			else if (HeroOrbitYawDeg >= 230.0f && HeroOrbitYawDeg < 310.0f) AngleName = TEXT("SIDE LEFT");
			ElemVariantNoteText->SetText(FText::FromString(FString::Printf(
				TEXT("3D STUDIO: DRAG TO ORBIT 360°  |  %s (%d°)  |  4 Stage Versions + Boy/Girl"),
				AngleName, FMath::RoundToInt(HeroOrbitYawDeg))));
			ElemVariantNoteText->SetColorAndOpacity(FSlateColor(FLinearColor(1.0f, 0.88f, 0.25f, 1.0f)));
		}
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UWrongBodyMainMenuWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDraggingHero && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDraggingHero = false;
		if (HeroHitTarget) HeroHitTarget->SetCursor(EMouseCursor::Default);
		SyncElementaryUI();
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

void UWrongBodyMainMenuWidget::OnElemPrimaryActionClicked()
{
	UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>();
	if (!GI) return;
	const int32 ActiveCat = (ElemTopTab == 1) ? 9 : ((ElemTopTab == 2) ? 10 : ElemCategory);
	const TArray<FElemItemMeta>& Items = GetCatalogForCategory(ActiveCat);
	if (!Items.IsValidIndex(ElemPreviewItemIdx)) return;
	GI->BuyOrEquipElementaryItem(ActiveCat, ElemPreviewItemIdx, Items[ElemPreviewItemIdx].Cost);
	RebuildElemGrid();
	SyncAllLabels();
}

void UWrongBodyMainMenuWidget::OnElemBookmarkClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->ToggleFavoriteOutfit(ElemPreviewItemIdx);
		SyncAllLabels();
	}
}

void UWrongBodyMainMenuWidget::OnElemRandomizeClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->RandomizeElementaryLoadout();
		const int32 ActiveCat = (ElemTopTab == 1) ? 9 : ((ElemTopTab == 2) ? 10 : ElemCategory);
		ElemPreviewItemIdx = GI->GetElementarySelectedItem(ActiveCat);
		RebuildElemGrid();
		SyncAllLabels();
	}
}

void UWrongBodyMainMenuWidget::OnElemSaveProfileClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (ElemProfileNameBox)
		{
			const FString NewName = ElemProfileNameBox->GetText().ToString().TrimStartAndEnd();
			if (!NewName.IsEmpty()) GI->PlayerDisplayName = NewName.Left(16);
		}
		GI->SavePlayerSettings();
		SyncAllLabels();
	}
}

void UWrongBodyMainMenuWidget::OnCloseModalClicked()
{
	PendingRebindAction = NAME_None;
	if (ModalOverlay) ModalOverlay->SetVisibility(ESlateVisibility::Collapsed);
}

void UWrongBodyMainMenuWidget::OnPrevStageClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->CurrentStageIndex = (GI->CurrentStageIndex + 3) % 4;
		GI->PreviewStageVariant = GI->CurrentStageIndex;
	}
	SyncAllLabels();
}

void UWrongBodyMainMenuWidget::OnNextStageClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->CurrentStageIndex = (GI->CurrentStageIndex + 1) % 4;
		GI->PreviewStageVariant = GI->CurrentStageIndex;
	}
	SyncAllLabels();
}

void UWrongBodyMainMenuWidget::OnPlayMenuClicked() { OpenModal(0); }
void UWrongBodyMainMenuWidget::OnSettingsMenuClicked() { OpenModal(1); }
void UWrongBodyMainMenuWidget::OnShopMenuClicked() { OpenElementaryScreen(0); }
void UWrongBodyMainMenuWidget::OnProfileMenuClicked() { OpenElementaryScreen(3); }
void UWrongBodyMainMenuWidget::OnCharactersMenuClicked() { OpenCharacterSelect(); }

void UWrongBodyMainMenuWidget::OpenCharacterSelect()
{
	if (ModalOverlay) ModalOverlay->SetVisibility(ESlateVisibility::Collapsed);
	if (MainViewSwitcher) MainViewSwitcher->SetActiveWidgetIndex(2);
	if (CharSelectWidget)
	{
		CharSelectWidget->BindShowcaseActor(ShowcaseActor);
		CharSelectWidget->OpenScreen();
	}
}

void UWrongBodyMainMenuWidget::CloseCharacterSelect()
{
	if (CharSelectWidget)
	{
		CharSelectWidget->CloseScreen();
	}
	if (MainViewSwitcher) MainViewSwitcher->SetActiveWidgetIndex(0);
	if (TopSelectedCharText)
	{
		if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			const FWrongBodyCastV3Info* Info = FWrongBodyCastV3Catalog::FindById(GI->SelectedCharacterId);
			const FString Name = Info ? Info->DisplayName.ToString() : TEXT("SPARK");
			TopSelectedCharText->SetText(FText::FromString(FString::Printf(TEXT("RUNNER: %s"), *Name)));
		}
	}
	SyncAllLabels();
}

void UWrongBodyMainMenuWidget::OpenCharacterCustomize(FName CharacterId)
{
	if (ModalOverlay) ModalOverlay->SetVisibility(ESlateVisibility::Collapsed);
	if (MainViewSwitcher) MainViewSwitcher->SetActiveWidgetIndex(3);
	if (CharCustomWidget)
	{
		CharCustomWidget->BindShowcaseActor(ShowcaseActor);
		CharCustomWidget->OpenForCharacter(CharacterId);
	}
}

void UWrongBodyMainMenuWidget::CloseCharacterCustomize()
{
	if (CharCustomWidget)
	{
		CharCustomWidget->CloseScreen();
	}
	OpenCharacterSelect();
}

void UWrongBodyMainMenuWidget::OnInviteFriendsClicked()
{
	OpenModal(0);
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (GI->InviteFriendsToLobby())
		{
			if (StatusText) StatusText->SetText(FText::FromString(TEXT("Steam Friends Invite overlay opened!")));
		}
		else
		{
			if (StatusText) StatusText->SetText(FText::FromString(TEXT("Start Steam client & Host Lobby first to invite Steam friends, or use LAN.")));
		}
	}
}

void UWrongBodyMainMenuWidget::BeginKeyRebind(FName ActionName, UTextBlock* TargetLabel)
{
	PendingRebindAction = ActionName;
	if (TargetLabel) TargetLabel->SetText(FText::FromString(TEXT(">> PRESS ANY KEY <<")));
	SetKeyboardFocus();
}

FReply UWrongBodyMainMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (!PendingRebindAction.IsNone())
	{
		const FKey Pressed = InKeyEvent.GetKey();
		if (Pressed == EKeys::Escape && PendingRebindAction != TEXT("Pause"))
		{
			PendingRebindAction = NAME_None;
			SyncAllLabels();
			return FReply::Handled();
		}
		if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			GI->RebindActionKey(PendingRebindAction, Pressed);
		}
		PendingRebindAction = NAME_None;
		SyncAllLabels();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UWrongBodyMainMenuWidget::OnHostSteamClicked()
{
	if (StatusText) StatusText->SetText(FText::FromString(TEXT("Creating Steam Lobby...")));
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>()) GI->HostLobby(8, false);
}

void UWrongBodyMainMenuWidget::OnHostLANClicked()
{
	if (StatusText) StatusText->SetText(FText::FromString(TEXT("Creating LAN Lobby...")));
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>()) GI->HostLobby(8, true);
}

void UWrongBodyMainMenuWidget::OnFindSteamClicked()
{
	if (StatusText) StatusText->SetText(FText::FromString(TEXT("Searching Steam Lobbies...")));
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>()) GI->FindGames(false);
}

void UWrongBodyMainMenuWidget::OnFindLANClicked()
{
	if (StatusText) StatusText->SetText(FText::FromString(TEXT("Searching LAN Lobbies...")));
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>()) GI->FindGames(true);
}

void UWrongBodyMainMenuWidget::OnPlaySoloClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (GI->TravelToStage(GI->CurrentStageIndex)) return;
	}
	UGameplayStatics::OpenLevel(GetWorld(), FName(TEXT("/Game/WrongBody/Maps/Map_TropicalIsland")), true, TEXT("listen"));
}

void UWrongBodyMainMenuWidget::OnQuitClicked()
{
	UKismetSystemLibrary::QuitGame(GetWorld(), GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UWrongBodyMainMenuWidget::OnSensitivityClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (GI->MouseSensitivity < 0.8f) GI->MouseSensitivity = 1.0f;
		else if (GI->MouseSensitivity < 1.2f) GI->MouseSensitivity = 1.4f;
		else if (GI->MouseSensitivity < 1.6f) GI->MouseSensitivity = 1.8f;
		else GI->MouseSensitivity = 0.6f;
		GI->SavePlayerSettings();
		SyncAllLabels();
	}
}

void UWrongBodyMainMenuWidget::OnInvertYClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->bInvertY = !GI->bInvertY;
		GI->SavePlayerSettings();
		SyncAllLabels();
	}
}

void UWrongBodyMainMenuWidget::OnFOVClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (GI->CameraFOV < 85.0f) GI->CameraFOV = 90.0f;
		else if (GI->CameraFOV < 95.0f) GI->CameraFOV = 100.0f;
		else if (GI->CameraFOV < 105.0f) GI->CameraFOV = 110.0f;
		else GI->CameraFOV = 80.0f;
		GI->SavePlayerSettings();
		SyncAllLabels();
	}
}

void UWrongBodyMainMenuWidget::OnVolumeClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		if (GI->MasterVolume > 0.8f) GI->MasterVolume = 0.6f;
		else if (GI->MasterVolume > 0.4f) GI->MasterVolume = 0.3f;
		else if (GI->MasterVolume > 0.1f) GI->MasterVolume = 0.0f;
		else GI->MasterVolume = 1.0f;
		FApp::SetVolumeMultiplier(GI->MasterVolume);
		GI->SavePlayerSettings();
		SyncAllLabels();
	}
}

void UWrongBodyMainMenuWidget::OnGraphicsClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->ApplyGraphicsQuality((GI->GraphicsQualityLevel + 1) % 4);
		SyncAllLabels();
	}
}

void UWrongBodyMainMenuWidget::OnDisplayModeClicked()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->ApplyDisplayMode(!GI->bFullscreen);
		SyncAllLabels();
	}
}

void UWrongBodyMainMenuWidget::OnRebindInteractClicked() { BeginKeyRebind(TEXT("Interact"), KeyInteractText); }
void UWrongBodyMainMenuWidget::OnRebindThrowClicked() { BeginKeyRebind(TEXT("Throw"), KeyThrowText); }
void UWrongBodyMainMenuWidget::OnRebindJumpClicked() { BeginKeyRebind(TEXT("Jump"), KeyJumpText); }
void UWrongBodyMainMenuWidget::OnRebindScoreboardClicked() { BeginKeyRebind(TEXT("Scoreboard"), KeyScoreText); }
void UWrongBodyMainMenuWidget::OnRebindPauseClicked() { BeginKeyRebind(TEXT("Pause"), KeyPauseText); }

void UWrongBodyMainMenuWidget::OnResetKeysClicked()
{
	PendingRebindAction = NAME_None;
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>()) GI->ResetDefaultKeybinds();
	SyncAllLabels();
}

void UWrongBodyMainMenuWidget::HandleHostComplete(bool bSuccess)
{
	if (StatusText && !bSuccess) StatusText->SetText(FText::FromString(TEXT("Failed to create lobby. Is Steam running?")));
}

void UWrongBodyMainMenuWidget::HandleJoinComplete(bool bSuccess)
{
	if (StatusText && !bSuccess) StatusText->SetText(FText::FromString(TEXT("Failed to join lobby.")));
}

void UWrongBodyMainMenuWidget::HandleSessionsFound(const TArray<FWrongBodySessionInfo>& Sessions)
{
	if (!ServerListBox) return;
	ServerListBox->ClearChildren();
	SessionHandlers.Reset();
	if (StatusText) StatusText->SetText(FText::FromString(FString::Printf(TEXT("Found %d Lobby(s)"), Sessions.Num())));

	UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>();
	for (const FWrongBodySessionInfo& Info : Sessions)
	{
		const FString Label = FString::Printf(TEXT("JOIN: %s  (%d/%d)  %dms"), *Info.HostName, Info.CurrentPlayers, Info.MaxPlayers, Info.PingMs);
		UButton* RowBtn = CreateStyledButton(ServerListBox, Label, FLinearColor::Black, 14, nullptr, 4.0f, TEXT("Pill_Blue"));

		UWrongBodySessionRowButton* Handler = NewObject<UWrongBodySessionRowButton>(this);
		Handler->SessionIndex = Info.SessionIndex;
		Handler->GameInstance = GI;
		SessionHandlers.Add(Handler);
		RowBtn->OnClicked.AddDynamic(Handler, &UWrongBodySessionRowButton::OnJoinClicked);
	}
}
