#include "WrongBodyCharSelectWidget.h"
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
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Styling/CoreStyle.h"

void UWrongBodyCharSelectActionHandler::HandleClick()
{
	if (Owner)
	{
		Owner->HandleAction(ActionType, IntArg, CharId);
	}
}

namespace
{
	void ApplyCharSelect9Slice(UBorder* Border, const TCHAR* TexPath, const FLinearColor& Tint = FLinearColor::White, const FMargin& Pad = FMargin(14.0f, 10.0f))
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

	UTextBlock* MakeText(UWidgetTree* Tree, const FString& Text, int32 Size, const FLinearColor& Color, ETextJustify::Type Justify = ETextJustify::Left, bool bWrap = false)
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

void UWrongBodyCharSelectWidget::BindShowcaseActor(AWrongBodyShowcaseActor* InShowcase)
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

void UWrongBodyCharSelectWidget::OpenScreen()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		PreviewCharacterId = FWrongBodyCastV3Catalog::IsValidId(GI->SelectedCharacterId)
			? GI->SelectedCharacterId
			: FWrongBodyCastV3Catalog::GetDefaultId();
	}
	else
	{
		PreviewCharacterId = FWrongBodyCastV3Catalog::GetDefaultId();
	}

	OrbitYawDeg = 0.0f;
	OrbitPitchDeg = 0.0f;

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
		if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			ShowcaseActor->ApplyCastV3Customization(GI->GetCustomizationForCharacter(PreviewCharacterId));
		}
		else
		{
			ShowcaseActor->ApplyCastV3Preview(PreviewCharacterId);
		}
	}

	RefreshSelectionUI();
}

void UWrongBodyCharSelectWidget::CloseScreen()
{
	bDraggingPreview = false;
	if (ShowcaseActor)
	{
		ShowcaseActor->SetCaptureEnabled(false);
		ShowcaseActor->ClearCastV3Preview();
	}
}

bool UWrongBodyCharSelectWidget::SelectCharacterById(FName CharacterId)
{
	if (!FWrongBodyCastV3Catalog::IsValidId(CharacterId))
	{
		return false;
	}

	PreviewCharacterId = CharacterId;
	if (ShowcaseActor)
	{
		ShowcaseActor->SetCaptureEnabled(true);
		if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			ShowcaseActor->ApplyCastV3Customization(GI->GetCustomizationForCharacter(PreviewCharacterId));
		}
		else
		{
			ShowcaseActor->ApplyCastV3Preview(PreviewCharacterId);
		}
		ShowcaseActor->SetTurntableRotation(OrbitYawDeg, OrbitPitchDeg);
	}
	RefreshSelectionUI();
	return true;
}

void UWrongBodyCharSelectWidget::SetGenderFilter(int32 InFilter)
{
	GenderFilter = FMath::Clamp(InFilter, 0, 2);
	if (MaleListBox)
	{
		MaleListBox->SetVisibility((GenderFilter == 0 || GenderFilter == 1) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (FemaleListBox)
	{
		FemaleListBox->SetVisibility((GenderFilter == 0 || GenderFilter == 2) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	RefreshSelectionUI();
}

void UWrongBodyCharSelectWidget::RotatePreview(float DeltaYawDeg)
{
	OrbitYawDeg = FMath::Fmod(OrbitYawDeg + DeltaYawDeg, 360.0f);
	if (OrbitYawDeg < 0.0f) OrbitYawDeg += 360.0f;
	if (ShowcaseActor)
	{
		ShowcaseActor->SetTurntableRotation(OrbitYawDeg, OrbitPitchDeg);
	}
}

void UWrongBodyCharSelectWidget::ConfirmSelection()
{
	if (!FWrongBodyCastV3Catalog::IsValidId(PreviewCharacterId))
	{
		PreviewCharacterId = FWrongBodyCastV3Catalog::GetDefaultId();
	}

	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		GI->SetSelectedCharacterId(PreviewCharacterId);
		GI->SavePlayerSettings();
	}

	if (APlayerController* PC = GetOwningPlayer())
	{
		if (AWrongBodyPlayerState* PS = PC->GetPlayerState<AWrongBodyPlayerState>())
		{
			PS->SetSelectedCharacterId(PreviewCharacterId);
			if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
			{
				PS->SetCustomizationData(GI->GetCustomizationForCharacter(PreviewCharacterId));
			}
		}
	}

	if (StatusNoteText)
	{
		if (const FWrongBodyCastV3Info* Info = FWrongBodyCastV3Catalog::FindById(PreviewCharacterId))
		{
			StatusNoteText->SetText(FText::FromString(FString::Printf(TEXT("CONFIRMED: %s READY!"), *Info->DisplayName.ToString())));
		}
	}

	CloseScreen();
	OnConfirmed.Broadcast();
}

void UWrongBodyCharSelectWidget::CancelAndBack()
{
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		PreviewCharacterId = FWrongBodyCastV3Catalog::IsValidId(GI->SelectedCharacterId)
			? GI->SelectedCharacterId
			: FWrongBodyCastV3Catalog::GetDefaultId();
	}
	CloseScreen();
	OnBack.Broadcast();
}

void UWrongBodyCharSelectWidget::HandleAction(int32 ActionType, int32 IntArg, FName CharId)
{
	switch (ActionType)
	{
	case 0:
		SelectCharacterById(CharId);
		break;
	case 1:
		SetGenderFilter(IntArg);
		break;
	case 2:
		RotatePreview(static_cast<float>(IntArg));
		break;
	case 3:
		ConfirmSelection();
		break;
	case 4:
		CancelAndBack();
		break;
	case 5:
		CloseScreen();
		OnCustomize.Broadcast();
		break;
	default:
		break;
	}
}

UButton* UWrongBodyCharSelectWidget::CreatePillButton(UPanelWidget* Parent, const FString& Label, const TCHAR* PillBase, int32 FontSize, float Width, float Height)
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
			Brush.ImageSize = FVector2D(Width > 0.0f ? Width : 180.0f, Height > 0.0f ? Height : 56.0f);
			Brush.TintColor = FSlateColor(FLinearColor::White);
		}
	};
	SetState(Style.Normal, TEXT("normal"));
	SetState(Style.Hovered, TEXT("hover"));
	SetState(Style.Pressed, TEXT("pressed"));
	Style.Disabled = Style.Normal;
	Style.NormalPadding = FMargin(14.0f, 8.0f);
	Style.PressedPadding = FMargin(14.0f, 10.0f, 14.0f, 6.0f);
	Btn->SetStyle(Style);
	Btn->SetBackgroundColor(FLinearColor::White);

	UTextBlock* Txt = MakeText(WidgetTree, Label, FontSize, FLinearColor::White, ETextJustify::Center, false);
	Btn->AddChild(Txt);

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
			S->SetPadding(FMargin(6.0f, 0.0f));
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

TSharedRef<SWidget> UWrongBodyCharSelectWidget::RebuildWidget()
{
	if (!WidgetTree) return Super::RebuildWidget();
	if (bLayoutBuilt && WidgetTree->RootWidget) return Super::RebuildWidget();
	bLayoutBuilt = true;
	Handlers.Empty();
	RosterCards.Empty();

	auto BindHandler = [this](UButton* Btn, int32 Type, int32 Arg, FName Id)
	{
		if (!Btn) return;
		UWrongBodyCharSelectActionHandler* H = NewObject<UWrongBodyCharSelectActionHandler>(this);
		H->Owner = this;
		H->ActionType = Type;
		H->IntArg = Arg;
		H->CharId = Id;
		Handlers.Add(H);
		Btn->OnClicked.AddDynamic(H, &UWrongBodyCharSelectActionHandler::HandleClick);
	};

	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass());
	WidgetTree->RootWidget = Root;

	// Colorful party backdrop
	UImage* Backdrop = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
	if (UTexture2D* BgTex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/WrongBody/UI/Backdrops/Bg_Elem_Customize.Bg_Elem_Customize")))
	{
		Backdrop->SetBrushFromTexture(BgTex);
	}
	Backdrop->SetColorAndOpacity(FLinearColor(0.88f, 0.94f, 1.0f, 1.0f));
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(Backdrop))
	{
		S->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		S->SetOffsets(FMargin(0.0f));
	}

	// Subtle gradient tint scrim for readability
	UBorder* Scrim = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	Scrim->SetBrushColor(FLinearColor(0.04f, 0.08f, 0.16f, 0.45f));
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(Scrim))
	{
		S->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		S->SetOffsets(FMargin(0.0f));
	}

	// Main vertical layout
	UVerticalBox* MainVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UCanvasPanelSlot* S = Root->AddChildToCanvas(MainVBox))
	{
		S->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		S->SetOffsets(FMargin(28.0f, 20.0f, 28.0f, 22.0f));
	}

	// === TOP HEADER BAR ===
	UHorizontalBox* HeaderBar = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = MainVBox->AddChildToVerticalBox(HeaderBar))
	{
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}

	UButton* TopBackBtn = CreatePillButton(HeaderBar, TEXT("BACK"), TEXT("Pill_Red"), 15, 130.0f, 48.0f);
	BindHandler(TopBackBtn, 4, 0, NAME_None);

	UBorder* TitleCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyCharSelect9Slice(TitleCard, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.10f, 0.14f, 0.28f, 0.94f), FMargin(22.0f, 8.0f));
	UVerticalBox* TitleVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	TitleVBox->AddChildToVerticalBox(MakeText(WidgetTree, TEXT("SELECT YOUR RUNNER"), 22, FLinearColor(1.0f, 0.88f, 0.25f), ETextJustify::Center));
	TitleVBox->AddChildToVerticalBox(MakeText(WidgetTree, TEXT("CAST_V3 MULTIPLAYER ROSTER  •  8 PLAYABLE CHARACTERS"), 11, FLinearColor(0.75f, 0.92f, 1.0f), ETextJustify::Center));
	TitleCard->SetContent(TitleVBox);
	if (UHorizontalBoxSlot* S = HeaderBar->AddChildToHorizontalBox(TitleCard))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetPadding(FMargin(14.0f, 0.0f));
		S->SetVerticalAlignment(VAlign_Center);
	}

	// Filter buttons: ALL / MALE / FEMALE
	UHorizontalBox* FilterBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UHorizontalBoxSlot* S = HeaderBar->AddChildToHorizontalBox(FilterBox))
	{
		S->SetVerticalAlignment(VAlign_Center);
	}
	FilterBtns[0] = CreatePillButton(FilterBox, TEXT("ALL (8)"), TEXT("Pill_Gold"), 13, 110.0f, 44.0f);
	FilterBtns[1] = CreatePillButton(FilterBox, TEXT("MALE (4)"), TEXT("Pill_Blue"), 13, 118.0f, 44.0f);
	FilterBtns[2] = CreatePillButton(FilterBox, TEXT("FEMALE (4)"), TEXT("Pill_Purple"), 13, 130.0f, 44.0f);
	BindHandler(FilterBtns[0], 1, 0, NAME_None);
	BindHandler(FilterBtns[1], 1, 1, NAME_None);
	BindHandler(FilterBtns[2], 1, 2, NAME_None);

	// === MAIN SPLIT CONTENT ===
	UHorizontalBox* BodyHBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = MainVBox->AddChildToVerticalBox(BodyHBox))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	// LEFT: Roster Panel (45%)
	UBorder* RosterPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyCharSelect9Slice(RosterPanel, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.07f, 0.10f, 0.22f, 0.90f), FMargin(16.0f, 14.0f));
	if (UHorizontalBoxSlot* S = BodyHBox->AddChildToHorizontalBox(RosterPanel))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetPadding(FMargin(0.0f, 0.0f, 14.0f, 0.0f));
	}

	UScrollBox* RosterScroll = WidgetTree->ConstructWidget<UScrollBox>(UScrollBox::StaticClass());
	RosterPanel->SetContent(RosterScroll);

	UVerticalBox* RosterVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	RosterScroll->AddChild(RosterVBox);

	// Male section
	MaleListBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UVerticalBoxSlot* S = RosterVBox->AddChildToVerticalBox(MaleListBox))
	{
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}
	UBorder* MaleHdr = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	MaleHdr->SetBrushColor(FLinearColor(0.12f, 0.45f, 0.92f, 0.85f));
	MaleHdr->SetPadding(FMargin(12.0f, 6.0f));
	MaleHdr->SetContent(MakeText(WidgetTree, TEXT("MALE RUNNERS"), 14, FLinearColor::White));
	if (UVerticalBoxSlot* S = MaleListBox->AddChildToVerticalBox(MaleHdr))
	{
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	}
	MaleGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
	MaleGrid->SetSlotPadding(FMargin(5.0f));
	MaleListBox->AddChildToVerticalBox(MaleGrid);

	// Female section
	FemaleListBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	RosterVBox->AddChildToVerticalBox(FemaleListBox);
	UBorder* FemaleHdr = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	FemaleHdr->SetBrushColor(FLinearColor(0.88f, 0.24f, 0.58f, 0.85f));
	FemaleHdr->SetPadding(FMargin(12.0f, 6.0f));
	FemaleHdr->SetContent(MakeText(WidgetTree, TEXT("FEMALE RUNNERS"), 14, FLinearColor::White));
	if (UVerticalBoxSlot* S = FemaleListBox->AddChildToVerticalBox(FemaleHdr))
	{
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	}
	FemaleGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass());
	FemaleGrid->SetSlotPadding(FMargin(5.0f));
	FemaleListBox->AddChildToVerticalBox(FemaleGrid);

	BuildRosterCards();

	// RIGHT: 3D Preview + Info + Actions (55%)
	UVerticalBox* RightVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	if (UHorizontalBoxSlot* S = BodyHBox->AddChildToHorizontalBox(RightVBox))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	// 3D Stage Card
	UBorder* StageCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyCharSelect9Slice(StageCard, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.07f, 0.12f, 0.25f, 0.86f), FMargin(12.0f));
	if (UVerticalBoxSlot* S = RightVBox->AddChildToVerticalBox(StageCard))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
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

	// Left / Right Rotate Controls overlaid on Stage
	UHorizontalBox* RotOverlayBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UOverlaySlot* S = StageOverlay->AddChildToOverlay(RotOverlayBox))
	{
		S->SetHorizontalAlignment(HAlign_Fill);
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(10.0f, 0.0f));
	}

	UButton* RotLeftBtn = CreatePillButton(RotOverlayBox, TEXT("<"), TEXT("Pill_Blue"), 22, 54.0f, 54.0f);
	BindHandler(RotLeftBtn, 2, -45, NAME_None);

	USizeBox* Spacer = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
	if (UHorizontalBoxSlot* S = RotOverlayBox->AddChildToHorizontalBox(Spacer))
	{
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	UButton* RotRightBtn = CreatePillButton(RotOverlayBox, TEXT(">"), TEXT("Pill_Blue"), 22, 54.0f, 54.0f);
	BindHandler(RotRightBtn, 2, 45, NAME_None);

	UTextBlock* DragHint = MakeText(WidgetTree, TEXT("DRAG OR USE ARROWS TO ROTATE 360°"), 11, FLinearColor(0.82f, 0.94f, 1.0f, 0.90f), ETextJustify::Center);
	if (UOverlaySlot* S = StageOverlay->AddChildToOverlay(DragHint))
	{
		S->SetHorizontalAlignment(HAlign_Center);
		S->SetVerticalAlignment(VAlign_Bottom);
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
	}

	// Character Info & Confirm Card
	UBorder* InfoCard = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	ApplyCharSelect9Slice(InfoCard, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.08f, 0.12f, 0.24f, 0.94f), FMargin(18.0f, 14.0f));
	RightVBox->AddChildToVerticalBox(InfoCard);

	UVerticalBox* InfoVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
	InfoCard->SetContent(InfoVBox);

	UHorizontalBox* InfoTopRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	if (UVerticalBoxSlot* S = InfoVBox->AddChildToVerticalBox(InfoTopRow))
	{
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
	}

	InfoNameText = MakeText(WidgetTree, TEXT("SPARK"), 24, FLinearColor(1.0f, 0.90f, 0.28f));
	if (UHorizontalBoxSlot* S = InfoTopRow->AddChildToHorizontalBox(InfoNameText))
	{
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(0.0f, 0.0f, 12.0f, 0.0f));
	}

	InfoGenderBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	InfoGenderBadge->SetBrushColor(FLinearColor(0.14f, 0.56f, 0.96f, 1.0f));
	InfoGenderBadge->SetPadding(FMargin(10.0f, 4.0f));
	InfoGenderText = MakeText(WidgetTree, TEXT("MALE"), 12, FLinearColor::White);
	InfoGenderBadge->SetContent(InfoGenderText);
	if (UHorizontalBoxSlot* S = InfoTopRow->AddChildToHorizontalBox(InfoGenderBadge))
	{
		S->SetVerticalAlignment(VAlign_Center);
		S->SetPadding(FMargin(0.0f, 0.0f, 10.0f, 0.0f));
	}

	InfoRoleText = MakeText(WidgetTree, TEXT("Energy Striker"), 14, FLinearColor(0.68f, 0.95f, 1.0f));
	if (UHorizontalBoxSlot* S = InfoTopRow->AddChildToHorizontalBox(InfoRoleText))
	{
		S->SetVerticalAlignment(VAlign_Center);
		S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	}

	InfoHeightText = MakeText(WidgetTree, TEXT("178 CM"), 13, FLinearColor(0.85f, 0.88f, 0.95f), ETextJustify::Right);
	if (UHorizontalBoxSlot* S = InfoTopRow->AddChildToHorizontalBox(InfoHeightText))
	{
		S->SetVerticalAlignment(VAlign_Center);
	}

	InfoDescText = MakeText(WidgetTree, TEXT("Description"), 13, FLinearColor(0.92f, 0.95f, 1.0f), ETextJustify::Left, true);
	if (UVerticalBoxSlot* S = InfoVBox->AddChildToVerticalBox(InfoDescText))
	{
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 10.0f));
	}

	StatusNoteText = MakeText(WidgetTree, TEXT(""), 12, FLinearColor(0.32f, 1.0f, 0.55f), ETextJustify::Left);
	if (UVerticalBoxSlot* S = InfoVBox->AddChildToVerticalBox(StatusNoteText))
	{
		S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
	}

	UHorizontalBox* ActionRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
	InfoVBox->AddChildToVerticalBox(ActionRow);

	UButton* ConfirmBtn = CreatePillButton(ActionRow, TEXT("CONFIRM RUNNER"), TEXT("Pill_Gold"), 16, 220.0f, 52.0f);
	BindHandler(ConfirmBtn, 3, 0, NAME_None);

	UButton* CustomBtn = CreatePillButton(ActionRow, TEXT("CUSTOMIZE"), TEXT("Pill_Purple"), 15, 160.0f, 52.0f);
	BindHandler(CustomBtn, 5, 0, NAME_None);

	UButton* BottomBackBtn = CreatePillButton(ActionRow, TEXT("BACK"), TEXT("Pill_Blue"), 15, 120.0f, 52.0f);
	BindHandler(BottomBackBtn, 4, 0, NAME_None);

	return Super::RebuildWidget();
}

void UWrongBodyCharSelectWidget::BuildRosterCards()
{
	if (!WidgetTree || !MaleGrid || !FemaleGrid) return;

	const TArray<FWrongBodyCastV3Info>& All = FWrongBodyCastV3Catalog::GetAll();
	int32 MaleIdx = 0;
	int32 FemaleIdx = 0;

	for (const FWrongBodyCastV3Info& Info : All)
	{
		UUniformGridPanel* TargetGrid = Info.bIsFemale ? FemaleGrid : MaleGrid;
		const int32 SlotIdx = Info.bIsFemale ? FemaleIdx++ : MaleIdx++;
		const int32 Row = SlotIdx / 2;
		const int32 Col = SlotIdx % 2;

		UButton* CardBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		FButtonStyle BtnStyle = CardBtn->GetStyle();
		BtnStyle.Normal.TintColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.0f));
		BtnStyle.Hovered.TintColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.16f));
		BtnStyle.Pressed.TintColor = FSlateColor(FLinearColor(1.0f, 1.0f, 1.0f, 0.25f));
		CardBtn->SetStyle(BtnStyle);
		CardBtn->SetBackgroundColor(FLinearColor::Transparent);

		UBorder* Outer = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		ApplyCharSelect9Slice(Outer, TEXT("/Game/WrongBody/UI/Panels/Panel_StagePill.Panel_StagePill"), FLinearColor(0.14f, 0.19f, 0.34f, 0.96f), FMargin(16.0f, 16.0f));
		CardBtn->AddChild(Outer);

		UVerticalBox* CardVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		Outer->SetContent(CardVBox);

		// Top row: accent color swatch + gender tag + SELECTED badge
		UHorizontalBox* TopRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (UVerticalBoxSlot* S = CardVBox->AddChildToVerticalBox(TopRow))
		{
			S->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
		}

		UBorder* Swatch = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Swatch->SetBrushColor(Info.AccentColor);
		USizeBox* SwatchBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		SwatchBox->SetWidthOverride(16.0f);
		SwatchBox->SetHeightOverride(16.0f);
		SwatchBox->AddChild(Swatch);
		if (UHorizontalBoxSlot* S = TopRow->AddChildToHorizontalBox(SwatchBox))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 0.0f));
		}

		UTextBlock* GenderChip = MakeText(WidgetTree, Info.bIsFemale ? TEXT("F") : TEXT("M"), 11, Info.bIsFemale ? FLinearColor(1.0f, 0.56f, 0.80f) : FLinearColor(0.45f, 0.82f, 1.0f));
		if (UHorizontalBoxSlot* S = TopRow->AddChildToHorizontalBox(GenderChip))
		{
			S->SetVerticalAlignment(VAlign_Center);
			S->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		UBorder* SelBadge = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		SelBadge->SetBrushColor(FLinearColor(1.0f, 0.78f, 0.16f, 1.0f));
		SelBadge->SetPadding(FMargin(7.0f, 2.0f));
		UTextBlock* SelBadgeTxt = MakeText(WidgetTree, TEXT("SELECTED"), 10, FLinearColor(0.12f, 0.08f, 0.02f));
		SelBadge->SetContent(SelBadgeTxt);
		SelBadge->SetVisibility(ESlateVisibility::Collapsed);
		if (UHorizontalBoxSlot* S = TopRow->AddChildToHorizontalBox(SelBadge))
		{
			S->SetVerticalAlignment(VAlign_Center);
		}

		CardVBox->AddChildToVerticalBox(MakeText(WidgetTree, Info.DisplayName.ToString(), 17, FLinearColor::White));
		CardVBox->AddChildToVerticalBox(MakeText(WidgetTree, Info.RoleTag.ToString(), 11, FLinearColor(0.74f, 0.88f, 1.0f)));

		UWrongBodyCharSelectActionHandler* H = NewObject<UWrongBodyCharSelectActionHandler>(this);
		H->Owner = this;
		H->ActionType = 0;
		H->CharId = Info.CharacterId;
		Handlers.Add(H);
		CardBtn->OnClicked.AddDynamic(H, &UWrongBodyCharSelectActionHandler::HandleClick);

		if (UUniformGridSlot* GSlot = TargetGrid->AddChildToUniformGrid(CardBtn, Row, Col))
		{
			GSlot->SetHorizontalAlignment(HAlign_Fill);
			GSlot->SetVerticalAlignment(VAlign_Fill);
		}

		FRosterCardRefs Refs;
		Refs.CharacterId = Info.CharacterId;
		Refs.bIsFemale = Info.bIsFemale;
		Refs.Button = CardBtn;
		Refs.OuterBorder = Outer;
		Refs.SelectedBadge = SelBadge;
		Refs.SelectedBadgeText = SelBadgeTxt;
		RosterCards.Add(Refs);
	}
}

void UWrongBodyCharSelectWidget::RefreshSelectionUI()
{
	const FWrongBodyCastV3Info* Info = FWrongBodyCastV3Catalog::FindById(PreviewCharacterId);
	if (!Info)
	{
		PreviewCharacterId = FWrongBodyCastV3Catalog::GetDefaultId();
		Info = FWrongBodyCastV3Catalog::FindById(PreviewCharacterId);
	}

	if (Info)
	{
		if (InfoNameText) InfoNameText->SetText(Info->DisplayName);
		if (InfoGenderText) InfoGenderText->SetText(FText::FromString(Info->bIsFemale ? TEXT("FEMALE") : TEXT("MALE")));
		if (InfoGenderBadge)
		{
			InfoGenderBadge->SetBrushColor(Info->bIsFemale
				? FLinearColor(0.88f, 0.24f, 0.58f, 1.0f)
				: FLinearColor(0.14f, 0.56f, 0.96f, 1.0f));
		}
		if (InfoRoleText) InfoRoleText->SetText(Info->RoleTag);
		if (InfoHeightText) InfoHeightText->SetText(FText::FromString(FString::Printf(TEXT("%.0f CM"), Info->PreviewHeightCm)));
		if (InfoDescText) InfoDescText->SetText(Info->Description);
	}

	for (const FRosterCardRefs& Card : RosterCards)
	{
		const bool bSelected = (Card.CharacterId == PreviewCharacterId);
		const FWrongBodyCastV3Info* CardInfo = FWrongBodyCastV3Catalog::FindById(Card.CharacterId);
		const FLinearColor BaseCol = CardInfo ? FLinearColor(CardInfo->AccentColor.R * 0.22f + 0.08f, CardInfo->AccentColor.G * 0.22f + 0.10f, CardInfo->AccentColor.B * 0.22f + 0.18f, 0.95f) : FLinearColor(0.14f, 0.19f, 0.34f, 0.95f);
		const FLinearColor SelCol = CardInfo ? FLinearColor(CardInfo->AccentColor.R * 0.55f + 0.25f, CardInfo->AccentColor.G * 0.55f + 0.25f, CardInfo->AccentColor.B * 0.55f + 0.25f, 1.0f) : FLinearColor(0.28f, 0.65f, 1.0f, 1.0f);

		if (Card.OuterBorder)
		{
			Card.OuterBorder->SetBrushColor(bSelected ? SelCol : BaseCol);
		}
		if (Card.SelectedBadge)
		{
			Card.SelectedBadge->SetVisibility(bSelected ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}
	}

	for (int32 i = 0; i < 3; ++i)
	{
		if (FilterBtns[i])
		{
			FilterBtns[i]->SetRenderOpacity((GenderFilter == i) ? 1.0f : 0.68f);
		}
	}
}

void UWrongBodyCharSelectWidget::NativeConstruct()
{
	Super::NativeConstruct();
	RefreshSelectionUI();
}

FReply UWrongBodyCharSelectWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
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

FReply UWrongBodyCharSelectWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDraggingPreview && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDraggingPreview = false;
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UWrongBodyCharSelectWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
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
