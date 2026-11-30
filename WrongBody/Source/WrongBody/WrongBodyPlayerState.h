#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyPlayerState.generated.h"

UCLASS()
class WRONGBODY_API AWrongBodyPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	AWrongBodyPlayerState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Stats")
	int32 OrdersDeliveredCount = 0;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Stats")
	int32 TimesSwapped = 0;

	UPROPERTY(ReplicatedUsing = OnRep_IsReadyInLobby, BlueprintReadOnly, Category = "WrongBody|Lobby")
	bool bIsReadyInLobby = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Lobby")
	bool bIsHost = false;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Lobby")
	int32 LobbySlotIndex = 0;

	UPROPERTY(ReplicatedUsing = OnRep_LobbyInfo, BlueprintReadOnly, Category = "WrongBody|Lobby")
	FString LobbyDisplayName;

	UPROPERTY(ReplicatedUsing = OnRep_SelectedCharacterId, BlueprintReadOnly, Category = "WrongBody|CastV3")
	FName SelectedCharacterId = TEXT("M1_Spark");

	UPROPERTY(ReplicatedUsing = OnRep_CustomizationData, BlueprintReadOnly, Category = "WrongBody|CastV3")
	FWrongBodyCustomizationData CustomizationData;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Lobby")
	void SetReadyInLobby(bool bNewReady);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Lobby")
	void SetLobbyProfile(const FString& InDisplayName, FName InCharacterId, const FWrongBodyCustomizationData& InCustomization);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Lobby")
	FString GetLobbyDisplayName() const;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|CastV3")
	void SetSelectedCharacterId(FName NewCharacterId);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|CastV3")
	void SetCustomizationData(const FWrongBodyCustomizationData& NewData);

protected:
	UFUNCTION(Server, Reliable)
	void ServerSetReadyInLobby(bool bNewReady);

	UFUNCTION(Server, Reliable)
	void ServerSetLobbyProfile(const FString& InDisplayName, FName InCharacterId, const FWrongBodyCustomizationData& InCustomization);

	UFUNCTION(Server, Reliable)
	void ServerSetSelectedCharacterId(FName NewCharacterId);

	UFUNCTION(Server, Reliable)
	void ServerSetCustomizationData(const FWrongBodyCustomizationData& NewData);

	UFUNCTION()
	void OnRep_IsReadyInLobby();

	UFUNCTION()
	void OnRep_LobbyInfo();

	UFUNCTION()
	void OnRep_SelectedCharacterId();

	UFUNCTION()
	void OnRep_CustomizationData();
};
