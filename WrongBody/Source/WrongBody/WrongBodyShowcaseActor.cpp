#include "WrongBodyShowcaseActor.h"
#include "WrongBodyGameInstance.h"
#include "WrongBodyCastV3Catalog.h"
#include "Engine/AssetManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/PointLightComponent.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimationAsset.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	void ApplyStagePalette(int32 StageVar, FLinearColor& Primary, FLinearColor& Accent, FLinearColor& Pants)
	{
		if (StageVar == 0) // Tropical
		{
			Primary = FLinearColor::LerpUsingHSV(Primary, FLinearColor(1.0f, 0.85f, 0.20f, 1.0f), 0.12f);
		}
		else if (StageVar == 1) // Volcano
		{
			Primary = FLinearColor::LerpUsingHSV(Primary, FLinearColor(0.92f, 0.20f, 0.05f, 1.0f), 0.40f);
			Accent = FLinearColor(1.0f, 0.45f, 0.05f, 1.0f);
			Pants = FLinearColor(0.10f, 0.05f, 0.05f, 1.0f);
		}
		else if (StageVar == 2) // Ocean
		{
			Primary = FLinearColor::LerpUsingHSV(Primary, FLinearColor(0.06f, 0.65f, 0.88f, 1.0f), 0.42f);
			Accent = FLinearColor(0.25f, 0.95f, 1.0f, 1.0f);
			Pants = FLinearColor(0.05f, 0.14f, 0.25f, 1.0f);
		}
		else // Cyber
		{
			Primary = FLinearColor::LerpUsingHSV(Primary, FLinearColor(0.28f, 0.14f, 0.85f, 1.0f), 0.18f);
			Accent = FLinearColor(1.0f, 0.16f, 0.82f, 1.0f);
			Pants = FLinearColor(0.06f, 0.05f, 0.14f, 1.0f);
		}
	}
}

AWrongBodyShowcaseActor::AWrongBodyShowcaseActor()
{
	PrimaryActorTick.bCanEverTick = true;

	RootPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RootPivot"));
	SetRootComponent(RootPivot);

	TurntablePivot = CreateDefaultSubobject<USceneComponent>(TEXT("TurntablePivot"));
	TurntablePivot->SetupAttachment(RootPivot);

	PedestalMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PedestalMesh"));
	PedestalMesh->SetupAttachment(TurntablePivot);
	PedestalMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PedestalMesh->SetVisibility(false);

	AuraMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AuraMesh"));
	AuraMesh->SetupAttachment(TurntablePivot);
	AuraMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AuraMesh->SetVisibility(false);

	HeroMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("HeroMesh"));
	HeroMesh->SetupAttachment(TurntablePivot);
	HeroMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeroMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	HeroMesh->SetBoundsScale(100.0f);
	HeroMesh->bComponentUseFixedSkelBounds = true;
	HeroMesh->bEnableUpdateRateOptimizations = false;
	HeroMesh->bPerBoneMotionBlur = false;
	HeroMesh->bUseAsOccluder = false;
	HeroMesh->bNeverDistanceCull = true;
	HeroMesh->bAllowCullDistanceVolume = false;

	PoseHeroMesh = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("PoseHeroMesh"));
	PoseHeroMesh->SetupAttachment(TurntablePivot);
	PoseHeroMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PoseHeroMesh->SetVisibility(false);

	CustomHeroMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CustomHeroMesh"));
	CustomHeroMesh->SetupAttachment(TurntablePivot);
	CustomHeroMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CustomHeroMesh->SetVisibility(false);

	auto MakeSkelLayer = [this](const TCHAR* Name) -> USkeletalMeshComponent*
	{
		USkeletalMeshComponent* C = CreateDefaultSubobject<USkeletalMeshComponent>(Name);
		C->SetupAttachment(HeroMesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetLeaderPoseComponent(HeroMesh);
		return C;
	};
	SkelHairMesh     = MakeSkelLayer(TEXT("SkelHairMesh"));
	SkelUnderTeeMesh = MakeSkelLayer(TEXT("SkelUnderTeeMesh"));
	SkelOutfitMesh   = MakeSkelLayer(TEXT("SkelOutfitMesh"));
	SkelPantsMesh   = MakeSkelLayer(TEXT("SkelPantsMesh"));
	SkelShoesMesh   = MakeSkelLayer(TEXT("SkelShoesMesh"));
	SkelNeckMesh    = MakeSkelLayer(TEXT("SkelNeckMesh"));
	SkelHatMesh     = MakeSkelLayer(TEXT("SkelHatMesh"));
	SkelFaceAccMesh = MakeSkelLayer(TEXT("SkelFaceAccMesh"));
	SkelBackMesh    = MakeSkelLayer(TEXT("SkelBackMesh"));
	SkelHandsMesh   = MakeSkelLayer(TEXT("SkelHandsMesh"));

	auto MakeAccComp = [this](const TCHAR* Name) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* C = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		C->SetupAttachment(HeroMesh);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetVisibility(false);
		return C;
	};
	AccHatMesh   = MakeAccComp(TEXT("AccHatMesh"));
	AccFaceMesh  = MakeAccComp(TEXT("AccFaceMesh"));
	AccBackMesh  = MakeAccComp(TEXT("AccBackMesh"));
	AccHandMeshL = MakeAccComp(TEXT("AccHandMeshL"));
	AccHandMeshR = MakeAccComp(TEXT("AccHandMeshR"));

	// Studio 3-point lighting looking cleanly at the hero (balanced for SCS_SceneColorHDR without clipping)
	KeyLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("KeyLight"));
	KeyLight->SetupAttachment(RootPivot);
	KeyLight->SetRelativeLocation(FVector(-120.0f, 240.0f, 210.0f));
	KeyLight->SetIntensityUnits(ELightUnits::Unitless);
	KeyLight->SetIntensity(16.0f);
	KeyLight->SetAttenuationRadius(1500.0f);
	KeyLight->SetLightColor(FLinearColor(1.0f, 0.95f, 0.90f));
	KeyLight->CastShadows = false;

	RimLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RimLight"));
	RimLight->SetupAttachment(RootPivot);
	RimLight->SetRelativeLocation(FVector(140.0f, -190.0f, 180.0f));
	RimLight->SetIntensityUnits(ELightUnits::Unitless);
	RimLight->SetIntensity(10.0f);
	RimLight->SetAttenuationRadius(1500.0f);
	RimLight->SetLightColor(FLinearColor(0.88f, 0.92f, 1.0f));
	RimLight->CastShadows = false;

	FillLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FillLight"));
	FillLight->SetupAttachment(RootPivot);
	FillLight->SetRelativeLocation(FVector(150.0f, 220.0f, 115.0f));
	FillLight->SetIntensityUnits(ELightUnits::Unitless);
	FillLight->SetIntensity(10.0f);
	FillLight->SetAttenuationRadius(1500.0f);
	FillLight->SetLightColor(FLinearColor(1.0f, 0.96f, 0.92f));
	FillLight->CastShadows = false;

	CaptureComp = CreateDefaultSubobject<USceneCaptureComponent2D>(TEXT("CaptureComp"));
	CaptureComp->SetupAttachment(RootPivot);
	CaptureComp->SetRelativeLocation(FVector(0.0f, 275.0f, 92.0f));
	CaptureComp->SetRelativeRotation(FRotator(-2.0f, -90.0f, 0.0f));
	CaptureComp->FOVAngle = 33.0f;
	CaptureComp->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
	CaptureComp->CaptureSource = ESceneCaptureSource::SCS_SceneColorHDR;
	CaptureComp->bCaptureEveryFrame = false;
	CaptureComp->bCaptureOnMovement = false;
	CaptureComp->bAlwaysPersistRenderingState = false;
	CaptureComp->MaxViewDistanceOverride = 5000.0f;
	CaptureComp->ShowFlags.SetTemporalAA(false);
	CaptureComp->ShowFlags.SetMotionBlur(false);
	CaptureComp->ShowFlags.SetBloom(false);
	CaptureComp->ShowFlags.SetEyeAdaptation(false);
}

void AWrongBodyShowcaseActor::BeginPlay()
{
	Super::BeginPlay();
	InitializeStudio();
}

void AWrongBodyShowcaseActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (AuraMesh && AuraMesh->IsVisible())
	{
		AuraMesh->AddRelativeRotation(FRotator(0.0f, 75.0f * DeltaSeconds, 0.0f));
	}
	if (HeroMesh && HeroMesh->IsVisible())
	{
		const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0f;
		HeroMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
		HeroMesh->SetRelativeRotation(FRotator(0.0f, FMath::Sin(T * 0.65f) * 6.0f, 0.0f));
	}
}

void AWrongBodyShowcaseActor::InitializeStudio()
{
	if (!ShowcaseRT)
	{
		ShowcaseRT = NewObject<UTextureRenderTarget2D>(this);
		ShowcaseRT->RenderTargetFormat = RTF_RGBA16f;
		ShowcaseRT->bAutoGenerateMips = false;
		ShowcaseRT->LODGroup = TEXTUREGROUP_UI;
		ShowcaseRT->Filter = TF_Bilinear;
		ShowcaseRT->ClearColor = FLinearColor(0.0f, 0.0f, 0.0f, 1.0f); // Alpha=1 -> Transparent in M_UI_ShowcaseRT
		ShowcaseRT->InitAutoFormat(640, 800);
		ShowcaseRT->UpdateResourceImmediate(true);
	}
	if (CaptureComp)
	{
		CaptureComp->ShowOnlyActors.Reset();
		CaptureComp->ShowOnlyActors.Add(this);
		CaptureComp->TextureTarget = ShowcaseRT;
	}
	if (!ShowcaseUIMID)
	{
		if (UMaterialInterface* UIMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/WrongBody/UI/Elementary/M_UI_ShowcaseRT.M_UI_ShowcaseRT")))
		{
			ShowcaseUIMID = UMaterialInstanceDynamic::Create(UIMat, this);
			ShowcaseUIMID->SetTextureParameterValue(TEXT("ShowcaseRT"), ShowcaseRT);
		}
	}
	if (PedestalMesh)
	{
		PedestalMesh->SetVisibility(false);
	}
	if (AuraMesh)
	{
		if (UStaticMesh* AuSM = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_AuraRing.SM_Elem_AuraRing")))
		{
			AuraMesh->SetStaticMesh(AuSM);
		}
	}
}

void AWrongBodyShowcaseActor::SetCaptureEnabled(bool bEnable)
{
	if (CaptureComp)
	{
		CaptureComp->bCaptureEveryFrame = bEnable;
		if (bEnable)
		{
			CaptureComp->CaptureScene();
		}
	}
}

void AWrongBodyShowcaseActor::SetTurntableRotation(float InYawDeg, float InPitchDeg)
{
	if (TurntablePivot)
	{
		TurntablePivot->SetRelativeRotation(FRotator(0.0f, InYawDeg, 0.0f));
	}
	if (CaptureComp)
	{
		const float Pitch = FMath::Clamp(InPitchDeg, -14.0f, 14.0f);
		const float Rad = FMath::DegreesToRadians(Pitch);
		const float Dist = PreviewDist;
		const float FocusZ = PreviewFocusZ;
		CaptureComp->SetRelativeLocation(FVector(0.0f, Dist * FMath::Cos(Rad), FocusZ + Dist * FMath::Sin(Rad)));
		CaptureComp->SetRelativeRotation(FRotator(-Pitch - 2.0f, -90.0f, 0.0f));
	}
}

void AWrongBodyShowcaseActor::PaintSlot(UStaticMeshComponent* Comp, int32 SlotIndex, const FLinearColor& Color, const FLinearColor& Emissive, float Roughness, float Metallic)
{
	if (!Comp) return;
	if (UMaterialInterface* BaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/WrongBody/Materials/M_Elem_PBR.M_Elem_PBR")))
	{
		UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseMat, this);
		MID->SetVectorParameterValue(TEXT("Color"), Color);
		MID->SetVectorParameterValue(TEXT("EmissiveColor"), Emissive);
		MID->SetScalarParameterValue(TEXT("Roughness"), Roughness);
		MID->SetScalarParameterValue(TEXT("Metallic"), Metallic);
		Comp->SetMaterial(SlotIndex, MID);
	}
}

void AWrongBodyShowcaseActor::SetModularSkeletalLayer(USkeletalMeshComponent* Comp, const TCHAR* MeshPath)
{
	if (!Comp || !HeroMesh) return;
	USkeletalMesh* SK = MeshPath ? LoadObject<USkeletalMesh>(nullptr, MeshPath) : nullptr;
	if (!SK)
	{
		Comp->SetVisibility(false);
		return;
	}
	if (Comp->GetSkeletalMeshAsset() != SK)
	{
		Comp->SetSkinnedAssetAndUpdate(SK, true);
	}
	Comp->SetLeaderPoseComponent(HeroMesh);
	Comp->SetVisibility(true);
}

void AWrongBodyShowcaseActor::TintSkeletalMaterial(USkeletalMeshComponent* Comp, FName SlotName, const FLinearColor& Color, const FLinearColor& Emissive)
{
	if (!Comp) return;
	const int32 NumMats = Comp->GetNumMaterials();
	for (int32 i = 0; i < NumMats; ++i)
	{
		if (SlotName != NAME_None && Comp->GetMaterialSlotNames().IsValidIndex(i) && Comp->GetMaterialSlotNames()[i] != SlotName)
		{
			continue;
		}
		UMaterialInterface* BaseMat = Comp->GetMaterial(i);
		if (!BaseMat) continue;
		UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(BaseMat);
		if (!MID)
		{
			MID = UMaterialInstanceDynamic::Create(BaseMat, this);
			Comp->SetMaterial(i, MID);
		}
		if (MID)
		{
			MID->SetVectorParameterValue(TEXT("Color"), Color);
			MID->SetVectorParameterValue(TEXT("Tint"), Color);
			MID->SetScalarParameterValue(TEXT("TintAmount"), (Color == FLinearColor::White && Emissive == FLinearColor::Black) ? 0.0f : 1.0f);
			MID->SetVectorParameterValue(TEXT("EmissiveColor"), Emissive);
		}
	}
}

void AWrongBodyShowcaseActor::AttachAccessory(UStaticMeshComponent* Comp, const TCHAR* MeshPath, FName BoneName, const FVector& Offset, const FVector& Scale)
{
	if (!Comp || !HeroMesh) return;
	UStaticMesh* SM = MeshPath ? LoadObject<UStaticMesh>(nullptr, MeshPath) : nullptr;
	if (!SM)
	{
		Comp->SetVisibility(false);
		return;
	}
	Comp->SetStaticMesh(SM);
	Comp->AttachToComponent(HeroMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, BoneName);
	Comp->SetRelativeLocation(Offset);
	Comp->SetRelativeRotation(FRotator::ZeroRotator);
	Comp->SetRelativeScale3D(Scale);
	Comp->SetVisibility(true);
}

void AWrongBodyShowcaseActor::RebuildCharacterSkeleton(bool bIsFemale)
{
	if (!HeroMesh) return;
	if (CustomHeroMesh) CustomHeroMesh->SetVisibility(false);
	if (PoseHeroMesh) PoseHeroMesh->SetVisibility(false);

	const UWrongBodyGameInstance* ShowcaseGI = GetGameInstance<UWrongBodyGameInstance>();
	const bool bUseV2 = (ShowcaseGI && ShowcaseGI->bUseHeroV2Preview) || FParse::Param(FCommandLine::Get(), TEXT("HeroV2"));
	const TCHAR* AssetDir = bUseV2 ? TEXT("/Game/WrongBody/Characters/Hero_V2") : TEXT("/Game/WrongBody/Characters");
	const TCHAR* AssetPrefix = bUseV2 ? TEXT("SK_HeroV2") : TEXT("SK_WB");
	const TCHAR* Prefix = bIsFemale ? TEXT("Girl") : TEXT("Boy");
	const FString BasePath = FString::Printf(TEXT("%s/%s_%s_Base.%s_%s_Base"), AssetDir, AssetPrefix, Prefix, AssetPrefix, Prefix);
	USkeletalMesh* SK = LoadObject<USkeletalMesh>(nullptr, *BasePath);
	if (!SK)
	{
		const TCHAR* FallbackPath = bIsFemale
			? TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn.SKM_Quinn")
			: TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny.SKM_Manny");
		SK = LoadObject<USkeletalMesh>(nullptr, FallbackPath);
	}
	if (SK) HeroMesh->SetSkinnedAssetAndUpdate(SK, true);

	HeroMesh->SetRelativeScale3D(FVector(1.0f, 1.0f, 1.0f));
	HeroMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 0.0f));
	HeroMesh->SetRelativeRotation(FRotator(0.0f, 0.0f, 0.0f));
	HeroMesh->SetVisibility(true);

	const TCHAR* IdleAnimPath = TEXT("/Game/Characters/Mannequins/Animations/Manny/MM_Idle.MM_Idle");
	if (UAnimationAsset* Anim = LoadObject<UAnimationAsset>(nullptr, IdleAnimPath))
	{
		HeroMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		HeroMesh->PlayAnimation(Anim, true);
	}
	HeroMesh->RefreshBoneTransforms();
	bLastFemale = bIsFemale;
	bGenderInitialized = true;
}

void AWrongBodyShowcaseActor::ApplyLoadout(const UWrongBodyGameInstance* GI, int32 ActiveCategory, int32 PreviewItemIdx)
{
	if (!GI || !HeroMesh) return;
	InitializeStudio();

	if (!bGenderInitialized || bLastFemale != GI->bIsFemale)
	{
		RebuildCharacterSkeleton(GI->bIsFemale);
		LastEmoteIdx = -1;
	}

	auto GetVal = [&](int32 CatIdx) -> int32
	{
		return (CatIdx == ActiveCategory && PreviewItemIdx >= 0) ? PreviewItemIdx : GI->GetElementarySelectedItem(CatIdx);
	};

	const int32 StageVar   = FMath::Clamp(GI->PreviewStageVariant, 0, 3);
	const int32 OutfitIdx  = FMath::Clamp(GetVal(0), 0, 9);
	const int32 HeadIdx    = FMath::Clamp(GetVal(1), 0, 5);
	const int32 HairIdx    = FMath::Clamp(GetVal(2), 0, 5);
	const int32 EyeIdx     = FMath::Clamp(GetVal(3), 0, 5);
	const int32 FaceIdx    = FMath::Clamp(GetVal(4), 0, 5);
	const int32 BackIdx    = FMath::Clamp(GetVal(5), 0, 5);
	const int32 HandsIdx   = FMath::Clamp(GetVal(6), 0, 5);
	const int32 FeetIdx    = FMath::Clamp(GetVal(7), 0, 5);
	const int32 EmoteIdx   = FMath::Clamp(GetVal(9), 0, 5);
	const int32 EffectIdx  = FMath::Clamp(GetVal(10), 0, 5);

	// 1. Outfit colors adapted for active Stage Variant 0..3
	static const FLinearColor OutfitPrimaries[10] = {
		FLinearColor(0.98f, 0.72f, 0.10f), // Urban Explorer
		FLinearColor(0.88f, 0.16f, 0.18f), // Crimson Striker
		FLinearColor(0.10f, 0.72f, 0.85f), // Lagoon Runner
		FLinearColor(0.58f, 0.20f, 0.94f), // Neon Phantom
		FLinearColor(0.84f, 0.90f, 0.98f), // Glacier Parka
		FLinearColor(0.14f, 0.18f, 0.24f), // Stealth Raider
		FLinearColor(0.20f, 0.74f, 0.22f), // Emerald Ranger
		FLinearColor(0.14f, 0.40f, 0.92f), // Varsity Captain
		FLinearColor(0.94f, 0.92f, 0.98f), // Royal Sovereign
		FLinearColor(1.00f, 0.84f, 0.28f), // Celestial Archon
	};
	static const FLinearColor OutfitAccents[10] = {
		FLinearColor(0.16f, 0.82f, 1.00f),
		FLinearColor(1.00f, 0.86f, 0.28f),
		FLinearColor(1.00f, 0.90f, 0.42f),
		FLinearColor(0.14f, 0.95f, 1.00f),
		FLinearColor(0.16f, 0.56f, 0.96f),
		FLinearColor(0.10f, 0.92f, 1.00f),
		FLinearColor(1.00f, 0.80f, 0.18f),
		FLinearColor(0.98f, 0.98f, 1.00f),
		FLinearColor(0.98f, 0.74f, 0.16f),
		FLinearColor(1.00f, 0.98f, 0.88f),
	};

	FLinearColor Primary = OutfitPrimaries[OutfitIdx];
	FLinearColor Accent  = OutfitAccents[OutfitIdx];
	FLinearColor Pants   = FLinearColor(0.12f, 0.14f, 0.20f);
	ApplyStagePalette(StageVar, Primary, Accent, Pants);

	const TCHAR* GenderPrefix = GI->bIsFemale ? TEXT("Girl") : TEXT("Boy");

	const TCHAR* SRPrefix = GI->bIsFemale ? TEXT("Rain") : TEXT("Snow");
	const FName TopMatSlot  = GI->bIsFemale ? FName(TEXT("MAT-rain_top")) : FName(TEXT("snow_shirt"));
	const FName PantMatSlot = GI->bIsFemale ? FName(TEXT("MAT-rain_jeans")) : FName(TEXT("snow_pants"));
	const FName HairMatSlot = GI->bIsFemale ? FName(TEXT("MAT-rain_hair")) : FName(TEXT("snow_hair"));
	const FName ShoeMatSlot = GI->bIsFemale ? FName(TEXT("MAT-rain_shoes")) : FName(TEXT("snow_shoe"));

	// Wire upgraded modular SK_WB_* hero layers slaved via SetLeaderPoseComponent
	const UWrongBodyGameInstance* ShowcaseGI = GetGameInstance<UWrongBodyGameInstance>();
	const bool bUseV2 = (ShowcaseGI && ShowcaseGI->bUseHeroV2Preview) || FParse::Param(FCommandLine::Get(), TEXT("HeroV2"));
	const TCHAR* AssetDir = bUseV2 ? TEXT("/Game/WrongBody/Characters/Hero_V2") : TEXT("/Game/WrongBody/Characters");
	const TCHAR* AssetPrefix = bUseV2 ? TEXT("SK_HeroV2") : TEXT("SK_WB");
	SetModularSkeletalLayer(SkelHairMesh,     *FString::Printf(TEXT("%s/%s_%s_Hair.%s_%s_Hair"), AssetDir, AssetPrefix, GenderPrefix, AssetPrefix, GenderPrefix));
	SetModularSkeletalLayer(SkelUnderTeeMesh, *FString::Printf(TEXT("%s/%s_%s_Tee.%s_%s_Tee"), AssetDir, AssetPrefix, GenderPrefix, AssetPrefix, GenderPrefix));
	SetModularSkeletalLayer(SkelOutfitMesh,   *FString::Printf(TEXT("%s/%s_%s_Hoodie.%s_%s_Hoodie"), AssetDir, AssetPrefix, GenderPrefix, AssetPrefix, GenderPrefix));
	SetModularSkeletalLayer(SkelPantsMesh,    *FString::Printf(TEXT("%s/%s_%s_Joggers.%s_%s_Joggers"), AssetDir, AssetPrefix, GenderPrefix, AssetPrefix, GenderPrefix));
	SetModularSkeletalLayer(SkelShoesMesh,    *FString::Printf(TEXT("%s/%s_%s_Sneakers.%s_%s_Sneakers"), AssetDir, AssetPrefix, GenderPrefix, AssetPrefix, GenderPrefix));
	SetModularSkeletalLayer(SkelNeckMesh,     *FString::Printf(TEXT("%s/%s_%s_NeckPhones.%s_%s_NeckPhones"), AssetDir, AssetPrefix, GenderPrefix, AssetPrefix, GenderPrefix));
	SetModularSkeletalLayer(SkelBackMesh,     *FString::Printf(TEXT("%s/%s_%s_Back_1.%s_%s_Back_1"), AssetDir, AssetPrefix, GenderPrefix, AssetPrefix, GenderPrefix));
	if (SkelHatMesh) SkelHatMesh->SetVisibility(false);
	if (SkelFaceAccMesh) SkelFaceAccMesh->SetVisibility(false);
	if (SkelHandsMesh) SkelHandsMesh->SetVisibility(false);

	const FLinearColor OutfitCol = (OutfitIdx == 0 && StageVar == 0) ? FLinearColor::White : Primary;
	TintSkeletalMaterial(SkelOutfitMesh, FName(TEXT("M_Hero_OutfitPrimary")), OutfitCol, FLinearColor::Black);
	TintSkeletalMaterial(SkelBackMesh, FName(TEXT("M_Hero_OutfitPrimary")), OutfitCol, FLinearColor::Black);
	TintSkeletalMaterial(SkelPantsMesh, FName(TEXT("M_Hero_PantsPrimary")), (StageVar == 0) ? FLinearColor::White : Pants, FLinearColor::Black);

	// 2. Hair (6 selectable colors!)
	static const FLinearColor HairColors[6] = {
		FLinearColor(1.00f, 1.00f, 1.00f), // Natural Original (TintAmount=0)
		FLinearColor(0.84f, 0.90f, 1.00f), // Frost Silver
		FLinearColor(0.95f, 0.22f, 0.26f), // Inferno Crimson
		FLinearColor(0.20f, 0.90f, 1.00f), // Neon Cyan
		FLinearColor(1.00f, 0.84f, 0.22f), // Solar Blonde
		FLinearColor(0.76f, 0.34f, 1.00f), // Mystic Violet
	};
	const FName HeroHairSlot = GI->bIsFemale ? FName(TEXT("M_Hero_GirlHair")) : FName(TEXT("M_Hero_BoyHair"));
	TintSkeletalMaterial(SkelHairMesh, HeroHairSlot, HairColors[HairIdx], FLinearColor::Black);

	// 3. Shoes (6 selectable colors!)
	static const FLinearColor ShoeCols[6] = {
		FLinearColor(0.96f, 0.96f, 0.99f),
		FLinearColor(1.00f, 0.76f, 0.18f),
		FLinearColor(0.95f, 0.22f, 0.26f),
		FLinearColor(0.18f, 0.88f, 1.00f),
		FLinearColor(0.72f, 0.32f, 0.98f),
		FLinearColor(1.00f, 0.88f, 0.34f),
	};
	TintSkeletalMaterial(SkelShoesMesh, FName(TEXT("M_Hero_OutfitPrimary")), (FeetIdx == 0 && OutfitIdx == 0 && StageVar == 0) ? FLinearColor::White : ((FeetIdx == 0) ? Primary : ShoeCols[FeetIdx]), FLinearColor::Black);

	const FName HeadBone  = HeroMesh->DoesSocketExist(TEXT("head")) ? TEXT("head") : TEXT("Head");
	const FName SpineBone = HeroMesh->DoesSocketExist(TEXT("spine_03")) ? TEXT("spine_03") : TEXT("Spine2");
	const FName HandLBone = HeroMesh->DoesSocketExist(TEXT("hand_l")) ? TEXT("hand_l") : TEXT("LeftHand");
	const FName HandRBone = HeroMesh->DoesSocketExist(TEXT("hand_r")) ? TEXT("hand_r") : TEXT("RightHand");

	// 4. Hats (Head 0..5)
	if (HeadIdx > 0)
	{
		const FString HatPath = FString::Printf(TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Head_%d.SM_Elem_Head_%d"), HeadIdx, HeadIdx);
		AttachAccessory(AccHatMesh, *HatPath, HeadBone, FVector(0.0f, 0.0f, 12.0f), FVector(1.05f));
	}
	else if (AccHatMesh) AccHatMesh->SetVisibility(false);

	// 5. Face Glasses / Visor (Face 0..5)
	if (FaceIdx > 0)
	{
		const FString FacePath = FString::Printf(TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Face_%d.SM_Elem_Face_%d"), FaceIdx, FaceIdx);
		AttachAccessory(AccFaceMesh, *FacePath, HeadBone, FVector(0.0f, 1.0f, 5.0f), FVector(1.05f));
	}
	else if (AccFaceMesh) AccFaceMesh->SetVisibility(false);

	// 6. Back Gear (Backpack / Wings / Jetpack / Cape)
	if (BackIdx > 0)
	{
		const FString BackPath = FString::Printf(TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Back_%d.SM_Elem_Back_%d"), BackIdx, BackIdx);
		AttachAccessory(AccBackMesh, *BackPath, SpineBone, FVector(0.0f, -6.0f, 0.0f), FVector(1.0f));
	}
	else if (AccBackMesh) AccBackMesh->SetVisibility(false);

	// 7. Hands Gloves (0..5)
	if (HandsIdx > 0 && AccHandMeshL && AccHandMeshR)
	{
		static const FLinearColor GloveCols[6] = { FLinearColor::White, FLinearColor(0.16f, 0.18f, 0.26f), FLinearColor(1.0f, 0.78f, 0.16f), FLinearColor(0.14f, 0.90f, 1.0f), FLinearColor(0.94f, 0.20f, 0.20f), FLinearColor(0.68f, 0.32f, 0.96f) };
		AttachAccessory(AccHandMeshL, TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Glove.SM_Elem_Glove"), HandLBone, FVector::ZeroVector, FVector(0.9f));
		AttachAccessory(AccHandMeshR, TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Glove.SM_Elem_Glove"), HandRBone, FVector::ZeroVector, FVector(0.9f));
		PaintSlot(AccHandMeshL, 0, GloveCols[HandsIdx]);
		PaintSlot(AccHandMeshR, 0, GloveCols[HandsIdx]);
	}
	else
	{
		if (AccHandMeshL) AccHandMeshL->SetVisibility(false);
		if (AccHandMeshR) AccHandMeshR->SetVisibility(false);
	}

	// 9. Pedestal Neon Rim matches active Stage or Aura!
	static const FLinearColor StageNeon[4] = {
		FLinearColor(0.15f, 0.90f, 1.00f), // Tropical Cyan
		FLinearColor(1.00f, 0.42f, 0.08f), // Volcano Lava
		FLinearColor(0.20f, 0.96f, 0.88f), // Ocean Aqua
		FLinearColor(0.95f, 0.20f, 0.92f), // Cyber Magenta
	};
	PaintSlot(PedestalMesh, 1, StageNeon[StageVar], StageNeon[StageVar] * 1.6f, 0.2f, 0.2f);

	// 10. Orbiting 3D Energy Effect Aura Ring
	if (AuraMesh)
	{
		if (EffectIdx > 0)
		{
			static const FLinearColor FxCols[6] = { FLinearColor::White, FLinearColor(0.16f, 0.92f, 1.0f), FLinearColor(1.0f, 0.45f, 0.08f), FLinearColor(0.75f, 0.24f, 1.0f), FLinearColor(0.24f, 0.94f, 0.45f), FLinearColor(1.0f, 0.82f, 0.16f) };
			AuraMesh->SetVisibility(true);
			PaintSlot(AuraMesh, 0, FxCols[EffectIdx], FxCols[EffectIdx] * 1.8f, 0.15f, 0.1f);
		}
		else
		{
			AuraMesh->SetVisibility(false);
		}
	}

	// 11. Emote Animation Preview on 3D Skeletal Mesh!
	if (ActiveCategory == 9 && LastEmoteIdx != EmoteIdx)
	{
		LastEmoteIdx = EmoteIdx;
		const TCHAR* AnimToPlay = (EmoteIdx == 1 || EmoteIdx == 4)
			? TEXT("/Game/Characters/Mannequins/Animations/Manny/MM_Jump.MM_Jump")
			: (EmoteIdx == 2 || EmoteIdx == 5)
				? TEXT("/Game/Characters/Mannequins/Animations/Manny/MM_Run_Fwd.MM_Run_Fwd")
				: (EmoteIdx == 3)
					? TEXT("/Game/Characters/Mannequins/Animations/Manny/MM_Walk_Fwd.MM_Walk_Fwd")
					: TEXT("/Game/Characters/Mannequins/Animations/Manny/MM_Idle.MM_Idle");
		if (UAnimationAsset* EmAnim = LoadObject<UAnimationAsset>(nullptr, AnimToPlay))
		{
			HeroMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			HeroMesh->PlayAnimation(EmAnim, true);
		}
	}
	else if (ActiveCategory != 9 && LastEmoteIdx != -1)
	{
		LastEmoteIdx = -1;
		const TCHAR* IdleAnim = TEXT("/Game/Characters/Mannequins/Animations/Manny/MM_Idle.MM_Idle");
		if (UAnimationAsset* A = LoadObject<UAnimationAsset>(nullptr, IdleAnim))
		{
			HeroMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
			HeroMesh->PlayAnimation(A, true);
		}
	}
}

void AWrongBodyShowcaseActor::ClearCastV3Preview()
{
	if (CastV3StreamHandle.IsValid())
	{
		CastV3StreamHandle->CancelHandle();
		CastV3StreamHandle.Reset();
	}
	bShowingCastV3 = false;
	bHasPendingCastV3Custom = false;
	CurrentCastV3Id = NAME_None;
	PendingCastV3Id = NAME_None;
	bGenderInitialized = false;
	PreviewFocusZ = 92.0f;
	PreviewDist = 275.0f;
}

void AWrongBodyShowcaseActor::ApplyCastV3Customization(const FWrongBodyCustomizationData& Data)
{
	FWrongBodyCustomizationData Clean = Data;
	FWrongBodyCastV3Catalog::SanitizeCustomization(Clean);
	PendingCastV3Custom = Clean;
	bHasPendingCastV3Custom = true;

	if (!bShowingCastV3 || CurrentCastV3Id != Clean.CharacterId)
	{
		ApplyCastV3Preview(Clean.CharacterId);
		return;
	}

	// Live update without recreating skeletal meshes!
	TArray<FSoftObjectPath> AccPaths;
	FWrongBodyCastV3Catalog::GatherCustomizationAssetPaths(Clean, AccPaths);
	bool bAllLoaded = true;
	for (const FSoftObjectPath& P : AccPaths)
	{
		if (!P.ResolveObject())
		{
			bAllLoaded = false;
			break;
		}
	}

	if (bAllLoaded)
	{
		FWrongBodyCastV3Catalog::ApplyCustomizationToMeshes(
			this, HeroMesh, SkelHairMesh, SkelOutfitMesh, SkelBackMesh,
			AccHatMesh, AccFaceMesh, AccBackMesh, Clean);
		return;
	}

	TWeakObjectPtr<AWrongBodyShowcaseActor> WeakThis(this);
	FStreamableManager& Streamable = UAssetManager::GetStreamableManager();
	CastV3StreamHandle = Streamable.RequestAsyncLoad(
		AccPaths,
		FStreamableDelegate::CreateLambda([WeakThis, Clean]()
		{
			if (AWrongBodyShowcaseActor* Self = WeakThis.Get())
			{
				if (Self->bShowingCastV3 && Self->CurrentCastV3Id == Clean.CharacterId && Self->PendingCastV3Custom == Clean)
				{
					FWrongBodyCastV3Catalog::ApplyCustomizationToMeshes(
						Self, Self->HeroMesh, Self->SkelHairMesh, Self->SkelOutfitMesh, Self->SkelBackMesh,
						Self->AccHatMesh, Self->AccFaceMesh, Self->AccBackMesh, Clean);
				}
			}
		}),
		FStreamableManager::AsyncLoadHighPriority);
}

void AWrongBodyShowcaseActor::ApplyCastV3Preview(FName CharacterId)
{
	if (!HeroMesh) return;

	const FWrongBodyCastV3Info* Info = FWrongBodyCastV3Catalog::FindById(CharacterId);
	const FName ResolvedId = Info ? Info->CharacterId : FWrongBodyCastV3Catalog::GetDefaultId();
	Info = FWrongBodyCastV3Catalog::FindById(ResolvedId);
	if (!Info) return;

	bShowingCastV3 = true;
	PendingCastV3Id = ResolvedId;

	if (CastV3StreamHandle.IsValid())
	{
		CastV3StreamHandle->CancelHandle();
		CastV3StreamHandle.Reset();
	}

	TArray<FSoftObjectPath> PathsToLoad;
	PathsToLoad.Add(FSoftObjectPath(FWrongBodyCastV3Catalog::GetMeshPath(ResolvedId, TEXT("Base"))));
	PathsToLoad.Add(FSoftObjectPath(FWrongBodyCastV3Catalog::GetMeshPath(ResolvedId, TEXT("Hair"))));
	PathsToLoad.Add(FSoftObjectPath(FWrongBodyCastV3Catalog::GetMeshPath(ResolvedId, TEXT("Outfit"))));
	PathsToLoad.Add(FSoftObjectPath(FWrongBodyCastV3Catalog::GetMeshPath(ResolvedId, TEXT("Acc"))));
	PathsToLoad.Add(FSoftObjectPath(FWrongBodyCastV3Catalog::GetAnimPath(ResolvedId, TEXT("MM_Idle"))));

	// Check if already loaded in memory for zero-latency switching
	bool bAllLoaded = true;
	for (const FSoftObjectPath& P : PathsToLoad)
	{
		if (!P.ResolveObject())
		{
			bAllLoaded = false;
			break;
		}
	}

	if (bAllLoaded)
	{
		ApplyCastV3AssetsLoaded(ResolvedId);
		return;
	}

	TWeakObjectPtr<AWrongBodyShowcaseActor> WeakThis(this);
	FStreamableManager& Streamable = UAssetManager::GetStreamableManager();
	CastV3StreamHandle = Streamable.RequestAsyncLoad(
		PathsToLoad,
		FStreamableDelegate::CreateLambda([WeakThis, ResolvedId]()
		{
			if (AWrongBodyShowcaseActor* Self = WeakThis.Get())
			{
				if (Self->bShowingCastV3 && Self->PendingCastV3Id == ResolvedId)
				{
					Self->ApplyCastV3AssetsLoaded(ResolvedId);
				}
			}
		}),
		FStreamableManager::AsyncLoadHighPriority);
}

void AWrongBodyShowcaseActor::ApplyCastV3AssetsLoaded(FName CharacterId)
{
	if (!HeroMesh) return;
	const FWrongBodyCastV3Info* Info = FWrongBodyCastV3Catalog::FindById(CharacterId);
	if (!Info) return;

	CurrentCastV3Id = CharacterId;

	// Hide all legacy Elementary/static layers
	if (CustomHeroMesh) CustomHeroMesh->SetVisibility(false);
	if (PoseHeroMesh) PoseHeroMesh->SetVisibility(false);
	if (AuraMesh) AuraMesh->SetVisibility(false);

	USkeletalMeshComponent* UnusedSkel[] = {
		SkelUnderTeeMesh, SkelPantsMesh, SkelShoesMesh,
		SkelNeckMesh, SkelHatMesh, SkelFaceAccMesh, SkelHandsMesh
	};
	for (USkeletalMeshComponent* Comp : UnusedSkel)
	{
		if (Comp) Comp->SetVisibility(false);
	}
	UStaticMeshComponent* UnusedStatic[] = {
		AccHatMesh, AccFaceMesh, AccBackMesh, AccHandMeshL, AccHandMeshR
	};
	for (UStaticMeshComponent* Comp : UnusedStatic)
	{
		if (Comp) Comp->SetVisibility(false);
	}

	// Load & apply Base, Hair, Outfit, Acc
	const FString BasePath = FWrongBodyCastV3Catalog::GetMeshPath(CharacterId, TEXT("Base"));
	if (USkeletalMesh* BaseSK = LoadObject<USkeletalMesh>(nullptr, *BasePath))
	{
		if (HeroMesh->GetSkeletalMeshAsset() != BaseSK)
		{
			HeroMesh->SetSkinnedAssetAndUpdate(BaseSK, true);
		}
		HeroMesh->SetVisibility(true);
		HeroMesh->SetRelativeScale3D(FVector(1.0f));
	}

	SetModularSkeletalLayer(SkelHairMesh, *FWrongBodyCastV3Catalog::GetMeshPath(CharacterId, TEXT("Hair")));
	SetModularSkeletalLayer(SkelOutfitMesh, *FWrongBodyCastV3Catalog::GetMeshPath(CharacterId, TEXT("Outfit")));
	SetModularSkeletalLayer(SkelBackMesh, *FWrongBodyCastV3Catalog::GetMeshPath(CharacterId, TEXT("Acc")));

	// Ensure original MI_CastV3_* materials from the skeletal mesh are not overridden with stale MIDs
	auto ResetToMeshMaterials = [](USkeletalMeshComponent* Comp)
	{
		if (!Comp) return;
		Comp->EmptyOverrideMaterials();
	};
	ResetToMeshMaterials(HeroMesh);
	ResetToMeshMaterials(SkelHairMesh);
	ResetToMeshMaterials(SkelOutfitMesh);
	ResetToMeshMaterials(SkelBackMesh);

	// Play character's own retargeted Idle animation
	const FString IdlePath = FWrongBodyCastV3Catalog::GetAnimPath(CharacterId, TEXT("MM_Idle"));
	if (UAnimationAsset* IdleAnim = LoadObject<UAnimationAsset>(nullptr, *IdlePath))
	{
		HeroMesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		HeroMesh->PlayAnimation(IdleAnim, true);
	}

	// Frame camera cleanly for character height (146cm - 192cm)
	PreviewFocusZ = Info->PreviewHeightCm * 0.51f;
	PreviewDist = FMath::Max(240.0f, Info->PreviewHeightCm * 1.62f);

	// Tint pedestal rim to character accent color
	PaintSlot(PedestalMesh, 1, Info->AccentColor, Info->AccentColor * 1.5f, 0.2f, 0.2f);

	if (bHasPendingCastV3Custom && PendingCastV3Custom.CharacterId == CharacterId)
	{
		FWrongBodyCastV3Catalog::ApplyCustomizationToMeshes(
			this, HeroMesh, SkelHairMesh, SkelOutfitMesh, SkelBackMesh,
			AccHatMesh, AccFaceMesh, AccBackMesh, PendingCastV3Custom);
	}
}
