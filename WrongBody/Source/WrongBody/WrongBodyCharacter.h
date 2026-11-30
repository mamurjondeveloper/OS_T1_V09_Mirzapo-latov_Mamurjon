// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "WrongBodyCastV3Catalog.h"
#include "WrongBodyCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;
class USceneComponent;
class UTextRenderComponent;
class AWrongBodyCarryItem;
class UTropicalCharacterEnvComponent;
struct FInputActionValue;

UENUM(BlueprintType)
enum class EWrongBodyFacialExpression : uint8
{
	Neutral    UMETA(DisplayName = "Neutral"),
	Happy      UMETA(DisplayName = "Happy"),
	Smiling    UMETA(DisplayName = "Smiling"),
	Laughing   UMETA(DisplayName = "Laughing"),
	Angry      UMETA(DisplayName = "Angry"),
	Surprised  UMETA(DisplayName = "Surprised"),
	Sad        UMETA(DisplayName = "Sad"),
	Confused   UMETA(DisplayName = "Confused"),
	Determined UMETA(DisplayName = "Determined"),
	Winking    UMETA(DisplayName = "Winking")
};

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

UCLASS(config=Game)
class AWrongBodyCharacter : public ACharacter
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = Camera, meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|Carry", meta = (AllowPrivateAccess = "true"))
	USceneComponent* CarryAnchor;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|Visual", meta = (AllowPrivateAccess = "true"))
	UTextRenderComponent* OverheadNameTag;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|Visual", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* BodyColorBadge;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|Environment", meta = (AllowPrivateAccess = "true"))
	UTropicalCharacterEnvComponent* TropicalEnvComp;

	// Modular SK_WB_* character layers slaved via SetLeaderPoseComponent(GetMesh())
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|Visual", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* HairMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|Visual", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* TeeMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|Visual", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* HoodieMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|Visual", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* PantsMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|Visual", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* ShoesMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|Visual", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* NeckPhonesMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|Visual", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* BackGearMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|CastV3", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* CastV3HeadAccMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|CastV3", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* CastV3FaceAccMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WrongBody|CastV3", meta = (AllowPrivateAccess = "true"))
	UStaticMeshComponent* CastV3BackAccMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputMappingContext* DefaultMappingContext;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* JumpAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* MoveAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* LookAction;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input, meta = (AllowPrivateAccess = "true"))
	UInputAction* InteractAction;

public:
	AWrongBodyCharacter();

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void OnRep_Controller() override;
	virtual void OnRep_PlayerState() override;
	virtual void FellOutOfWorld(const class UDamageType& dmgType) override;

	UPROPERTY(Replicated, BlueprintReadOnly, Category = "WrongBody|Carry")
	AWrongBodyCarryItem* HeldItem = nullptr;

	UPROPERTY(ReplicatedUsing = OnRep_BodyIdentity, BlueprintReadOnly, Category = "WrongBody|Visual")
	int32 BodySlotIndex = 0;

	UPROPERTY(ReplicatedUsing = OnRep_BodyIdentity, BlueprintReadOnly, Category = "WrongBody|Visual")
	FLinearColor BodyColor = FLinearColor(0.95f, 0.25f, 0.25f, 1.0f);

	UPROPERTY(ReplicatedUsing = OnRep_CastV3CharacterId, BlueprintReadOnly, Category = "WrongBody|CastV3")
	FName CastV3CharacterId;

	UPROPERTY(ReplicatedUsing = OnRep_CastV3Customization, BlueprintReadOnly, Category = "WrongBody|CastV3")
	FWrongBodyCustomizationData CastV3Customization;

	UFUNCTION(BlueprintCallable, Category = "WrongBody|CastV3")
	void SetSelectedCastV3Character(FName NewCharacterId);

	UFUNCTION(BlueprintCallable, Category = "WrongBody|CastV3")
	void SetCastV3Customization(const FWrongBodyCustomizationData& NewData);

	const FWrongBodyCustomizationData& GetCastV3Customization() const { return CastV3Customization; }

	void SetBodyIdentity(int32 InSlotIndex);

	static FLinearColor GetColorForSlot(int32 SlotIndex);

	/** Capture movement state right before Controller is unpossessed */
	void CapturePreSwapState(FVector& OutVelocity, EMovementMode& OutMode, FVector& OutMoveDir) const;

	/** Restore movement state onto this Pawn after a new Controller possesses it */
	void ApplyPostSwapState(const FVector& SavedVelocity, EMovementMode SavedMode, const FVector& SavedMoveDir, float InertiaDuration = 0.70f);

	UFUNCTION(Client, Reliable)
	void ClientOnBodySwapped(const FVector& SavedVelocity, EMovementMode SavedMode, const FVector& SavedMoveDir, float InertiaDuration);

	/** Throw currently held item forward */
	UFUNCTION(BlueprintCallable, Category = "WrongBody|Carry")
	void ThrowHeldItem();

	UFUNCTION(BlueprintCallable, Category = "WrongBody|Visual")
	void SetFacialExpression(EWrongBodyFacialExpression NewExpression, float HoldDuration = -1.0f);

	void SetFacialExpressionOverride(bool bLock, EWrongBodyFacialExpression LockedExpression, bool bLockBlink = false);

	UFUNCTION(BlueprintPure, Category = "WrongBody|Visual")
	EWrongBodyFacialExpression GetCurrentFacialExpression() const { return CurrentFacialExpr; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Carry")
	float ThrowForwardSpeed = 880.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|Carry")
	float ThrowUpSpeed = 340.0f;

protected:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Interact();

	UFUNCTION(Server, Reliable)
	void ServerInteract();

	UFUNCTION(Server, Reliable)
	void ServerThrowItem(FVector ThrowDirection);

	UFUNCTION()
	void OnCapsuleHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	UFUNCTION()
	void OnRep_BodyIdentity();

	void ApplyBodyColorToMesh();
	void UpdateOverheadNameTag();

	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void BeginPlay() override;

	void EnsureInputMappingContext();

	/** Last non-zero movement direction in world space (used to continue action after swap) */
	FVector LastWorldMoveDir = FVector::ZeroVector;

	/** Remaining time during which previous owner's movement direction continues automatically */
	float SwapInertiaRemaining = 0.0f;
	FVector InheritedMoveDir = FVector::ZeroVector;

	/** Camera FOV Punch & Shake juice after swap */
	float SwapJuiceTimer = 0.0f;
	float LastBumpTime = -10.0f;
	float LastSplashTime = -10.0f;
	int32 LastLocomotionState = -1;
	void UpdatePlayLocomotionAnim();
	void SetupModularHeroAppearance();
	void UpdateFacialExpressions(float DeltaSeconds);

	UFUNCTION()
	void OnRep_CastV3CharacterId();

	UFUNCTION()
	void OnRep_CastV3Customization();

	UPROPERTY(Transient) UAnimSequence* CastV3IdleAnim = nullptr;
	UPROPERTY(Transient) UAnimSequence* CastV3WalkAnim = nullptr;
	UPROPERTY(Transient) UAnimSequence* CastV3RunAnim = nullptr;
	UPROPERTY(Transient) UAnimSequence* CastV3JumpAnim = nullptr;
	UPROPERTY(Transient) UAnimSequence* CastV3FallAnim = nullptr;

	EWrongBodyFacialExpression CurrentFacialExpr = EWrongBodyFacialExpression::Neutral;
	float ExprHoldRemaining = 0.0f;
	bool bFacialExprLocked = false;
	bool bBlinkLocked = false;
	float NextBlinkDelay = 3.2f;
	float BlinkProgress = -1.0f;
	float MorphWeightHappy = 0.0f;
	float MorphWeightSmiling = 0.0f;
	float MorphWeightLaughing = 0.0f;
	float MorphWeightAngry = 0.0f;
	float MorphWeightSurprised = 0.0f;
	float MorphWeightSad = 0.0f;
	float MorphWeightConfused = 0.0f;
	float MorphWeightDetermined = 0.0f;
	float MorphWeightWinking = 0.0f;
	float MorphWeightBlink = 0.0f;

public:
	/** Opt-in toggle for Hero_V2 stylized character assets (kept false on production BP_ThirdPersonCharacter) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WrongBody|HeroV2")
	bool bUseHeroV2Assets = false;

	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }
	FORCEINLINE class USceneComponent* GetCarryAnchor() const { return CarryAnchor; }
	FORCEINLINE class USkeletalMeshComponent* GetShoesMesh() const { return ShoesMesh; }
	FORCEINLINE class USkeletalMeshComponent* GetHairMesh() const { return HairMesh; }
	FORCEINLINE class USkeletalMeshComponent* GetHoodieMesh() const { return HoodieMesh; }
	FORCEINLINE class USkeletalMeshComponent* GetBackGearMesh() const { return BackGearMesh; }
	FORCEINLINE FName GetSelectedCastV3Character() const { return CastV3CharacterId; }
	void RefreshModularHeroAppearance() { SetupModularHeroAppearance(); }
};
