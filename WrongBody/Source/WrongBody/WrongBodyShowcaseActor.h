#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/StreamableManager.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyShowcaseActor.generated.h"

class USkeletalMeshComponent;
class UPoseableMeshComponent;
class UStaticMeshComponent;
class USceneCaptureComponent2D;
class UPointLightComponent;
class UTextureRenderTarget2D;
class UMaterialInstanceDynamic;
class UWrongBodyGameInstance;

UCLASS()
class WRONGBODY_API AWrongBodyShowcaseActor : public AActor
{
	GENERATED_BODY()

public:
	AWrongBodyShowcaseActor();

	virtual void Tick(float DeltaSeconds) override;

	void InitializeStudio();
	void SetCaptureEnabled(bool bEnable);
	void SetTurntableRotation(float InYawDeg, float InPitchDeg = 0.0f);
	void ApplyLoadout(const UWrongBodyGameInstance* GI, int32 ActiveCategory, int32 PreviewItemIdx);
	void ApplyCastV3Preview(FName CharacterId);
	void ApplyCastV3Customization(const FWrongBodyCustomizationData& Data);
	void ClearCastV3Preview();
	FName GetCurrentCastV3Id() const { return CurrentCastV3Id; }

	UMaterialInstanceDynamic* GetShowcaseUIMaterial() const { return ShowcaseUIMID; }

protected:
	virtual void BeginPlay() override;

	UPROPERTY() USceneComponent* RootPivot = nullptr;
	UPROPERTY() USceneComponent* TurntablePivot = nullptr;
	UPROPERTY() USkeletalMeshComponent* HeroMesh = nullptr;
	UPROPERTY() UPoseableMeshComponent* PoseHeroMesh = nullptr;
	UPROPERTY() UStaticMeshComponent* CustomHeroMesh = nullptr;

	// Rigged modular character layers driven by HeroMesh via SetLeaderPoseComponent
	UPROPERTY() USkeletalMeshComponent* SkelHairMesh = nullptr;
	UPROPERTY() USkeletalMeshComponent* SkelUnderTeeMesh = nullptr;
	UPROPERTY() USkeletalMeshComponent* SkelOutfitMesh = nullptr;
	UPROPERTY() USkeletalMeshComponent* SkelPantsMesh = nullptr;
	UPROPERTY() USkeletalMeshComponent* SkelShoesMesh = nullptr;
	UPROPERTY() USkeletalMeshComponent* SkelNeckMesh = nullptr;
	UPROPERTY() USkeletalMeshComponent* SkelHatMesh = nullptr;
	UPROPERTY() USkeletalMeshComponent* SkelFaceAccMesh = nullptr;
	UPROPERTY() USkeletalMeshComponent* SkelBackMesh = nullptr;
	UPROPERTY() USkeletalMeshComponent* SkelHandsMesh = nullptr;

	UPROPERTY() UStaticMeshComponent* AccHatMesh = nullptr;
	UPROPERTY() UStaticMeshComponent* AccFaceMesh = nullptr;
	UPROPERTY() UStaticMeshComponent* AccBackMesh = nullptr;
	UPROPERTY() UStaticMeshComponent* AccHandMeshL = nullptr;
	UPROPERTY() UStaticMeshComponent* AccHandMeshR = nullptr;

	UPROPERTY() UStaticMeshComponent* PedestalMesh = nullptr;
	UPROPERTY() UStaticMeshComponent* AuraMesh = nullptr;

	UPROPERTY() USceneCaptureComponent2D* CaptureComp = nullptr;
	UPROPERTY() UPointLightComponent* KeyLight = nullptr;
	UPROPERTY() UPointLightComponent* RimLight = nullptr;
	UPROPERTY() UPointLightComponent* FillLight = nullptr;

	UPROPERTY() UTextureRenderTarget2D* ShowcaseRT = nullptr;
	UPROPERTY() UMaterialInstanceDynamic* ShowcaseUIMID = nullptr;

	bool bLastFemale = false;
	bool bGenderInitialized = false;
	int32 LastEmoteIdx = -1;
	int32 LastEffectIdx = 0;

	bool bShowingCastV3 = false;
	bool bHasPendingCastV3Custom = false;
	FName CurrentCastV3Id = NAME_None;
	FName PendingCastV3Id = NAME_None;
	FWrongBodyCustomizationData PendingCastV3Custom;
	float PreviewFocusZ = 92.0f;
	float PreviewDist = 275.0f;
	TSharedPtr<FStreamableHandle> CastV3StreamHandle;

	void ApplyCastV3AssetsLoaded(FName CharacterId);

	void RebuildCharacterSkeleton(bool bIsFemale);
	void SetModularSkeletalLayer(USkeletalMeshComponent* Comp, const TCHAR* MeshPath);
	void AttachAccessory(UStaticMeshComponent* Comp, const TCHAR* MeshPath, FName BoneName, const FVector& Offset, const FVector& Scale);
	void TintSkeletalMaterial(USkeletalMeshComponent* Comp, FName SlotName, const FLinearColor& Color, const FLinearColor& Emissive = FLinearColor::Black);
	void PaintSlot(UStaticMeshComponent* Comp, int32 SlotIndex, const FLinearColor& Color, const FLinearColor& Emissive = FLinearColor::Black, float Roughness = 0.42f, float Metallic = 0.12f);
};
