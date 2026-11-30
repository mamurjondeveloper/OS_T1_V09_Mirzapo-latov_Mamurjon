#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "WrongBodyCastV3Catalog.generated.h"

class USkeletalMeshComponent;
class UStaticMeshComponent;

USTRUCT(BlueprintType)
struct WRONGBODY_API FWrongBodyCastV3Info
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|CastV3")
	FName CharacterId;

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|CastV3")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|CastV3")
	bool bIsFemale = false;

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|CastV3")
	FText RoleTag;

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|CastV3")
	FText Description;

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|CastV3")
	FLinearColor AccentColor = FLinearColor::White;

	UPROPERTY(BlueprintReadOnly, Category = "WrongBody|CastV3")
	float PreviewHeightCm = 165.0f;
};

USTRUCT(BlueprintType)
struct WRONGBODY_API FWrongBodyCustomizationData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Customization")
	FName CharacterId = TEXT("M1_Spark");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Customization")
	int32 HairstyleId = 0; // 0 = Signature Hair, 1 = Clean / Hat-Ready

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Customization")
	int32 HairColorIndex = -1; // -1 = Character Default, 0..9 = Palette

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Customization")
	int32 OutfitId = 0; // 0 = Signature Outfit

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Customization")
	bool bShowSignatureAcc = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Customization")
	int32 HeadAccId = 0; // 0 = None, 1..5 = SM_Elem_Head_1..5

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Customization")
	int32 FaceAccId = 0; // 0 = None, 1..5 = SM_Elem_Face_1..5

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Customization")
	int32 BackAccId = 0; // 0 = None, 1..5 = SM_Elem_Back_1..5

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Customization")
	int32 PrimaryColorIndex = -1; // -1 = Character Default, 0..9 = Palette

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Customization")
	int32 SecondaryColorIndex = -1; // -1 = Character Default, 0..9 = Palette

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Customization")
	int32 AccentColorIndex = -1; // -1 = Character Default, 0..9 = Palette

	bool operator==(const FWrongBodyCustomizationData& Other) const
	{
		return CharacterId == Other.CharacterId
			&& HairstyleId == Other.HairstyleId
			&& HairColorIndex == Other.HairColorIndex
			&& OutfitId == Other.OutfitId
			&& bShowSignatureAcc == Other.bShowSignatureAcc
			&& HeadAccId == Other.HeadAccId
			&& FaceAccId == Other.FaceAccId
			&& BackAccId == Other.BackAccId
			&& PrimaryColorIndex == Other.PrimaryColorIndex
			&& SecondaryColorIndex == Other.SecondaryColorIndex
			&& AccentColorIndex == Other.AccentColorIndex;
	}

	bool operator!=(const FWrongBodyCustomizationData& Other) const
	{
		return !(*this == Other);
	}

	FString SerializeToString() const;
	static bool DeserializeFromString(const FString& InStr, FWrongBodyCustomizationData& OutData);
};

struct WRONGBODY_API FWrongBodyColorSwatch
{
	FName Id;
	FText Label;
	FLinearColor Color;
};

struct WRONGBODY_API FWrongBodyOutfitTheme
{
	FText Label;
	int32 PrimaryIdx = -1;
	int32 SecondaryIdx = -1;
	int32 AccentIdx = -1;
};

struct WRONGBODY_API FWrongBodyAccOption
{
	int32 Id = 0;
	FText Label;
	const TCHAR* AssetPath = nullptr;
};

class WRONGBODY_API FWrongBodyCastV3Catalog
{
public:
	static const TArray<FWrongBodyCastV3Info>& GetAll();
	static const FWrongBodyCastV3Info* FindById(FName CharacterId);
	static bool IsValidId(FName CharacterId);
	static FName GetDefaultId();

	static FString GetMeshPath(FName CharacterId, const TCHAR* Slot); // Base, Hair, Outfit, Acc
	static FString GetAnimPath(FName CharacterId, const TCHAR* AnimSuffix); // MM_Idle, MM_Walk_Fwd, etc.

	static const TArray<FWrongBodyColorSwatch>& GetColorPalette();
	static const TArray<FWrongBodyOutfitTheme>& GetOutfitThemes();
	static const TArray<FWrongBodyAccOption>& GetHeadAccOptions();
	static const TArray<FWrongBodyAccOption>& GetFaceAccOptions();
	static const TArray<FWrongBodyAccOption>& GetBackAccOptions();

	static FWrongBodyCustomizationData MakeDefaultCustomization(FName CharacterId);
	static void SanitizeCustomization(FWrongBodyCustomizationData& InOutData);
	static void GatherCustomizationAssetPaths(const FWrongBodyCustomizationData& Data, TArray<FSoftObjectPath>& OutPaths);

	static void ApplyCustomizationToMeshes(
		UObject* Outer,
		USkeletalMeshComponent* BaseMesh,
		USkeletalMeshComponent* HairMesh,
		USkeletalMeshComponent* OutfitMesh,
		USkeletalMeshComponent* SigAccMesh,
		UStaticMeshComponent* HeadAccMesh,
		UStaticMeshComponent* FaceAccMesh,
		UStaticMeshComponent* BackAccMesh,
		const FWrongBodyCustomizationData& RawData);
};
