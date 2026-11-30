// Copyright Epic Games, Inc. All Rights Reserved.

#include "WrongBodyCharacter.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyPlayerState.h"
#include "WrongBodyCarryItem.h"
#include "WrongBodyOrderStation.h"
#include "WrongBodyPrepStation.h"
#include "WrongBodyGameInstance.h"
#include "WrongBodyGameState.h"
#include "TropicalCharacterEnvComponent.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Particles/ParticleSystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerState.h"
#include "Kismet/GameplayStatics.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY(LogTemplateCharacter);

AWrongBodyCharacter::AWrongBodyCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	GetCharacterMovement()->JumpZVelocity = 700.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.f;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->PostProcessSettings.bOverride_AutoExposureMethod = true;
	FollowCamera->PostProcessSettings.AutoExposureMethod = EAutoExposureMethod::AEM_Histogram;
	FollowCamera->PostProcessSettings.bOverride_AutoExposureBias = true;
	FollowCamera->PostProcessSettings.AutoExposureBias = 0.0f;
	FollowCamera->PostProcessSettings.bOverride_BloomIntensity = true;
	FollowCamera->PostProcessSettings.BloomIntensity = 0.0f;

	CarryAnchor = CreateDefaultSubobject<USceneComponent>(TEXT("CarryAnchor"));
	CarryAnchor->SetupAttachment(GetMesh());
	CarryAnchor->SetRelativeLocation(FVector(10.0f, 8.0f, 0.0f));

	OverheadNameTag = CreateDefaultSubobject<UTextRenderComponent>(TEXT("OverheadNameTag"));
	OverheadNameTag->SetupAttachment(GetCapsuleComponent());
	OverheadNameTag->SetRelativeLocation(FVector(0.0f, 0.0f, 108.0f));
	OverheadNameTag->SetHorizontalAlignment(EHTA_Center);
	OverheadNameTag->SetWorldSize(11.0f);
	OverheadNameTag->SetText(FText::FromString(TEXT("Chef")));

	BodyColorBadge = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BodyColorBadge"));
	BodyColorBadge->SetupAttachment(GetCapsuleComponent());
	BodyColorBadge->SetVisibility(false);
	BodyColorBadge->SetHiddenInGame(true);
	BodyColorBadge->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	TropicalEnvComp = CreateDefaultSubobject<UTropicalCharacterEnvComponent>(TEXT("TropicalEnvComp"));

	auto MakeHeroLayer = [this](const TCHAR* Name) -> USkeletalMeshComponent*
	{
		USkeletalMeshComponent* Layer = CreateDefaultSubobject<USkeletalMeshComponent>(Name);
		Layer->SetupAttachment(GetMesh());
		Layer->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Layer->SetGenerateOverlapEvents(false);
		Layer->bReceivesDecals = false;
		return Layer;
	};
	HairMesh       = MakeHeroLayer(TEXT("HeroHairMesh"));
	TeeMesh        = MakeHeroLayer(TEXT("HeroTeeMesh"));
	HoodieMesh     = MakeHeroLayer(TEXT("HeroHoodieMesh"));
	PantsMesh      = MakeHeroLayer(TEXT("HeroPantsMesh"));
	ShoesMesh      = MakeHeroLayer(TEXT("HeroShoesMesh"));
	NeckPhonesMesh = MakeHeroLayer(TEXT("HeroNeckPhonesMesh"));
	BackGearMesh   = MakeHeroLayer(TEXT("HeroBackGearMesh"));

	auto MakeCastV3Acc = [this](const TCHAR* Name) -> UStaticMeshComponent*
	{
		UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Comp->SetupAttachment(GetMesh());
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Comp->SetGenerateOverlapEvents(false);
		Comp->bReceivesDecals = false;
		Comp->SetVisibility(false);
		return Comp;
	};
	CastV3HeadAccMesh = MakeCastV3Acc(TEXT("CastV3HeadAccMesh"));
	CastV3FaceAccMesh = MakeCastV3Acc(TEXT("CastV3FaceAccMesh"));
	CastV3BackAccMesh = MakeCastV3Acc(TEXT("CastV3BackAccMesh"));
}

void AWrongBodyCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AWrongBodyCharacter, HeldItem);
	DOREPLIFETIME(AWrongBodyCharacter, BodySlotIndex);
	DOREPLIFETIME(AWrongBodyCharacter, BodyColor);
	DOREPLIFETIME(AWrongBodyCharacter, CastV3CharacterId);
	DOREPLIFETIME(AWrongBodyCharacter, CastV3Customization);
}

void AWrongBodyCharacter::SetSelectedCastV3Character(FName NewCharacterId)
{
	if (!FWrongBodyCastV3Catalog::IsValidId(NewCharacterId))
	{
		return;
	}
	if (CastV3CharacterId != NewCharacterId)
	{
		CastV3CharacterId = NewCharacterId;
		LastLocomotionState = -1;
		SetupModularHeroAppearance();
		ApplyBodyColorToMesh();
		UpdatePlayLocomotionAnim();
	}
}

void AWrongBodyCharacter::OnRep_CastV3CharacterId()
{
	LastLocomotionState = -1;
	SetupModularHeroAppearance();
	ApplyBodyColorToMesh();
	UpdatePlayLocomotionAnim();
}

void AWrongBodyCharacter::SetCastV3Customization(const FWrongBodyCustomizationData& NewData)
{
	FWrongBodyCustomizationData Clean = NewData;
	FWrongBodyCastV3Catalog::SanitizeCustomization(Clean);
	CastV3Customization = Clean;
	if (CastV3CharacterId != Clean.CharacterId)
	{
		SetSelectedCastV3Character(Clean.CharacterId);
	}
	else
	{
		FWrongBodyCastV3Catalog::ApplyCustomizationToMeshes(
			this,
			GetMesh(),
			HairMesh,
			HoodieMesh,
			BackGearMesh,
			CastV3HeadAccMesh,
			CastV3FaceAccMesh,
			CastV3BackAccMesh,
			CastV3Customization);
	}
}

void AWrongBodyCharacter::OnRep_CastV3Customization()
{
	SetCastV3Customization(CastV3Customization);
}

FLinearColor AWrongBodyCharacter::GetColorForSlot(int32 SlotIndex)
{
	static const FLinearColor Palette[] = {
		FLinearColor(0.95f, 0.22f, 0.22f, 1.0f), // Red
		FLinearColor(0.20f, 0.55f, 0.98f, 1.0f), // Blue
		FLinearColor(0.98f, 0.80f, 0.15f, 1.0f), // Gold
		FLinearColor(0.20f, 0.88f, 0.52f, 1.0f), // Mint
		FLinearColor(0.72f, 0.30f, 0.95f, 1.0f), // Purple
		FLinearColor(0.98f, 0.48f, 0.12f, 1.0f), // Orange
		FLinearColor(0.15f, 0.90f, 0.92f, 1.0f), // Cyan
		FLinearColor(0.98f, 0.35f, 0.72f, 1.0f)  // Pink
	};
	const int32 Count = UE_ARRAY_COUNT(Palette);
	return Palette[((SlotIndex % Count) + Count) % Count];
}

void AWrongBodyCharacter::SetBodyIdentity(int32 InSlotIndex)
{
	BodySlotIndex = InSlotIndex;
	int32 ColorIdx = InSlotIndex;
	if (InSlotIndex == 0)
	{
		if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			ColorIdx = GI->SelectedSkinIndex;
		}
	}
	BodyColor = GetColorForSlot(ColorIdx);
	ApplyBodyColorToMesh();
	UpdateOverheadNameTag();
}

void AWrongBodyCharacter::OnRep_BodyIdentity()
{
	ApplyBodyColorToMesh();
	UpdateOverheadNameTag();
}

void AWrongBodyCharacter::ApplyBodyColorToMesh()
{
	// Cast_V3 characters already carry per-character MI_CastV3_* color palettes; skip legacy SK_WB_* tinting.
	const bool bUseV2 = bUseHeroV2Assets || FParse::Param(FCommandLine::Get(), TEXT("HeroV2"));
	if (!bUseV2 && FWrongBodyCastV3Catalog::IsValidId(CastV3CharacterId))
	{
		if (OverheadNameTag)
		{
			OverheadNameTag->SetTextRenderColor(BodyColor.ToFColor(true));
		}
		if (TropicalEnvComp)
		{
			TropicalEnvComp->SyncMaterialWetnessNow();
		}
		return;
	}

	const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>();
	const int32 OutfitIdx = GI ? FMath::Clamp(GI->GetElementarySelectedItem(0), 0, 9) : 0;
	const int32 HairIdx   = GI ? FMath::Clamp(GI->GetElementarySelectedItem(2), 0, 5) : 0;

	static const FLinearColor OutfitPrimaries[10] = {
		FLinearColor(0.98f, 0.56f, 0.035f), FLinearColor(0.88f, 0.16f, 0.18f),
		FLinearColor(0.10f, 0.72f, 0.85f),  FLinearColor(0.58f, 0.20f, 0.94f),
		FLinearColor(0.84f, 0.90f, 0.98f),  FLinearColor(0.14f, 0.18f, 0.24f),
		FLinearColor(0.20f, 0.74f, 0.22f),  FLinearColor(0.14f, 0.40f, 0.92f),
		FLinearColor(0.94f, 0.92f, 0.98f),  FLinearColor(1.00f, 0.84f, 0.28f),
	};
	static const FLinearColor HairColors[6] = {
		FLinearColor(1.0f, 1.0f, 1.0f),
		FLinearColor(0.84f, 0.90f, 1.00f),
		FLinearColor(0.95f, 0.22f, 0.26f),
		FLinearColor(0.20f, 0.90f, 1.00f),
		FLinearColor(1.00f, 0.84f, 0.22f),
		FLinearColor(0.76f, 0.34f, 1.00f),
	};

	auto ApplyTintToComp = [this](USkeletalMeshComponent* Comp, const TCHAR* SlotContains, const FLinearColor& TintCol, float TintAmt)
	{
		if (!Comp) return;
		const TArray<FName> SlotNames = Comp->GetMaterialSlotNames();
		for (int32 i = 0; i < Comp->GetNumMaterials(); ++i)
		{
			const FString SName = SlotNames.IsValidIndex(i) ? SlotNames[i].ToString() : FString();
			if (!SName.Contains(SlotContains)) continue;
			UMaterialInterface* Mat = Comp->GetMaterial(i);
			UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mat);
			if (!MID && Mat)
			{
				MID = UMaterialInstanceDynamic::Create(Mat, this);
				Comp->SetMaterial(i, MID);
			}
			if (MID)
			{
				MID->SetVectorParameterValue(TEXT("Tint"), TintCol);
				MID->SetScalarParameterValue(TEXT("TintAmount"), TintAmt);
			}
		}
	};

	// Preserve approved concept look by default (yellow/black outfit, dark spiky brown hair, cyan headphones, backpack)
	const float OutfitTintAmt = (OutfitIdx > 0) ? 1.0f : 0.0f;
	const FLinearColor OutfitCol = OutfitPrimaries[OutfitIdx];
	ApplyTintToComp(HoodieMesh, TEXT("OutfitPrimary"), OutfitCol, OutfitTintAmt);
	ApplyTintToComp(ShoesMesh, TEXT("OutfitPrimary"), OutfitCol, OutfitTintAmt);
	ApplyTintToComp(PantsMesh, TEXT("OutfitPrimary"), OutfitCol, OutfitTintAmt);
	ApplyTintToComp(BackGearMesh, TEXT("OutfitPrimary"), OutfitCol, OutfitTintAmt);

	const float HairTintAmt = (HairIdx > 0) ? 1.0f : 0.0f;
	ApplyTintToComp(HairMesh, TEXT("Hair"), HairColors[HairIdx], HairTintAmt);

	if (OverheadNameTag)
	{
		OverheadNameTag->SetTextRenderColor(BodyColor.ToFColor(true));
	}
	if (BodyColorBadge && BodyColorBadge->GetStaticMesh() && BodyColorBadge->GetNumMaterials() > 0)
	{
		if (UMaterialInstanceDynamic* MID = BodyColorBadge->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), BodyColor);
		}
	}
	if (TropicalEnvComp)
	{
		TropicalEnvComp->SyncMaterialWetnessNow();
	}
}

void AWrongBodyCharacter::UpdateOverheadNameTag()
{
	if (!OverheadNameTag)
	{
		return;
	}

	OverheadNameTag->SetVisibility(!IsLocallyControlled());

	const AWrongBodyGameState* GS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyGameState>() : nullptr;
	const bool bKitchenMode = !GS || GS->bEnableKitchenMissions;
	FString DisplayName = bKitchenMode
		? FString::Printf(TEXT("Chef %d"), BodySlotIndex + 1)
		: FString::Printf(TEXT("Player %d"), BodySlotIndex + 1);
	if (const APlayerState* PS = GetPlayerState())
	{
		FString RawName = PS->GetPlayerName();
		FString Left, Right;
		if (RawName.Split(TEXT("-"), &Left, &Right) && Right.Len() >= 8)
		{
			RawName = Left;
		}
		if (!RawName.IsEmpty())
		{
			DisplayName = RawName.Left(14);
		}
	}
	OverheadNameTag->SetText(FText::FromString(DisplayName));
}

void AWrongBodyCharacter::SetupModularHeroAppearance()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp) return;

	bool bFemale = false;
	bool bUseV2 = bUseHeroV2Assets || FParse::Param(FCommandLine::Get(), TEXT("HeroV2"));
	FName TargetCastV3Id = CastV3CharacterId;
	if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		bFemale = GI->bIsFemale;
		bUseV2 = bUseV2 || GI->bUseHeroV2Preview;
		if (!FWrongBodyCastV3Catalog::IsValidId(TargetCastV3Id) && IsLocallyControlled())
		{
			TargetCastV3Id = GI->SelectedCharacterId;
		}
	}
	if (!FWrongBodyCastV3Catalog::IsValidId(TargetCastV3Id))
	{
		if (const AWrongBodyPlayerState* WBPS = GetPlayerState<AWrongBodyPlayerState>())
		{
			TargetCastV3Id = WBPS->SelectedCharacterId;
		}
	}

	auto SetLayer = [MeshComp](USkeletalMeshComponent* Layer, const FString& Path)
	{
		if (!Layer) return;
		if (USkeletalMesh* SK = LoadObject<USkeletalMesh>(nullptr, *Path))
		{
			Layer->SetSkinnedAssetAndUpdate(SK, true);
			Layer->SetLeaderPoseComponent(MeshComp);
			Layer->SetVisibility(true);
		}
		else
		{
			Layer->SetVisibility(false);
		}
	};

	if (!bUseV2 && FWrongBodyCastV3Catalog::IsValidId(TargetCastV3Id))
	{
		CastV3CharacterId = TargetCastV3Id;
		if (USkeletalMesh* BaseSK = LoadObject<USkeletalMesh>(nullptr, *FWrongBodyCastV3Catalog::GetMeshPath(TargetCastV3Id, TEXT("Base"))))
		{
			MeshComp->SetSkinnedAssetAndUpdate(BaseSK, true);
			const float CapHalfH = GetCapsuleComponent() ? GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() : 90.0f;
			MeshComp->SetRelativeLocation(FVector(0.0f, 0.0f, -CapHalfH));
			MeshComp->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
			MeshComp->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		}
		SetLayer(HairMesh,     FWrongBodyCastV3Catalog::GetMeshPath(TargetCastV3Id, TEXT("Hair")));
		SetLayer(HoodieMesh,   FWrongBodyCastV3Catalog::GetMeshPath(TargetCastV3Id, TEXT("Outfit")));
		SetLayer(BackGearMesh, FWrongBodyCastV3Catalog::GetMeshPath(TargetCastV3Id, TEXT("Acc")));
		for (USkeletalMeshComponent* Unused : { TeeMesh, PantsMesh, ShoesMesh, NeckPhonesMesh })
		{
			if (Unused) { Unused->SetVisibility(false); }
		}

		CastV3IdleAnim = LoadObject<UAnimSequence>(nullptr, *FWrongBodyCastV3Catalog::GetAnimPath(TargetCastV3Id, TEXT("MM_Idle")));
		CastV3WalkAnim = LoadObject<UAnimSequence>(nullptr, *FWrongBodyCastV3Catalog::GetAnimPath(TargetCastV3Id, TEXT("MM_Walk_Fwd")));
		CastV3RunAnim  = LoadObject<UAnimSequence>(nullptr, *FWrongBodyCastV3Catalog::GetAnimPath(TargetCastV3Id, TEXT("MM_Run_Fwd")));
		CastV3JumpAnim = LoadObject<UAnimSequence>(nullptr, *FWrongBodyCastV3Catalog::GetAnimPath(TargetCastV3Id, TEXT("MM_Jump")));
		CastV3FallAnim = LoadObject<UAnimSequence>(nullptr, *FWrongBodyCastV3Catalog::GetAnimPath(TargetCastV3Id, TEXT("MM_Fall_Loop")));
		if (CastV3Customization.CharacterId == TargetCastV3Id)
		{
			FWrongBodyCastV3Catalog::ApplyCustomizationToMeshes(
				this,
				MeshComp,
				HairMesh,
				HoodieMesh,
				BackGearMesh,
				CastV3HeadAccMesh,
				CastV3FaceAccMesh,
				CastV3BackAccMesh,
				CastV3Customization);
		}
		return;
	}

	const TCHAR* Prefix = bFemale ? TEXT("Girl") : TEXT("Boy");
	const TCHAR* AssetDir = bUseV2 ? TEXT("/Game/WrongBody/Characters/Hero_V2") : TEXT("/Game/WrongBody/Characters");
	const TCHAR* AssetPrefix = bUseV2 ? TEXT("SK_HeroV2") : TEXT("SK_WB");

	const FString BasePath = FString::Printf(TEXT("%s/%s_%s_Base.%s_%s_Base"), AssetDir, AssetPrefix, Prefix, AssetPrefix, Prefix);
	if (USkeletalMesh* BaseSK = LoadObject<USkeletalMesh>(nullptr, *BasePath))
	{
		MeshComp->SetSkinnedAssetAndUpdate(BaseSK, true);
		const float CapHalfH = GetCapsuleComponent() ? GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() : 90.0f;
		MeshComp->SetRelativeLocation(FVector(0.0f, 0.0f, -CapHalfH));
		MeshComp->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
		const TCHAR* AnimBPPath = bFemale
			? TEXT("/Game/Characters/Mannequins/Animations/ABP_Quinn.ABP_Quinn_C")
			: TEXT("/Game/Characters/Mannequins/Animations/ABP_Manny.ABP_Manny_C");
		if (UClass* AnimClass = LoadClass<UAnimInstance>(nullptr, AnimBPPath))
		{
			MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
			MeshComp->SetAnimInstanceClass(AnimClass);
		}
	}

	SetLayer(HairMesh,       FString::Printf(TEXT("%s/%s_%s_Hair.%s_%s_Hair"), AssetDir, AssetPrefix, Prefix, AssetPrefix, Prefix));
	SetLayer(TeeMesh,        FString::Printf(TEXT("%s/%s_%s_Tee.%s_%s_Tee"), AssetDir, AssetPrefix, Prefix, AssetPrefix, Prefix));
	SetLayer(HoodieMesh,     FString::Printf(TEXT("%s/%s_%s_Hoodie.%s_%s_Hoodie"), AssetDir, AssetPrefix, Prefix, AssetPrefix, Prefix));
	SetLayer(PantsMesh,      FString::Printf(TEXT("%s/%s_%s_Joggers.%s_%s_Joggers"), AssetDir, AssetPrefix, Prefix, AssetPrefix, Prefix));
	SetLayer(ShoesMesh,      FString::Printf(TEXT("%s/%s_%s_Sneakers.%s_%s_Sneakers"), AssetDir, AssetPrefix, Prefix, AssetPrefix, Prefix));
	SetLayer(NeckPhonesMesh, FString::Printf(TEXT("%s/%s_%s_NeckPhones.%s_%s_NeckPhones"), AssetDir, AssetPrefix, Prefix, AssetPrefix, Prefix));
	SetLayer(BackGearMesh,   FString::Printf(TEXT("%s/%s_%s_Back_1.%s_%s_Back_1"), AssetDir, AssetPrefix, Prefix, AssetPrefix, Prefix));
}

void AWrongBodyCharacter::BeginPlay()
{
	Super::BeginPlay();
	SetupModularHeroAppearance();
	if (CarryAnchor && GetMesh())
	{
		const FName HandBone = GetMesh()->DoesSocketExist(TEXT("hand_r")) ? TEXT("hand_r") : TEXT("RightHand");
		if (GetMesh()->DoesSocketExist(HandBone))
		{
			CarryAnchor->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, HandBone);
			CarryAnchor->SetRelativeLocation(FVector(10.0f, 8.0f, 0.0f));
		}
	}
	UpdatePlayLocomotionAnim();
	EnsureInputMappingContext();
	ApplyBodyColorToMesh();
	UpdateOverheadNameTag();
	NextBlinkDelay = FMath::FRandRange(2.4f, 4.8f);

	if (GetCapsuleComponent())
	{
		GetCapsuleComponent()->OnComponentHit.AddDynamic(this, &AWrongBodyCharacter::OnCapsuleHit);
	}
}

void AWrongBodyCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	EnsureInputMappingContext();
	UpdateOverheadNameTag();
}

void AWrongBodyCharacter::OnRep_Controller()
{
	Super::OnRep_Controller();
	EnsureInputMappingContext();
	UpdateOverheadNameTag();
}

void AWrongBodyCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	UpdateOverheadNameTag();
	if (const AWrongBodyPlayerState* WBPS = GetPlayerState<AWrongBodyPlayerState>())
	{
		if (FWrongBodyCastV3Catalog::IsValidId(WBPS->SelectedCharacterId) && CastV3CharacterId != WBPS->SelectedCharacterId)
		{
			SetSelectedCastV3Character(WBPS->SelectedCharacterId);
		}
		if (WBPS->CustomizationData.CharacterId == CastV3CharacterId && CastV3Customization != WBPS->CustomizationData)
		{
			SetCastV3Customization(WBPS->CustomizationData);
		}
	}
}

void AWrongBodyCharacter::FellOutOfWorld(const UDamageType& dmgType)
{
	// Destroy held item so its ItemSpawner cleanly respawns it
	if (HasAuthority() && HeldItem)
	{
		HeldItem->Destroy();
		HeldItem = nullptr;
	}
	Super::FellOutOfWorld(dmgType);
}

void AWrongBodyCharacter::EnsureInputMappingContext()
{
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (DefaultMappingContext && !Subsystem->HasMappingContext(DefaultMappingContext))
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void AWrongBodyCharacter::UpdatePlayLocomotionAnim()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp) return;

	const bool bUseV2 = bUseHeroV2Assets || FParse::Param(FCommandLine::Get(), TEXT("HeroV2"));
	if (!bUseV2 && FWrongBodyCastV3Catalog::IsValidId(CastV3CharacterId))
	{
		int32 DesiredState = 0; // 0=Idle, 1=Walk, 2=Run, 3=Jump, 4=Fall
		if (const UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			if (MoveComp->IsFalling())
			{
				DesiredState = (MoveComp->Velocity.Z > 80.0f) ? 3 : 4;
			}
			else
			{
				const float Speed2D = MoveComp->Velocity.Size2D();
				if (Speed2D > 280.0f) DesiredState = 2;
				else if (Speed2D > 15.0f) DesiredState = 1;
			}
		}
		if (DesiredState != LastLocomotionState || MeshComp->GetAnimationMode() != EAnimationMode::AnimationSingleNode)
		{
			LastLocomotionState = DesiredState;
			UAnimSequence* TargetAnim = CastV3IdleAnim;
			bool bLoop = true;
			if (DesiredState == 1 && CastV3WalkAnim) TargetAnim = CastV3WalkAnim;
			else if (DesiredState == 2 && CastV3RunAnim) TargetAnim = CastV3RunAnim;
			else if (DesiredState == 3 && CastV3JumpAnim) { TargetAnim = CastV3JumpAnim; bLoop = false; }
			else if (DesiredState == 4 && CastV3FallAnim) TargetAnim = CastV3FallAnim;
			if (TargetAnim)
			{
				MeshComp->SetAnimationMode(EAnimationMode::AnimationSingleNode);
				MeshComp->PlayAnimation(TargetAnim, bLoop);
			}
		}
		return;
	}

	// Locomotion is driven by ABP_Manny / ABP_Quinn (Locomotion StateMachine + BlendSpace + Foot IK).
	// Ensure AnimationBlueprint mode remains active if anything resets it.
	if (MeshComp->GetAnimationMode() != EAnimationMode::AnimationBlueprint)
	{
		MeshComp->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	}
}

void AWrongBodyCharacter::SetFacialExpression(EWrongBodyFacialExpression NewExpression, float HoldDuration)
{
	CurrentFacialExpr = NewExpression;
	ExprHoldRemaining = HoldDuration;
}

void AWrongBodyCharacter::SetFacialExpressionOverride(bool bLock, EWrongBodyFacialExpression LockedExpression, bool bLockBlink)
{
	bFacialExprLocked = bLock;
	bBlinkLocked = bLockBlink;
	CurrentFacialExpr = LockedExpression;
	ExprHoldRemaining = -1.0f;
}

void AWrongBodyCharacter::UpdateFacialExpressions(float DeltaSeconds)
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (!MeshComp || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	EWrongBodyFacialExpression TargetExpr = CurrentFacialExpr;
	if (!bFacialExprLocked)
	{
		if (ExprHoldRemaining > 0.0f)
		{
			ExprHoldRemaining = FMath::Max(0.0f, ExprHoldRemaining - DeltaSeconds);
			if (ExprHoldRemaining <= 0.0f)
			{
				CurrentFacialExpr = EWrongBodyFacialExpression::Neutral;
			}
			TargetExpr = CurrentFacialExpr;
		}
		else
		{
			const UCharacterMovementComponent* MoveComp = GetCharacterMovement();
			if (MoveComp && MoveComp->IsFalling())
			{
				TargetExpr = EWrongBodyFacialExpression::Surprised;
			}
			else if (TropicalEnvComp && TropicalEnvComp->IsInWater() && MoveComp && MoveComp->Velocity.Size2D() > 260.0f)
			{
				TargetExpr = EWrongBodyFacialExpression::Happy;
			}
			else if (HeldItem)
			{
				TargetExpr = EWrongBodyFacialExpression::Determined;
			}
			else
			{
				TargetExpr = CurrentFacialExpr;
			}
		}
	}

	// Natural periodic eye blink (or forced blink when QA-locked); suppressed during Surprised & Winking
	float TgtBlink = 0.0f;
	if (bBlinkLocked)
	{
		TgtBlink = 1.0f;
	}
	else if (TargetExpr != EWrongBodyFacialExpression::Surprised && TargetExpr != EWrongBodyFacialExpression::Winking)
	{
		if (BlinkProgress >= 0.0f)
		{
			BlinkProgress += DeltaSeconds;
			const float BlinkHalf = 0.085f;
			if (BlinkProgress >= BlinkHalf * 2.0f)
			{
				BlinkProgress = -1.0f;
				NextBlinkDelay = FMath::FRandRange(3.2f, 5.6f);
			}
			else
			{
				TgtBlink = 1.0f - FMath::Abs(BlinkProgress - BlinkHalf) / BlinkHalf;
			}
		}
		else
		{
			NextBlinkDelay -= DeltaSeconds;
			if (NextBlinkDelay <= 0.0f)
			{
				BlinkProgress = 0.0f;
			}
		}
	}

	struct FExprMorphSlot
	{
		EWrongBodyFacialExpression Expr;
		FName MorphName;
		float TargetScale;
		float& CurrentWeight;
	};
	FExprMorphSlot Slots[] = {
		{ EWrongBodyFacialExpression::Happy,      TEXT("Expr_Happy"),      1.00f, MorphWeightHappy },
		{ EWrongBodyFacialExpression::Smiling,    TEXT("Expr_Smiling"),    1.00f, MorphWeightSmiling },
		{ EWrongBodyFacialExpression::Laughing,   TEXT("Expr_Laughing"),   1.00f, MorphWeightLaughing },
		{ EWrongBodyFacialExpression::Angry,      TEXT("Expr_Angry"),      1.00f, MorphWeightAngry },
		{ EWrongBodyFacialExpression::Surprised,  TEXT("Expr_Surprised"),  0.90f, MorphWeightSurprised },
		{ EWrongBodyFacialExpression::Sad,        TEXT("Expr_Sad"),        1.00f, MorphWeightSad },
		{ EWrongBodyFacialExpression::Confused,   TEXT("Expr_Confused"),   1.00f, MorphWeightConfused },
		{ EWrongBodyFacialExpression::Determined, TEXT("Expr_Determined"), 1.00f, MorphWeightDetermined },
		{ EWrongBodyFacialExpression::Winking,    TEXT("Expr_Winking"),    1.00f, MorphWeightWinking },
	};

	const float Rate = bFacialExprLocked ? 18.0f : 10.0f;
	for (FExprMorphSlot& Slot : Slots)
	{
		const float Prev = Slot.CurrentWeight;
		const float Target = (TargetExpr == Slot.Expr) ? Slot.TargetScale : 0.0f;
		Slot.CurrentWeight = FMath::FInterpTo(Slot.CurrentWeight, Target, DeltaSeconds, Rate);
		if (!FMath::IsNearlyEqual(Slot.CurrentWeight, Prev, 0.0005f))
		{
			MeshComp->SetMorphTarget(Slot.MorphName, Slot.CurrentWeight);
		}
	}

	const float PrevBlink = MorphWeightBlink;
	MorphWeightBlink = bBlinkLocked ? 1.0f : TgtBlink;
	if (!FMath::IsNearlyEqual(MorphWeightBlink, PrevBlink, 0.0005f))
	{
		MeshComp->SetMorphTarget(TEXT("Expr_Blink"), MorphWeightBlink);
	}
}

void AWrongBodyCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	UpdatePlayLocomotionAnim();
	UpdateFacialExpressions(DeltaSeconds);

	// Track horizontal movement direction for swap momentum carry-over
	if (const UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		const FVector HorizVel(MoveComp->Velocity.X, MoveComp->Velocity.Y, 0.0f);
		if (HorizVel.SizeSquared() > 100.0f)
		{
			LastWorldMoveDir = HorizVel.GetSafeNormal();
		}
		else if (!MoveComp->IsFalling())
		{
			LastWorldMoveDir = FVector::ZeroVector;
		}
	}

	const AWrongBodyGameState* GS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyGameState>() : nullptr;
	const bool bSwapActive = !GS || GS->bEnableBodySwap;

	// Continue the previous owner's movement action briefly after a body swap
	if (bSwapActive && SwapInertiaRemaining > 0.0f)
	{
		SwapInertiaRemaining = FMath::Max(0.0f, SwapInertiaRemaining - DeltaSeconds);
		if (IsLocallyControlled() && !InheritedMoveDir.IsNearlyZero())
		{
			AddMovementInput(InheritedMoveDir, 1.0f);
		}
	}
	else if (!bSwapActive)
	{
		SwapInertiaRemaining = 0.0f;
		SwapJuiceTimer = 0.0f;
	}

	// Face overhead nameplate toward the local camera
	if (OverheadNameTag && GetNetMode() != NM_DedicatedServer)
	{
		if (const APlayerCameraManager* CamMgr = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			const FVector ToCam = CamMgr->GetCameraLocation() - OverheadNameTag->GetComponentLocation();
			OverheadNameTag->SetWorldRotation(ToCam.Rotation());
		}
	}

	// Swap Camera FOV Punch & Micro-Shake Juice
	if (IsLocallyControlled() && FollowCamera && CameraBoom)
	{
		float BaseFOV = 90.0f;
		if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			BaseFOV = GI->CameraFOV;
		}
		if (SwapJuiceTimer > 0.0f)
		{
			SwapJuiceTimer = FMath::Max(0.0f, SwapJuiceTimer - DeltaSeconds);
			const float Alpha = SwapJuiceTimer / 0.45f;
			FollowCamera->SetFieldOfView(FMath::Lerp(BaseFOV, BaseFOV + 18.0f, Alpha));
			const float Shake = Alpha * 10.0f;
			CameraBoom->SocketOffset = FVector(0.0f, FMath::Sin(GetWorld()->GetTimeSeconds() * 55.0f) * Shake, FMath::Cos(GetWorld()->GetTimeSeconds() * 48.0f) * Shake);
		}
		else if (!FMath::IsNearlyEqual(FollowCamera->FieldOfView, BaseFOV, 0.1f))
		{
			FollowCamera->SetFieldOfView(BaseFOV);
			CameraBoom->SocketOffset = FVector::ZeroVector;
		}
	}
}

void AWrongBodyCharacter::CapturePreSwapState(FVector& OutVelocity, EMovementMode& OutMode, FVector& OutMoveDir) const
{
	if (const UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		OutVelocity = MoveComp->Velocity;
		OutMode = MoveComp->MovementMode;
	}
	else
	{
		OutVelocity = FVector::ZeroVector;
		OutMode = MOVE_Walking;
	}
	OutMoveDir = LastWorldMoveDir;
}

void AWrongBodyCharacter::ApplyPostSwapState(const FVector& SavedVelocity, EMovementMode SavedMode, const FVector& SavedMoveDir, float InertiaDuration)
{
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->Velocity = SavedVelocity;
		if (SavedMode == MOVE_Falling)
		{
			MoveComp->SetMovementMode(MOVE_Falling);
		}
	}

	InheritedMoveDir = SavedMoveDir;
	SwapInertiaRemaining = SavedMoveDir.IsNearlyZero() ? 0.0f : InertiaDuration;
}

void AWrongBodyCharacter::ClientOnBodySwapped_Implementation(const FVector& SavedVelocity, EMovementMode SavedMode, const FVector& SavedMoveDir, float InertiaDuration)
{
	if (const AWrongBodyGameState* GS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyGameState>() : nullptr)
	{
		if (!GS->bEnableBodySwap)
		{
			return;
		}
	}
	EnsureInputMappingContext();
	UpdateOverheadNameTag();
	ApplyPostSwapState(SavedVelocity, SavedMode, SavedMoveDir, InertiaDuration);
	SwapJuiceTimer = 0.45f;

	if (USoundBase* SwapSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/StarterContent/Audio/Light01_Cue.Light01_Cue")))
	{
		UGameplayStatics::PlaySound2D(this, SwapSfx, 1.0f, 1.25f);
	}
	if (UParticleSystem* SparkVfx = LoadObject<UParticleSystem>(nullptr, TEXT("/Game/StarterContent/Particles/P_Sparks.P_Sparks")))
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), SparkVfx, GetActorLocation(), FRotator::ZeroRotator, FVector(0.35f));
	}
}

void AWrongBodyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	EnsureInputMappingContext();

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		}
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AWrongBodyCharacter::Move);
		}
		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AWrongBodyCharacter::Look);
		}
		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &AWrongBodyCharacter::Interact);
		}
	}
	else
	{
		UE_LOG(LogTemplateCharacter, Error, TEXT("'%s' Failed to find an Enhanced Input component!"), *GetNameSafe(this));
	}

	// Bind customizable keys from GameInstance (+ RMB throw convenience)
	FKey InteractKey = EKeys::E;
	FKey ThrowKey = EKeys::F;
	FKey JumpKey = EKeys::SpaceBar;
	if (UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
	{
		InteractKey = GI->InteractKey;
		ThrowKey = GI->ThrowKey;
		JumpKey = GI->JumpKey;
		GI->OnKeybindsChanged.AddWeakLambda(this, [this]()
		{
			if (InputComponent)
			{
				InputComponent->KeyBindings.Empty();
				SetupPlayerInputComponent(InputComponent);
			}
		});
	}

	PlayerInputComponent->BindKey(InteractKey, IE_Pressed, this, &AWrongBodyCharacter::Interact);
	PlayerInputComponent->BindKey(ThrowKey, IE_Pressed, this, &AWrongBodyCharacter::ThrowHeldItem);
	PlayerInputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AWrongBodyCharacter::ThrowHeldItem);
	if (JumpKey != EKeys::SpaceBar)
	{
		PlayerInputComponent->BindKey(JumpKey, IE_Pressed, this, &ACharacter::Jump);
		PlayerInputComponent->BindKey(JumpKey, IE_Released, this, &ACharacter::StopJumping);
	}
}

void AWrongBodyCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MovementVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		const FRotator Rotation = Controller->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		AddMovementInput(ForwardDirection, MovementVector.Y);
		AddMovementInput(RightDirection, MovementVector.X);
	}
}

void AWrongBodyCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookAxisVector = Value.Get<FVector2D>();

	if (Controller != nullptr)
	{
		float Sens = 1.0f;
		float YSign = 1.0f;
		if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			Sens = GI->MouseSensitivity;
			YSign = GI->bInvertY ? -1.0f : 1.0f;
		}
		AddControllerYawInput(LookAxisVector.X * Sens);
		AddControllerPitchInput(LookAxisVector.Y * Sens * YSign);
	}
}

void AWrongBodyCharacter::ThrowHeldItem()
{
	if (const AWrongBodyGameState* GS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyGameState>() : nullptr)
	{
		if (!GS->bEnableKitchenMissions)
		{
			return;
		}
	}
	if (!HeldItem)
	{
		return;
	}
	const FVector AimDir = FollowCamera ? FollowCamera->GetForwardVector() : GetActorForwardVector();
	ServerThrowItem(AimDir);
}

void AWrongBodyCharacter::ServerThrowItem_Implementation(FVector ThrowDirection)
{
	if (!HeldItem)
	{
		return;
	}
	const FVector Dir = ThrowDirection.GetSafeNormal();
	const FVector LaunchVel = Dir * ThrowForwardSpeed + FVector(0.0f, 0.0f, ThrowUpSpeed);
	HeldItem->SetHeldState(false, nullptr, LaunchVel);
	HeldItem = nullptr;
}

void AWrongBodyCharacter::OnCapsuleHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	if (!HasAuthority())
	{
		return;
	}
	AWrongBodyCharacter* OtherChar = Cast<AWrongBodyCharacter>(OtherActor);
	if (!OtherChar || OtherChar == this || !GetWorld())
	{
		return;
	}
	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastBumpTime < 0.6f)
	{
		return;
	}
	const float MySpeed = GetVelocity().Size2D();
	if (MySpeed > 240.0f)
	{
		LastBumpTime = Now;
		const FVector PushDir = (OtherChar->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		OtherChar->LaunchCharacter(PushDir * 320.0f + FVector(0.0f, 0.0f, 180.0f), false, true);
	}
}

void AWrongBodyCharacter::Interact()
{
	ServerInteract();
}

void AWrongBodyCharacter::ServerInteract_Implementation()
{
	if (const AWrongBodyGameState* GS = GetWorld() ? GetWorld()->GetGameState<AWrongBodyGameState>() : nullptr)
	{
		if (!GS->bEnableKitchenMissions)
		{
			return;
		}
	}

	TArray<AActor*> OverlappingActors;
	GetOverlappingActors(OverlappingActors);

	if (HeldItem)
	{
		// First check if standing at an Order Station to deliver
		for (AActor* Actor : OverlappingActors)
		{
			if (AWrongBodyOrderStation* Station = Cast<AWrongBodyOrderStation>(Actor))
			{
				if (Station->DeliverItem(HeldItem))
				{
					HeldItem = nullptr;
					return;
				}
			}
			if (AWrongBodyPrepStation* Prep = Cast<AWrongBodyPrepStation>(Actor))
			{
				if (Prep->StartPrep(HeldItem))
				{
					HeldItem = nullptr;
					return;
				}
			}
		}

		// Otherwise drop/toss the item forward
		const FVector TossVel = GetActorForwardVector() * 250.0f + FVector(0.0f, 0.0f, 150.0f);
		HeldItem->SetHeldState(false, nullptr, TossVel);
		HeldItem = nullptr;
		return;
	}

	// Pick up nearest overlapping CarryItem
	AWrongBodyCarryItem* BestItem = nullptr;
	float BestDistSq = TNumericLimits<float>::Max();
	for (AActor* Actor : OverlappingActors)
	{
		AWrongBodyCarryItem* Candidate = Cast<AWrongBodyCarryItem>(Actor);
		if (Candidate && !Candidate->bIsHeld)
		{
			const float DistSq = FVector::DistSquared(GetActorLocation(), Candidate->GetActorLocation());
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				BestItem = Candidate;
			}
		}
	}

	if (BestItem)
	{
		BestItem->SetHeldState(true, CarryAnchor);
		HeldItem = BestItem;
	}
}
