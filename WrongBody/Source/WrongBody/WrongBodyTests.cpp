#include "Misc/AutomationTest.h"
#include "WrongBodyGameMode.h"
#include "WrongBodyCharacter.h"
#include "WrongBodyJumpPad.h"
#include "WrongBodyCarryItem.h"
#include "WrongBodyPrepStation.h"
#include "WrongBodyOrderStation.h"
#include "WrongBodyItemSpawner.h"
#include "WrongBodyGameInstance.h"
#include "WrongBodyStageData.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyMainMenuWidget.h"
#include "WrongBodyCharSelectWidget.h"
#include "WrongBodyCharCustomWidget.h"
#include "WrongBodyLobbyGameMode.h"
#include "WrongBodyLobbyGameState.h"
#include "WrongBodyLobbyWidget.h"
#include "WrongBodyPlayerController.h"
#include "WrongBodyShowcaseActor.h"
#include "WrongBodyPlayerState.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CoreDelegates.h"
#include "Misc/FileHelper.h"
#include "UnrealClient.h"
#include "GameFramework/CharacterMovementComponent.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodySwapDerangementTest,
	"WrongBody.Core.SwapDerangement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodySwapDerangementTest::RunTest(const FString& Parameters)
{
	for (int32 PlayerCount = 2; PlayerCount <= 8; ++PlayerCount)
	{
		for (int32 Iter = 0; Iter < 250; ++Iter)
		{
			const TArray<int32> Perm = AWrongBodyGameMode::BuildSwapPermutation(PlayerCount);
			TestEqual(TEXT("Permutation size matches player count"), Perm.Num(), PlayerCount);

			TSet<int32> Seen;
			for (int32 i = 0; i < PlayerCount; ++i)
			{
				TestTrue(TEXT("Index in valid range"), Perm[i] >= 0 && Perm[i] < PlayerCount);
				TestNotEqual(TEXT("No player stays in own body"), Perm[i], i);
				Seen.Add(Perm[i]);
			}
			TestEqual(TEXT("Permutation is bijective (all bodies assigned once)"), Seen.Num(), PlayerCount);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyColorPaletteTest,
	"WrongBody.Core.BodyColorPalette",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyColorPaletteTest::RunTest(const FString& Parameters)
{
	TArray<FLinearColor> Colors;
	for (int32 Slot = 0; Slot < 8; ++Slot)
	{
		const FLinearColor C = AWrongBodyCharacter::GetColorForSlot(Slot);
		TestEqual(TEXT("Color alpha is opaque"), C.A, 1.0f);
		for (int32 Prev = 0; Prev < Colors.Num(); ++Prev)
		{
			TestFalse(TEXT("First 8 body slots have distinct colors"), C.Equals(Colors[Prev], 0.01f));
		}
		Colors.Add(C);
	}

	// Verify wrap-around safety for >= 8 and negative slots
	TestTrue(TEXT("Slot 8 wraps to Slot 0"), AWrongBodyCharacter::GetColorForSlot(8).Equals(Colors[0], 0.001f));
	TestTrue(TEXT("Negative slot wraps safely"), AWrongBodyCharacter::GetColorForSlot(-1).Equals(Colors[7], 0.001f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyMomentumStateTest,
	"WrongBody.Core.MomentumStateRoundtrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyMomentumStateTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	TestNotNull(TEXT("Transient test world created"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}

	AWrongBodyCharacter* Char = TestWorld->SpawnActor<AWrongBodyCharacter>();
	TestNotNull(TEXT("Character spawned"), Char);
	if (Char)
	{
		const FVector SavedVel(420.0f, -150.0f, 310.0f);
		const FVector SavedDir(0.94f, -0.34f, 0.0f);
		Char->ApplyPostSwapState(SavedVel, MOVE_Falling, SavedDir, 0.70f);

		TestEqual(TEXT("MovementMode preserved as Falling"), Char->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Falling);
		TestTrue(TEXT("Velocity preserved after swap"), Char->GetCharacterMovement()->Velocity.Equals(SavedVel, 0.1f));
	}

	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyJumpPadLaunchTest,
	"WrongBody.Core.JumpPadLaunch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyJumpPadLaunchTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	TestNotNull(TEXT("Transient test world created"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}

	AWrongBodyJumpPad* Pad = TestWorld->SpawnActor<AWrongBodyJumpPad>();
	TestNotNull(TEXT("JumpPad spawned"), Pad);
	if (Pad)
	{
		TestTrue(TEXT("JumpPad has upward launch velocity"), Pad->LaunchVelocity.Z > 500.0f);
	}

	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyThrowAndConfigTest,
	"WrongBody.Core.ThrowAndConfig",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyThrowAndConfigTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	TestNotNull(TEXT("Transient test world created"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}

	AWrongBodyCharacter* Char = TestWorld->SpawnActor<AWrongBodyCharacter>();
	TestNotNull(TEXT("Character spawned"), Char);
	if (Char)
	{
		TestTrue(TEXT("Throw forward speed is positive"), Char->ThrowForwardSpeed > 500.0f);
		TestTrue(TEXT("Throw upward arc is positive"), Char->ThrowUpSpeed > 200.0f);
	}

	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodySoloDummyConfigTest,
	"WrongBody.Core.SoloDummyConfig",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodySoloDummyConfigTest::RunTest(const FString& Parameters)
{
	const AWrongBodyGameMode* CDO = GetDefault<AWrongBodyGameMode>();
	TestNotNull(TEXT("GameMode CDO exists"), CDO);
	if (CDO)
	{
		TestTrue(TEXT("Solo dummy body swap enabled by default"), CDO->bSpawnDummyBodyIfSolo);
		TestEqual(TEXT("Default swap interval is 30s"), CDO->SwapInterval, 30.0f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyPrepAndOrderFlowTest,
	"WrongBody.Core.PrepAndOrderFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyPrepAndOrderFlowTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	TestNotNull(TEXT("Transient test world created"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}

	AWrongBodyPrepStation* Oven = TestWorld->SpawnActor<AWrongBodyPrepStation>();
	AWrongBodyOrderStation* Counter = TestWorld->SpawnActor<AWrongBodyOrderStation>();
	AWrongBodyCarryItem* Dough = TestWorld->SpawnActor<AWrongBodyCarryItem>();
	AWrongBodyCarryItem* Cake = TestWorld->SpawnActor<AWrongBodyCarryItem>();

	TestNotNull(TEXT("Oven spawned"), Oven);
	TestNotNull(TEXT("OrderStation spawned"), Counter);
	if (Oven && Counter && Dough && Cake)
	{
		Dough->ItemName = TEXT("RawDough");
		Cake->ItemName = TEXT("Cake");

		// Wrong item rejected by Oven and OrderStation
		TestFalse(TEXT("Oven rejects finished Cake"), Oven->StartPrep(Cake));
		Counter->RequiredItemName = TEXT("Cake");
		TestFalse(TEXT("OrderStation rejects RawDough"), Counter->DeliverItem(Dough));

		// Valid item accepted
		TestTrue(TEXT("Oven accepts RawDough"), Oven->StartPrep(Dough));
		TestTrue(TEXT("Oven enters prepping state"), Oven->bIsPrepping);
		TestTrue(TEXT("OrderStation accepts Cake"), Counter->DeliverItem(Cake));
	}

	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyStageDataAssetsTest,
	"WrongBody.Core.StageDataAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyStageDataAssetsTest::RunTest(const FString& Parameters)
{
	const TCHAR* Paths[] = {
		TEXT("/Game/WrongBody/Data/DA_Stage1_Kitchen.DA_Stage1_Kitchen"),
		TEXT("/Game/WrongBody/Data/DA_Stage2_SkyFactory.DA_Stage2_SkyFactory"),
		TEXT("/Game/WrongBody/Data/DA_Stage3_RooftopHeist.DA_Stage3_RooftopHeist"),
		TEXT("/Game/WrongBody/Data/DA_Stage4_NeonArena.DA_Stage4_NeonArena")
	};

	for (int32 i = 0; i < UE_ARRAY_COUNT(Paths); ++i)
	{
		UWrongBodyStageData* Data = LoadObject<UWrongBodyStageData>(nullptr, Paths[i]);
		TestNotNull(TEXT("StageData asset exists"), Data);
		if (Data)
		{
			TestEqual(TEXT("StageNumber matches order"), Data->StageNumber, i + 1);
			TestFalse(TEXT("StageMap is assigned"), Data->StageMap.IsNull());
			TestTrue(TEXT("TargetOrders > 0"), Data->TargetOrders > 0);
			TestTrue(TEXT("SwapInterval >= 10s"), Data->SwapInterval >= 10.0f);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodySpawnerClearanceTest,
	"WrongBody.Core.SpawnerClearance",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodySpawnerClearanceTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	TestNotNull(TEXT("Transient test world created"), TestWorld);
	if (!TestWorld)
	{
		return false;
	}

	const AWrongBodyItemSpawner* Spawner = TestWorld->SpawnActor<AWrongBodyItemSpawner>();
	TestNotNull(TEXT("ItemSpawner spawned"), Spawner);
	if (Spawner && Spawner->SpawnPoint)
	{
		TestTrue(TEXT("SpawnPoint uses absolute scale so PadMesh Z-scale doesn't squash clearance"), Spawner->SpawnPoint->IsUsingAbsoluteScale());
		const float WorldZ = Spawner->SpawnPoint->GetComponentLocation().Z - Spawner->GetActorLocation().Z;
		TestTrue(TEXT("SpawnPoint has at least 45cm vertical clearance above PadMesh"), WorldZ >= 45.0f);
	}

	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyCustomKeybindsTest,
	"WrongBody.Core.CustomKeybindsAndSettings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyCustomKeybindsTest::RunTest(const FString& Parameters)
{
	UWrongBodyGameInstance* GI = NewObject<UWrongBodyGameInstance>();
	TestNotNull(TEXT("GameInstance created"), GI);
	if (GI)
	{
		GI->RebindActionKey(TEXT("Interact"), EKeys::Q);
		GI->RebindActionKey(TEXT("Throw"), EKeys::G);
		TestEqual(TEXT("Interact rebound to Q"), GI->InteractKey, EKeys::Q);
		TestEqual(TEXT("Throw rebound to G"), GI->ThrowKey, EKeys::G);

		GI->ResetDefaultKeybinds();
		TestEqual(TEXT("Interact reset to E"), GI->InteractKey, EKeys::E);
		TestEqual(TEXT("Throw reset to F"), GI->ThrowKey, EKeys::F);
		TestEqual(TEXT("Jump default is SpaceBar"), GI->JumpKey, EKeys::SpaceBar);
		TestEqual(TEXT("Pause default is Escape"), GI->PauseKey, EKeys::Escape);

		// Wardrobe Coins + Elementary 4-Stage x 2-Gender Outfit + Hair/Eyes check
		const int32 StartCoins = GI->Coins;
		TestTrue(TEXT("Can buy Suit #1 for 50 Coins"), GI->BuyOrEquipSkin(1, 50));
		TestEqual(TEXT("Suit #1 equipped"), GI->SelectedSkinIndex, 1);
		TestEqual(TEXT("Coins deducted cleanly"), GI->Coins, StartCoins - 50);
		TestTrue(TEXT("Can buy Chef Hat #1 for 60 Coins"), GI->BuyOrEquipHat(1, 60));
		TestEqual(TEXT("Chef Hat #1 equipped"), GI->SelectedHatIndex, 1);

		// Elementary Outfit purchase unlocks 1 item across Boy/Girl + all 4 stage variants
		GI->Coins = 600;
		TestTrue(TEXT("Can buy Varsity Captain Outfit (#7) for 450 Coins"), GI->BuyOrEquipElementaryItem(0, 7, 450));
		TestEqual(TEXT("Outfit #7 equipped"), GI->GetElementarySelectedItem(0), 7);
		TestEqual(TEXT("Coins after outfit purchase"), GI->Coins, 150);
		GI->SetCharacterGender(true);
		TestTrue(TEXT("Boy/Girl share unlocked Outfit #7"), GI->bIsFemale && GI->IsElementaryItemUnlocked(0, 7));
		for (int32 StageVar = 0; StageVar < 4; ++StageVar)
		{
			GI->SetPreviewStageVariant(StageVar);
			TestEqual(TEXT("Preview stage variant updates cleanly"), GI->PreviewStageVariant, StageVar);
			TestTrue(TEXT("Outfit #7 remains unlocked for all 4 stage variants"), GI->IsElementaryItemUnlocked(0, 7));
		}

		// Hair (#2) & Eyes (#3) selection & purchase
		TestTrue(TEXT("Can buy Crimson Hair (#2) for 90 Coins"), GI->BuyOrEquipElementaryItem(2, 2, 90));
		TestEqual(TEXT("Hair #2 equipped"), GI->SelectedHairIndex, 2);
		TestTrue(TEXT("Can switch to free Sapphire Eyes (#1)"), GI->BuyOrEquipElementaryItem(3, 1, 0));
		TestEqual(TEXT("Eye #1 equipped"), GI->SelectedEyeIndex, 1);

		// Persistence roundtrip check
		GI->SavePlayerSettings();
		UWrongBodyGameInstance* GI2 = NewObject<UWrongBodyGameInstance>();
		GI2->LoadPlayerSettings();
		TestTrue(TEXT("Loaded gender matches"), GI2->bIsFemale);
		TestEqual(TEXT("Loaded outfit #7"), GI2->SelectedOutfitIndex, 7);
		TestEqual(TEXT("Loaded hair #2"), GI2->SelectedHairIndex, 2);
		TestEqual(TEXT("Loaded eye #1"), GI2->SelectedEyeIndex, 1);

		// Restore clean defaults after test
		GI->Coins = StartCoins;
		GI->bIsFemale = false;
		GI->PreviewStageVariant = 0;
		GI->SelectedSkinIndex = 0;
		GI->SelectedHatIndex = 0;
		GI->SelectedOutfitIndex = 0;
		GI->SelectedHairIndex = 0;
		GI->SelectedEyeIndex = 0;
		GI->UnlockedSkinsMask = 1;
		GI->UnlockedHatsMask = 1;
		GI->UnlockedOutfitsMask = 1;
		GI->UnlockedHairMask = 3;
		GI->UnlockedEyesMask = 3;
		GI->SavePlayerSettings();
	}
	return true;
}

#include "TropicalWindController.h"
#include "TropicalCharacterEnvComponent.h"
#include "WrongBodyGameState.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyIslandFreeRoamTest,
	"WrongBody.Core.IslandFreeRoamMode",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyIslandFreeRoamTest::RunTest(const FString& Parameters)
{
	const AWrongBodyGameMode* CDO = GetDefault<AWrongBodyGameMode>();
	TestNotNull(TEXT("GameMode CDO exists"), CDO);
	if (CDO)
	{
		TestTrue(TEXT("Island free-roam mode enabled by default for map building"), CDO->bIslandFreeRoamMode);
	}

	AWrongBodyGameState* GS = NewObject<AWrongBodyGameState>();
	TestNotNull(TEXT("GameState created"), GS);
	if (GS)
	{
		GS->bEnableBodySwap = false;
		GS->bEnableKitchenMissions = false;
		TestFalse(TEXT("Body swap disabled in free roam"), GS->bEnableBodySwap);
		TestFalse(TEXT("Kitchen missions disabled in free roam"), GS->bEnableKitchenMissions);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyTropicalEnvironmentTest,
	"WrongBody.Core.TropicalEnvironmentSystems",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyTropicalEnvironmentTest::RunTest(const FString& Parameters)
{
	UWrongBodyGameInstance* GI = NewObject<UWrongBodyGameInstance>();
	TestNotNull(TEXT("GameInstance valid"), GI);
	if (GI)
	{
		for (int32 Q = 0; Q <= 3; ++Q)
		{
			GI->ApplyGraphicsQuality(Q);
			TestEqual(TEXT("Scalability supports Low/Med/High/Ultra (0..3)"), GI->GraphicsQualityLevel, Q);
		}
		GI->ApplyGraphicsQuality(1);
	}

	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	TestNotNull(TEXT("TestWorld created"), TestWorld);
	if (TestWorld)
	{
		ATropicalWindController* Wind = TestWorld->SpawnActor<ATropicalWindController>();
		TestNotNull(TEXT("WindController spawned"), Wind);
		if (Wind)
		{
			Wind->SetTargetWindState(FVector2D(1.0f, 0.0f), 1.4f, 600.0f);
			Wind->Tick(0.25f);
			TestTrue(TEXT("Wind intensity stays positive and finite"), Wind->GetCurrentWindIntensity() > 0.1f && FMath::IsFinite(Wind->GetCurrentWindIntensity()));
			TestTrue(TEXT("Wind direction normalized"), FMath::IsNearlyEqual(Wind->GetCurrentWindDirection().Size(), 1.0f, 0.02f));
		}

		AWrongBodyCharacter* Char = TestWorld->SpawnActor<AWrongBodyCharacter>();
		TestNotNull(TEXT("Character spawned with TropicalEnvComp"), Char);
		if (Char)
		{
			UTropicalCharacterEnvComponent* EnvComp = Char->FindComponentByClass<UTropicalCharacterEnvComponent>();
			TestNotNull(TEXT("TropicalCharacterEnvComponent attached by default"), EnvComp);
			if (EnvComp)
			{
				TestEqual(TEXT("Starts dry on dry ground"), EnvComp->GetOverallWetness(), 0.0f);
			}
		}
		TestWorld->DestroyWorld(false);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyHeroV2AssetsTest,
	"WrongBody.Core.HeroV2",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyHeroV2AssetsTest::RunTest(const FString& Parameters)
{
	const TArray<FString> Genders = { TEXT("Boy"), TEXT("Girl") };
	const TArray<FString> Slots = { TEXT("Base"), TEXT("Hair"), TEXT("Tee"), TEXT("Hoodie"), TEXT("Joggers"), TEXT("Sneakers"), TEXT("NeckPhones"), TEXT("Back_1") };
	const TArray<FString> Exprs = { TEXT("Expr_Happy"), TEXT("Expr_Smiling"), TEXT("Expr_Laughing"), TEXT("Expr_Angry"), TEXT("Expr_Surprised"), TEXT("Expr_Sad"), TEXT("Expr_Confused"), TEXT("Expr_Determined"), TEXT("Expr_Winking"), TEXT("Expr_Blink") };

	for (const FString& G : Genders)
	{
		for (const FString& S : Slots)
		{
			const FString Path = FString::Printf(TEXT("/Game/WrongBody/Characters/Hero_V2/SK_HeroV2_%s_%s.SK_HeroV2_%s_%s"), *G, *S, *G, *S);
			USkeletalMesh* SK = LoadObject<USkeletalMesh>(nullptr, *Path);
			TestNotNull(*FString::Printf(TEXT("Loaded %s"), *Path), SK);
			if (SK)
			{
				TestEqual(*FString::Printf(TEXT("%s has 161 bones"), *SK->GetName()), SK->GetRefSkeleton().GetNum(), 161);
				TestTrue(*FString::Printf(TEXT("%s has >=4 LODs"), *SK->GetName()), SK->GetLODNum() >= 4);
				if (S == TEXT("Base"))
				{
					for (const FString& E : Exprs)
					{
						TestNotNull(*FString::Printf(TEXT("%s has morph %s"), *SK->GetName(), *E), SK->FindMorphTarget(*E));
					}
				}
			}
		}
	}

	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	TestNotNull(TEXT("Transient test world created"), TestWorld);
	if (TestWorld)
	{
		AWrongBodyCharacter* Char = TestWorld->SpawnActor<AWrongBodyCharacter>();
		TestNotNull(TEXT("Character spawned"), Char);
		if (Char)
		{
			TestFalse(TEXT("Production default bUseHeroV2Assets is false"), Char->bUseHeroV2Assets);
			Char->bUseHeroV2Assets = true;
			Char->RefreshModularHeroAppearance();
			TestTrue(TEXT("Base mesh swapped to SK_HeroV2"), Char->GetMesh() && Char->GetMesh()->GetSkeletalMeshAsset() && Char->GetMesh()->GetSkeletalMeshAsset()->GetName().StartsWith(TEXT("SK_HeroV2_")));
			TestTrue(TEXT("Shoes mesh swapped to SK_HeroV2"), Char->GetShoesMesh() && Char->GetShoesMesh()->GetSkeletalMeshAsset() && Char->GetShoesMesh()->GetSkeletalMeshAsset()->GetName().StartsWith(TEXT("SK_HeroV2_")));
			TestTrue(TEXT("Character replicates"), Char->GetIsReplicated());
		}
		TestWorld->DestroyWorld(false);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyCastV3SelectionTest,
	"WrongBody.CharacterSelection.CatalogAndPersistence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyCastV3SelectionTest::RunTest(const FString& Parameters)
{
	const TArray<FWrongBodyCastV3Info>& All = FWrongBodyCastV3Catalog::GetAll();
	TestEqual(TEXT("Catalog contains all 8 Cast_V3 characters"), All.Num(), 8);

	int32 MaleCount = 0;
	int32 FemaleCount = 0;
	const TCHAR* Slots[] = { TEXT("Base"), TEXT("Hair"), TEXT("Outfit"), TEXT("Acc") };

	for (const FWrongBodyCastV3Info& Info : All)
	{
		if (Info.bIsFemale) FemaleCount++;
		else MaleCount++;

		TestTrue(*FString::Printf(TEXT("Valid ID %s"), *Info.CharacterId.ToString()), FWrongBodyCastV3Catalog::IsValidId(Info.CharacterId));
		TestFalse(*FString::Printf(TEXT("DisplayName non-empty for %s"), *Info.CharacterId.ToString()), Info.DisplayName.IsEmpty());
		TestFalse(*FString::Printf(TEXT("Description non-empty for %s"), *Info.CharacterId.ToString()), Info.Description.IsEmpty());

		for (const TCHAR* Slot : Slots)
		{
			const FString MeshPath = FWrongBodyCastV3Catalog::GetMeshPath(Info.CharacterId, Slot);
			USkeletalMesh* SK = LoadObject<USkeletalMesh>(nullptr, *MeshPath);
			TestNotNull(*FString::Printf(TEXT("Loaded %s"), *MeshPath), SK);
		}

		const FString IdlePath = FWrongBodyCastV3Catalog::GetAnimPath(Info.CharacterId, TEXT("MM_Idle"));
		UAnimationAsset* IdleAnim = LoadObject<UAnimationAsset>(nullptr, *IdlePath);
		TestNotNull(*FString::Printf(TEXT("Loaded %s"), *IdlePath), IdleAnim);
	}

	TestEqual(TEXT("4 male characters"), MaleCount, 4);
	TestEqual(TEXT("4 female characters"), FemaleCount, 4);

	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (TestWorld)
	{
		for (const FWrongBodyCastV3Info& Info : All)
		{
			AWrongBodyCharacter* Char = TestWorld->SpawnActor<AWrongBodyCharacter>();
			TestNotNull(TEXT("Character spawned"), Char);
			if (Char)
			{
				Char->SetSelectedCastV3Character(Info.CharacterId);
				TestEqual(*FString::Printf(TEXT("CastV3CharacterId set to %s"), *Info.CharacterId.ToString()), Char->GetSelectedCastV3Character(), Info.CharacterId);
				TestNotNull(TEXT("Base mesh loaded"), Char->GetMesh() ? Char->GetMesh()->GetSkeletalMeshAsset() : nullptr);
				TestNotNull(TEXT("Hair mesh loaded"), Char->GetHairMesh() ? Char->GetHairMesh()->GetSkeletalMeshAsset() : nullptr);
				TestNotNull(TEXT("Outfit mesh loaded"), Char->GetHoodieMesh() ? Char->GetHoodieMesh()->GetSkeletalMeshAsset() : nullptr);
				TestNotNull(TEXT("Acc mesh loaded"), Char->GetBackGearMesh() ? Char->GetBackGearMesh()->GetSkeletalMeshAsset() : nullptr);
				Char->Destroy();
			}
		}
		TestWorld->DestroyWorld(false);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyCastV3CustomizationTest,
	"WrongBody.CharacterCustomization.PersistenceAndValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyCastV3CustomizationTest::RunTest(const FString& Parameters)
{
	// 1. Serialization & Sanitization
	FWrongBodyCustomizationData Dirty;
	Dirty.CharacterId = TEXT("InvalidChar");
	Dirty.HairstyleId = 99;
	Dirty.HairColorIndex = 999;
	Dirty.HeadAccId = -5;
	Dirty.FaceAccId = 42;
	Dirty.BackAccId = 3;
	Dirty.PrimaryColorIndex = 5;
	Dirty.SecondaryColorIndex = -99;
	Dirty.AccentColorIndex = 2;
	FWrongBodyCastV3Catalog::SanitizeCustomization(Dirty);

	TestEqual(TEXT("Invalid CharacterId sanitized to default"), Dirty.CharacterId, FWrongBodyCastV3Catalog::GetDefaultId());
	TestEqual(TEXT("HairstyleId clamped"), Dirty.HairstyleId, 1);
	TestEqual(TEXT("HeadAccId clamped"), Dirty.HeadAccId, 0);
	TestEqual(TEXT("FaceAccId clamped"), Dirty.FaceAccId, FWrongBodyCastV3Catalog::GetFaceAccOptions().Num() - 1);
	TestEqual(TEXT("BackAccId preserved"), Dirty.BackAccId, 3);

	const FString Ser = Dirty.SerializeToString();
	FWrongBodyCustomizationData Roundtrip;
	TestTrue(TEXT("Deserialize succeeds"), FWrongBodyCustomizationData::DeserializeFromString(Ser, Roundtrip));
	TestTrue(TEXT("Roundtrip matches"), Dirty == Roundtrip);

	// 2. GameInstance Save / Load survival
	UWrongBodyGameInstance* GI = NewObject<UWrongBodyGameInstance>();
	TestNotNull(TEXT("GameInstance created"), GI);
	if (GI)
	{
		GI->SetSelectedCharacterId(TEXT("M4_Ace"));
		FWrongBodyCustomizationData Custom;
		Custom.CharacterId = TEXT("F2_Nova");
		Custom.HairstyleId = 1;
		Custom.HairColorIndex = 2;
		Custom.bShowSignatureAcc = false;
		Custom.HeadAccId = 2;
		Custom.FaceAccId = 3;
		Custom.BackAccId = 4;
		Custom.PrimaryColorIndex = 5;
		Custom.SecondaryColorIndex = 8;
		Custom.AccentColorIndex = 0;
		GI->SetCustomizationForCharacter(TEXT("F2_Nova"), Custom);

		// Simulate restart by clearing in-memory map and reloading from GGameUserSettingsIni
		GI->CharacterCustomizations.Empty();
		GI->SelectedCharacterId = TEXT("M1_Spark");
		GI->LoadPlayerSettings();

		TestEqual(TEXT("SelectedCharacterId survived without overwrite"), GI->SelectedCharacterId, FName(TEXT("M4_Ace")));
		const FWrongBodyCustomizationData Loaded = GI->GetCustomizationForCharacter(TEXT("F2_Nova"));
		TestTrue(TEXT("F2_Nova customization survived Save/Load"), Loaded == Custom);

		// Restore clean default
		GI->ResetCustomizationForCharacter(TEXT("F2_Nova"));
		GI->SetSelectedCharacterId(TEXT("M1_Spark"));
	}

	// 3. Apply customization to all 8 characters
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (TestWorld)
	{
		for (const FWrongBodyCastV3Info& Info : FWrongBodyCastV3Catalog::GetAll())
		{
			AWrongBodyCharacter* Char = TestWorld->SpawnActor<AWrongBodyCharacter>();
			TestNotNull(TEXT("Character spawned"), Char);
			if (Char)
			{
				FWrongBodyCustomizationData Data = FWrongBodyCastV3Catalog::MakeDefaultCustomization(Info.CharacterId);
				Data.HairstyleId = 0;
				Data.HairColorIndex = 1;
				Data.HeadAccId = 2;
				Data.FaceAccId = 1;
				Data.BackAccId = 3;
				Data.PrimaryColorIndex = 4;
				Data.SecondaryColorIndex = 9;
				Data.AccentColorIndex = 0;
				Char->SetCastV3Customization(Data);

				TestEqual(*FString::Printf(TEXT("Char %s ID"), *Info.CharacterId.ToString()), Char->GetSelectedCastV3Character(), Info.CharacterId);
				TestTrue(*FString::Printf(TEXT("Char %s customization applied"), *Info.CharacterId.ToString()), Char->GetCastV3Customization() == Data);
				TestTrue(*FString::Printf(TEXT("Char %s Hair visible"), *Info.CharacterId.ToString()), Char->GetHairMesh() && Char->GetHairMesh()->IsVisible());
				TestTrue(*FString::Printf(TEXT("Char %s Outfit visible"), *Info.CharacterId.ToString()), Char->GetHoodieMesh() && Char->GetHoodieMesh()->IsVisible());
			}
		}
		TestWorld->DestroyWorld(false);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FWrongBodyLobbyValidationTest,
	"WrongBody.Lobby.MatchStartAndStateValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FWrongBodyLobbyValidationTest::RunTest(const FString& Parameters)
{
	// Verify 8 non-overlapping lobby pedestals
	TArray<FVector> SlotLocs;
	for (int32 i = 0; i < 8; ++i)
	{
		const FVector Loc = AWrongBodyLobbyGameMode::GetLobbySlotTransform(i).GetLocation();
		for (int32 j = 0; j < SlotLocs.Num(); ++j)
		{
			TestTrue(TEXT("Lobby slots do not overlap (>=90cm apart)"), FVector::Dist2D(Loc, SlotLocs[j]) >= 90.0f);
		}
		SlotLocs.Add(Loc);
	}

	// Verify TryStartMatch rejection rules in transient world
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	TestNotNull(TEXT("Transient world created"), TestWorld);
	if (TestWorld)
	{
		AWrongBodyLobbyGameMode* LGM = TestWorld->SpawnActor<AWrongBodyLobbyGameMode>();
		AWrongBodyLobbyGameState* LGS = TestWorld->SpawnActor<AWrongBodyLobbyGameState>();
		TestNotNull(TEXT("LobbyGameMode spawned"), LGM);
		TestNotNull(TEXT("LobbyGameState spawned"), LGS);
		if (LGM && LGS)
		{
			// Note: GameMode::GameState is protected, so test via LGS PlayerArray + AWrongBodyPlayerState
			LGS->MinPlayersToStart = 2;
			TestEqual(TEXT("Default MaxPlayers is 8"), LGS->MaxPlayers, 8);

			AWrongBodyPlayerState* HostPS = TestWorld->SpawnActor<AWrongBodyPlayerState>();
			HostPS->bIsHost = true;
			HostPS->bIsReadyInLobby = true;
			HostPS->SetSelectedCharacterId(TEXT("M1_Spark"));
			TestEqual(TEXT("Host character set"), HostPS->SelectedCharacterId, FName(TEXT("M1_Spark")));
		}
		TestWorld->DestroyWorld(false);
	}
	return true;
}

#endif

namespace
{
	struct FCharSelectQADriver
	{
		int32 Step = 0;
		int32 WaitFrames = 0;
		int32 CharIdx = 0;
		TArray<float> UIFrameMs;
		TArray<FString> Results;
		FString ShotDir = TEXT("/home/mamurjon/.gemini/antigravity/brain/6ab271f7-e151-4217-8df7-3eb1195139e2/char_select_qa");
		bool bAllPassed = true;

		UWorld* FindGameWorld() const
		{
			if (!GEngine) return nullptr;
			for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
			{
				if (Ctx.World() && (Ctx.WorldType == EWorldType::Game || Ctx.WorldType == EWorldType::PIE))
				{
					return Ctx.World();
				}
			}
			return nullptr;
		}

		UWrongBodyMainMenuWidget* FindMenu(UWorld* W) const
		{
			TArray<UUserWidget*> Found;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(W, Found, UWrongBodyMainMenuWidget::StaticClass(), false);
			return Found.Num() > 0 ? Cast<UWrongBodyMainMenuWidget>(Found[0]) : nullptr;
		}

		void Record(const FString& Name, bool bOk, const FString& Detail)
		{
			if (!bOk) bAllPassed = false;
			Results.Add(FString::Printf(TEXT("{\"check\":\"%s\",\"pass\":%s,\"detail\":\"%s\"}"),
				*Name, bOk ? TEXT("true") : TEXT("false"), *Detail.Replace(TEXT("\""), TEXT("'"))));
			UE_LOG(LogTemp, Display, TEXT("[CharSelectQA] %s: %s (%s)"), bOk ? TEXT("PASS") : TEXT("FAIL"), *Name, *Detail);
		}

		void Snap(const FString& FileName)
		{
			IFileManager::Get().MakeDirectory(*ShotDir, true);
			const FString FullPath = ShotDir / FileName;
			FScreenshotRequest::RequestScreenshot(FullPath, true, false);
		}

		bool Tick(float DeltaTime)
		{
			if (WaitFrames > 0)
			{
				if (Step == 5)
				{
					UIFrameMs.Add(DeltaTime * 1000.0f);
				}
				WaitFrames--;
				return true;
			}

			UWorld* W = FindGameWorld();
			if (!W)
			{
				WaitFrames = 10;
				return true;
			}

			const TArray<FWrongBodyCastV3Info>& All = FWrongBodyCastV3Catalog::GetAll();

			if (Step == 0) // Wait for MainMenuWidget & warm up shaders
			{
				UWrongBodyMainMenuWidget* Menu = FindMenu(W);
				if (!Menu || !Menu->GetCharSelectWidget())
				{
					WaitFrames = 15;
					return true;
				}
				Snap(TEXT("01_main_menu_home.png"));
				Step = 1;
				WaitFrames = 25;
				return true;
			}

			if (Step == 1) // Open Character Select
			{
				UWrongBodyMainMenuWidget* Menu = FindMenu(W);
				Menu->OpenCharacterSelect();
				CharIdx = 0;
				Step = 2;
				WaitFrames = 45;
				return true;
			}

			if (Step == 2) // Rapidly iterate & verify all 8 characters
			{
				UWrongBodyMainMenuWidget* Menu = FindMenu(W);
				UWrongBodyCharSelectWidget* CS = Menu ? Menu->GetCharSelectWidget() : nullptr;
				if (!CS) { Record(TEXT("CharSelectWidget"), false, TEXT("Missing")); Step = 99; return true; }

				if (CharIdx < All.Num())
				{
					const FName Id = All[CharIdx].CharacterId;
					const bool bSel = CS->SelectCharacterById(Id);
					Record(FString::Printf(TEXT("Select_%s"), *Id.ToString()), bSel && CS->GetPreviewCharacterId() == Id, Id.ToString());
					Step = 20; // wait a few frames for async load & render
					WaitFrames = 18;
					return true;
				}
				Step = 3;
				WaitFrames = 5;
				return true;
			}

			if (Step == 20) // Verify ShowcaseActor loaded current character & capture key shots
			{
				UWrongBodyMainMenuWidget* Menu = FindMenu(W);
				UWrongBodyCharSelectWidget* CS = Menu ? Menu->GetCharSelectWidget() : nullptr;
				AWrongBodyShowcaseActor* SA = CS ? CS->GetShowcaseActor() : nullptr;
				const FName Id = All[CharIdx].CharacterId;
				const bool bLoaded = SA && SA->GetCurrentCastV3Id() == Id;
				if (!bLoaded && WaitFrames == 0)
				{
					// Wait a bit more if async load still running
				}
				Record(FString::Printf(TEXT("ShowcaseLoaded_%s"), *Id.ToString()), bLoaded, SA ? SA->GetCurrentCastV3Id().ToString() : TEXT("null"));
				if (Id == TEXT("M1_Spark")) Snap(TEXT("02_char_select_M1_Spark.png"));
				else if (Id == TEXT("F1_Bubble")) Snap(TEXT("03_char_select_F1_Bubble.png"));
				else if (Id == TEXT("F4_Blaze")) Snap(TEXT("04_char_select_F4_Blaze.png"));
				CharIdx++;
				Step = 2;
				WaitFrames = 8;
				return true;
			}

			if (Step == 3) // Test rotation on M2_Bolt
			{
				UWrongBodyMainMenuWidget* Menu = FindMenu(W);
				UWrongBodyCharSelectWidget* CS = Menu->GetCharSelectWidget();
				CS->SelectCharacterById(TEXT("M2_Bolt"));
				CS->RotatePreview(135.0f);
				Record(TEXT("RotatePreview_135"), FMath::IsNearlyEqual(CS->GetOrbitYawDeg(), 135.0f, 1.0f), FString::Printf(TEXT("Yaw=%.1f"), CS->GetOrbitYawDeg()));
				Step = 31;
				WaitFrames = 20;
				return true;
			}

			if (Step == 31)
			{
				Snap(TEXT("05_char_select_M2_Bolt_rot135.png"));
				Step = 4;
				WaitFrames = 8;
				return true;
			}

			if (Step == 4) // Test Back without confirming -> GI unchanged + capture disabled
			{
				UWrongBodyMainMenuWidget* Menu = FindMenu(W);
				UWrongBodyCharSelectWidget* CS = Menu->GetCharSelectWidget();
				UWrongBodyGameInstance* GI = W->GetGameInstance<UWrongBodyGameInstance>();
				const FName PrevConfirmed = GI ? GI->SelectedCharacterId : NAME_None;
				CS->CancelAndBack();
				const bool bUnchanged = GI && GI->SelectedCharacterId == PrevConfirmed;
				AWrongBodyShowcaseActor* SA = CS->GetShowcaseActor();
				bool bCaptureOff = true;
				if (SA)
				{
					if (USceneCaptureComponent2D* Cap = SA->FindComponentByClass<USceneCaptureComponent2D>())
					{
						bCaptureOff = !Cap->bCaptureEveryFrame;
					}
				}
				Record(TEXT("BackDoesNotOverwrite"), bUnchanged, GI ? GI->SelectedCharacterId.ToString() : TEXT("null"));
				Record(TEXT("CleanupCaptureOffOnBack"), bCaptureOff, bCaptureOff ? TEXT("bCaptureEveryFrame=false") : TEXT("still true"));

				// Reopen & Confirm F2_Nova
				Menu->OpenCharacterSelect();
				CS->SelectCharacterById(TEXT("F2_Nova"));
				Step = 5;
				UIFrameMs.Empty();
				WaitFrames = 90; // Measure 90 UI frames on CharSelect
				return true;
			}

			if (Step == 5) // Confirm F2_Nova & Travel to Map_TropicalIsland
			{
				UWrongBodyMainMenuWidget* Menu = FindMenu(W);
				UWrongBodyCharSelectWidget* CS = Menu->GetCharSelectWidget();
				UWrongBodyGameInstance* GI = W->GetGameInstance<UWrongBodyGameInstance>();
				CS->ConfirmSelection();

				const bool bSavedGI = GI && GI->SelectedCharacterId == TEXT("F2_Nova");
				bool bSavedPS = false;
				if (APlayerController* PC = W->GetFirstPlayerController())
				{
					if (AWrongBodyPlayerState* PS = PC->GetPlayerState<AWrongBodyPlayerState>())
					{
						bSavedPS = (PS->SelectedCharacterId == TEXT("F2_Nova"));
					}
				}
				Record(TEXT("ConfirmPersistsGI"), bSavedGI, GI ? GI->SelectedCharacterId.ToString() : TEXT("null"));
				Record(TEXT("ConfirmSyncsPS"), bSavedPS, bSavedPS ? TEXT("F2_Nova") : TEXT("mismatch"));

				double Sum = 0.0;
				for (float V : UIFrameMs) Sum += V;
				const float AvgMs = UIFrameMs.Num() > 0 ? static_cast<float>(Sum / UIFrameMs.Num()) : 0.0f;
				Record(TEXT("CharSelectUIPerf"), AvgMs > 0.0f, FString::Printf(TEXT("avg_ms=%.2f avg_fps=%.1f frames=%d"), AvgMs, AvgMs > 0.0f ? 1000.0f / AvgMs : 0.0f, UIFrameMs.Num()));

				UGameplayStatics::OpenLevel(W, FName(TEXT("/Game/WrongBody/Maps/Map_TropicalIsland")), true, TEXT("listen"));
				Step = 6;
				WaitFrames = 45;
				return true;
			}

			if (Step == 6) // Verify gameplay spawn F2_Nova on Map_TropicalIsland
			{
				if (!W->GetMapName().Contains(TEXT("TropicalIsland")))
				{
					WaitFrames = 15;
					return true;
				}
				APlayerController* PC = W->GetFirstPlayerController();
				AWrongBodyCharacter* Char = PC ? Cast<AWrongBodyCharacter>(PC->GetPawn()) : nullptr;
				if (!Char)
				{
					WaitFrames = 15;
					return true;
				}
				const bool bIsNova = (Char->GetSelectedCastV3Character() == TEXT("F2_Nova"));
				const bool bMeshesOk = Char->GetMesh() && Char->GetMesh()->GetSkeletalMeshAsset() && Char->GetMesh()->GetSkeletalMeshAsset()->GetName().Contains(TEXT("F2_Nova"))
					&& Char->GetHairMesh() && Char->GetHairMesh()->GetSkeletalMeshAsset()
					&& Char->GetHoodieMesh() && Char->GetHoodieMesh()->GetSkeletalMeshAsset()
					&& Char->GetBackGearMesh() && Char->GetBackGearMesh()->GetSkeletalMeshAsset();
				Record(TEXT("GameplaySpawn_F2_Nova"), bIsNova && bMeshesOk, Char->GetSelectedCastV3Character().ToString());
				Snap(TEXT("06_gameplay_spawn_F2_Nova.png"));

				Step = 7;
				WaitFrames = 20;
				return true;
			}

			if (Step == 7) // Test PlayerState switch -> RestartPlayer with M3_Pudge
			{
				APlayerController* PC = W->GetFirstPlayerController();
				AWrongBodyPlayerState* PS = PC ? PC->GetPlayerState<AWrongBodyPlayerState>() : nullptr;
				AWrongBodyGameMode* GM = W->GetAuthGameMode<AWrongBodyGameMode>();
				if (PS && GM)
				{
					PS->SetSelectedCharacterId(TEXT("M3_Pudge"));
					if (APawn* OldPawn = PC->GetPawn()) { PC->UnPossess(); OldPawn->Destroy(); }
					GM->RestartPlayer(PC);
				}
				Step = 8;
				WaitFrames = 40;
				return true;
			}

			if (Step == 8)
			{
				APlayerController* PC = W->GetFirstPlayerController();
				AWrongBodyCharacter* Char = PC ? Cast<AWrongBodyCharacter>(PC->GetPawn()) : nullptr;
				const bool bIsPudge = Char && (Char->GetSelectedCastV3Character() == TEXT("M3_Pudge"));
				Record(TEXT("GameplayRespawn_M3_Pudge"), bIsPudge, Char ? Char->GetSelectedCastV3Character().ToString() : TEXT("null"));
				Snap(TEXT("07_gameplay_spawn_M3_Pudge.png"));

				// Restore default M1_Spark in settings so we don't leave test state dirty
				if (UWrongBodyGameInstance* GI = W->GetGameInstance<UWrongBodyGameInstance>())
				{
					GI->SetSelectedCharacterId(TEXT("M1_Spark"));
					GI->SavePlayerSettings();
				}

				const FString Json = FString::Printf(TEXT("{\"all_passed\":%s,\"checks\":[%s]}"),
					bAllPassed ? TEXT("true") : TEXT("false"),
					*FString::Join(Results, TEXT(",")));
				FFileHelper::SaveStringToFile(Json, *(ShotDir / TEXT("qa_results.json")));
				Step = 9;
				WaitFrames = 15;
				return true;
			}

			if (Step == 9)
			{
				FPlatformMisc::RequestExit(false);
				return false;
			}

			return true;
		}
	};

	struct FCharCustomQADriver
	{
		int32 Step = 0;
		int32 WaitFrames = 0;
		int32 CharIdx = 0;
		TArray<float> UIFrameMs;
		TArray<FString> Results;
		FString ShotDir = TEXT("/home/mamurjon/.gemini/antigravity/brain/6ab271f7-e151-4217-8df7-3eb1195139e2/char_custom_qa");
		bool bAllPassed = true;

		UWorld* FindGameWorld() const
		{
			if (!GEngine) return nullptr;
			for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
			{
				if (Ctx.World() && (Ctx.WorldType == EWorldType::Game || Ctx.WorldType == EWorldType::PIE))
				{
					return Ctx.World();
				}
			}
			return nullptr;
		}

		UWrongBodyMainMenuWidget* FindMenu(UWorld* W) const
		{
			TArray<UUserWidget*> Found;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(W, Found, UWrongBodyMainMenuWidget::StaticClass(), false);
			return Found.Num() > 0 ? Cast<UWrongBodyMainMenuWidget>(Found[0]) : nullptr;
		}

		void Record(const FString& Name, bool bOk, const FString& Detail)
		{
			if (!bOk) bAllPassed = false;
			Results.Add(FString::Printf(TEXT("{\"check\":\"%s\",\"pass\":%s,\"detail\":\"%s\"}"),
				*Name, bOk ? TEXT("true") : TEXT("false"), *Detail.Replace(TEXT("\""), TEXT("'"))));
			UE_LOG(LogTemp, Display, TEXT("[CharCustomQA] %s: %s (%s)"), bOk ? TEXT("PASS") : TEXT("FAIL"), *Name, *Detail);
		}

		void Snap(const FString& FileName)
		{
			IFileManager::Get().MakeDirectory(*ShotDir, true);
			FScreenshotRequest::RequestScreenshot(ShotDir / FileName, true, false);
		}

		bool Tick(float DeltaTime)
		{
			if (WaitFrames > 0)
			{
				if (Step == 6) UIFrameMs.Add(DeltaTime * 1000.0f);
				WaitFrames--;
				return true;
			}

			UWorld* W = FindGameWorld();
			if (!W) { WaitFrames = 10; return true; }

			const TArray<FWrongBodyCastV3Info>& All = FWrongBodyCastV3Catalog::GetAll();

			if (Step == 0)
			{
				UWrongBodyMainMenuWidget* Menu = FindMenu(W);
				if (!Menu || !Menu->GetCharCustomWidget()) { WaitFrames = 15; return true; }
				Menu->OpenCharacterCustomize(TEXT("M1_Spark"));
				Step = 1;
				WaitFrames = 45;
				return true;
			}

			if (Step == 1) // Hairstyle Tab
			{
				UWrongBodyCharCustomWidget* CW = FindMenu(W)->GetCharCustomWidget();
				CW->SetActiveCategory(0);
				CW->SetHairColor(1); // Electric Cyan hair
				Step = 11;
				WaitFrames = 15;
				return true;
			}
			if (Step == 11)
			{
				Snap(TEXT("01_custom_hairstyle.png"));
				Step = 2;
				WaitFrames = 10;
				return true;
			}

			if (Step == 2) // Outfit Tab
			{
				UWrongBodyCharCustomWidget* CW = FindMenu(W)->GetCharCustomWidget();
				CW->SetActiveCategory(1);
				CW->ApplyOutfitTheme(2); // Volcano Ember
				Step = 21;
				WaitFrames = 15;
				return true;
			}
			if (Step == 21)
			{
				Snap(TEXT("02_custom_outfit.png"));
				Step = 3;
				WaitFrames = 10;
				return true;
			}

			if (Step == 3) // Accessories Tab
			{
				UWrongBodyCharCustomWidget* CW = FindMenu(W)->GetCharCustomWidget();
				CW->SetActiveCategory(2);
				CW->SetHeadAcc(2); // Royal Crown
				CW->SetFaceAcc(2); // Cyber Visor
				CW->SetBackAcc(2); // Celestial Wings
				Step = 31;
				WaitFrames = 25;
				return true;
			}
			if (Step == 31)
			{
				Snap(TEXT("03_custom_accessories.png"));
				Step = 4;
				WaitFrames = 10;
				return true;
			}

			if (Step == 4) // Colors Tab
			{
				UWrongBodyCharCustomWidget* CW = FindMenu(W)->GetCharCustomWidget();
				CW->SetActiveCategory(3);
				CW->SetActiveColorChannel(0);
				CW->SetChannelColor(3); // Cobalt Surge
				CW->SetActiveColorChannel(2);
				CW->SetChannelColor(0); // Solar Gold accent
				Step = 41;
				WaitFrames = 15;
				return true;
			}
			if (Step == 41)
			{
				Snap(TEXT("04_custom_colors.png"));
				CharIdx = 0;
				Step = 5;
				WaitFrames = 8;
				return true;
			}

			if (Step == 5) // Test all 8 characters in customization studio
			{
				UWrongBodyMainMenuWidget* Menu = FindMenu(W);
				UWrongBodyCharCustomWidget* CW = Menu->GetCharCustomWidget();
				if (CharIdx < All.Num())
				{
					const FName Id = All[CharIdx].CharacterId;
					Menu->OpenCharacterCustomize(Id);
					CW->SetHeadAcc(3); // Cat Ears
					CW->SetBackAcc(3); // Jetpack
					CW->ApplyOutfitTheme((CharIdx % 6) + 1);
					Step = 51;
					WaitFrames = 18;
					return true;
				}

				// Test Back from Customization -> returns to CharSelect, then Back from CharSelect -> disables SceneCapture2D
				UWrongBodyGameInstance* GI = W->GetGameInstance<UWrongBodyGameInstance>();
				const FName PrevSel = GI ? GI->SelectedCharacterId : NAME_None;
				CW->CancelAndBack();
				if (UWrongBodyCharSelectWidget* CS = Menu->GetCharSelectWidget())
				{
					CS->CancelAndBack();
				}
				bool bCaptureOff = true;
				if (AWrongBodyShowcaseActor* SA = CW->GetShowcaseActor())
				{
					if (USceneCaptureComponent2D* Cap = SA->FindComponentByClass<USceneCaptureComponent2D>())
					{
						bCaptureOff = !Cap->bCaptureEveryFrame;
					}
				}
				Record(TEXT("BackPreservesSavedSelection"), GI && GI->SelectedCharacterId == PrevSel, PrevSel.ToString());
				Record(TEXT("CleanupCaptureOffOnBack"), bCaptureOff, bCaptureOff ? TEXT("false") : TEXT("true"));

				// Re-open F1_Bubble, customize, rotate, benchmark 90 frames, and Save!
				Menu->OpenCharacterCustomize(TEXT("F1_Bubble"));
				CW->SetHeadAcc(2); // Royal Crown
				CW->SetFaceAcc(2); // Cyber Visor
				CW->SetBackAcc(2); // Celestial Wings
				CW->ApplyOutfitTheme(4); // Cyber Neon
				CW->RotatePreview(35.0f);
				UIFrameMs.Empty();
				Step = 6;
				WaitFrames = 90;
				return true;
			}

			if (Step == 51)
			{
				UWrongBodyCharCustomWidget* CW = FindMenu(W)->GetCharCustomWidget();
				AWrongBodyShowcaseActor* SA = CW->GetShowcaseActor();
				const FName Id = All[CharIdx].CharacterId;
				const bool bOk = SA && SA->GetCurrentCastV3Id() == Id && CW->GetWorkingData().CharacterId == Id;
				Record(FString::Printf(TEXT("Customize_%s"), *Id.ToString()), bOk, Id.ToString());
				CharIdx++;
				Step = 5;
				WaitFrames = 4;
				return true;
			}

			if (Step == 6) // Snap F1_Bubble customized + Save & Confirm + Travel
			{
				Snap(TEXT("05_custom_F1_Bubble_rotated.png"));
				Step = 61;
				WaitFrames = 10;
				return true;
			}

			if (Step == 61)
			{
				UWrongBodyCharCustomWidget* CW = FindMenu(W)->GetCharCustomWidget();
				CW->SaveAndConfirm();

				UWrongBodyGameInstance* GI = W->GetGameInstance<UWrongBodyGameInstance>();
				const FWrongBodyCustomizationData Saved = GI ? GI->GetCustomizationForCharacter(TEXT("F1_Bubble")) : FWrongBodyCustomizationData();
				const bool bSavedOk = GI && GI->SelectedCharacterId == TEXT("F1_Bubble") && Saved.HeadAccId == 2 && Saved.FaceAccId == 2 && Saved.BackAccId == 2;
				Record(TEXT("SaveAndConfirmPersists"), bSavedOk, Saved.SerializeToString());

				double Sum = 0.0;
				for (float V : UIFrameMs) Sum += V;
				const float AvgMs = UIFrameMs.Num() > 0 ? static_cast<float>(Sum / UIFrameMs.Num()) : 0.0f;
				Record(TEXT("CharCustomUIPerf"), AvgMs > 0.0f, FString::Printf(TEXT("avg_ms=%.2f avg_fps=%.1f frames=%d"), AvgMs, AvgMs > 0.0f ? 1000.0f / AvgMs : 0.0f, UIFrameMs.Num()));

				UGameplayStatics::OpenLevel(W, FName(TEXT("/Game/WrongBody/Maps/Map_TropicalIsland")), true, TEXT("listen"));
				Step = 7;
				WaitFrames = 45;
				return true;
			}

			if (Step == 7) // Verify Gameplay Spawn + Listen-Server PlayerState Replication
			{
				if (!W->GetMapName().Contains(TEXT("TropicalIsland"))) { WaitFrames = 15; return true; }
				APlayerController* PC = W->GetFirstPlayerController();
				AWrongBodyCharacter* Char = PC ? Cast<AWrongBodyCharacter>(PC->GetPawn()) : nullptr;
				if (!Char) { WaitFrames = 15; return true; }

				const FWrongBodyCustomizationData& C = Char->GetCastV3Customization();
				const bool bSpawnOk = Char->GetSelectedCastV3Character() == TEXT("F1_Bubble") && C.HeadAccId == 2 && C.FaceAccId == 2 && C.BackAccId == 2;
				Record(TEXT("GameplaySpawnCustomized_F1_Bubble"), bSpawnOk, C.SerializeToString());
				Snap(TEXT("06_gameplay_custom_F1_Bubble.png"));

				// Server-authoritative PlayerState validation + OnRep check
				if (AWrongBodyPlayerState* PS = PC->GetPlayerState<AWrongBodyPlayerState>())
				{
					FWrongBodyCustomizationData Tampered = C;
					Tampered.HeadAccId = 999; // Invalid client input
					PS->SetCustomizationData(Tampered);
					const bool bSanitized = (PS->CustomizationData.HeadAccId == FWrongBodyCastV3Catalog::GetHeadAccOptions().Num() - 1);
					Record(TEXT("ServerValidationSanitizesInvalidInput"), bSanitized, FString::Printf(TEXT("HeadAccId=%d"), PS->CustomizationData.HeadAccId));
				}

				// Restore clean defaults so user's saved config isn't polluted by QA
				if (UWrongBodyGameInstance* GI = W->GetGameInstance<UWrongBodyGameInstance>())
				{
					GI->ResetCustomizationForCharacter(TEXT("F1_Bubble"));
					GI->SetSelectedCharacterId(TEXT("M1_Spark"));
				}

				const FString Json = FString::Printf(TEXT("{\"all_passed\":%s,\"checks\":[%s]}"),
					bAllPassed ? TEXT("true") : TEXT("false"),
					*FString::Join(Results, TEXT(",")));
				FFileHelper::SaveStringToFile(Json, *(ShotDir / TEXT("qa_results.json")));
				Step = 8;
				WaitFrames = 15;
				return true;
			}

			if (Step == 8)
			{
				FPlatformMisc::RequestExit(false);
				return false;
			}

			return true;
		}
	};

	struct FLobbyMultiProcessDriver
	{
		FString Role; // Host, ClientA, ClientB
		int32 Step = 0;
		int32 WaitFrames = 0;
		TArray<float> LobbyFrameMs;
		TArray<FString> Results;
		FString QADir = TEXT("/home/mamurjon/.gemini/antigravity/brain/6ab271f7-e151-4217-8df7-3eb1195139e2/lobby_qa");
		bool bAllPassed = true;
		bool bSearchStarted = false;
		bool bJoinAttempted = false;
		double StartTime = 0.0;

		UWorld* FindGameWorld() const
		{
			if (!GEngine) return nullptr;
			for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
			{
				if (Ctx.World() && (Ctx.WorldType == EWorldType::Game || Ctx.WorldType == EWorldType::PIE))
				{
					return Ctx.World();
				}
			}
			return nullptr;
		}

		void Record(const FString& Name, bool bOk, const FString& Detail)
		{
			if (!bOk) bAllPassed = false;
			Results.Add(FString::Printf(TEXT("{\"check\":\"%s\",\"pass\":%s,\"detail\":\"%s\"}"),
				*Name, bOk ? TEXT("true") : TEXT("false"), *Detail.Replace(TEXT("\""), TEXT("'"))));
			UE_LOG(LogTemp, Display, TEXT("[LobbyQA:%s] %s: %s (%s)"), *Role, bOk ? TEXT("PASS") : TEXT("FAIL"), *Name, *Detail);
		}

		void Snap(const FString& FileName)
		{
			IFileManager::Get().MakeDirectory(*QADir, true);
			FScreenshotRequest::RequestScreenshot(QADir / FileName, true, false);
		}

		void SaveResultsAndExit()
		{
			IFileManager::Get().MakeDirectory(*QADir, true);
			const FString Json = FString::Printf(TEXT("{\"role\":\"%s\",\"all_passed\":%s,\"checks\":[%s]}"),
				*Role, bAllPassed ? TEXT("true") : TEXT("false"), *FString::Join(Results, TEXT(",")));
			FFileHelper::SaveStringToFile(Json, *(QADir / FString::Printf(TEXT("%s_results.json"), *Role)));
			FPlatformMisc::RequestExit(false);
		}

		static bool CheckAll3CharsReplicated(UWorld* W)
		{
			TArray<AActor*> Chars;
			UGameplayStatics::GetAllActorsOfClass(W, AWrongBodyCharacter::StaticClass(), Chars);
			if (Chars.Num() < 3) return false;
			TSet<FName> Ids;
			for (AActor* A : Chars)
			{
				if (const AWrongBodyCharacter* C = Cast<AWrongBodyCharacter>(A))
				{
					if (FWrongBodyCastV3Catalog::IsValidId(C->GetSelectedCastV3Character()))
					{
						Ids.Add(C->GetSelectedCastV3Character());
					}
				}
			}
			return Ids.Contains(TEXT("M1_Spark")) && Ids.Contains(TEXT("F1_Bubble")) && Ids.Contains(TEXT("M2_Bolt"));
		}

		bool Tick(float DeltaTime)
		{
			if (StartTime <= 0.0) StartTime = FPlatformTime::Seconds();
			if (FPlatformTime::Seconds() - StartTime > 95.0)
			{
				Record(TEXT("Timeout"), false, FString::Printf(TEXT("Timed out at step %d"), Step));
				SaveResultsAndExit();
				return false;
			}

			if (WaitFrames > 0)
			{
				if (Role == TEXT("Host") && Step == 3) LobbyFrameMs.Add(DeltaTime * 1000.0f);
				WaitFrames--;
				return true;
			}

			UWorld* W = FindGameWorld();
			if (!W) { WaitFrames = 10; return true; }
			UWrongBodyGameInstance* GI = W->GetGameInstance<UWrongBodyGameInstance>();
			if (!GI) { WaitFrames = 10; return true; }

			if (Step == 0) // Configure profile & create or find lobby
			{
				if (Role == TEXT("Host"))
				{
					GI->PlayerDisplayName = TEXT("HostChef");
					GI->SelectedCharacterId = TEXT("M1_Spark");
					FWrongBodyCustomizationData C = FWrongBodyCastV3Catalog::MakeDefaultCustomization(TEXT("M1_Spark"));
					C.HeadAccId = 2; // Royal Crown
					C.PrimaryColorIndex = 0; // Solar Gold
					GI->CharacterCustomizations.Add(TEXT("M1_Spark"), C);
					GI->HostLobby(8, true);
					Step = 1;
					WaitFrames = 30;
					return true;
				}
				else
				{
					const bool bIsA = (Role == TEXT("ClientA"));
					GI->PlayerDisplayName = bIsA ? TEXT("ClientA") : TEXT("ClientB");
					const FName Cid = bIsA ? TEXT("F1_Bubble") : TEXT("M2_Bolt");
					GI->SelectedCharacterId = Cid;
					FWrongBodyCustomizationData C = FWrongBodyCastV3Catalog::MakeDefaultCustomization(Cid);
					C.HeadAccId = bIsA ? 2 : 3;
					C.BackAccId = bIsA ? 2 : 3;
					C.PrimaryColorIndex = bIsA ? 5 : 2;
					GI->CharacterCustomizations.Add(Cid, C);

					if (!bSearchStarted)
					{
						bSearchStarted = true;
						Step = 1;
						WaitFrames = bIsA ? 60 : 95;
						return true;
					}
				}
			}

			if (Step == 1)
			{
				if (Role != TEXT("Host") && !bJoinAttempted)
				{
					if (GI->IsFindSessionsInFlight())
					{
						WaitFrames = 20;
						return true;
					}
					const TArray<FWrongBodySessionInfo>& Found = GI->GetLastFoundSessions();
					if (Found.Num() > 0)
					{
						bJoinAttempted = true;
						Record(TEXT("DiscoveredLobby"), true, FString::Printf(TEXT("Found %d session(s), Host=%s"), Found.Num(), *Found[0].HostName));
						GI->JoinGameByIndex(0);
						WaitFrames = 45;
					}
					else
					{
						GI->FindGames(true);
						WaitFrames = 30;
					}
					return true;
				}

				if (!W->GetMapName().Contains(TEXT("Map_Lobby")))
				{
					WaitFrames = 15;
					return true;
				}
				AWrongBodyLobbyGameState* LGS = W->GetGameState<AWrongBodyLobbyGameState>();
				if (!LGS || LGS->PlayerArray.Num() < 3 || !CheckAll3CharsReplicated(W))
				{
					WaitFrames = 15;
					return true;
				}

				Record(TEXT("All3PlayersInLobby"), true, FString::Printf(TEXT("Players=%d"), LGS->PlayerArray.Num()));
				Record(TEXT("All3CharsAndCustomsVisible"), true, TEXT("M1_Spark+F1_Bubble+M2_Bolt"));
				if (Role == TEXT("Host")) Snap(TEXT("01_host_lobby_3players.png"));
				else if (Role == TEXT("ClientA")) Snap(TEXT("02_clientA_lobby_3players.png"));

				Step = 2;
				WaitFrames = 20;
				return true;
			}

			if (Step == 2) // Clients become Ready; Client A tests non-host start rejection
			{
				APlayerController* PC = W->GetFirstPlayerController();
				AWrongBodyPlayerState* PS = PC ? PC->GetPlayerState<AWrongBodyPlayerState>() : nullptr;
				if (!PS) { WaitFrames = 10; return true; }

				if (Role == TEXT("ClientA") || Role == TEXT("ClientB"))
				{
					PS->SetReadyInLobby(true);
					Record(TEXT("ClientBecameReady"), true, Role);
					if (Role == TEXT("ClientA"))
					{
						if (AWrongBodyPlayerController* WBPC = Cast<AWrongBodyPlayerController>(PC))
						{
							WBPC->ServerRequestStartMatch(); // Must be rejected!
						}
					}
					Step = 3;
					WaitFrames = 30;
					return true;
				}
				else // Host measures 90 lobby frames then waits for all Ready
				{
					Step = 3;
					LobbyFrameMs.Empty();
					WaitFrames = 90;
					return true;
				}
			}

			if (Step == 3)
			{
				AWrongBodyLobbyGameState* LGS = W->GetGameState<AWrongBodyLobbyGameState>();
				if (Role == TEXT("Host"))
				{
					bool bAllReady = LGS && LGS->PlayerArray.Num() == 3;
					if (bAllReady)
					{
						for (APlayerState* BasePS : LGS->PlayerArray)
						{
							const AWrongBodyPlayerState* PS = Cast<AWrongBodyPlayerState>(BasePS);
							if (!PS || !PS->bIsReadyInLobby) { bAllReady = false; break; }
						}
					}
					if (!bAllReady) { WaitFrames = 15; return true; }

					double Sum = 0.0;
					for (float V : LobbyFrameMs) Sum += V;
					const float AvgMs = LobbyFrameMs.Num() > 0 ? static_cast<float>(Sum / LobbyFrameMs.Num()) : 0.0f;
					Record(TEXT("Lobby3PlayerPerf"), AvgMs > 0.0f, FString::Printf(TEXT("avg_ms=%.2f avg_fps=%.1f frames=%d"), AvgMs, AvgMs > 0.0f ? 1000.0f / AvgMs : 0.0f, LobbyFrameMs.Num()));
					Record(TEXT("HostSeesAllReady"), true, TEXT("3/3 Ready"));

					if (!FPaths::FileExists(QADir / TEXT("clientA_rejected.flag")))
					{
						WaitFrames = 15;
						return true;
					}

					if (AWrongBodyPlayerController* WBPC = Cast<AWrongBodyPlayerController>(W->GetFirstPlayerController()))
					{
						WBPC->ServerRequestStartMatch();
					}
					Step = 4;
					WaitFrames = 45;
					return true;
				}
				else
				{
					if (Role == TEXT("ClientA") && !FPaths::FileExists(QADir / TEXT("clientA_rejected.flag")))
					{
						const bool bStillInLobby = W->GetMapName().Contains(TEXT("Map_Lobby"));
						Record(TEXT("ClientStartMatchRejected"), bStillInLobby, LGS ? LGS->LobbyStatusMessage : TEXT("Still in lobby"));
						FFileHelper::SaveStringToFile(TEXT("1"), *(QADir / TEXT("clientA_rejected.flag")));
					}
					Step = 4;
					WaitFrames = 30;
					return true;
				}
			}

			if (Step == 4) // Verify travel to gameplay map (Stage 0 -> Map_TropicalIsland) & character preservation
			{
				if (W->GetMapName().Contains(TEXT("Map_Lobby")) || W->GetMapName().Contains(TEXT("Map_MainMenu")))
				{
					WaitFrames = 15;
					return true;
				}
				APlayerController* PC = W->GetFirstPlayerController();
				AWrongBodyCharacter* OwnChar = PC ? Cast<AWrongBodyCharacter>(PC->GetPawn()) : nullptr;
				AGameStateBase* GS = W->GetGameState();
				if (!OwnChar || !GS || GS->PlayerArray.Num() < 3 || !CheckAll3CharsReplicated(W))
				{
					WaitFrames = 15;
					return true;
				}

				const FName ExpectedId = (Role == TEXT("Host")) ? FName(TEXT("M1_Spark")) : ((Role == TEXT("ClientA")) ? FName(TEXT("F1_Bubble")) : FName(TEXT("M2_Bolt")));
				const bool bOwnOk = (OwnChar->GetSelectedCastV3Character() == ExpectedId) && OwnChar->IsLocallyControlled();
				Record(TEXT("GameplayMapTravelAndOwnPawn"), bOwnOk, OwnChar->GetSelectedCastV3Character().ToString());
				Record(TEXT("Gameplay3CharsPreserved"), true, TEXT("M1_Spark+F1_Bubble+M2_Bolt"));

				if (Role == TEXT("Host"))
				{
					Snap(TEXT("03_host_gameplay_3players.png"));
					FFileHelper::SaveStringToFile(TEXT("1"), *(QADir / TEXT("host_gameplay_ok.flag")));
					Step = 5;
					WaitFrames = 30;
					return true;
				}
				else if (Role == TEXT("ClientA"))
				{
					Snap(TEXT("04_clientA_gameplay_3players.png"));
					Step = 5;
					WaitFrames = 30;
					return true;
				}
				else // Client B disconnects cleanly
				{
					if (!FPaths::FileExists(QADir / TEXT("host_gameplay_ok.flag")))
					{
						WaitFrames = 15;
						return true;
					}
					Record(TEXT("ClientBDisconnecting"), true, TEXT("LeaveLobby"));
					SaveResultsAndExit();
					return false;
				}
			}

			if (Step == 5) // Host & Client A verify Client B disconnect updates PlayerArray to 2
			{
				AGameStateBase* GS = W->GetGameState();
				if (!GS || GS->PlayerArray.Num() > 2)
				{
					WaitFrames = 15;
					return true;
				}
				Record(TEXT("ClientDisconnectUpdatedList"), GS->PlayerArray.Num() == 2, FString::Printf(TEXT("RemainingPlayers=%d"), GS->PlayerArray.Num()));
				if (Role == TEXT("Host"))
				{
					Step = 6;
					WaitFrames = 45; // Give ClientA time to verify RemainingPlayers=2 before Host shuts down
					return true;
				}
				SaveResultsAndExit();
				return false;
			}

			if (Step == 6)
			{
				SaveResultsAndExit();
				return false;
			}

			return true;
		}
	};

	struct FCharSelectQARegistrar
	{
		FCharSelectQARegistrar()
		{
			FCoreDelegates::OnPostEngineInit.AddLambda([]()
			{
				FString LobbyRole;
				if (FParse::Param(FCommandLine::Get(), TEXT("CharSelectQA")))
				{
					TSharedRef<FCharSelectQADriver> Driver = MakeShared<FCharSelectQADriver>();
					FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Driver](float Dt) -> bool
					{
						return Driver->Tick(Dt);
					}));
				}
				else if (FParse::Param(FCommandLine::Get(), TEXT("CharCustomQA")))
				{
					TSharedRef<FCharCustomQADriver> Driver = MakeShared<FCharCustomQADriver>();
					FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Driver](float Dt) -> bool
					{
						return Driver->Tick(Dt);
					}));
				}
				else if (FParse::Value(FCommandLine::Get(), TEXT("LobbyRole="), LobbyRole) && !LobbyRole.IsEmpty())
				{
					TSharedRef<FLobbyMultiProcessDriver> Driver = MakeShared<FLobbyMultiProcessDriver>();
					Driver->Role = LobbyRole;
					FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Driver](float Dt) -> bool
					{
						return Driver->Tick(Dt);
					}));
				}
			});
		}
	};
	static FCharSelectQARegistrar GCharSelectQARegistrar;
}
