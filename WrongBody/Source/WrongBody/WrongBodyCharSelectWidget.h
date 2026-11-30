#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyCharSelectWidget.generated.h"

class AWrongBodyShowcaseActor;
class UBorder;
class UButton;
class UImage;
class UPanelWidget;
class UTextBlock;
class UUniformGridPanel;
class UVerticalBox;

UCLASS()
class WRONGBODY_API UWrongBodyCharSelectActionHandler : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY()
	class UWrongBodyCharSelectWidget* Owner = nullptr;

	int32 ActionType = 0; // 0 = SelectChar, 1 = Filter, 2 = Rotate, 3 = Confirm, 4 = Back
	int32 IntArg = 0;
	FName CharId = NAME_None;

	UFUNCTION()
	void HandleClick();
};

/**
 * Fullscreen Cast_V3 Character Selection screen with 8-character roster,
 * live 3D turntable preview, male/female distinction, info panel, and Confirm/Back flow.
 */
UCLASS()
class WRONGBODY_API UWrongBodyCharSelectWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	DECLARE_MULTICAST_DELEGATE(FOnCharSelectNav);
	FOnCharSelectNav OnConfirmed;
	FOnCharSelectNav OnBack;
	FOnCharSelectNav OnCustomize;

	void BindShowcaseActor(AWrongBodyShowcaseActor* InShowcase);
	void OpenScreen();
	void CloseScreen();

	bool SelectCharacterById(FName CharacterId);
	void SetGenderFilter(int32 InFilter); // 0=All, 1=Male, 2=Female
	void RotatePreview(float DeltaYawDeg);
	void ConfirmSelection();
	void CancelAndBack();

	FName GetPreviewCharacterId() const { return PreviewCharacterId; }
	float GetOrbitYawDeg() const { return OrbitYawDeg; }
	AWrongBodyShowcaseActor* GetShowcaseActor() const { return ShowcaseActor; }

	void HandleAction(int32 ActionType, int32 IntArg, FName CharId);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	struct FRosterCardRefs
	{
		FName CharacterId;
		bool bIsFemale = false;
		UButton* Button = nullptr;
		UBorder* OuterBorder = nullptr;
		UBorder* SelectedBadge = nullptr;
		UTextBlock* SelectedBadgeText = nullptr;
	};

	void BuildRosterCards();
	void RefreshSelectionUI();
	UButton* CreatePillButton(UPanelWidget* Parent, const FString& Label, const TCHAR* PillBase, int32 FontSize, float Width = 0.0f, float Height = 0.0f);

	UPROPERTY()
	AWrongBodyShowcaseActor* ShowcaseActor = nullptr;

	UPROPERTY()
	UImage* PreviewRTImg = nullptr;

	UPROPERTY()
	UBorder* PreviewHitTarget = nullptr;

	UPROPERTY()
	UVerticalBox* MaleListBox = nullptr;

	UPROPERTY()
	UVerticalBox* FemaleListBox = nullptr;

	UPROPERTY()
	UUniformGridPanel* MaleGrid = nullptr;

	UPROPERTY()
	UUniformGridPanel* FemaleGrid = nullptr;

	UPROPERTY()
	UButton* FilterBtns[3] = { nullptr, nullptr, nullptr };

	UPROPERTY()
	UTextBlock* InfoNameText = nullptr;

	UPROPERTY()
	UBorder* InfoGenderBadge = nullptr;

	UPROPERTY()
	UTextBlock* InfoGenderText = nullptr;

	UPROPERTY()
	UTextBlock* InfoRoleText = nullptr;

	UPROPERTY()
	UTextBlock* InfoHeightText = nullptr;

	UPROPERTY()
	UTextBlock* InfoDescText = nullptr;

	UPROPERTY()
	UTextBlock* StatusNoteText = nullptr;

	UPROPERTY()
	TArray<UObject*> Handlers;

	TArray<FRosterCardRefs> RosterCards;

	FName PreviewCharacterId = TEXT("M1_Spark");
	int32 GenderFilter = 0; // 0=All, 1=Male, 2=Female
	float OrbitYawDeg = 0.0f;
	float OrbitPitchDeg = 0.0f;
	bool bDraggingPreview = false;
	double LastDragX = 0.0;
	double LastDragY = 0.0;
	bool bLayoutBuilt = false;
};
