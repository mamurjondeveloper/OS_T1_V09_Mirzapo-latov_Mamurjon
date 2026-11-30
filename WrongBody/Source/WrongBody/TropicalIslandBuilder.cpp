#include "TropicalIslandBuilder.h"

#if WITH_EDITOR
#include "Landscape.h"
#include "LandscapeProxy.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeDataAccess.h"
#include "WaterZoneActor.h"
#include "WaterBodyOceanActor.h"
#include "WaterBodyOceanComponent.h"
#include "WaterSplineComponent.h"
#include "WaterWaves.h"
#include "GerstnerWaterWaves.h"
#include "NiagaraSystem.h"
#include "NiagaraEmitter.h"
#include "NiagaraEmitterHandle.h"
#include "NiagaraSpriteRendererProperties.h"
#include "NiagaraMeshRendererProperties.h"
#include "NiagaraRibbonRendererProperties.h"
#include "NiagaraLightRendererProperties.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpression.h"
#include "Materials/MaterialParameterCollection.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Editor.h"

static ULandscapeLayerInfoObject* CreateOrLoadLayerInfo(const FString& Folder, FName LayerName, bool bNoWeightBlend)
{
	const FString AssetName = FString::Printf(TEXT("LayerInfo_%s"), *LayerName.ToString());
	const FString PackagePath = Folder / AssetName;
	const FString ObjectPath = PackagePath + TEXT(".") + AssetName;

	if (ULandscapeLayerInfoObject* Existing = LoadObject<ULandscapeLayerInfoObject>(nullptr, *ObjectPath))
	{
		Existing->LayerName = LayerName;
		Existing->bNoWeightBlend = bNoWeightBlend ? 1 : 0;
		Existing->MarkPackageDirty();
		return Existing;
	}

	UPackage* Pkg = CreatePackage(*PackagePath);
	ULandscapeLayerInfoObject* Info = NewObject<ULandscapeLayerInfoObject>(Pkg, *AssetName, RF_Public | RF_Standalone);
	if (Info)
	{
		Info->LayerName = LayerName;
		Info->bNoWeightBlend = bNoWeightBlend ? 1 : 0;
		Info->Hardness = (LayerName == TEXT("CliffRock")) ? 0.9f : 0.35f;
		Info->LayerUsageDebugColor = Info->GenerateLayerUsageDebugColor();
		FAssetRegistryModule::AssetCreated(Info);
		Pkg->MarkPackageDirty();

		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		const FString Filename = FPackageName::LongPackageNameToFilename(PackagePath, FPackageName::GetAssetPackageExtension());
		UPackage::SavePackage(Pkg, Info, *Filename, SaveArgs);
	}
	return Info;
}

ALandscape* UTropicalIslandBuilder::BuildTropicalLandscape(
	const FString& RawHeightAndLayersPath,
	UMaterialInterface* LandscapeMaterial,
	const FString& LayerInfoFolder)
{
	TArray<uint8> Bytes;
	if (!FFileHelper::LoadFileToArray(Bytes, *RawHeightAndLayersPath) || Bytes.Num() < 16)
	{
		UE_LOG(LogTemp, Error, TEXT("BuildTropicalLandscape: Failed to load %s"), *RawHeightAndLayersPath);
		return nullptr;
	}

	const int32 GridSize = *reinterpret_cast<const int32*>(Bytes.GetData());
	const int64 VertexCount = static_cast<int64>(GridSize) * static_cast<int64>(GridSize);
	const int64 ExpectedBytes = 4 + VertexCount * 2 + VertexCount * 4;
	if (GridSize < 8 || Bytes.Num() != ExpectedBytes)
	{
		UE_LOG(LogTemp, Error, TEXT("BuildTropicalLandscape: Invalid binary size (%d != %lld, Grid=%d)"), Bytes.Num(), ExpectedBytes, GridSize);
		return nullptr;
	}

	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		UE_LOG(LogTemp, Error, TEXT("BuildTropicalLandscape: No editor world"));
		return nullptr;
	}

	const uint8* Ptr = Bytes.GetData() + 4;
	TArray<uint16> HeightData;
	HeightData.SetNumUninitialized(VertexCount);
	FMemory::Memcpy(HeightData.GetData(), Ptr, VertexCount * 2);
	Ptr += VertexCount * 2;

	static const FName LayerNames[4] = {
		FName(TEXT("WetSand")),
		FName(TEXT("DrySand")),
		FName(TEXT("Grass")),
		FName(TEXT("CliffRock"))
	};

	TArray<FLandscapeImportLayerInfo> LayerInfos;
	LayerInfos.Reserve(4);
	for (int32 i = 0; i < 4; ++i)
	{
		FLandscapeImportLayerInfo Info(LayerNames[i]);
		Info.LayerInfo = CreateOrLoadLayerInfo(LayerInfoFolder, LayerNames[i], false);
		Info.LayerData.SetNumUninitialized(VertexCount);
		FMemory::Memcpy(Info.LayerData.GetData(), Ptr, VertexCount);
		Ptr += VertexCount;
		LayerInfos.Add(MoveTemp(Info));
	}

	// Center landscape around (0,0) with 100cm (1m) XY spacing and 100cm Z scale
	const int32 Quads = GridSize - 1;
	const float HalfSpan = (Quads * 100.0f) * 0.5f;
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ALandscape* Landscape = World->SpawnActor<ALandscape>(ALandscape::StaticClass(), FVector(-HalfSpan, -HalfSpan, 0.0f), FRotator::ZeroRotator, SpawnParams);
	if (!Landscape)
	{
		return nullptr;
	}

	Landscape->SetActorScale3D(FVector(100.0f, 100.0f, 100.0f));
	if (LandscapeMaterial)
	{
		Landscape->LandscapeMaterial = LandscapeMaterial;
	}

	TMap<FGuid, TArray<uint16>> ImportHeightData;
	ImportHeightData.Add(FGuid(), MoveTemp(HeightData));

	TMap<FGuid, TArray<FLandscapeImportLayerInfo>> ImportLayerMap;
	ImportLayerMap.Add(FGuid(), MoveTemp(LayerInfos));

	const int32 SubsectionSizeQuads = 63;
	const int32 NumSubsections = 1;
	Landscape->Import(
		FGuid::NewGuid(),
		0, 0,
		Quads, Quads,
		NumSubsections,
		SubsectionSizeQuads,
		ImportHeightData,
		TEXT(""),
		ImportLayerMap,
		ELandscapeImportAlphamapType::Additive,
		nullptr);

	Landscape->CreateLandscapeInfo();
	Landscape->RegisterAllComponents();
	Landscape->MarkPackageDirty();
	return Landscape;
}

bool UTropicalIslandBuilder::ConfigureWaterOcean(
	AWaterZone* WaterZone,
	AWaterBodyOcean* WaterOcean,
	UMaterialInterface* OceanMaterial,
	UMaterialInterface* UnderwaterPostProcessMaterial)
{
	if (!WaterZone || !WaterOcean)
	{
		return false;
	}

	WaterZone->SetActorLocation(FVector(0.0f, 0.0f, 0.0f));
	WaterZone->SetZoneExtent(FVector2D(300000.0, 300000.0));
	WaterZone->SetRenderTargetResolution(FIntPoint(1024, 1024));

	// Create custom Gerstner ocean wave setup tuned for readable coastal swells + shore break
	const FString WavePkgPath = TEXT("/Game/WrongBody/Water/DA_TropicalOceanWaves");
	UWaterWavesAsset* WavesAsset = LoadObject<UWaterWavesAsset>(nullptr, TEXT("/Game/WrongBody/Water/DA_TropicalOceanWaves.DA_TropicalOceanWaves"));
	if (!WavesAsset)
	{
		UPackage* WavePkg = CreatePackage(*WavePkgPath);
		WavesAsset = NewObject<UWaterWavesAsset>(WavePkg, TEXT("DA_TropicalOceanWaves"), RF_Public | RF_Standalone);
		UGerstnerWaterWaves* Gerstner = NewObject<UGerstnerWaterWaves>(WavesAsset);
		UGerstnerWaterWaveGeneratorSimple* Gen = NewObject<UGerstnerWaterWaveGeneratorSimple>(Gerstner);
		Gen->NumWaves = 14;
		Gen->Seed = 42;
		Gen->Randomness = 0.25f;
		Gen->MinWavelength = 360.0f;
		Gen->MaxWavelength = 4200.0f;
		Gen->WavelengthFalloff = 1.8f;
		Gen->MinAmplitude = 2.8f;
		Gen->MaxAmplitude = 28.0f;
		Gen->AmplitudeFalloff = 1.9f;
		Gen->WindAngleDeg = -135.0f;
		Gen->DirectionAngularSpreadDeg = 68.0f;
		Gen->SmallWaveSteepness = 0.42f;
		Gen->LargeWaveSteepness = 0.24f;
		Gen->SteepnessFalloff = 1.0f;
		Gerstner->GerstnerWaveGenerator = Gen;
		Gerstner->RecomputeWaves(false);
		WavesAsset->SetWaterWaves(Gerstner);

		FAssetRegistryModule::AssetCreated(WavesAsset);
		WavePkg->MarkPackageDirty();
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		const FString WaveFile = FPackageName::LongPackageNameToFilename(WavePkgPath, FPackageName::GetAssetPackageExtension());
		UPackage::SavePackage(WavePkg, WavesAsset, *WaveFile, SaveArgs);
	}

	if (UWaterWavesAssetReference* WavesRef = NewObject<UWaterWavesAssetReference>(WaterOcean))
	{
		WavesRef->SetWaterWavesAsset(WavesAsset);
		WaterOcean->SetWaterWaves(WavesRef);
	}

	WaterOcean->SetActorLocation(FVector(0.0f, 0.0f, 0.0f));
	if (UWaterSplineComponent* Spline = WaterOcean->GetWaterSpline())
	{
		Spline->ClearSplinePoints(false);
		// Place inner exclusion spline inside the high central interior hill (r = 95m, dry height > +900cm)
		// so all beach shorelines, harbor bay, and outer waters receive full continuous ocean simulation & waves.
		const int32 NumPts = 12;
		const float InnerR = 9500.0f;
		for (int32 i = 0; i < NumPts; ++i)
		{
			const float Ang = UE_TWO_PI * static_cast<float>(i) / static_cast<float>(NumPts);
			Spline->AddSplinePoint(FVector(FMath::Cos(Ang) * InnerR, FMath::Sin(Ang) * InnerR, 0.0f), ESplineCoordinateSpace::Local, false);
		}
		Spline->SetClosedLoop(true, false);
		Spline->UpdateSpline();
		Spline->K2_SynchronizeAndBroadcastDataChange();
	}

	if (UWaterBodyOceanComponent* OceanComp = Cast<UWaterBodyOceanComponent>(WaterOcean->GetWaterBodyComponent()))
	{
		OceanComp->bAffectsLandscape = false;
		OceanComp->TargetWaveMaskDepth = 220.0f;
		OceanComp->SetOceanExtent(FVector2D(300000.0, 300000.0));
		OceanComp->SetCollisionExtents(FVector(290000.0, 290000.0, 12000.0));
		if (OceanMaterial)
		{
			OceanComp->SetWaterMaterial(OceanMaterial);
		}
		if (UnderwaterPostProcessMaterial)
		{
			OceanComp->SetUnderwaterPostProcessMaterial(UnderwaterPostProcessMaterial);
		}
		OceanComp->FillWaterZoneWithOcean();
		FOnWaterBodyChangedParams ChangedParams;
		ChangedParams.bShapeOrPositionChanged = true;
		ChangedParams.bWeightmapSettingsChanged = false;
		ChangedParams.bUserTriggered = true;
		OceanComp->UpdateAll(ChangedParams);
		WaterZone->AddWaterBodyComponent(OceanComp);
	}

	WaterZone->MarkForRebuild(EWaterZoneRebuildFlags::All);
	WaterZone->Update();
	WaterZone->MarkPackageDirty();
	WaterOcean->MarkPackageDirty();
	return true;
}

bool UTropicalIslandBuilder::ConfigureNiagaraWaterSystem(
	UNiagaraSystem* System,
	UMaterialInterface* SpriteMaterial,
	bool bUseHorizontalPlaneMesh)
{
	if (!System)
	{
		return false;
	}

	UStaticMesh* PlaneMesh = nullptr;
	if (bUseHorizontalPlaneMesh)
	{
		PlaneMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
	}

	TArray<FNiagaraEmitterHandle>& Handles = System->GetEmitterHandles();
	for (FNiagaraEmitterHandle& Handle : Handles)
	{
		FVersionedNiagaraEmitterData* Data = Handle.GetEmitterData();
		UNiagaraEmitter* EmitterObj = Handle.GetInstance().Emitter;
		const FGuid VersionGuid = Handle.GetInstance().Version;
		if (!Data || !EmitterObj)
		{
			continue;
		}

		// Strip any Ribbon or Light renderers that create distracting opaque streaks over beach/ocean
		TArray<UNiagaraRendererProperties*> AllRenderers = Data->GetRenderers();
		for (UNiagaraRendererProperties* Renderer : AllRenderers)
		{
			if (Cast<UNiagaraRibbonRendererProperties>(Renderer) || Cast<UNiagaraLightRendererProperties>(Renderer))
			{
				EmitterObj->RemoveRenderer(Renderer, VersionGuid);
				continue;
			}
			if (UNiagaraSpriteRendererProperties* Sprite = Cast<UNiagaraSpriteRendererProperties>(Renderer))
			{
				if (SpriteMaterial)
				{
					Sprite->Material = SpriteMaterial;
				}
				Sprite->Alignment = ENiagaraSpriteAlignment::Unaligned;
				Sprite->FacingMode = ENiagaraSpriteFacingMode::FaceCamera;
				Sprite->SubImageSize = FVector2D(1.0, 1.0);
			}
		}

		if (bUseHorizontalPlaneMesh && PlaneMesh && SpriteMaterial)
		{
			// Replace sprite renderer with crisp Z-up horizontal plane mesh renderer for true water-surface rings
			TArray<UNiagaraRendererProperties*> Existing = Data->GetRenderers();
			for (UNiagaraRendererProperties* R : Existing)
			{
				EmitterObj->RemoveRenderer(R, VersionGuid);
			}
			UNiagaraMeshRendererProperties* MeshRenderer = NewObject<UNiagaraMeshRendererProperties>(EmitterObj);
			if (MeshRenderer)
			{
				FNiagaraMeshRendererMeshProperties MeshProp;
				MeshProp.Mesh = PlaneMesh;
				MeshProp.Scale = FVector(1.0f, 1.0f, 1.0f);
				MeshRenderer->Meshes.Add(MeshProp);
				MeshRenderer->FacingMode = ENiagaraMeshFacingMode::Default;
				MeshRenderer->bLockedAxisEnable = false;
				MeshRenderer->bOverrideMaterials = true;
				FNiagaraMeshMaterialOverride MatOv;
				MatOv.ExplicitMat = SpriteMaterial;
				MeshRenderer->OverrideMaterials.Add(MatOv);
				EmitterObj->AddRenderer(MeshRenderer, VersionGuid);
			}
		}
		else if (Data->GetRenderers().Num() == 0)
		{
			Handle.SetIsEnabled(false, *System, false);
		}
	}

	System->RequestCompile(false);
	System->WaitForCompilationComplete(true, false);
	System->MarkPackageDirty();
	return true;
}

UMaterialParameterCollection* UTropicalIslandBuilder::EnsureTropicalWindMPC()
{
	const FString PkgPath = TEXT("/Game/WrongBody/Materials/MPC_TropicalWind");
	const FString ObjPath = PkgPath + TEXT(".MPC_TropicalWind");

	UMaterialParameterCollection* MPC = LoadObject<UMaterialParameterCollection>(nullptr, *ObjPath);
	UPackage* Pkg = MPC ? MPC->GetOutermost() : CreatePackage(*PkgPath);
	if (!MPC)
	{
		MPC = NewObject<UMaterialParameterCollection>(Pkg, TEXT("MPC_TropicalWind"), RF_Public | RF_Standalone);
		if (MPC)
		{
			FAssetRegistryModule::AssetCreated(MPC);
		}
	}
	if (!MPC)
	{
		return nullptr;
	}

	auto UpsertVector = [MPC](FName Name, const FLinearColor& DefaultVal)
	{
		for (FCollectionVectorParameter& V : MPC->VectorParameters)
		{
			if (V.ParameterName == Name)
			{
				V.DefaultValue = DefaultVal;
				return;
			}
		}
		FCollectionVectorParameter P;
		P.ParameterName = Name;
		P.Id = FGuid::NewGuid();
		P.DefaultValue = DefaultVal;
		MPC->VectorParameters.Add(P);
	};

	auto UpsertScalar = [MPC](FName Name, float DefaultVal)
	{
		for (FCollectionScalarParameter& S : MPC->ScalarParameters)
		{
			if (S.ParameterName == Name)
			{
				S.DefaultValue = DefaultVal;
				return;
			}
		}
		FCollectionScalarParameter P;
		P.ParameterName = Name;
		P.Id = FGuid::NewGuid();
		P.DefaultValue = DefaultVal;
		MPC->ScalarParameters.Add(P);
	};

	UpsertVector(TEXT("WindDirAndStrength"), FLinearColor(-0.78f, 0.62f, 1.0f, 0.25f));
	UpsertVector(TEXT("WindCloudOffset"), FLinearColor(0.0f, 0.0f, 0.0f, 1.0f));
	UpsertScalar(TEXT("WindTime"), 0.0f);
	UpsertScalar(TEXT("WindIntensity"), 1.0f);
	UpsertScalar(TEXT("WindGust"), 0.25f);
	UpsertScalar(TEXT("FoliageSwayScale"), 1.0f);

	MPC->StateId = FGuid::NewGuid();
	Pkg->MarkPackageDirty();
	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	const FString FilePath = FPackageName::LongPackageNameToFilename(PkgPath, FPackageName::GetAssetPackageExtension());
	UPackage::SavePackage(Pkg, MPC, *FilePath, SaveArgs);
	return MPC;
}

bool UTropicalIslandBuilder::ConnectWorldPositionOffset(UMaterial* Material, UMaterialExpression* Expression)
{
	if (!Material || !Expression)
	{
		return false;
	}
	UMaterialEditorOnlyData* EditorData = Material->GetEditorOnlyData();
	if (!EditorData)
	{
		return false;
	}
	EditorData->WorldPositionOffset.Connect(0, Expression);
	return true;
}

bool UTropicalIslandBuilder::ClearMaterialGraph(UMaterial* Material)
{
	if (!Material)
	{
		return false;
	}

	Material->Modify();
	for (int32 InputIndex = 0; InputIndex < MP_MAX; ++InputIndex)
	{
		if (FExpressionInput* Input = Material->GetExpressionInputForProperty(static_cast<EMaterialProperty>(InputIndex)))
		{
			Input->Expression = nullptr;
		}
	}

	TArray<UMaterialExpression*> ExistingCopy;
	for (UMaterialExpression* Expr : Material->GetExpressions())
	{
		if (Expr)
		{
			ExistingCopy.Add(Expr);
		}
	}
	for (UMaterialExpression* Expr : ExistingCopy)
	{
		Material->RemoveExpressionParameter(Expr);
	}
	Material->GetExpressionCollection().Empty();
	Material->EditorParameters.Empty();
	Material->MarkPackageDirty();
	return true;
}

bool UTropicalIslandBuilder::FinalizeMaterialForUsage(UMaterial* Material, bool bInstancedStaticMeshes)
{
	if (!Material)
	{
		return false;
	}
	Material->PreEditChange(nullptr);
	if (bInstancedStaticMeshes)
	{
		Material->bUsedWithInstancedStaticMeshes = true;
	}
	Material->PostEditChange();
	Material->MarkPackageDirty();
	if (UPackage* Pkg = Material->GetOutermost())
	{
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		const FString FilePath = FPackageName::LongPackageNameToFilename(Pkg->GetName(), FPackageName::GetAssetPackageExtension());
		UPackage::SavePackage(Pkg, Material, *FilePath, SaveArgs);
	}
	return true;
}

AActor* UTropicalIslandBuilder::SpawnInstancedFoliageGroup(
	const FString& ActorLabel,
	UStaticMesh* StaticMesh,
	const TArray<FTransform>& Transforms,
	bool bHasCollision,
	int32 CullStartDistance,
	int32 CullEndDistance)
{
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World || !StaticMesh || Transforms.Num() == 0)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Container = World->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	if (!Container)
	{
		return nullptr;
	}
	Container->SetActorLabel(ActorLabel);

	UHierarchicalInstancedStaticMeshComponent* HISM = NewObject<UHierarchicalInstancedStaticMeshComponent>(Container);
	if (!HISM)
	{
		return Container;
	}
	HISM->SetStaticMesh(StaticMesh);
	HISM->SetCullDistances(CullStartDistance, CullEndDistance);
	if (bHasCollision)
	{
		HISM->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);
	}
	else
	{
		HISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HISM->SetCastShadow(CullEndDistance == 0 || CullEndDistance > 9000);
	}
	Container->SetRootComponent(HISM);
	Container->AddInstanceComponent(HISM);
	HISM->RegisterComponent();
	HISM->AddInstances(Transforms, false, true);
	Container->MarkPackageDirty();
	return Container;
}
#endif
