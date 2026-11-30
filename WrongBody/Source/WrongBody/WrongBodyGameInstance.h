#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "InputCoreTypes.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyGameInstance.generated.h"

class UWrongBodyStageData;

USTRUCT(BlueprintType)
struct FWrongBodySessionInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|Online")
	int32 SessionIndex = -1;

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|Online")
	FString HostName;

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|Online")
	int32 CurrentPlayers = 0;

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|Online")
	int32 MaxPlayers = 8;

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|Online")
	int32 PingMs = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSessionsFoundDelegate, const TArray<FWrongBodySessionInfo>&, Sessions);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnOnlineOperationResultDelegate, bool, bSuccess);

UCLASS()
class WRONGBODY_API UWrongBodyGameInstance : public UGameInstance
{
	GENERATED_BODY()

public:
	virtual void Init() override;

	/** Ordered list of playable stages (Stage 1, Stage 2, ...) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Stages")
	TArray<UWrongBodyStageData*> StageList;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Stages")
	int32 CurrentStageIndex = 0;

	UFUNCTION(BlueprintPure, Category = "WrongBody|Stages")
	UWrongBodyStageData* GetCurrentStageData() const;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Stages")
	bool TravelToStage(int32 StageIndex);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Stages")
	bool AdvanceToNextStage();

	/** Host a Steam (or LAN) multiplayer session */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Online")
	void HostGame(int32 MaxPlayers = 8, bool bIsLAN = false, const FString& MapPathOverride = TEXT(""));

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Online")
	void HostLobby(int32 MaxPlayers = 8, bool bIsLAN = true);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Online")
	void LeaveLobby();

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|Online")
	FString LastNetworkError;

	bool bPendingIsLAN = false;

	/** Search for active WrongBody lobbies */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Online")
	void FindGames(bool bIsLAN = false);

	/** Join a session from the last FindGames result */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Online")
	void JoinGameByIndex(int32 SessionIndex);

	UPROPERTY(BlueprintAssignable, Category = "WrongBody|Online")
	FOnSessionsFoundDelegate OnSessionsFound;

	const TArray<FWrongBodySessionInfo>& GetLastFoundSessions() const { return LastFoundSessions; }
	bool IsFindSessionsInFlight() const { return bFindSessionsInFlight; }

	UPROPERTY(BlueprintAssignable, Category = "WrongBody|Online")
	FOnOnlineOperationResultDelegate OnHostComplete;

	UPROPERTY(BlueprintAssignable, Category = "WrongBody|Online")
	FOnOnlineOperationResultDelegate OnJoinComplete;

	/** Player Settings (persisted to config) */
	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Settings")
	float MouseSensitivity = 1.0f;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Settings")
	bool bInvertY = false;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Settings")
	float CameraFOV = 90.0f;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Settings")
	float MasterVolume = 1.0f;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Settings")
	int32 GraphicsQualityLevel = 1; // 0=Low, 1=Medium, 2=High, 3=Ultra

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Settings")
	bool bFullscreen = false;

	/** Player Profile & Shop Progression */
	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Profile")
	FString PlayerDisplayName = TEXT("Chef");

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Profile")
	int32 Coins = 600;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 Gems = 320;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	bool bIsFemale = false;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 PreviewStageVariant = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Profile")
	int32 SelectedSkinIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Profile")
	int32 UnlockedSkinsMask = 1;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Profile")
	int32 SelectedHatIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Profile")
	int32 UnlockedHatsMask = 1;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 SelectedOutfitIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 UnlockedOutfitsMask = 1;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 FavoriteOutfitsMask = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 SelectedHairIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 UnlockedHairMask = 3;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 SelectedEyeIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 UnlockedEyesMask = 3;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 SelectedFaceIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 UnlockedFaceMask = 1;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 SelectedBackIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 UnlockedBackMask = 1;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 SelectedHandsIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 UnlockedHandsMask = 1;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 SelectedFeetIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 UnlockedFeetMask = 1;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 SelectedEmoteIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 UnlockedEmotesMask = 1;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 SelectedEffectIndex = 0;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Elementary")
	int32 UnlockedEffectsMask = 1;

	// Elementary Category IDs: 0=Outfits, 1=Head, 2=Hair, 3=Eyes, 4=Face, 5=Back, 6=Hands, 7=Feet, 8=Colors, 9=Emotes, 10=Effects
	UFUNCTION(BlueprintPure, Category = "WrongBody|Elementary")
	bool IsElementaryItemUnlocked(int32 Category, int32 ItemIndex) const;

	UFUNCTION(BlueprintPure, Category = "WrongBody|Elementary")
	int32 GetElementarySelectedItem(int32 Category) const;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Elementary")
	bool BuyOrEquipElementaryItem(int32 Category, int32 ItemIndex, int32 CostCoins);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Elementary")
	void SetCharacterGender(bool bInFemale);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Elementary")
	void SetPreviewStageVariant(int32 VariantIndex);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Elementary")
	void ToggleFavoriteOutfit(int32 OutfitIndex);

	UFUNCTION(BlueprintPure, Category = "WrongBody|Elementary")
	bool IsOutfitFavorited(int32 OutfitIndex) const;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Elementary")
	void RandomizeElementaryLoadout();

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Shop")
	bool BuyOrEquipSkin(int32 SkinIndex, int32 Cost);

	UFUNCTION(BlueprintPure, Category = "WrongBody|Shop")
	bool IsSkinUnlocked(int32 SkinIndex) const;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Shop")
	bool BuyOrEquipHat(int32 HatIndex, int32 Cost);

	UFUNCTION(BlueprintPure, Category = "WrongBody|Shop")
	bool IsHatUnlocked(int32 HatIndex) const;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Profile")
	void AddCoins(int32 Amount);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Online")
	bool InviteFriendsToLobby();

	/** Customizable Keybindings */
	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Controls")
	FKey InteractKey = EKeys::E;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Controls")
	FKey ThrowKey = EKeys::F;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Controls")
	FKey JumpKey = EKeys::SpaceBar;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Controls")
	FKey ScoreboardKey = EKeys::Tab;

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|Controls")
	FKey PauseKey = EKeys::Escape;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Settings")
	void ApplyGraphicsQuality(int32 Level);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Settings")
	void ApplyDisplayMode(bool bInFullscreen);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Settings")
	void SavePlayerSettings() const;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Settings")
	void LoadPlayerSettings();

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Controls")
	void ResetDefaultKeybinds();

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Controls")
	void RebindActionKey(FName ActionName, FKey NewKey);

	/** Selected Cast_V3 playable character ID (M1_Spark..F4_Blaze) */
	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|CastV3")
	FName SelectedCharacterId = TEXT("M1_Spark");

	UFUNCTION(BlueprintCallable, Category = "WrongBody|CastV3")
	void SetSelectedCharacterId(FName NewCharacterId);

	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|CastV3")
	TMap<FName, FWrongBodyCustomizationData> CharacterCustomizations;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|CastV3")
	FWrongBodyCustomizationData GetCustomizationForCharacter(FName CharacterId) const;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|CastV3")
	void SetCustomizationForCharacter(FName CharacterId, const FWrongBodyCustomizationData& InData);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|CastV3")
	void ResetCustomizationForCharacter(FName CharacterId);

	/** Opt-in toggle to preview Hero_V2 stylized character assets (false keeps production SK_WB_* untouched) */
	UPROPERTY(BlueprintReadWrite, Category = "WrongBody|HeroV2")
	bool bUseHeroV2Preview = false;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|HeroV2")
	void SetUseHeroV2Preview(bool bEnabled) { bUseHeroV2Preview = bEnabled; }

	FSimpleMulticastDelegate OnKeybindsChanged;

protected:
	void OnCreateSessionComplete(FName SessionName, bool bWasSuccessful);
	void OnDestroySessionComplete(FName SessionName, bool bWasSuccessful);
	void OnFindSessionsComplete(bool bWasSuccessful);
	void OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result);

	IOnlineSessionPtr SessionInterface;
	TSharedPtr<FOnlineSessionSearch> SessionSearch;
	TArray<FWrongBodySessionInfo> LastFoundSessions;
	bool bFindSessionsInFlight = false;

	FString PendingTravelMap;
	int32 PendingMaxPlayers = 8;
	bool bCreateAfterDestroy = false;

	void BindSessionSubsystem(bool bPreferLAN);
	void HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);
};
