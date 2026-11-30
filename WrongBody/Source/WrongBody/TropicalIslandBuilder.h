#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "TropicalIslandBuilder.generated.h"

class ALandscape;
class AWaterZone;
class AWaterBodyOcean;
class UMaterialInterface;
class UMaterialParameterCollection;
class UNiagaraSystem;

UCLASS()
class WRONGBODY_API UTropicalIslandBuilder : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	/** Imports a 16-bit raw heightmap + 4 painted layers (WetSand, DrySand, Grass, CliffRock) into a real UE5 ALandscape */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Editor")
	static ALandscape* BuildTropicalLandscape(
		const FString& RawHeightAndLayersPath,
		UMaterialInterface* LandscapeMaterial,
		const FString& LayerInfoFolder);

	/** Configures AWaterZone + AWaterBodyOcean with GerstnerWaves_Ocean and coastlines */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Editor")
	static bool ConfigureWaterOcean(
		AWaterZone* WaterZone,
		AWaterBodyOcean* WaterOcean,
		UMaterialInterface* OceanMaterial,
		UMaterialInterface* UnderwaterPostProcessMaterial);

	/** Updates Niagara system sprite/mesh renderers, materials, alignment, and compiles cleanly */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Editor")
	static bool ConfigureNiagaraWaterSystem(
		UNiagaraSystem* System,
		UMaterialInterface* SpriteMaterial,
		bool bUseHorizontalPlaneMesh);

	/** Creates/updates MPC_TropicalWind with all global wind and cloud parameters */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Editor")
	static UMaterialParameterCollection* EnsureTropicalWindMPC();

	/** Connects a MaterialExpression to Material's WorldPositionOffset (since EMaterialProperty::MP_WorldPositionOffset is hidden in Python) */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Editor")
	static bool ConnectWorldPositionOffset(UMaterial* Material, class UMaterialExpression* Expression);

	/** Safely detaches all properties and empties expressions without triggering UE5.4 DeleteAllMaterialExpressions iterator invalidation */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Editor")
	static bool ClearMaterialGraph(UMaterial* Material);

	/** Marks material usage flags (InstancedStaticMeshes, etc.), triggers PostEditChange, and saves clean cooked shaders */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Editor")
	static bool FinalizeMaterialForUsage(UMaterial* Material, bool bInstancedStaticMeshes);

	/** Spawns an Actor containing a HierarchicalInstancedStaticMeshComponent populated with instances & cull settings */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Editor")
	static AActor* SpawnInstancedFoliageGroup(
		const FString& ActorLabel,
		class UStaticMesh* StaticMesh,
		const TArray<FTransform>& Transforms,
		bool bHasCollision,
		int32 CullStartDistance,
		int32 CullEndDistance);
#endif
};
