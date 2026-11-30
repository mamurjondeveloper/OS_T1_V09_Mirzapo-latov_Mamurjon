#include "WrongBodyGameInstance.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyStageData.h"
#include "TropicalWindController.h"
#include "TropicalEnvironmentManager.h"
#include "OnlineSubsystem.h"
#include "Interfaces/OnlineExternalUIInterface.h"
#include "Online/OnlineSessionNames.h"
#include "GameFramework/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"

void UWrongBodyGameInstance::Init()
{
	Super::Init();
	LoadPlayerSettings();
	FApp::SetVolumeMultiplier(MasterVolume);

	if (StageList.IsEmpty())
	{
		if (UWrongBodyStageData* S1 = LoadObject<UWrongBodyStageData>(nullptr, TEXT("/Game/WrongBody/Data/DA_Stage1_Kitchen.DA_Stage1_Kitchen")))
		{
			StageList.Add(S1);
		}
		if (UWrongBodyStageData* S2 = LoadObject<UWrongBodyStageData>(nullptr, TEXT("/Game/WrongBody/Data/DA_Stage2_SkyFactory.DA_Stage2_SkyFactory")))
		{
			StageList.Add(S2);
		}
		if (UWrongBodyStageData* S3 = LoadObject<UWrongBodyStageData>(nullptr, TEXT("/Game/WrongBody/Data/DA_Stage3_RooftopHeist.DA_Stage3_RooftopHeist")))
		{
			StageList.Add(S3);
		}
		if (UWrongBodyStageData* S4 = LoadObject<UWrongBodyStageData>(nullptr, TEXT("/Game/WrongBody/Data/DA_Stage4_NeonArena.DA_Stage4_NeonArena")))
		{
			StageList.Add(S4);
		}
	}

	BindSessionSubsystem(false);
	if (GEngine)
	{
		GEngine->OnNetworkFailure().AddUObject(this, &UWrongBodyGameInstance::HandleNetworkFailure);
	}
}

void UWrongBodyGameInstance::BindSessionSubsystem(bool bPreferLAN)
{
	IOnlineSubsystem* Subsystem = bPreferLAN ? IOnlineSubsystem::Get(TEXT("NULL")) : IOnlineSubsystem::Get();
	if (!Subsystem)
	{
		Subsystem = IOnlineSubsystem::Get(TEXT("NULL"));
	}
	if (Subsystem)
	{
		IOnlineSessionPtr NewSession = Subsystem->GetSessionInterface();
		if (NewSession.IsValid() && NewSession != SessionInterface)
		{
			SessionInterface = NewSession;
			SessionInterface->OnCreateSessionCompleteDelegates.AddUObject(this, &UWrongBodyGameInstance::OnCreateSessionComplete);
			SessionInterface->OnDestroySessionCompleteDelegates.AddUObject(this, &UWrongBodyGameInstance::OnDestroySessionComplete);
			SessionInterface->OnFindSessionsCompleteDelegates.AddUObject(this, &UWrongBodyGameInstance::OnFindSessionsComplete);
			SessionInterface->OnJoinSessionCompleteDelegates.AddUObject(this, &UWrongBodyGameInstance::OnJoinSessionComplete);
		}
	}
}

void UWrongBodyGameInstance::HandleNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString)
{
	LastNetworkError = ErrorString.IsEmpty() ? TEXT("Host disconnected from lobby.") : ErrorString;
	if (SessionInterface.IsValid() && SessionInterface->GetNamedSession(NAME_GameSession) != nullptr)
	{
		SessionInterface->DestroySession(NAME_GameSession);
	}
	UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/WrongBody/Maps/Map_MainMenu")), true);
}

UWrongBodyStageData* UWrongBodyGameInstance::GetCurrentStageData() const
{
	if (StageList.IsValidIndex(CurrentStageIndex))
	{
		return StageList[CurrentStageIndex];
	}
	return nullptr;
}

bool UWrongBodyGameInstance::TravelToStage(int32 StageIndex)
{
	if (!StageList.IsValidIndex(StageIndex) || !GetWorld())
	{
		return false;
	}

	CurrentStageIndex = StageIndex;
	const UWrongBodyStageData* Stage = StageList[StageIndex];
	if (!Stage || Stage->StageMap.IsNull())
	{
		return false;
	}

	const FString MapName = Stage->StageMap.GetLongPackageName();
	return GetWorld()->ServerTravel(MapName + TEXT("?listen?game=/Script/WrongBody.WrongBodyGameMode"));
}

bool UWrongBodyGameInstance::AdvanceToNextStage()
{
	const int32 NextIndex = CurrentStageIndex + 1;
	if (StageList.IsValidIndex(NextIndex))
	{
		return TravelToStage(NextIndex);
	}
	return false;
}

void UWrongBodyGameInstance::HostLobby(int32 MaxPlayers, bool bIsLAN)
{
	LastNetworkError.Empty();
	HostGame(MaxPlayers, bIsLAN, TEXT("/Game/WrongBody/Maps/Map_Lobby"));
}

void UWrongBodyGameInstance::LeaveLobby()
{
	bCreateAfterDestroy = false;
	if (SessionInterface.IsValid() && SessionInterface->GetNamedSession(NAME_GameSession) != nullptr)
	{
		SessionInterface->DestroySession(NAME_GameSession);
	}
	if (UWorld* World = GetWorld())
	{
		UGameplayStatics::OpenLevel(World, FName(TEXT("/Game/WrongBody/Maps/Map_MainMenu")), true);
	}
}

void UWrongBodyGameInstance::HostGame(int32 MaxPlayers, bool bIsLAN, const FString& MapPathOverride)
{
	BindSessionSubsystem(bIsLAN);
	PendingMaxPlayers = FMath::Clamp(MaxPlayers, 2, 8);
	bPendingIsLAN = bIsLAN;

	if (!MapPathOverride.IsEmpty())
	{
		PendingTravelMap = MapPathOverride;
	}
	else if (UWrongBodyStageData* Stage = GetCurrentStageData())
	{
		if (!Stage->StageMap.IsNull())
		{
			PendingTravelMap = Stage->StageMap.GetLongPackageName();
		}
	}

	if (PendingTravelMap.IsEmpty())
	{
		PendingTravelMap = TEXT("/Game/ThirdPerson/Maps/ThirdPersonMap");
	}

	if (!SessionInterface.IsValid())
	{
		UGameplayStatics::OpenLevel(GetWorld(), FName(*PendingTravelMap), true, TEXT("listen"));
		OnHostComplete.Broadcast(true);
		return;
	}

	if (SessionInterface->GetNamedSession(NAME_GameSession) != nullptr)
	{
		bCreateAfterDestroy = true;
		SessionInterface->DestroySession(NAME_GameSession);
		return;
	}

	FOnlineSessionSettings Settings;
	Settings.NumPublicConnections = PendingMaxPlayers;
	Settings.bIsLANMatch = bPendingIsLAN;
	Settings.bShouldAdvertise = true;
	Settings.bUsesPresence = true;
	Settings.bUseLobbiesIfAvailable = true;
	Settings.bAllowJoinInProgress = true;
	Settings.bAllowJoinViaPresence = true;
	Settings.Set(FName(TEXT("WRONGBODY_VER")), FString(TEXT("1.0")), EOnlineDataAdvertisementType::ViaOnlineServiceAndPing);

	const ULocalPlayer* LocalPlayer = GetFirstGamePlayer();
	if (LocalPlayer && LocalPlayer->GetPreferredUniqueNetId().IsValid())
	{
		SessionInterface->CreateSession(*LocalPlayer->GetPreferredUniqueNetId(), NAME_GameSession, Settings);
	}
	else
	{
		SessionInterface->CreateSession(0, NAME_GameSession, Settings);
	}
}

void UWrongBodyGameInstance::OnDestroySessionComplete(FName SessionName, bool bWasSuccessful)
{
	if (bCreateAfterDestroy)
	{
		bCreateAfterDestroy = false;
		HostGame(PendingMaxPlayers, bPendingIsLAN, PendingTravelMap);
	}
}

void UWrongBodyGameInstance::OnCreateSessionComplete(FName SessionName, bool bWasSuccessful)
{
	OnHostComplete.Broadcast(bWasSuccessful);
	if (bWasSuccessful && GetWorld())
	{
		GetWorld()->ServerTravel(PendingTravelMap + TEXT("?listen"));
	}
}

void UWrongBodyGameInstance::FindGames(bool bIsLAN)
{
	BindSessionSubsystem(bIsLAN);
	if (!SessionInterface.IsValid())
	{
		OnSessionsFound.Broadcast({});
		return;
	}
	if (bFindSessionsInFlight)
	{
		return;
	}

	bFindSessionsInFlight = true;
	LastFoundSessions.Empty();
	SessionSearch = MakeShareable(new FOnlineSessionSearch());
	SessionSearch->MaxSearchResults = 25;
	SessionSearch->bIsLanQuery = bIsLAN;
	SessionSearch->QuerySettings.Set(SEARCH_PRESENCE, true, EOnlineComparisonOp::Equals);

	const ULocalPlayer* LocalPlayer = GetFirstGamePlayer();
	if (LocalPlayer && LocalPlayer->GetPreferredUniqueNetId().IsValid())
	{
		SessionInterface->FindSessions(*LocalPlayer->GetPreferredUniqueNetId(), SessionSearch.ToSharedRef());
	}
	else
	{
		SessionInterface->FindSessions(0, SessionSearch.ToSharedRef());
	}
}

void UWrongBodyGameInstance::OnFindSessionsComplete(bool bWasSuccessful)
{
	bFindSessionsInFlight = false;
	TArray<FWrongBodySessionInfo> Results;
	if (bWasSuccessful && SessionSearch.IsValid())
	{
		for (int32 i = 0; i < SessionSearch->SearchResults.Num(); ++i)
		{
			const FOnlineSessionSearchResult& SearchResult = SessionSearch->SearchResults[i];
			FWrongBodySessionInfo Info;
			Info.SessionIndex = i;
			Info.HostName = SearchResult.Session.OwningUserName;
			Info.MaxPlayers = SearchResult.Session.SessionSettings.NumPublicConnections;
			Info.CurrentPlayers = Info.MaxPlayers - SearchResult.Session.NumOpenPublicConnections;
			Info.PingMs = SearchResult.PingInMs;
			Results.Add(Info);
		}
	}
	LastFoundSessions = Results;
	OnSessionsFound.Broadcast(Results);
}

void UWrongBodyGameInstance::JoinGameByIndex(int32 SessionIndex)
{
	if (!SessionInterface.IsValid() || !SessionSearch.IsValid() || !SessionSearch->SearchResults.IsValidIndex(SessionIndex))
	{
		OnJoinComplete.Broadcast(false);
		return;
	}

	const ULocalPlayer* LocalPlayer = GetFirstGamePlayer();
	if (LocalPlayer && LocalPlayer->GetPreferredUniqueNetId().IsValid())
	{
		SessionInterface->JoinSession(*LocalPlayer->GetPreferredUniqueNetId(), NAME_GameSession, SessionSearch->SearchResults[SessionIndex]);
	}
	else
	{
		SessionInterface->JoinSession(0, NAME_GameSession, SessionSearch->SearchResults[SessionIndex]);
	}
}

void UWrongBodyGameInstance::OnJoinSessionComplete(FName SessionName, EOnJoinSessionCompleteResult::Type Result)
{
	const bool bOk = (Result == EOnJoinSessionCompleteResult::Success);
	if (bOk && SessionInterface.IsValid())
	{
		FString ConnectInfo;
		if (SessionInterface->GetResolvedConnectString(SessionName, ConnectInfo))
		{
			if (APlayerController* PC = GetFirstLocalPlayerController())
			{
				PC->ClientTravel(ConnectInfo, TRAVEL_Absolute);
				OnJoinComplete.Broadcast(true);
				return;
			}
		}
	}
	OnJoinComplete.Broadcast(false);
}

void UWrongBodyGameInstance::ApplyGraphicsQuality(int32 Level)
{
	GraphicsQualityLevel = FMath::Clamp(Level, 0, 3);
	if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		Settings->SetOverallScalabilityLevel(GraphicsQualityLevel);
		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}

	auto SetCVarInt = [](const TCHAR* Name, int32 Value, uint32 Flags = ECVF_SetByGameOverride)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, static_cast<EConsoleVariableFlags>(Flags));
		}
	};
	auto SetCVarFloat = [](const TCHAR* Name, float Value, uint32 Flags = ECVF_SetByGameOverride)
	{
		if (IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(Name))
		{
			CVar->Set(Value, static_cast<EConsoleVariableFlags>(Flags));
		}
	};

	if (GraphicsQualityLevel == 0) // Low — maximum FPS on integrated GPUs with lightweight quarter-res clouds
	{
		SetCVarFloat(TEXT("r.ScreenPercentage"), 68.0f);
		SetCVarInt(TEXT("r.VolumetricCloud"), 1);
		SetCVarInt(TEXT("r.VolumetricRenderTarget.Mode"), 2);
		SetCVarInt(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"), 10);
		SetCVarInt(TEXT("r.VolumetricCloud.Shadow.ViewRaySampleMaxCount"), 0);
		SetCVarFloat(TEXT("r.VolumetricCloud.StepSizeOnZeroConservativeDensity"), 4.0f);
		SetCVarInt(TEXT("r.AntiAliasingMethod"), 0);
		SetCVarInt(TEXT("r.Water.SingleLayerWater.Refraction"), 0);
		SetCVarInt(TEXT("r.Water.SingleLayerWater.SupportCloudShadow"), 0);
		SetCVarInt(TEXT("r.Water.WaterMesh.TessFactorBias"), -3);
		SetCVarInt(TEXT("r.Water.WaterMesh.LODCountBias"), 1);
		SetCVarFloat(TEXT("r.Water.WaterMesh.LODScaleBias"), -0.35f);
		SetCVarInt(TEXT("r.VolumetricFog"), 0);
		SetCVarInt(TEXT("r.SkyLight.RealTimeReflectionCapture"), 0);
		SetCVarInt(TEXT("r.AmbientOcclusionLevels"), 0);
		SetCVarFloat(TEXT("r.Shadow.DistanceScale"), 0.50f);
		SetCVarInt(TEXT("r.Shadow.MaxResolution"), 768);
		SetCVarInt(TEXT("r.Shadow.CSM.MaxCascades"), 1);
	}
	else if (GraphicsQualityLevel == 1) // Medium — smooth 60+ FPS balanced tropical visuals
	{
		SetCVarFloat(TEXT("r.ScreenPercentage"), 80.0f);
		SetCVarInt(TEXT("r.VolumetricCloud"), 1);
		SetCVarInt(TEXT("r.VolumetricRenderTarget.Mode"), 2);
		SetCVarInt(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"), 16);
		SetCVarInt(TEXT("r.VolumetricCloud.Shadow.ViewRaySampleMaxCount"), 3);
		SetCVarFloat(TEXT("r.VolumetricCloud.StepSizeOnZeroConservativeDensity"), 2.4f);
		SetCVarInt(TEXT("r.AntiAliasingMethod"), 1);
		SetCVarInt(TEXT("r.Water.SingleLayerWater.Refraction"), 0);
		SetCVarInt(TEXT("r.Water.SingleLayerWater.SupportCloudShadow"), 0);
		SetCVarInt(TEXT("r.Water.WaterMesh.TessFactorBias"), -2);
		SetCVarInt(TEXT("r.Water.WaterMesh.LODCountBias"), 1);
		SetCVarFloat(TEXT("r.Water.WaterMesh.LODScaleBias"), -0.15f);
		SetCVarInt(TEXT("r.VolumetricFog"), 0);
		SetCVarInt(TEXT("r.SkyLight.RealTimeReflectionCapture"), 0);
		SetCVarInt(TEXT("r.AmbientOcclusionLevels"), 1);
		SetCVarInt(TEXT("r.AmbientOcclusionMaxQuality"), 35);
		SetCVarFloat(TEXT("r.Shadow.DistanceScale"), 0.75f);
		SetCVarInt(TEXT("r.Shadow.MaxResolution"), 1024);
		SetCVarInt(TEXT("r.Shadow.CSM.MaxCascades"), 2);
	}
	else if (GraphicsQualityLevel == 2) // High — crisp ocean refraction, cloud shadows & foliage
	{
		SetCVarFloat(TEXT("r.ScreenPercentage"), 90.0f);
		SetCVarInt(TEXT("r.VolumetricCloud"), 1);
		SetCVarInt(TEXT("r.VolumetricRenderTarget.Mode"), 0);
		SetCVarInt(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"), 24);
		SetCVarInt(TEXT("r.VolumetricCloud.Shadow.ViewRaySampleMaxCount"), 4);
		SetCVarFloat(TEXT("r.VolumetricCloud.StepSizeOnZeroConservativeDensity"), 1.6f);
		SetCVarInt(TEXT("r.AntiAliasingMethod"), 1);
		SetCVarInt(TEXT("r.Water.SingleLayerWater.Refraction"), 1);
		SetCVarInt(TEXT("r.Water.SingleLayerWater.SupportCloudShadow"), 0);
		SetCVarInt(TEXT("r.Water.WaterMesh.TessFactorBias"), -2);
		SetCVarInt(TEXT("r.Water.WaterMesh.LODCountBias"), 0);
		SetCVarFloat(TEXT("r.Water.WaterMesh.LODScaleBias"), 0.0f);
		SetCVarInt(TEXT("r.VolumetricFog"), 0);
		SetCVarInt(TEXT("r.SkyLight.RealTimeReflectionCapture"), 0);
		SetCVarInt(TEXT("r.AmbientOcclusionLevels"), 1);
		SetCVarInt(TEXT("r.AmbientOcclusionMaxQuality"), 45);
		SetCVarFloat(TEXT("r.Shadow.DistanceScale"), 0.85f);
		SetCVarInt(TEXT("r.Shadow.MaxResolution"), 1536);
		SetCVarInt(TEXT("r.Shadow.CSM.MaxCascades"), 2);
	}
	else // Ultra (3) — maximum visual fidelity with quarter-res trace + full-density cloud shadows
	{
		SetCVarFloat(TEXT("r.ScreenPercentage"), 100.0f);
		SetCVarInt(TEXT("r.VolumetricCloud"), 1);
		SetCVarInt(TEXT("r.VolumetricRenderTarget.Mode"), 0);
		SetCVarInt(TEXT("r.VolumetricCloud.ViewRaySampleMaxCount"), 38);
		SetCVarInt(TEXT("r.VolumetricCloud.Shadow.ViewRaySampleMaxCount"), 8);
		SetCVarFloat(TEXT("r.VolumetricCloud.StepSizeOnZeroConservativeDensity"), 1.1f);
		SetCVarInt(TEXT("r.AntiAliasingMethod"), 1);
		SetCVarInt(TEXT("r.Water.SingleLayerWater.Refraction"), 1);
		SetCVarInt(TEXT("r.Water.SingleLayerWater.SupportCloudShadow"), 0);
		SetCVarInt(TEXT("r.Water.WaterMesh.TessFactorBias"), -1);
		SetCVarInt(TEXT("r.Water.WaterMesh.LODCountBias"), 0);
		SetCVarFloat(TEXT("r.Water.WaterMesh.LODScaleBias"), 0.0f);
		SetCVarInt(TEXT("r.VolumetricFog"), 0);
		SetCVarInt(TEXT("r.SkyLight.RealTimeReflectionCapture"), 0);
		SetCVarInt(TEXT("r.AmbientOcclusionLevels"), -1);
		SetCVarInt(TEXT("r.AmbientOcclusionMaxQuality"), 75);
		SetCVarFloat(TEXT("r.Shadow.DistanceScale"), 1.15f);
		SetCVarInt(TEXT("r.Shadow.MaxResolution"), 2048);
		SetCVarInt(TEXT("r.Shadow.CSM.MaxCascades"), 3);
	}

	if (ATropicalWindController* Wind = ATropicalWindController::Get(this))
	{
		Wind->SetFoliageSwayQualityScale((GraphicsQualityLevel == 0) ? 0.55f : (GraphicsQualityLevel == 1 ? 0.85f : 1.0f));
	}
	if (ATropicalEnvironmentManager* Env = ATropicalEnvironmentManager::Get(this))
	{
		Env->SetEnvironmentScalability(GraphicsQualityLevel);
	}

	SavePlayerSettings();
}

void UWrongBodyGameInstance::ApplyDisplayMode(bool bInFullscreen)
{
	bFullscreen = bInFullscreen;
	if (UGameUserSettings* Settings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		Settings->SetFullscreenMode(bFullscreen ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
		Settings->ApplySettings(false);
		Settings->SaveSettings();
	}
	SavePlayerSettings();
}

namespace
{
	struct FWrongBodyElemSlotDesc
	{
		int32* SelectedPtr;
		int32* MaskPtr;
		int32 MaxItems;
		int32 DefaultMask;
		const TCHAR* SaveSelectedKey;
		const TCHAR* SaveMaskKey;
	};

	void BuildElementarySlots(UWrongBodyGameInstance* GI, TArray<FWrongBodyElemSlotDesc>& OutSlots)
	{
		OutSlots = {
			{ &GI->SelectedOutfitIndex, &GI->UnlockedOutfitsMask, 10, 1, TEXT("SelectedOutfitIndex"), TEXT("UnlockedOutfitsMask") }, // 0 Outfits
			{ &GI->SelectedHatIndex,    &GI->UnlockedHatsMask,    6,  1, TEXT("SelectedHatIndex"),    TEXT("UnlockedHatsMask") },    // 1 Head
			{ &GI->SelectedHairIndex,   &GI->UnlockedHairMask,    6,  3, TEXT("SelectedHairIndex"),   TEXT("UnlockedHairMask") },    // 2 Hair
			{ &GI->SelectedEyeIndex,    &GI->UnlockedEyesMask,    6,  3, TEXT("SelectedEyeIndex"),    TEXT("UnlockedEyesMask") },    // 3 Eyes
			{ &GI->SelectedFaceIndex,   &GI->UnlockedFaceMask,    6,  1, TEXT("SelectedFaceIndex"),   TEXT("UnlockedFaceMask") },    // 4 Face
			{ &GI->SelectedBackIndex,   &GI->UnlockedBackMask,    6,  1, TEXT("SelectedBackIndex"),   TEXT("UnlockedBackMask") },    // 5 Back
			{ &GI->SelectedHandsIndex,  &GI->UnlockedHandsMask,   6,  1, TEXT("SelectedHandsIndex"),  TEXT("UnlockedHandsMask") },   // 6 Hands
			{ &GI->SelectedFeetIndex,   &GI->UnlockedFeetMask,    6,  1, TEXT("SelectedFeetIndex"),   TEXT("UnlockedFeetMask") },    // 7 Feet
			{ &GI->SelectedSkinIndex,   &GI->UnlockedSkinsMask,   8,  1, TEXT("SelectedSkinIndex"),   TEXT("UnlockedSkinsMask") },   // 8 Colors
			{ &GI->SelectedEmoteIndex,  &GI->UnlockedEmotesMask,  6,  1, TEXT("SelectedEmoteIndex"),  TEXT("UnlockedEmotesMask") },  // 9 Emotes
			{ &GI->SelectedEffectIndex, &GI->UnlockedEffectsMask, 6,  1, TEXT("SelectedEffectIndex"), TEXT("UnlockedEffectsMask") }, // 10 Effects
		};
	}
}

void UWrongBodyGameInstance::SavePlayerSettings() const
{
	if (!GConfig)
	{
		return;
	}
	const TCHAR* Section = TEXT("WrongBody.UserSettings");
	GConfig->SetFloat(Section, TEXT("MouseSensitivity"), MouseSensitivity, GGameUserSettingsIni);
	GConfig->SetBool(Section, TEXT("InvertY"), bInvertY, GGameUserSettingsIni);
	GConfig->SetFloat(Section, TEXT("CameraFOV"), CameraFOV, GGameUserSettingsIni);
	GConfig->SetFloat(Section, TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
	GConfig->SetInt(Section, TEXT("GraphicsQualityLevel"), GraphicsQualityLevel, GGameUserSettingsIni);
	GConfig->SetBool(Section, TEXT("Fullscreen"), bFullscreen, GGameUserSettingsIni);

	GConfig->SetString(Section, TEXT("InteractKey"), *InteractKey.ToString(), GGameUserSettingsIni);
	GConfig->SetString(Section, TEXT("ThrowKey"), *ThrowKey.ToString(), GGameUserSettingsIni);
	GConfig->SetString(Section, TEXT("JumpKey"), *JumpKey.ToString(), GGameUserSettingsIni);
	GConfig->SetString(Section, TEXT("ScoreboardKey"), *ScoreboardKey.ToString(), GGameUserSettingsIni);
	GConfig->SetString(Section, TEXT("PauseKey"), *PauseKey.ToString(), GGameUserSettingsIni);
	GConfig->SetString(Section, TEXT("PlayerDisplayName"), *PlayerDisplayName, GGameUserSettingsIni);
	GConfig->SetInt(Section, TEXT("Coins"), Coins, GGameUserSettingsIni);
	GConfig->SetInt(Section, TEXT("Gems"), Gems, GGameUserSettingsIni);
	GConfig->SetBool(Section, TEXT("IsFemale"), bIsFemale, GGameUserSettingsIni);
	GConfig->SetString(Section, TEXT("SelectedCharacterId"), *SelectedCharacterId.ToString(), GGameUserSettingsIni);
	for (const FWrongBodyCastV3Info& Info : FWrongBodyCastV3Catalog::GetAll())
	{
		const FString Key = FString::Printf(TEXT("CastV3Custom_%s"), *Info.CharacterId.ToString());
		if (const FWrongBodyCustomizationData* Found = CharacterCustomizations.Find(Info.CharacterId))
		{
			GConfig->SetString(Section, *Key, *Found->SerializeToString(), GGameUserSettingsIni);
		}
		else
		{
			GConfig->RemoveKey(Section, *Key, GGameUserSettingsIni);
		}
	}
	GConfig->SetInt(Section, TEXT("PreviewStageVariant"), PreviewStageVariant, GGameUserSettingsIni);
	GConfig->SetInt(Section, TEXT("FavoriteOutfitsMask"), FavoriteOutfitsMask, GGameUserSettingsIni);

	TArray<FWrongBodyElemSlotDesc> Slots;
	BuildElementarySlots(const_cast<UWrongBodyGameInstance*>(this), Slots);
	for (const FWrongBodyElemSlotDesc& S : Slots)
	{
		GConfig->SetInt(Section, S.SaveSelectedKey, *S.SelectedPtr, GGameUserSettingsIni);
		GConfig->SetInt(Section, S.SaveMaskKey, *S.MaskPtr, GGameUserSettingsIni);
	}
	GConfig->Flush(false, GGameUserSettingsIni);
}

void UWrongBodyGameInstance::LoadPlayerSettings()
{
	if (!GConfig)
	{
		return;
	}
	const TCHAR* Section = TEXT("WrongBody.UserSettings");
	GConfig->GetFloat(Section, TEXT("MouseSensitivity"), MouseSensitivity, GGameUserSettingsIni);
	GConfig->GetBool(Section, TEXT("InvertY"), bInvertY, GGameUserSettingsIni);
	GConfig->GetFloat(Section, TEXT("CameraFOV"), CameraFOV, GGameUserSettingsIni);
	GConfig->GetFloat(Section, TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("GraphicsQualityLevel"), GraphicsQualityLevel, GGameUserSettingsIni);
	GConfig->GetBool(Section, TEXT("Fullscreen"), bFullscreen, GGameUserSettingsIni);

	MouseSensitivity = FMath::Clamp(MouseSensitivity, 0.2f, 3.0f);
	CameraFOV = FMath::Clamp(CameraFOV, 75.0f, 115.0f);
	MasterVolume = FMath::Clamp(MasterVolume, 0.0f, 1.0f);
	GraphicsQualityLevel = FMath::Clamp(GraphicsQualityLevel, 0, 3);

	auto LoadKey = [&](const TCHAR* Name, FKey& TargetKey)
	{
		FString KeyStr;
		if (GConfig->GetString(Section, Name, KeyStr, GGameUserSettingsIni) && !KeyStr.IsEmpty())
		{
			const FKey Parsed(*KeyStr);
			if (Parsed.IsValid())
			{
				TargetKey = Parsed;
			}
		}
	};
	LoadKey(TEXT("InteractKey"), InteractKey);
	LoadKey(TEXT("ThrowKey"), ThrowKey);
	LoadKey(TEXT("JumpKey"), JumpKey);
	LoadKey(TEXT("ScoreboardKey"), ScoreboardKey);
	LoadKey(TEXT("PauseKey"), PauseKey);

	GConfig->GetString(Section, TEXT("PlayerDisplayName"), PlayerDisplayName, GGameUserSettingsIni);
	if (PlayerDisplayName.IsEmpty()) PlayerDisplayName = TEXT("Chef");
	GConfig->GetInt(Section, TEXT("Coins"), Coins, GGameUserSettingsIni);
	GConfig->GetInt(Section, TEXT("Gems"), Gems, GGameUserSettingsIni);
	GConfig->GetBool(Section, TEXT("IsFemale"), bIsFemale, GGameUserSettingsIni);
	{
		FString CharIdStr;
		if (GConfig->GetString(Section, TEXT("SelectedCharacterId"), CharIdStr, GGameUserSettingsIni) && !CharIdStr.IsEmpty())
		{
			const FName ParsedId(*CharIdStr);
			if (FWrongBodyCastV3Catalog::IsValidId(ParsedId))
			{
				SelectedCharacterId = ParsedId;
			}
		}
		if (!FWrongBodyCastV3Catalog::IsValidId(SelectedCharacterId))
		{
			SelectedCharacterId = FWrongBodyCastV3Catalog::GetDefaultId();
		}
	}
	CharacterCustomizations.Empty();
	for (const FWrongBodyCastV3Info& Info : FWrongBodyCastV3Catalog::GetAll())
	{
		const FString Key = FString::Printf(TEXT("CastV3Custom_%s"), *Info.CharacterId.ToString());
		FString CustomStr;
		if (GConfig->GetString(Section, *Key, CustomStr, GGameUserSettingsIni) && !CustomStr.IsEmpty())
		{
			FWrongBodyCustomizationData Parsed;
			if (FWrongBodyCustomizationData::DeserializeFromString(CustomStr, Parsed))
			{
				Parsed.CharacterId = Info.CharacterId;
				CharacterCustomizations.Add(Info.CharacterId, Parsed);
			}
		}
	}
	GConfig->GetInt(Section, TEXT("PreviewStageVariant"), PreviewStageVariant, GGameUserSettingsIni);
	PreviewStageVariant = FMath::Clamp(PreviewStageVariant, 0, 3);
	GConfig->GetInt(Section, TEXT("FavoriteOutfitsMask"), FavoriteOutfitsMask, GGameUserSettingsIni);

	TArray<FWrongBodyElemSlotDesc> Slots;
	BuildElementarySlots(this, Slots);
	for (const FWrongBodyElemSlotDesc& S : Slots)
	{
		GConfig->GetInt(Section, S.SaveSelectedKey, *S.SelectedPtr, GGameUserSettingsIni);
		GConfig->GetInt(Section, S.SaveMaskKey, *S.MaskPtr, GGameUserSettingsIni);
		*S.MaskPtr |= S.DefaultMask;
		*S.SelectedPtr = FMath::Clamp(*S.SelectedPtr, 0, S.MaxItems - 1);
	}

	FApp::SetVolumeMultiplier(MasterVolume);
}

bool UWrongBodyGameInstance::IsElementaryItemUnlocked(int32 Category, int32 ItemIndex) const
{
	TArray<FWrongBodyElemSlotDesc> Slots;
	BuildElementarySlots(const_cast<UWrongBodyGameInstance*>(this), Slots);
	if (!Slots.IsValidIndex(Category)) return false;
	const FWrongBodyElemSlotDesc& S = Slots[Category];
	return (ItemIndex >= 0 && ItemIndex < S.MaxItems) && (((*S.MaskPtr) & (1 << ItemIndex)) != 0);
}

int32 UWrongBodyGameInstance::GetElementarySelectedItem(int32 Category) const
{
	TArray<FWrongBodyElemSlotDesc> Slots;
	BuildElementarySlots(const_cast<UWrongBodyGameInstance*>(this), Slots);
	if (!Slots.IsValidIndex(Category)) return 0;
	return *Slots[Category].SelectedPtr;
}

bool UWrongBodyGameInstance::BuyOrEquipElementaryItem(int32 Category, int32 ItemIndex, int32 CostCoins)
{
	TArray<FWrongBodyElemSlotDesc> Slots;
	BuildElementarySlots(this, Slots);
	if (!Slots.IsValidIndex(Category)) return false;

	const FWrongBodyElemSlotDesc& S = Slots[Category];
	if (ItemIndex < 0 || ItemIndex >= S.MaxItems)
	{
		return false;
	}
	if (((*S.MaskPtr) & (1 << ItemIndex)) == 0)
	{
		if (Coins < CostCoins)
		{
			return false;
		}
		Coins -= CostCoins;
		*S.MaskPtr |= (1 << ItemIndex);
	}
	*S.SelectedPtr = ItemIndex;
	SavePlayerSettings();
	return true;
}

void UWrongBodyGameInstance::SetCharacterGender(bool bInFemale)
{
	bIsFemale = bInFemale;
	SavePlayerSettings();
}

void UWrongBodyGameInstance::SetPreviewStageVariant(int32 VariantIndex)
{
	PreviewStageVariant = FMath::Clamp(VariantIndex, 0, 3);
	SavePlayerSettings();
}

void UWrongBodyGameInstance::ToggleFavoriteOutfit(int32 OutfitIndex)
{
	if (OutfitIndex >= 0 && OutfitIndex < 30)
	{
		FavoriteOutfitsMask ^= (1 << OutfitIndex);
		SavePlayerSettings();
	}
}

bool UWrongBodyGameInstance::IsOutfitFavorited(int32 OutfitIndex) const
{
	return (OutfitIndex >= 0 && OutfitIndex < 30) && ((FavoriteOutfitsMask & (1 << OutfitIndex)) != 0);
}

void UWrongBodyGameInstance::RandomizeElementaryLoadout()
{
	TArray<FWrongBodyElemSlotDesc> Slots;
	BuildElementarySlots(this, Slots);
	for (const FWrongBodyElemSlotDesc& S : Slots)
	{
		TArray<int32> Owned;
		for (int32 i = 0; i < S.MaxItems; ++i)
		{
			if (((*S.MaskPtr) & (1 << i)) != 0)
			{
				Owned.Add(i);
			}
		}
		if (Owned.Num() > 0)
		{
			*S.SelectedPtr = Owned[FMath::RandRange(0, Owned.Num() - 1)];
		}
	}
	SavePlayerSettings();
}

bool UWrongBodyGameInstance::IsSkinUnlocked(int32 SkinIndex) const
{
	return IsElementaryItemUnlocked(8, SkinIndex);
}

bool UWrongBodyGameInstance::BuyOrEquipSkin(int32 SkinIndex, int32 Cost)
{
	return BuyOrEquipElementaryItem(8, SkinIndex, Cost);
}

bool UWrongBodyGameInstance::IsHatUnlocked(int32 HatIndex) const
{
	return IsElementaryItemUnlocked(1, HatIndex);
}

bool UWrongBodyGameInstance::BuyOrEquipHat(int32 HatIndex, int32 Cost)
{
	return BuyOrEquipElementaryItem(1, HatIndex, Cost);
}

void UWrongBodyGameInstance::SetSelectedCharacterId(FName NewCharacterId)
{
	if (!FWrongBodyCastV3Catalog::IsValidId(NewCharacterId))
	{
		return;
	}
	SelectedCharacterId = NewCharacterId;
	if (const FWrongBodyCastV3Info* Info = FWrongBodyCastV3Catalog::FindById(NewCharacterId))
	{
		bIsFemale = Info->bIsFemale;
	}
	SavePlayerSettings();
}

FWrongBodyCustomizationData UWrongBodyGameInstance::GetCustomizationForCharacter(FName CharacterId) const
{
	const FName ResolvedId = FWrongBodyCastV3Catalog::IsValidId(CharacterId) ? CharacterId : FWrongBodyCastV3Catalog::GetDefaultId();
	if (const FWrongBodyCustomizationData* Found = CharacterCustomizations.Find(ResolvedId))
	{
		FWrongBodyCustomizationData Copy = *Found;
		Copy.CharacterId = ResolvedId;
		FWrongBodyCastV3Catalog::SanitizeCustomization(Copy);
		return Copy;
	}
	return FWrongBodyCastV3Catalog::MakeDefaultCustomization(ResolvedId);
}

void UWrongBodyGameInstance::SetCustomizationForCharacter(FName CharacterId, const FWrongBodyCustomizationData& InData)
{
	if (!FWrongBodyCastV3Catalog::IsValidId(CharacterId))
	{
		return;
	}
	FWrongBodyCustomizationData Clean = InData;
	Clean.CharacterId = CharacterId;
	FWrongBodyCastV3Catalog::SanitizeCustomization(Clean);
	CharacterCustomizations.Add(CharacterId, Clean);
	SavePlayerSettings();
}

void UWrongBodyGameInstance::ResetCustomizationForCharacter(FName CharacterId)
{
	if (!FWrongBodyCastV3Catalog::IsValidId(CharacterId))
	{
		return;
	}
	CharacterCustomizations.Remove(CharacterId);
	SavePlayerSettings();
}

void UWrongBodyGameInstance::AddCoins(int32 Amount)
{
	if (Amount > 0)
	{
		Coins += Amount;
		SavePlayerSettings();
	}
}

bool UWrongBodyGameInstance::InviteFriendsToLobby()
{
	if (IOnlineSubsystem* Subsystem = IOnlineSubsystem::Get())
	{
		if (IOnlineExternalUIPtr ExternalUI = Subsystem->GetExternalUIInterface())
		{
			return ExternalUI->ShowInviteUI(0, NAME_GameSession);
		}
	}
	return false;
}

void UWrongBodyGameInstance::ResetDefaultKeybinds()
{
	InteractKey = EKeys::E;
	ThrowKey = EKeys::F;
	JumpKey = EKeys::SpaceBar;
	ScoreboardKey = EKeys::Tab;
	PauseKey = EKeys::Escape;
	SavePlayerSettings();
	OnKeybindsChanged.Broadcast();
}

void UWrongBodyGameInstance::RebindActionKey(FName ActionName, FKey NewKey)
{
	if (!NewKey.IsValid())
	{
		return;
	}
	if (ActionName == TEXT("Interact")) InteractKey = NewKey;
	else if (ActionName == TEXT("Throw")) ThrowKey = NewKey;
	else if (ActionName == TEXT("Jump")) JumpKey = NewKey;
	else if (ActionName == TEXT("Scoreboard")) ScoreboardKey = NewKey;
	else if (ActionName == TEXT("Pause")) PauseKey = NewKey;

	SavePlayerSettings();
	OnKeybindsChanged.Broadcast();
}
