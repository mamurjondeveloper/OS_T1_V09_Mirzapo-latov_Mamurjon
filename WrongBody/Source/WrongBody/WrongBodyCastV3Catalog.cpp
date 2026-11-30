#include "WrongBodyCastV3Catalog.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

const TArray<FWrongBodyCastV3Info>& FWrongBodyCastV3Catalog::GetAll()
{
	static TArray<FWrongBodyCastV3Info> Catalog;
	if (Catalog.IsEmpty())
	{
		Catalog.Add({
			TEXT("M1_Spark"),
			FText::FromString(TEXT("SPARK")),
			false,
			FText::FromString(TEXT("SPEEDSTER")),
			FText::FromString(TEXT("Energetic streetwear runner with neon neckphones and quick reflexes.")),
			FLinearColor(0.98f, 0.80f, 0.10f, 1.0f),
			148.0f
		});
		Catalog.Add({
			TEXT("M2_Bolt"),
			FText::FromString(TEXT("BOLT")),
			false,
			FText::FromString(TEXT("LONGSTRIDE")),
			FText::FromString(TEXT("Tall cobalt windbreaker athlete with an aerodynamic visor.")),
			FLinearColor(0.10f, 0.50f, 0.98f, 1.0f),
			192.0f
		});
		Catalog.Add({
			TEXT("M3_Pudge"),
			FText::FromString(TEXT("PUDGE")),
			false,
			FText::FromString(TEXT("HEAVYWEIGHT")),
			FText::FromString(TEXT("Jolly orange puffy-vest powerhouse carrying a rugged trail pack.")),
			FLinearColor(0.96f, 0.44f, 0.08f, 1.0f),
			158.0f
		});
		Catalog.Add({
			TEXT("M4_Ace"),
			FText::FromString(TEXT("ACE")),
			false,
			FText::FromString(TEXT("COMPETITOR")),
			FText::FromString(TEXT("Focused crimson varsity captain sporting a signature headband.")),
			FLinearColor(0.88f, 0.14f, 0.16f, 1.0f),
			176.0f
		});
		Catalog.Add({
			TEXT("F1_Bubble"),
			FText::FromString(TEXT("BUBBLE")),
			true,
			FText::FromString(TEXT("PARTY STAR")),
			FText::FromString(TEXT("Cheerful bubblegum-pink twin-buns dynamo with a golden star pack.")),
			FLinearColor(0.98f, 0.48f, 0.72f, 1.0f),
			146.0f
		});
		Catalog.Add({
			TEXT("F2_Nova"),
			FText::FromString(TEXT("NOVA")),
			true,
			FText::FromString(TEXT("NEON MYSTIC")),
			FText::FromString(TEXT("Cool violet hoodie tactician with glowing cyan wrist bands.")),
			FLinearColor(0.56f, 0.24f, 0.92f, 1.0f),
			186.0f
		});
		Catalog.Add({
			TEXT("F3_Sunny"),
			FText::FromString(TEXT("SUNNY")),
			true,
			FText::FromString(TEXT("TRAILBLAZER")),
			FText::FromString(TEXT("Upbeat lime-green overall explorer with protective kneepads.")),
			FLinearColor(0.54f, 0.84f, 0.20f, 1.0f),
			160.0f
		});
		Catalog.Add({
			TEXT("F4_Blaze"),
			FText::FromString(TEXT("BLAZE")),
			true,
			FText::FromString(TEXT("STRIKER")),
			FText::FromString(TEXT("Fierce coral track-jacket sprinter built for clutch deliveries.")),
			FLinearColor(0.95f, 0.28f, 0.22f, 1.0f),
			166.0f
		});
	}
	return Catalog;
}

const FWrongBodyCastV3Info* FWrongBodyCastV3Catalog::FindById(FName CharacterId)
{
	for (const FWrongBodyCastV3Info& Info : GetAll())
	{
		if (Info.CharacterId == CharacterId)
		{
			return &Info;
		}
	}
	return nullptr;
}

bool FWrongBodyCastV3Catalog::IsValidId(FName CharacterId)
{
	return FindById(CharacterId) != nullptr;
}

FName FWrongBodyCastV3Catalog::GetDefaultId()
{
	return TEXT("M1_Spark");
}

FString FWrongBodyCastV3Catalog::GetMeshPath(FName CharacterId, const TCHAR* Slot)
{
	const FString IdStr = CharacterId.ToString();
	return FString::Printf(TEXT("/Game/WrongBody/Characters/Cast_V3/%s/SK_CastV3_%s_%s.SK_CastV3_%s_%s"),
		*IdStr, *IdStr, Slot, *IdStr, Slot);
}

FString FWrongBodyCastV3Catalog::GetAnimPath(FName CharacterId, const TCHAR* AnimSuffix)
{
	const FString IdStr = CharacterId.ToString();
	return FString::Printf(TEXT("/Game/WrongBody/Characters/Cast_V3/%s/Anims/%s_%s.%s_%s"),
		*IdStr, *IdStr, AnimSuffix, *IdStr, AnimSuffix);
}

FString FWrongBodyCustomizationData::SerializeToString() const
{
	return FString::Printf(TEXT("%s|%d|%d|%d|%d|%d|%d|%d|%d|%d|%d"),
		*CharacterId.ToString(),
		HairstyleId,
		HairColorIndex,
		OutfitId,
		bShowSignatureAcc ? 1 : 0,
		HeadAccId,
		FaceAccId,
		BackAccId,
		PrimaryColorIndex,
		SecondaryColorIndex,
		AccentColorIndex);
}

bool FWrongBodyCustomizationData::DeserializeFromString(const FString& InStr, FWrongBodyCustomizationData& OutData)
{
	TArray<FString> Parts;
	InStr.ParseIntoArray(Parts, TEXT("|"), false);
	if (Parts.Num() != 11)
	{
		return false;
	}
	OutData.CharacterId = FName(*Parts[0]);
	OutData.HairstyleId = FCString::Atoi(*Parts[1]);
	OutData.HairColorIndex = FCString::Atoi(*Parts[2]);
	OutData.OutfitId = FCString::Atoi(*Parts[3]);
	OutData.bShowSignatureAcc = FCString::Atoi(*Parts[4]) != 0;
	OutData.HeadAccId = FCString::Atoi(*Parts[5]);
	OutData.FaceAccId = FCString::Atoi(*Parts[6]);
	OutData.BackAccId = FCString::Atoi(*Parts[7]);
	OutData.PrimaryColorIndex = FCString::Atoi(*Parts[8]);
	OutData.SecondaryColorIndex = FCString::Atoi(*Parts[9]);
	OutData.AccentColorIndex = FCString::Atoi(*Parts[10]);
	FWrongBodyCastV3Catalog::SanitizeCustomization(OutData);
	return true;
}

const TArray<FWrongBodyColorSwatch>& FWrongBodyCastV3Catalog::GetColorPalette()
{
	static TArray<FWrongBodyColorSwatch> Palette;
	if (Palette.Num() == 0)
	{
		Palette.Add({ TEXT("SolarGold"),     FText::FromString(TEXT("SOLAR GOLD")),     FLinearColor(1.00f, 0.78f, 0.12f, 1.0f) });
		Palette.Add({ TEXT("ElectricCyan"),  FText::FromString(TEXT("ELECTRIC CYAN")),  FLinearColor(0.10f, 0.86f, 0.98f, 1.0f) });
		Palette.Add({ TEXT("CrimsonBlaze"),  FText::FromString(TEXT("CRIMSON BLAZE")),  FLinearColor(0.92f, 0.16f, 0.18f, 1.0f) });
		Palette.Add({ TEXT("CobaltSurge"),   FText::FromString(TEXT("COBALT SURGE")),   FLinearColor(0.14f, 0.44f, 0.96f, 1.0f) });
		Palette.Add({ TEXT("BubblePink"),    FText::FromString(TEXT("BUBBLEGUM")),      FLinearColor(0.98f, 0.44f, 0.74f, 1.0f) });
		Palette.Add({ TEXT("NeonViolet"),    FText::FromString(TEXT("NEON VIOLET")),    FLinearColor(0.62f, 0.22f, 0.96f, 1.0f) });
		Palette.Add({ TEXT("LimeDash"),      FText::FromString(TEXT("LIME DASH")),      FLinearColor(0.48f, 0.88f, 0.18f, 1.0f) });
		Palette.Add({ TEXT("TangerinePop"),  FText::FromString(TEXT("TANGERINE")),      FLinearColor(0.98f, 0.46f, 0.08f, 1.0f) });
		Palette.Add({ TEXT("ArcticWhite"),   FText::FromString(TEXT("ARCTIC WHITE")),   FLinearColor(0.94f, 0.96f, 0.99f, 1.0f) });
		Palette.Add({ TEXT("MidnightSlate"), FText::FromString(TEXT("MIDNIGHT")),       FLinearColor(0.14f, 0.16f, 0.22f, 1.0f) });
	}
	return Palette;
}

const TArray<FWrongBodyOutfitTheme>& FWrongBodyCastV3Catalog::GetOutfitThemes()
{
	static TArray<FWrongBodyOutfitTheme> Themes;
	if (Themes.Num() == 0)
	{
		Themes.Add({ FText::FromString(TEXT("CHARACTER DEFAULT")), -1, -1, -1 });
		Themes.Add({ FText::FromString(TEXT("TROPICAL SUN")),       0,  1,  7 });
		Themes.Add({ FText::FromString(TEXT("VOLCANO EMBER")),      2,  9,  7 });
		Themes.Add({ FText::FromString(TEXT("OCEAN BREEZE")),       3,  1,  8 });
		Themes.Add({ FText::FromString(TEXT("CYBER NEON")),         5,  9,  1 });
		Themes.Add({ FText::FromString(TEXT("BUBBLEGUM POP")),      4,  8,  0 });
		Themes.Add({ FText::FromString(TEXT("EMERALD DASH")),       6,  9,  0 });
		Themes.Add({ FText::FromString(TEXT("STEALTH OPS")),        9,  9,  2 });
	}
	return Themes;
}

const TArray<FWrongBodyAccOption>& FWrongBodyCastV3Catalog::GetHeadAccOptions()
{
	static TArray<FWrongBodyAccOption> Opts;
	if (Opts.Num() == 0)
	{
		Opts.Add({ 0, FText::FromString(TEXT("NONE")),           nullptr });
		Opts.Add({ 1, FText::FromString(TEXT("CHEF HAT")),       TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Head_1.SM_Elem_Head_1") });
		Opts.Add({ 2, FText::FromString(TEXT("ROYAL CROWN")),    TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Head_2.SM_Elem_Head_2") });
		Opts.Add({ 3, FText::FromString(TEXT("CYBER CAT EARS")), TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Head_3.SM_Elem_Head_3") });
		Opts.Add({ 4, FText::FromString(TEXT("PIRATE BANDANA")), TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Head_4.SM_Elem_Head_4") });
		Opts.Add({ 5, FText::FromString(TEXT("NEON HEADSET")),   TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Head_5.SM_Elem_Head_5") });
	}
	return Opts;
}

const TArray<FWrongBodyAccOption>& FWrongBodyCastV3Catalog::GetFaceAccOptions()
{
	static TArray<FWrongBodyAccOption> Opts;
	if (Opts.Num() == 0)
	{
		Opts.Add({ 0, FText::FromString(TEXT("NONE")),           nullptr });
		Opts.Add({ 1, FText::FromString(TEXT("GOLD AVIATORS")),  TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Face_1.SM_Elem_Face_1") });
		Opts.Add({ 2, FText::FromString(TEXT("CYBER VISOR")),    TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Face_2.SM_Elem_Face_2") });
		Opts.Add({ 3, FText::FromString(TEXT("SCHOLAR ROUNDS")), TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Face_3.SM_Elem_Face_3") });
		Opts.Add({ 4, FText::FromString(TEXT("STARRY SHADES")),  TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Face_4.SM_Elem_Face_4") });
		Opts.Add({ 5, FText::FromString(TEXT("MAGENTA SHADES")), TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Face_5.SM_Elem_Face_5") });
	}
	return Opts;
}

const TArray<FWrongBodyAccOption>& FWrongBodyCastV3Catalog::GetBackAccOptions()
{
	static TArray<FWrongBodyAccOption> Opts;
	if (Opts.Num() == 0)
	{
		Opts.Add({ 0, FText::FromString(TEXT("NONE")),            nullptr });
		Opts.Add({ 1, FText::FromString(TEXT("EXPLORER PACK")),   TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Back_1.SM_Elem_Back_1") });
		Opts.Add({ 2, FText::FromString(TEXT("CELESTIAL WINGS")), TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Back_2.SM_Elem_Back_2") });
		Opts.Add({ 3, FText::FromString(TEXT("TURBO JETPACK")),   TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Back_3.SM_Elem_Back_3") });
		Opts.Add({ 4, FText::FromString(TEXT("HERO CAPE")),       TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Back_4.SM_Elem_Back_4") });
		Opts.Add({ 5, FText::FromString(TEXT("STAR SHIELD")),     TEXT("/Game/WrongBody/Meshes/Elementary/SM_Elem_Back_5.SM_Elem_Back_5") });
	}
	return Opts;
}

FWrongBodyCustomizationData FWrongBodyCastV3Catalog::MakeDefaultCustomization(FName CharacterId)
{
	FWrongBodyCustomizationData Data;
	Data.CharacterId = IsValidId(CharacterId) ? CharacterId : GetDefaultId();
	return Data;
}

void FWrongBodyCastV3Catalog::SanitizeCustomization(FWrongBodyCustomizationData& InOutData)
{
	if (!IsValidId(InOutData.CharacterId))
	{
		InOutData.CharacterId = GetDefaultId();
	}
	const int32 NumColors = GetColorPalette().Num();
	InOutData.HairstyleId = FMath::Clamp(InOutData.HairstyleId, 0, 1);
	InOutData.HairColorIndex = FMath::Clamp(InOutData.HairColorIndex, -1, NumColors - 1);
	InOutData.OutfitId = 0; // Single rigged Outfit mesh per Cast_V3 skeleton
	InOutData.HeadAccId = FMath::Clamp(InOutData.HeadAccId, 0, GetHeadAccOptions().Num() - 1);
	InOutData.FaceAccId = FMath::Clamp(InOutData.FaceAccId, 0, GetFaceAccOptions().Num() - 1);
	InOutData.BackAccId = FMath::Clamp(InOutData.BackAccId, 0, GetBackAccOptions().Num() - 1);
	InOutData.PrimaryColorIndex = FMath::Clamp(InOutData.PrimaryColorIndex, -1, NumColors - 1);
	InOutData.SecondaryColorIndex = FMath::Clamp(InOutData.SecondaryColorIndex, -1, NumColors - 1);
	InOutData.AccentColorIndex = FMath::Clamp(InOutData.AccentColorIndex, -1, NumColors - 1);
}

void FWrongBodyCastV3Catalog::GatherCustomizationAssetPaths(const FWrongBodyCustomizationData& Data, TArray<FSoftObjectPath>& OutPaths)
{
	FWrongBodyCustomizationData Clean = Data;
	SanitizeCustomization(Clean);

	if (Clean.HeadAccId > 0)
	{
		const auto& Opts = GetHeadAccOptions();
		if (Opts.IsValidIndex(Clean.HeadAccId) && Opts[Clean.HeadAccId].AssetPath)
		{
			OutPaths.Add(FSoftObjectPath(Opts[Clean.HeadAccId].AssetPath));
		}
	}
	if (Clean.FaceAccId > 0)
	{
		const auto& Opts = GetFaceAccOptions();
		if (Opts.IsValidIndex(Clean.FaceAccId) && Opts[Clean.FaceAccId].AssetPath)
		{
			OutPaths.Add(FSoftObjectPath(Opts[Clean.FaceAccId].AssetPath));
		}
	}
	if (Clean.BackAccId > 0)
	{
		const auto& Opts = GetBackAccOptions();
		if (Opts.IsValidIndex(Clean.BackAccId) && Opts[Clean.BackAccId].AssetPath)
		{
			OutPaths.Add(FSoftObjectPath(Opts[Clean.BackAccId].AssetPath));
		}
	}
}

void FWrongBodyCastV3Catalog::ApplyCustomizationToMeshes(
	UObject* Outer,
	USkeletalMeshComponent* BaseMesh,
	USkeletalMeshComponent* HairMesh,
	USkeletalMeshComponent* OutfitMesh,
	USkeletalMeshComponent* SigAccMesh,
	UStaticMeshComponent* HeadAccMesh,
	UStaticMeshComponent* FaceAccMesh,
	UStaticMeshComponent* BackAccMesh,
	const FWrongBodyCustomizationData& RawData)
{
	FWrongBodyCustomizationData Data = RawData;
	SanitizeCustomization(Data);

	const FWrongBodyCastV3Info* CharInfo = FindById(Data.CharacterId);
	const float HeightScale = CharInfo ? FMath::Clamp(CharInfo->PreviewHeightCm / 168.0f, 0.85f, 1.18f) : 1.0f;

	// 1. Visibility toggles (preserve skeleton & avoid recreating meshes)
	if (HairMesh)
	{
		HairMesh->SetVisibility(Data.HairstyleId == 0 && HairMesh->GetSkeletalMeshAsset() != nullptr);
	}
	if (OutfitMesh)
	{
		OutfitMesh->SetVisibility(OutfitMesh->GetSkeletalMeshAsset() != nullptr);
	}
	if (SigAccMesh)
	{
		SigAccMesh->SetVisibility(Data.bShowSignatureAcc && SigAccMesh->GetSkeletalMeshAsset() != nullptr);
	}

	// 2. Reset material overrides cleanly so Default (-1) always restores original MI_CastV3_*
	for (USkeletalMeshComponent* Comp : { BaseMesh, HairMesh, OutfitMesh, SigAccMesh })
	{
		if (Comp)
		{
			Comp->EmptyOverrideMaterials();
		}
	}

	const TArray<FWrongBodyColorSwatch>& Palette = GetColorPalette();
	auto ApplySlotColor = [Outer, &Palette](USkeletalMeshComponent* Comp, const TCHAR* Suffix, int32 ColorIdx)
	{
		if (!Comp || !Palette.IsValidIndex(ColorIdx)) return;
		const FLinearColor& Col = Palette[ColorIdx].Color;
		const TArray<FName> SlotNames = Comp->GetMaterialSlotNames();
		const int32 NumMats = Comp->GetNumMaterials();
		for (int32 i = 0; i < NumMats; ++i)
		{
			if (!SlotNames.IsValidIndex(i) || !SlotNames[i].ToString().EndsWith(Suffix))
			{
				continue;
			}
			UMaterialInterface* BaseMat = Comp->GetMaterial(i);
			if (!BaseMat) continue;
			UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(BaseMat);
			if (!MID)
			{
				MID = UMaterialInstanceDynamic::Create(BaseMat, Outer ? Outer : Comp);
				Comp->SetMaterial(i, MID);
			}
			if (MID)
			{
				MID->SetVectorParameterValue(TEXT("BaseColor"), Col);
				MID->SetVectorParameterValue(TEXT("EmissiveColor"), Col);
			}
		}
	};

	if (Data.HairColorIndex >= 0)
	{
		ApplySlotColor(BaseMesh, TEXT("_Hair"), Data.HairColorIndex);
		ApplySlotColor(HairMesh, TEXT("_Hair"), Data.HairColorIndex);
	}
	if (Data.PrimaryColorIndex >= 0)
	{
		ApplySlotColor(OutfitMesh, TEXT("_Top"), Data.PrimaryColorIndex);
		ApplySlotColor(OutfitMesh, TEXT("_Shoe"), Data.PrimaryColorIndex);
		ApplySlotColor(SigAccMesh, TEXT("_Dark"), Data.PrimaryColorIndex);
	}
	if (Data.SecondaryColorIndex >= 0)
	{
		ApplySlotColor(OutfitMesh, TEXT("_Bottom"), Data.SecondaryColorIndex);
	}
	if (Data.AccentColorIndex >= 0)
	{
		ApplySlotColor(HairMesh, TEXT("_Acc"), Data.AccentColorIndex);
		ApplySlotColor(SigAccMesh, TEXT("_Acc"), Data.AccentColorIndex);
	}

	// 3. Static-mesh accessories attached safely to Cast_V3 head / spine_03 bones
	auto ApplyStaticAcc = [BaseMesh, Outer, &Palette, &Data](
		UStaticMeshComponent* Comp,
		const TArray<FWrongBodyAccOption>& Opts,
		int32 OptId,
		FName BoneName,
		const FVector& Offset,
		const FRotator& RelRot,
		const FVector& Scale)
	{
		if (!Comp) return;
		if (!BaseMesh || OptId <= 0 || !Opts.IsValidIndex(OptId) || !Opts[OptId].AssetPath)
		{
			Comp->SetVisibility(false);
			return;
		}
		if (UStaticMesh* SM = LoadObject<UStaticMesh>(nullptr, Opts[OptId].AssetPath))
		{
			if (Comp->GetStaticMesh() != SM)
			{
				Comp->SetStaticMesh(SM);
			}
			Comp->AttachToComponent(BaseMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, BoneName);
			Comp->SetRelativeLocation(Offset);
			Comp->SetRelativeRotation(RelRot);
			Comp->SetRelativeScale3D(Scale);
			Comp->SetVisibility(true);

			if (Data.AccentColorIndex >= 0 && Palette.IsValidIndex(Data.AccentColorIndex))
			{
				const FLinearColor& AccCol = Palette[Data.AccentColorIndex].Color;
				if (UMaterialInterface* Mat = Comp->GetMaterial(0))
				{
					UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mat);
					if (!MID)
					{
						MID = UMaterialInstanceDynamic::Create(Mat, Outer ? Outer : Comp);
						Comp->SetMaterial(0, MID);
					}
					if (MID)
					{
						MID->SetVectorParameterValue(TEXT("Color"), AccCol);
						MID->SetVectorParameterValue(TEXT("BaseColor"), AccCol);
					}
				}
			}
			else
			{
				Comp->EmptyOverrideMaterials();
			}
		}
		else
		{
			Comp->SetVisibility(false);
		}
	};

	const FName HeadBone(TEXT("head"));
	const FName SpineBone(TEXT("spine_03"));
	// Cast_V3 head and spine_03 bones have Roll=+90 deg (-Y=Up, +Z=Front), so -90 deg Roll aligns static meshes upright.
	const FRotator BoneAlignRot(0.0f, 0.0f, -90.0f);
	ApplyStaticAcc(HeadAccMesh, GetHeadAccOptions(), Data.HeadAccId, HeadBone, FVector(0.0f, -15.0f * HeightScale, 0.0f), BoneAlignRot, FVector(1.05f * HeightScale));
	ApplyStaticAcc(FaceAccMesh, GetFaceAccOptions(), Data.FaceAccId, HeadBone, FVector(0.0f, -4.5f * HeightScale, 9.5f * HeightScale), BoneAlignRot, FVector(1.02f * HeightScale));
	ApplyStaticAcc(BackAccMesh, GetBackAccOptions(), Data.BackAccId, SpineBone, FVector(0.0f, 0.0f, -9.0f * HeightScale), BoneAlignRot, FVector(0.96f * HeightScale));
}
