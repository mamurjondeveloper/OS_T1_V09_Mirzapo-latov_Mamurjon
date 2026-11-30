#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyCharCustomWidget.generated.h"

class AWrongBodyShowcaseActor;
class UBorder;
class UButton;
class UImage;
class UPanelWidget;
class UTextBlock;
class UUniformGridPanel;
class UWidgetSwitcher;

UCLASS()
class WRONGBODY_API UWrongBodyCharCustomActionHandler : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY()
	class UWrongBodyCharCustomWidget* Owner = nullptr;

	// 0=CategoryTab, 1=Hairstyle, 2=HairColor, 3=OutfitTheme, 4=SigAcc, 5=HeadAcc, 6=FaceAcc, 7=BackAcc, 8=ColorChannel, 9=ColorSwatch, 10=Rotate, 11=Reset, 12=Save, 13=Back
	int32 ActionType = 0;
	int32 IntArg = 0;

	UFUNCTION()
	void HandleClick();
};

/**
 * Fullscreen Cast_V3 Character Customization Studio with Hairstyle, Outfit,
 * Accessories, and Color Palette tabs, live 3D turntable preview, and Save/Reset/Back flow.
 */
UCLASS()
class WRONGBODY_API UWrongBodyCharCustomWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	DECLARE_MULTICAST_DELEGATE(FOnCharCustomNav);
	FOnCharCustomNav OnSaved;
	FOnCharCustomNav OnBack;

	void BindShowcaseActor(AWrongBodyShowcaseActor* InShowcase);
	void OpenForCharacter(FName CharacterId);
	void CloseScreen();

	void SetActiveCategory(int32 TabIdx);
	void SetHairstyle(int32 HairstyleId);
	void SetHairColor(int32 ColorIdx);
	void ApplyOutfitTheme(int32 ThemeIdx);
	void SetSignatureAcc(bool bShow);
	void SetHeadAcc(int32 HeadId);
	void SetFaceAcc(int32 FaceId);
	void SetBackAcc(int32 BackId);
	void SetActiveColorChannel(int32 ChannelIdx); // 0=Primary, 1=Secondary, 2=Accent
	void SetChannelColor(int32 ColorIdx);
	void RotatePreview(float DeltaYawDeg);
	void ResetToDefault();
	void SaveAndConfirm();
	void CancelAndBack();

	const FWrongBodyCustomizationData& GetWorkingData() const { return WorkingData; }
	int32 GetActiveCategory() const { return ActiveCategory; }
	AWrongBodyShowcaseActor* GetShowcaseActor() const { return ShowcaseActor; }

	void HandleAction(int32 ActionType, int32 IntArg);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	struct FOptionBtnRef
	{
		int32 ActionType = 0;
		int32 Value = 0;
		UButton* Button = nullptr;
		UBorder* HighlightBorder = nullptr;
	};

	UButton* CreatePillButton(UPanelWidget* Parent, const FString& Label, const TCHAR* PillBase, int32 FontSize, float Width = 0.0f, float Height = 0.0f);
	UButton* CreateOptionCard(UPanelWidget* Parent, const FString& Label, int32 ActionType, int32 Value, const FLinearColor& SwatchColor = FLinearColor::Transparent, bool bShowSwatch = false);
	void BindClick(UButton* Btn, int32 ActionType, int32 IntArg);
	void ApplyLivePreview();
	void RefreshUI();

	UPROPERTY() AWrongBodyShowcaseActor* ShowcaseActor = nullptr;
	UPROPERTY() UImage* PreviewRTImg = nullptr;
	UPROPERTY() UBorder* PreviewHitTarget = nullptr;

	UPROPERTY() UTextBlock* HeaderSubText = nullptr;
	UPROPERTY() UTextBlock* StatusText = nullptr;
	UPROPERTY() UWidgetSwitcher* CategorySwitcher = nullptr;
	UPROPERTY() UButton* CategoryTabBtns[4] = { nullptr, nullptr, nullptr, nullptr };
	UPROPERTY() UButton* ColorChannelBtns[3] = { nullptr, nullptr, nullptr };

	UPROPERTY() TArray<UObject*> Handlers;
	TArray<FOptionBtnRef> OptionRefs;

	FWrongBodyCustomizationData WorkingData;
	int32 ActiveCategory = 0;
	int32 ActiveColorChannel = 0; // 0=Primary, 1=Secondary, 2=Accent
	float OrbitYawDeg = 0.0f;
	float OrbitPitchDeg = 0.0f;
	bool bDraggingPreview = false;
	double LastDragX = 0.0;
	double LastDragY = 0.0;
	bool bLayoutBuilt = false;
};
