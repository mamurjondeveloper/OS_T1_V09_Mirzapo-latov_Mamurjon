#include "WrongBodyCharCustomWidget.h"
#include "WrongBodyGameInstance.h"
#include "WrongBodyPlayerState.h"
#include "WrongBodyShowcaseActor.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/CoreStyle.h"

void UWrongBodyCharCustomActionHandler::HandleClick()
{
	if (Owner)
	{
		Owner->HandleAction(ActionType, IntArg);
	}
}

namespace
{
	void ApplyCustom9Slice(UBorder* Border, const TCHAR* TexPath, const FLinearColor& Tint = FLinearColor::White, const FMargin& Pad = FMargin(14.0f, 10.0f))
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

	UTextBlock* MakeCustomText(UWidgetTree* Tree, const FString& Text, int32 Size, const FLinearColor& Color, ETextJustify::Type Justify = ETextJustify::Left, bool bWrap = false)
	{
		UTextBlock* T = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		T->SetText(FText::FromString(Text));
		T->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", Size));
		T->SetColorAndOpacity(FSlateColor(Color));
		T->SetJustification(Justify);
		T->SetAutoWrapText(bWrap);
		T->SetShadowOffset(FVector2D(1.5f, 1.5f));
		T->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.72f));
		return T;
	}
}

void UWrongBodyCharCustomWidget::BindShowcaseActor(AWrongBodyShowcaseActor* InShowcase)
{
	ShowcaseActor = InShowcase;
	if (ShowcaseActor && PreviewRTImg)
	{
		if (UMaterialInstanceDynamic* UIMat = ShowcaseActor->GetShowcaseUIMaterial())
		{
			PreviewRTImg->SetBrushFromMaterial(UIMat);
		}
	}
}

void UWrongBodyCharCustomWidget::OpenForCharacter(FName CharacterId)
{
	const FName ResolvedId = FWrongBodyCastV3Catalog::IsValidId(CharacterId)
		? CharacterId
		: FWrongBodyCastV3Catalog::GetDefaultId();

	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		WorkingData = GI->GetCustomizationForCharacter(ResolvedId);
	}
	else
	{
		WorkingData = FWrongBodyCastV3Catalog::MakeDefaultCustomization(ResolvedId);
	}

	OrbitYawDeg = 0.0f;
	OrbitPitchDeg = 0.0f;
	ActiveCategory = 0;
	ActiveColorChannel = 0;
	if (StatusText) StatusText->SetText(FText::GetEmpty());

	if (ShowcaseActor)
	{
		if (PreviewRTImg)
		{
			if (UMaterialInstanceDynamic* UIMat = ShowcaseActor->GetShowcaseUIMaterial())
			{
				PreviewRTImg->SetBrushFromMaterial(UIMat);
			}
		}
		ShowcaseActor->SetTurntableRotation(OrbitYawDeg, OrbitPitchDeg);
		ShowcaseActor->SetCaptureEnabled(true);
		ShowcaseActor->ApplyCastV3Customization(WorkingData);
	}

	if (CategorySwitcher) CategorySwitcher->SetActiveWidgetIndex(ActiveCategory);
	RefreshUI();
}

void UWrongBodyCharCustomWidget::CloseScreen()
{
	bDraggingPreview = false;
	if (ShowcaseActor)
	{
		ShowcaseActor->SetCaptureEnabled(false);
		ShowcaseActor->ClearCastV3Preview();
	}
}

void UWrongBodyCharCustomWidget::ApplyLivePreview()
{
	FWrongBodyCastV3Catalog::SanitizeCustomization(WorkingData);
	if (ShowcaseActor)
	{
		ShowcaseActor->SetCaptureEnabled(true);
		ShowcaseActor->ApplyCastV3Customization(WorkingData);
	}
	RefreshUI();
}

void UWrongBodyCharCustomWidget::SetActiveCategory(int32 TabIdx)
{
	ActiveCategory = FMath::Clamp(TabIdx, 0, 3);
	if (CategorySwitcher)
	{
		CategorySwitcher->SetActiveWidgetIndex(ActiveCategory);
	}
	RefreshUI();
}

void UWrongBodyCharCustomWidget::SetHairstyle(int32 HairstyleId)
{
	WorkingData.HairstyleId = HairstyleId;
	ApplyLivePreview();
}

void UWrongBodyCharCustomWidget::SetHairColor(int32 ColorIdx)
{
	WorkingData.HairColorIndex = ColorIdx;
	ApplyLivePreview();
}

void UWrongBodyCharCustomWidget::ApplyOutfitTheme(int32 ThemeIdx)
{
	const auto& Themes = FWrongBodyCastV3Catalog::GetOutfitThemes();
	if (Themes.IsValidIndex(ThemeIdx))
	{
		WorkingData.PrimaryColorIndex = Themes[ThemeIdx].PrimaryIdx;
		WorkingData.SecondaryColorIndex = Themes[ThemeIdx].SecondaryIdx;
		WorkingData.AccentColorIndex = Themes[ThemeIdx].AccentIdx;
		ApplyLivePreview();
	}
}

void UWrongBodyCharCustomWidget::SetSignatureAcc(bool bShow)
{
	WorkingData.bShowSignatureAcc = bShow;
	ApplyLivePreview();
}

void UWrongBodyCharCustomWidget::SetHeadAcc(int32 HeadId)
{
	WorkingData.HeadAccId = HeadId;
	ApplyLivePreview();
}

void UWrongBodyCharCustomWidget::SetFaceAcc(int32 FaceId)
{
	WorkingData.FaceAccId = FaceId;
	ApplyLivePreview();
}

void UWrongBodyCharCustomWidget::SetBackAcc(int32 BackId)
{
	WorkingData.BackAccId = BackId;
	ApplyLivePreview();
}

void UWrongBodyCharCustomWidget::SetActiveColorChannel(int32 ChannelIdx)
{
	ActiveColorChannel = FMath::Clamp(ChannelIdx, 0, 2);
	RefreshUI();
}

void UWrongBodyCharCustomWidget::SetChannelColor(int32 ColorIdx)
{
	if (ActiveColorChannel == 0) WorkingData.PrimaryColorIndex = ColorIdx;
	else if (ActiveColorChannel == 1) WorkingData.SecondaryColorIndex = ColorIdx;
	else WorkingData.AccentColorIndex = ColorIdx;
	ApplyLivePreview();
}

void UWrongBodyCharCustomWidget::RotatePreview(float DeltaYawDeg)
{
	OrbitYawDeg = FMath::Fmod(OrbitYawDeg + DeltaYawDeg, 360.0f);
	if (OrbitYawDeg < 0.0f) OrbitYawDeg += 360.0f;
	if (ShowcaseActor)
	{
		ShowcaseActor->SetTurntableRotation(OrbitYawDeg, OrbitPitchDeg);
	}
}

void UWrongBodyCharCustomWidget::ResetToDefault()
{
	WorkingData = FWrongBodyCastV3Catalog::MakeDefaultCustomization(WorkingData.CharacterId);
	if (StatusText) StatusText->SetText(FText::FromString(TEXT("RESET TO CHARACTER DEFAULTS")));
	ApplyLivePreview();
}

void UWrongBodyCharCustomWidget::SaveAndConfirm()
{
	FWrongBodyCastV3Catalog::SanitizeCustomization(WorkingData);
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->SetSelectedCharacterId(WorkingData.CharacterId);
		GI->SetCustomizationForCharacter(WorkingData.CharacterId, WorkingData);
	}
	if (APlayerController* PC = GetOwningPlayer())
	{
		if (AWrongBodyPlayerState* PS = PC->GetPlayerState<AWrongBodyPlayerState>())
		{
			PS->SetSelectedCharacterId(WorkingData.CharacterId);
			PS->SetCustomizationData(WorkingData);
		}
	}
	if (StatusText) StatusText->SetText(FText::FromString(TEXT("CUSTOMIZATION SAVED!")));
	CloseScreen();
	OnSaved.Broadcast();
}

void UWrongBodyCharCustomWidget::CancelAndBack()
{
	CloseScreen();
	OnBack.Broadcast();
}

void UWrongBodyCharCustomWidget::HandleAction(int32 ActionType, int32 IntArg)
{
	switch (ActionType)
	{
	case 0: SetActiveCategory(IntArg); break;
	case 1: SetHairstyle(IntArg); break;
	case 2: SetHairColor(IntArg); break;
	case 3: ApplyOutfitTheme(IntArg); break;
	case 4: SetSignatureAcc(IntArg != 0); break;
	case 5: SetHeadAcc(IntArg); break;
	case 6: SetFaceAcc(IntArg); break;
	case 7: SetBackAcc(IntArg); break;
	case 8: SetActiveColorChannel(IntArg); break;
	case 9: SetChannelColor(IntArg); break;
	case 10: RotatePreview(static_cast<float>(IntArg)); break;
	case 11: ResetToDefault(); break;
	case 12: SaveAndConfirm(); break;
	case 13: CancelAndBack(); break;
	default: break;
	}
}

void UWrongBodyCharCustomWidget::BindClick(UButton* Btn, int32 ActionType, int32 IntArg)
{
	if (!Btn) return;
	UWrongBodyCharCustomActionHandler* H = NewObject<UWrongBodyCharCustomActionHandler>(this);
	H->Owner = this;
	H->ActionType = ActionType;
	H->IntArg = IntArg;
	Handlers.Add(H);
	Btn->OnClicked.AddDynamic(H, &UWrongBodyCharCustomActionHandler::HandleClick);
}

UButton* UWrongBodyCharCustomWidget::CreatePillButton(UPanelWidget* Parent, const FString& Label, const TCHAR* PillBase, int32 FontSize, float Width, float Height)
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
			Brush.ImageSize = FVector2D(Width > 0.0f ? Width : 170.0f, Height > 0.0f ? Height : 50.0f);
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

	Btn->AddChild(MakeCustomText(WidgetTree, Label, FontSize, FLinearColor::White, ETextJustify::Center, false));

	UWidget* ChildToAdd = Btn;
	if (Width > 0.0f || Height > 0.0f)
	{
		USizeBox* SBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		if (Width > 0.0f) SBox->SetWidthOverride(Width);
		if (Height > 0.0f) SBox->SetHeightOverride(Height);
		SBox->AddChild(Btn);
		ChildToAdd = SBox;
	}

	if (UHorizontalBox* HBox = Cast<UHorizontalBox>(Parent))
	{
		if (UHorizontalBoxSlot* S = HBox->AddChildToHorizontalBox(ChildToAdd))
		{
			S->SetPadding(FMargin(5.0f, 0.0f));
			S->SetVerticalAlignment(VAlign_Center);
		}
	}
	else if (UVerticalBox* VBox = Cast<UVerticalBox>(Parent))
	{
		if (UVerticalBoxSlot* S = VBox->AddChildToVerticalBox(ChildToAdd))
		{
			S->SetPadding(FMargin(0.0f, 4.0f));
		}
	}
	return Btn;
}

UButton* UWrongBodyCharCustomWidget::CreateOptionCard(UPanelWidget* Parent, const FString& Label, int32 ActionType, int32 Value, const FLinearColor& SwatchColor, bool bShowSwatch)
{
	UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	FButtonStyle Style = Btn->GetStyle();
	Style.Normal.TintColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.0f));
	Style.Hovered.TintColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.16f));
	Style.Pressed.TintColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.25f));
	Btn->SetStyle(Style);
	Btn->SetBackgroundColor(FLinearColor::Transparent);

	UBorder* Outer = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyCustom9Slice(Outer, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.14f, 0.18f, 0.34f, 0.96f), FMargin(10.0f, 8.0f));
	Btn->AddChild(Outer);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	Outer->SetContent(Row);

	if (bShowSwatch)
	{
		UBorder* Swatch = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Swatch->SetBrushColor(SwatchColor);
		USizeBox* SBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SBox->SetWidthOverride(22.0f);
		SBox->SetHeightOverride(22.0f);
		SBox->AddChild(Swatch);
		if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(SBox))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
		}
	}

	UTextBlock* Txt = MakeCustomText(WidgetTree, Label, 12, FLinearColor::White, ETextJustify::Left, false);
	if (UHorizontalBoxSlot* S = Row->AddChildToHorizontalBox(Txt))
	{
		S->SetVerticalAlignment(VAlign_Center);
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	BindClick(Btn, ActionType, Value);
	OptionRefs.Add({ ActionType, Value, Btn, Outer });

	if (UUniformGridPanel* Grid = Cast<UUniformGridPanel>(Parent))
	{
		const int32 Idx = Grid->GetChildrenCount();
		if (UUniformGridSlot* GSlot = Grid->AddChildToUniformGrid(Btn, Idx / 2, Idx % 2))
		{
			GSlot->SetHorizontalAlignment(HAlign_Fill);
			GSlot->SetVerticalAlignment(VAlign_Fill);
		}
	}
	else if (UHorizontalBox* HBox = Cast<UHorizontalBox>(Parent))
	{
		if (UHorizontalBoxSlot* S = HBox->AddChildToHorizontalBox(Btn))
		{
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			S->SetPadding(FMargin(4.0f, 0.0f));
		}
	}
	return Btn;
}

TSharedRef<SWidget> UWrongBodyCharCustomWidget::RebuildWidget()
{
	if (!WidgetTree) return Super::RebuildWidget();
	if (bLayoutBuilt && WidgetTree->RootWidget) return Super::RebuildWidget();
	bLayoutBuilt = true;
	Handlers.Empty();
	OptionRefs.Empty();

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	WidgetTree->RootWidget = Root;

	UImage* Backdrop = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	if (UTexture2D* BgTex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/WrongBody/UI/Backdrops/Bg_Elem_Customize.Bg_Elem_Customize")))
	{
		Backdrop->SetBrushFromTexture(BgTex);
	}
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(Backdrop))
	{
		S->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		S->SetOffsets(FMargin(0.0f));
	}

	UBorder* Scrim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Scrim->SetBrushColor(FLinearColor(0.04f, 0.07f, 0.16f, 0.48f));
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(Scrim))
	{
		S->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		S->SetOffsets(FMargin(0.0f));
	}

	UVerticalBox* MainVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(MainVBox))
	{
		S->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		S->SetOffsets(FMargin(28.0f, 18.0f, 28.0f, 20.0f));
	}

	// === HEADER BAR ===
	UHorizontalBox* HeaderBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = MainVBox->AddChildToVerticalBox(HeaderBar))
	{
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}

	BindClick(CreatePillButton(HeaderBar, TEXT("BACK"), TEXT("Pill_Red"), 14, 120.0f, 46.0f), 13, 0);

	UBorder* TitleCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyCustom9Slice(TitleCard, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.10f, 0.14f, 0.28f, 0.94f), FMargin(20.0f, 8.0f));
	UVerticalBox* TitleVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	TitleVBox->AddChildToVerticalBox(MakeCustomText(WidgetTree, TEXT("CUSTOMIZE RUNNER"), 21, FLinearColor(1.0f, 0.88f, 0.25f), ETextJustify::Center));
	HeaderSubText = MakeCustomText(WidgetTree, TEXT("SPARK  •  SPEEDSTER"), 11, FLinearColor(0.75f, 0.92f, 1.0f), ETextJustify::Center);
	TitleVBox->AddChildToVerticalBox(HeaderSubText);
	TitleCard->SetContent(TitleVBox);
	if (UHorizontalBoxSlot* S = HeaderBar->AddChildToHorizontalBox(TitleCard))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetPadding(FMargin(14.0f, 0.0f));
		S->SetVerticalAlignment(VAlign_Center);
	}

	BindClick(CreatePillButton(HeaderBar, TEXT("RESET"), TEXT("Pill_Purple"), 14, 120.0f, 46.0f), 11, 0);
	BindClick(CreatePillButton(HeaderBar, TEXT("SAVE & CONFIRM"), TEXT("Pill_Gold"), 14, 210.0f, 46.0f), 12, 0);

	// === SPLIT BODY ===
	UHorizontalBox* BodyHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = MainVBox->AddChildToVerticalBox(BodyHBox))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	// LEFT PANEL: Category Tabs + Options
	UBorder* LeftPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyCustom9Slice(LeftPanel, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.07f, 0.10f, 0.22f, 0.92f), FMargin(16.0f, 14.0f));
	if (UHorizontalBoxSlot* S = BodyHBox->AddChildToHorizontalBox(LeftPanel))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));
	}

	UVerticalBox* LeftVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	LeftPanel->SetContent(LeftVBox);

	UHorizontalBox* CatBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = LeftVBox->AddChildToVerticalBox(CatBar))
	{
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}
	const TCHAR* CatNames[4] = { TEXT("HAIRSTYLE"), TEXT("OUTFIT"), TEXT("ACCESSORIES"), TEXT("COLORS") };
	const TCHAR* CatPills[4] = { TEXT("Pill_Gold"), TEXT("Pill_Blue"), TEXT("Pill_Purple"), TEXT("Pill_Gold") };
	for (int32 i = 0; i < 4; ++i)
	{
		CategoryTabBtns[i] = CreatePillButton(CatBar, CatNames[i], CatPills[i], 12, 134.0f, 42.0f);
		BindClick(CategoryTabBtns[i], 0, i);
	}

	UScrollBox* OptScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	if (UVerticalBoxSlot* S = LeftVBox->AddChildToVerticalBox(OptScroll))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	CategorySwitcher = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass());
	OptScroll->AddChild(CategorySwitcher);

	auto MakeSectionHdr = [this](UVerticalBox* Box, const FString& Title, const FLinearColor& Bg)
	{
		UBorder* Hdr = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Hdr->SetBrushColor(Bg);
		Hdr->SetPadding(FMargin(10.0f, 5.0f));
		Hdr->SetContent(MakeCustomText(WidgetTree, Title, 12, FLinearColor::White));
		if (UVerticalBoxSlot* S = Box->AddChildToVerticalBox(Hdr))
		{
			S->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 6.0f));
		}
	};

	const auto& Palette = FWrongBodyCastV3Catalog::GetColorPalette();

	// TAB 0: HAIRSTYLE
	{
		UVerticalBox* Tab0 = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		CategorySwitcher->AddChild(Tab0);
		MakeSectionHdr(Tab0, TEXT("HAIR MESH"), FLinearColor(0.16f, 0.50f, 0.92f, 0.85f));
		UHorizontalBox* StyleRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Tab0->AddChildToVerticalBox(StyleRow);
		CreateOptionCard(StyleRow, TEXT("SIGNATURE HAIR"), 1, 0);
		CreateOptionCard(StyleRow, TEXT("CLEAN / HAT-READY"), 1, 1);

		MakeSectionHdr(Tab0, TEXT("HAIR COLOR"), FLinearColor(0.65f, 0.28f, 0.88f, 0.85f));
		UUniformGridPanel* HairColGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
		HairColGrid->SetSlotPadding(FMargin(4.0f));
		Tab0->AddChildToVerticalBox(HairColGrid);
		CreateOptionCard(HairColGrid, TEXT("CHARACTER DEFAULT"), 2, -1, FLinearColor(0.35f, 0.35f, 0.42f), true);
		for (int32 i = 0; i < Palette.Num(); ++i)
		{
			CreateOptionCard(HairColGrid, Palette[i].Label.ToString(), 2, i, Palette[i].Color, true);
		}
	}

	// TAB 1: OUTFIT
	{
		UVerticalBox* Tab1 = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		CategorySwitcher->AddChild(Tab1);
		MakeSectionHdr(Tab1, TEXT("COMPATIBLE OUTFIT MESH"), FLinearColor(0.16f, 0.50f, 0.92f, 0.85f));
		Tab1->AddChildToVerticalBox(MakeCustomText(WidgetTree, TEXT("Character's rigged Cast_V3 outfit mesh is active (skeleton-matched for zero clipping). Pick a color theme below or fine-tune channels in COLORS."), 11, FLinearColor(0.82f, 0.90f, 1.0f), ETextJustify::Left, true));

		MakeSectionHdr(Tab1, TEXT("OUTFIT COLOR THEMES"), FLinearColor(0.92f, 0.56f, 0.12f, 0.88f));
		UUniformGridPanel* ThemeGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
		ThemeGrid->SetSlotPadding(FMargin(4.0f));
		Tab1->AddChildToVerticalBox(ThemeGrid);
		const auto& Themes = FWrongBodyCastV3Catalog::GetOutfitThemes();
		for (int32 i = 0; i < Themes.Num(); ++i)
		{
			const FLinearColor Swatch = Palette.IsValidIndex(Themes[i].PrimaryIdx) ? Palette[Themes[i].PrimaryIdx].Color : FLinearColor(0.42f, 0.46f, 0.54f);
			CreateOptionCard(ThemeGrid, Themes[i].Label.ToString(), 3, i, Swatch, true);
		}
	}

	// TAB 2: ACCESSORIES
	{
		UVerticalBox* Tab2 = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		CategorySwitcher->AddChild(Tab2);

		MakeSectionHdr(Tab2, TEXT("CHARACTER SIGNATURE GEAR"), FLinearColor(0.16f, 0.50f, 0.92f, 0.85f));
		UHorizontalBox* SigRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Tab2->AddChildToVerticalBox(SigRow);
		CreateOptionCard(SigRow, TEXT("EQUIPPED"), 4, 1);
		CreateOptionCard(SigRow, TEXT("HIDDEN"), 4, 0);

		MakeSectionHdr(Tab2, TEXT("HEAD ACCESSORIES"), FLinearColor(0.86f, 0.24f, 0.56f, 0.85f));
		UUniformGridPanel* HeadGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
		HeadGrid->SetSlotPadding(FMargin(4.0f));
		Tab2->AddChildToVerticalBox(HeadGrid);
		for (const auto& Opt : FWrongBodyCastV3Catalog::GetHeadAccOptions())
		{
			CreateOptionCard(HeadGrid, Opt.Label.ToString(), 5, Opt.Id);
		}

		MakeSectionHdr(Tab2, TEXT("FACE & EYEWEAR"), FLinearColor(0.16f, 0.68f, 0.72f, 0.85f));
		UUniformGridPanel* FaceGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
		FaceGrid->SetSlotPadding(FMargin(4.0f));
		Tab2->AddChildToVerticalBox(FaceGrid);
		for (const auto& Opt : FWrongBodyCastV3Catalog::GetFaceAccOptions())
		{
			CreateOptionCard(FaceGrid, Opt.Label.ToString(), 6, Opt.Id);
		}

		MakeSectionHdr(Tab2, TEXT("BACKPACKS & BACK GEAR"), FLinearColor(0.56f, 0.28f, 0.90f, 0.85f));
		UUniformGridPanel* BackGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
		BackGrid->SetSlotPadding(FMargin(4.0f));
		Tab2->AddChildToVerticalBox(BackGrid);
		for (const auto& Opt : FWrongBodyCastV3Catalog::GetBackAccOptions())
		{
			CreateOptionCard(BackGrid, Opt.Label.ToString(), 7, Opt.Id);
		}
	}

	// TAB 3: COLORS
	{
		UVerticalBox* Tab3 = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		CategorySwitcher->AddChild(Tab3);
		MakeSectionHdr(Tab3, TEXT("COLOR CHANNEL"), FLinearColor(0.16f, 0.50f, 0.92f, 0.85f));
		UHorizontalBox* ChanRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Tab3->AddChildToVerticalBox(ChanRow);
		ColorChannelBtns[0] = CreatePillButton(ChanRow, TEXT("PRIMARY"), TEXT("Pill_Gold"), 12, 165.0f, 40.0f);
		ColorChannelBtns[1] = CreatePillButton(ChanRow, TEXT("SECONDARY"), TEXT("Pill_Blue"), 12, 165.0f, 40.0f);
		ColorChannelBtns[2] = CreatePillButton(ChanRow, TEXT("ACCENT"), TEXT("Pill_Purple"), 12, 165.0f, 40.0f);
		BindClick(ColorChannelBtns[0], 8, 0);
		BindClick(ColorChannelBtns[1], 8, 1);
		BindClick(ColorChannelBtns[2], 8, 2);

		MakeSectionHdr(Tab3, TEXT("PALETTE SWATCHES"), FLinearColor(0.86f, 0.24f, 0.56f, 0.85f));
		UUniformGridPanel* ColGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
		ColGrid->SetSlotPadding(FMargin(4.0f));
		Tab3->AddChildToVerticalBox(ColGrid);
		CreateOptionCard(ColGrid, TEXT("CHARACTER DEFAULT"), 9, -1, FLinearColor(0.35f, 0.35f, 0.42f), true);
		for (int32 i = 0; i < Palette.Num(); ++i)
		{
			CreateOptionCard(ColGrid, Palette[i].Label.ToString(), 9, i, Palette[i].Color, true);
		}
	}

	// RIGHT PANEL: 3D Preview + Status
	UVerticalBox* RightVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* S = BodyHBox->AddChildToHorizontalBox(RightVBox))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	UBorder* StageCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyCustom9Slice(StageCard, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.07f, 0.12f, 0.25f, 0.88f), FMargin(12.0f));
	if (UVerticalBoxSlot* S = RightVBox->AddChildToVerticalBox(StageCard))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	}

	UOverlay* StageOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass());
	StageCard->SetContent(StageOverlay);

	PreviewHitTarget = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	PreviewHitTarget->SetBrushColor(FLinearColor(0.0f, 0.0f, 0.0f, 0.0f));
	if (UOverlaySlot* S = StageOverlay->AddChildToOverlay(PreviewHitTarget))
	{
		S->SetHorizontalAlignment(HAlign_Fill);
		S->SetVerticalAlignment(VAlign_Fill);
	}

	PreviewRTImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	if (ShowcaseActor)
	{
		if (UMaterialInstanceDynamic* UIMat = ShowcaseActor->GetShowcaseUIMaterial())
		{
			PreviewRTImg->SetBrushFromMaterial(UIMat);
		}
	}
	PreviewHitTarget->SetContent(PreviewRTImg);

	UHorizontalBox* RotOverlayBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UOverlaySlot* S = StageOverlay->AddChildToOverlay(RotOverlayBox))
	{
		S->SetHorizontalAlignment(HAlign_Fill);
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(10.0f, 0.0f));
	}

	BindClick(CreatePillButton(RotOverlayBox, TEXT("<"), TEXT("Pill_Blue"), 22, 54.0f, 54.0f), 10, -45);
	USizeBox* Spacer = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	if (UHorizontalBoxSlot* S = RotOverlayBox->AddChildToHorizontalBox(Spacer))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}
	BindClick(CreatePillButton(RotOverlayBox, TEXT(">"), TEXT("Pill_Blue"), 22, 54.0f, 54.0f), 10, 45);

	UTextBlock* DragHint = MakeCustomText(WidgetTree, TEXT("DRAG OR USE ARROWS TO ROTATE 360°"), 11, FLinearColor(0.82f, 0.94f, 1.0f, 0.90f), ETextJustify::Center);
	if (UOverlaySlot* S = StageOverlay->AddChildToOverlay(DragHint))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetVerticalAlignment(VAlign_Bottom);
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
	}

	StatusText = MakeCustomText(WidgetTree, TEXT(""), 13, FLinearColor(0.32f, 1.0f, 0.55f), ETextJustify::Center);
	RightVBox->AddChildToVerticalBox(StatusText);

	return Super::RebuildWidget();
}

void UWrongBodyCharCustomWidget::RefreshUI()
{
	if (HeaderSubText)
	{
		const FWrongBodyCastV3Info* Info = FWrongBodyCastV3Catalog::FindById(WorkingData.CharacterId);
		const FString Name = Info ? Info->DisplayName.ToString() : WorkingData.CharacterId.ToString();
		const FString Role = Info ? Info->RoleTag.ToString() : TEXT("RUNNER");
		HeaderSubText->SetText(FText::FromString(FString::Printf(TEXT("%s  •  %s"), *Name, *Role)));
	}

	for (int32 i = 0; i < 4; ++i)
	{
		if (CategoryTabBtns[i])
		{
			CategoryTabBtns[i]->SetRenderOpacity((ActiveCategory == i) ? 1.0f : 0.65f);
		}
	}
	for (int32 i = 0; i < 3; ++i)
	{
		if (ColorChannelBtns[i])
		{
			ColorChannelBtns[i]->SetRenderOpacity((ActiveColorChannel == i) ? 1.0f : 0.65f);
		}
	}

	const int32 ActiveChannelColor = (ActiveColorChannel == 0)
		? WorkingData.PrimaryColorIndex
		: ((ActiveColorChannel == 1) ? WorkingData.SecondaryColorIndex : WorkingData.AccentColorIndex);

	for (const FOptionBtnRef& Ref : OptionRefs)
	{
		bool bSelected = false;
		switch (Ref.ActionType)
		{
		case 1: bSelected = (WorkingData.HairstyleId == Ref.Value); break;
		case 2: bSelected = (WorkingData.HairColorIndex == Ref.Value); break;
		case 3:
		{
			const auto& Themes = FWrongBodyCastV3Catalog::GetOutfitThemes();
			bSelected = Themes.IsValidIndex(Ref.Value)
				&& WorkingData.PrimaryColorIndex == Themes[Ref.Value].PrimaryIdx
				&& WorkingData.SecondaryColorIndex == Themes[Ref.Value].SecondaryIdx
				&& WorkingData.AccentColorIndex == Themes[Ref.Value].AccentIdx;
			break;
		}
		case 4: bSelected = ((WorkingData.bShowSignatureAcc ? 1 : 0) == Ref.Value); break;
		case 5: bSelected = (WorkingData.HeadAccId == Ref.Value); break;
		case 6: bSelected = (WorkingData.FaceAccId == Ref.Value); break;
		case 7: bSelected = (WorkingData.BackAccId == Ref.Value); break;
		case 9: bSelected = (ActiveChannelColor == Ref.Value); break;
		default: break;
		}
		if (Ref.HighlightBorder)
		{
			Ref.HighlightBorder->SetBrushColor(bSelected
				? FLinearColor(1.00f, 0.78f, 0.16f, 1.0f)
				: FLinearColor(0.14f, 0.18f, 0.34f, 0.96f));
		}
	}
}

void UWrongBodyCharCustomWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshUI();
}

FReply UWrongBodyCharCustomWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton && PreviewHitTarget && PreviewHitTarget->IsHovered())
	{
		bDraggingPreview = true;
		const FVector2D Pos = InMouseEvent.GetScreenSpacePosition();
		LastDragX = Pos.X;
		LastDragY = Pos.Y;
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UWrongBodyCharCustomWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDraggingPreview && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDraggingPreview = false;
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UWrongBodyCharCustomWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDraggingPreview)
	{
		const FVector2D Pos = InMouseEvent.GetScreenSpacePosition();
		const float DX = static_cast<float>(Pos.X - LastDragX);
		const float DY = static_cast<float>(Pos.Y - LastDragY);
		LastDragX = Pos.X;
		LastDragY = Pos.Y;

		OrbitYawDeg = FMath::Fmod(OrbitYawDeg - DX * 0.65f, 360.0f);
		if (OrbitYawDeg < 0.0f) OrbitYawDeg += 360.0f;
		OrbitPitchDeg = FMath::Clamp(OrbitPitchDeg + DY * 0.25f, -12.0f, 12.0f);
		if (ShowcaseActor)
		{
			ShowcaseActor->SetTurntableRotation(OrbitYawDeg, OrbitPitchDeg);
		}
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}
