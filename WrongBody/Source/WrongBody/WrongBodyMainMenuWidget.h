#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WrongBodyGameInstance.h"
#include "WrongBodyMainMenuWidget.generated.h"

class UButton;
class UCanvasPanel;
class UTextBlock;
class UImage;
class UBorder;
class UVerticalBox;
class UHorizontalBox;
class UScrollBox;
class UWidgetSwitcher;
class UPanelWidget;
class UOverlay;
class UEditableTextBox;
class UTexture2D;
class UUniformGridPanel;

UCLASS()
class WRONGBODY_API UWrongBodySessionRowButton : public UObject
{
	GENERATED_BODY()

public:
	int32 SessionIndex = -1;

	UPROPERTY()
	UWrongBodyGameInstance* GameInstance = nullptr;

	UFUNCTION()
	void OnJoinClicked();
};

UCLASS()
class WRONGBODY_API UWrongBodyShopSkinButton : public UObject
{
	GENERATED_BODY()

public:
	int32 SkinIndex = 0;
	int32 Cost = 0;
	bool bIsHat = false;

	UPROPERTY()
	UWrongBodyGameInstance* GameInstance = nullptr;

	UPROPERTY()
	class UWrongBodyMainMenuWidget* OwnerMenu = nullptr;

	UFUNCTION()
	void OnSkinClicked();
};

UCLASS()
class WRONGBODY_API UWrongBodyElemActionButton : public UObject
{
	GENERATED_BODY()

public:
	// 0=OpenElemTab, 1=TopTab, 2=Category, 3=RarityFilter, 4=SelectItem, 5=Gender, 6=StageVariant
	int32 ActionType = 0;
	int32 ActionArg = 0;

	UPROPERTY()
	class UWrongBodyMainMenuWidget* OwnerMenu = nullptr;

	UFUNCTION()
	void OnActionClicked();
};

UCLASS()
class WRONGBODY_API UWrongBodyMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void RefreshAfterShop();
	void HandleElemAction(int32 ActionType, int32 ActionArg);
	void OpenCharacterSelect();
	void CloseCharacterSelect();
	void OpenCharacterCustomize(FName CharacterId);
	void CloseCharacterCustomize();
	class UWrongBodyCharSelectWidget* GetCharSelectWidget() const { return CharSelectWidget; }
	class UWrongBodyCharCustomWidget* GetCharCustomWidget() const { return CharCustomWidget; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	UFUNCTION() void OnPrevStageClicked();
	UFUNCTION() void OnNextStageClicked();

	UFUNCTION() void OnPlayMenuClicked();
	UFUNCTION() void OnSettingsMenuClicked();
	UFUNCTION() void OnShopMenuClicked();
	UFUNCTION() void OnProfileMenuClicked();
	UFUNCTION() void OnCharactersMenuClicked();
	UFUNCTION() void OnInviteFriendsClicked();
	UFUNCTION() void OnCloseModalClicked();

	UFUNCTION() void OnHostSteamClicked();
	UFUNCTION() void OnHostLANClicked();
	UFUNCTION() void OnFindSteamClicked();
	UFUNCTION() void OnFindLANClicked();
	UFUNCTION() void OnPlaySoloClicked();
	UFUNCTION() void OnQuitClicked();

	UFUNCTION() void OnSensitivityClicked();
	UFUNCTION() void OnInvertYClicked();
	UFUNCTION() void OnFOVClicked();
	UFUNCTION() void OnVolumeClicked();
	UFUNCTION() void OnGraphicsClicked();
	UFUNCTION() void OnDisplayModeClicked();

	UFUNCTION() void OnRebindInteractClicked();
	UFUNCTION() void OnRebindThrowClicked();
	UFUNCTION() void OnRebindJumpClicked();
	UFUNCTION() void OnRebindScoreboardClicked();
	UFUNCTION() void OnRebindPauseClicked();
	UFUNCTION() void OnResetKeysClicked();

	// Elementary controls
	UFUNCTION() void OnElemBackClicked();
	UFUNCTION() void OnElemPrimaryActionClicked();
	UFUNCTION() void OnElemBookmarkClicked();
	UFUNCTION() void OnElemRandomizeClicked();
	UFUNCTION() void OnElemSaveProfileClicked();

	UFUNCTION() void HandleSessionsFound(const TArray<FWrongBodySessionInfo>& Sessions);
	UFUNCTION() void HandleHostComplete(bool bSuccess);
	UFUNCTION() void HandleJoinComplete(bool bSuccess);

	void BuildDefaultLayout();
	void BuildElementaryScreen(UCanvasPanel* ElemRootCanvas);
	void OpenModal(int32 ModalIndex);
	void OpenElementaryScreen(int32 TopTabIndex);
	void BeginKeyRebind(FName ActionName, UTextBlock* TargetLabel);
	void SyncAllLabels();
	void SyncElementaryUI();
	void RebuildElemGrid();

	UButton* CreateStyledButton(UPanelWidget* Parent, const FString& Label, const FLinearColor& BgColor, int32 FontSize = 15, UTextBlock** OutText = nullptr, float PadV = 5.0f, const TCHAR* PillOverride = nullptr);
	void ApplyPanel9Slice(UBorder* Border, const TCHAR* AssetPath, const FMargin& Padding = FMargin(16.0f), float BoxMargin = 0.22f);
	UButton* CreateMockupHomeButton(UPanelWidget* Parent, const FString& Label, const FString& StylePrefix, const FString& IconName, int32 FontSize, float Width, float Height);
	UTextBlock* CreateLabel(UPanelWidget* Parent, const FString& Text, int32 FontSize, const FLinearColor& Color, ETextJustify::Type Justify = ETextJustify::Left, float PadV = 4.0f);

	// Root switcher: 0=Home Page, 1=WRONGBODY ELEMENTARY Studio
	UPROPERTY() UWidgetSwitcher* MainViewSwitcher = nullptr;

	// Home widgets
	UPROPERTY() UImage* HomeBackdrop = nullptr;
	UPROPERTY() UImage* LogoImage = nullptr;
	UPROPERTY() UImage* ModalStageThumb = nullptr;
	UPROPERTY() UTexture2D* StageTextures[4] = { nullptr, nullptr, nullptr, nullptr };
	UPROPERTY() UTexture2D* LogoTextures[4] = { nullptr, nullptr, nullptr, nullptr };

	UPROPERTY() UTextBlock* StageBadgeText = nullptr;
	UPROPERTY() UTextBlock* TopCoinsText = nullptr;
	UPROPERTY() UTextBlock* TopPlayerText = nullptr;
	UPROPERTY() UTextBlock* TopSelectedCharText = nullptr;
	UPROPERTY() class UWrongBodyCharSelectWidget* CharSelectWidget = nullptr;
	UPROPERTY() class UWrongBodyCharCustomWidget* CharCustomWidget = nullptr;

	UPROPERTY() UBorder* ModalOverlay = nullptr;
	UPROPERTY() UWidgetSwitcher* ModalSwitcher = nullptr;
	UPROPERTY() UTextBlock* ModalTitleText = nullptr;

	UPROPERTY() UTextBlock* PlayStageSummaryText = nullptr;
	UPROPERTY() UTextBlock* StatusText = nullptr;
	UPROPERTY() UScrollBox* ServerListBox = nullptr;

	// Settings Labels
	UPROPERTY() UTextBlock* SensText = nullptr;
	UPROPERTY() UTextBlock* InvertYText = nullptr;
	UPROPERTY() UTextBlock* FOVText = nullptr;
	UPROPERTY() UTextBlock* VolumeText = nullptr;
	UPROPERTY() UTextBlock* GraphicsText = nullptr;
	UPROPERTY() UTextBlock* DisplayText = nullptr;
	UPROPERTY() UTextBlock* KeyInteractText = nullptr;
	UPROPERTY() UTextBlock* KeyThrowText = nullptr;
	UPROPERTY() UTextBlock* KeyJumpText = nullptr;
	UPROPERTY() UTextBlock* KeyScoreText = nullptr;
	UPROPERTY() UTextBlock* KeyPauseText = nullptr;

	// ELEMENTARY Studio Widgets
	UPROPERTY() UImage* ElemBackdropImg = nullptr;
	UPROPERTY() UTextBlock* ElemCoinsText = nullptr;
	UPROPERTY() UTextBlock* ElemGemsText = nullptr;

	UPROPERTY() UButton* ElemTopTabBtns[4] = { nullptr, nullptr, nullptr, nullptr };
	UPROPERTY() UBorder* ElemLeftSidebarCard = nullptr;
	UPROPERTY() UVerticalBox* ElemLeftCategoryBox = nullptr;
	UPROPERTY() UButton* ElemCategoryBtns[9] = {};
	UPROPERTY() UTextBlock* ElemSidebarInfoText = nullptr;

	// Center True-3D Interactive Character Showcase (RenderTarget from AWrongBodyShowcaseActor)
	UPROPERTY() UBorder* HeroHitTarget = nullptr;
	UPROPERTY() UImage* HeroShowcaseRTImg = nullptr;
	UPROPERTY() class AWrongBodyShowcaseActor* ShowcaseActor = nullptr;

	UPROPERTY() UButton* ElemBoyBtn = nullptr;
	UPROPERTY() UButton* ElemGirlBtn = nullptr;
	UPROPERTY() UButton* ElemStageVarBtns[4] = { nullptr, nullptr, nullptr, nullptr };
	UPROPERTY() UTextBlock* ElemVariantNoteText = nullptr;

	// Right Catalog / Profile Switcher
	UPROPERTY() UWidgetSwitcher* ElemRightSwitcher = nullptr;
	UPROPERTY() UButton* ElemRarityBtns[5] = {};
	UPROPERTY() UUniformGridPanel* ElemItemGrid = nullptr;

	UPROPERTY() UTextBlock* ElemSelectedNameText = nullptr;
	UPROPERTY() UBorder* ElemSelectedRarityBadge = nullptr;
	UPROPERTY() UTextBlock* ElemSelectedRarityText = nullptr;
	UPROPERTY() UTextBlock* ElemSelectedSubText = nullptr;
	UPROPERTY() UButton* ElemPrimaryActionBtn = nullptr;
	UPROPERTY() UTextBlock* ElemPrimaryActionText = nullptr;
	UPROPERTY() UButton* ElemBookmarkBtn = nullptr;

	// Elementary Profile Tab
	UPROPERTY() UEditableTextBox* ElemProfileNameBox = nullptr;
	UPROPERTY() UTextBlock* ElemProfileStatsText = nullptr;
	UPROPERTY() UImage* ProfHeroRTImg = nullptr;        // Live RT portrait shown on Profile tab
	UPROPERTY() UTextBlock* ProfGenderBadgeText = nullptr; // "BOY" / "GIRL" chip under portrait

	// GC-safe handler pools
	UPROPERTY() TArray<UObject*> PersistentHandlers;
	UPROPERTY() TArray<UObject*> DynamicGridHandlers;
	UPROPERTY() TArray<UObject*> SessionHandlers;

	// Current Elementary studio UI state
	int32 ElemTopTab = 0;         // 0=Customize, 1=Emotes, 2=Effects, 3=Profile
	int32 ElemCategory = 0;       // 0..8 in Customize; mapped to 9 for Emotes, 10 for Effects
	int32 ElemRarityFilter = -1;  // -1=All, 0=Common, 1=Rare, 2=Epic, 3=Legendary
	int32 ElemPreviewItemIdx = 0; // Currently previewed item index in active category
	float HeroOrbitYawDeg = 0.0f;   // 0=Front, 90=Right Side, 180=Back, 270=Left Side
	float HeroOrbitPitchDeg = 0.0f; // -14..+14 tilt pitch
	bool bDraggingHero = false;
	double LastDragScreenX = 0.0;
	double LastDragScreenY = 0.0;

	FName PendingRebindAction = NAME_None;
	bool bLayoutBuilt = false;
};
