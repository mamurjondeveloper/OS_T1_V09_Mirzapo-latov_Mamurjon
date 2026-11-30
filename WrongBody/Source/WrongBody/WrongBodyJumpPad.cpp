#include "WrongBodyJumpPad.h"
#include "WrongBodyCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AWrongBodyJumpPad::AWrongBodyJumpPad()
{
	bReplicates = true;

	PadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMesh"));
	RootComponent = PadMesh;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderMesh.Succeeded())
	{
		PadMesh->SetStaticMesh(CylinderMesh.Object);
		PadMesh->SetWorldScale3D(FVector(1.4f, 1.4f, 0.14f));
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BaseMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BaseMat.Succeeded())
	{
		PadMesh->SetMaterial(0, BaseMat.Object);
	}

	static ConstructorHelpers::FObjectFinder<USoundBase> SoundFinder(TEXT("/Game/StarterContent/Audio/Light01_Cue.Light01_Cue"));
	if (SoundFinder.Succeeded())
	{
		LaunchSound = SoundFinder.Object;
	}

	LaunchTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("LaunchTrigger"));
	LaunchTrigger->SetupAttachment(RootComponent);
	LaunchTrigger->SetAbsolute(false, false, true);
	LaunchTrigger->SetBoxExtent(FVector(80.0f, 80.0f, 45.0f));
	LaunchTrigger->SetRelativeLocation(FVector(0.0f, 0.0f, 220.0f));
	LaunchTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	LaunchTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	LaunchTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
}

void AWrongBodyJumpPad::BeginPlay()
{
	Super::BeginPlay();

	if (PadMesh)
	{
		if (UMaterialInstanceDynamic* MID = PadMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.10f, 0.90f, 0.98f, 1.0f));
		}
	}

	if (LaunchTrigger)
	{
		LaunchTrigger->OnComponentBeginOverlap.AddDynamic(this, &AWrongBodyJumpPad::OnTriggerOverlap);
	}
}

void AWrongBodyJumpPad::OnTriggerOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (AWrongBodyCharacter* Char = Cast<AWrongBodyCharacter>(OtherActor))
	{
		Char->LaunchCharacter(LaunchVelocity, false, true);
		if (LaunchSound && GetNetMode() != NM_DedicatedServer)
		{
			UGameplayStatics::PlaySoundAtLocation(this, LaunchSound, GetActorLocation(), 0.7f, 1.6f);
		}
	}
}
