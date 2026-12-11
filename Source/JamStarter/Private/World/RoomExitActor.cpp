#include "World/RoomExitActor.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/JamPuzzleCharacter.h"
#include "UObject/ConstructorHelpers.h"

ARoomExitActor::ARoomExitActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	ExitTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("ExitTrigger"));
	ExitTrigger->SetupAttachment(RootScene);
	ExitTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	ExitTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	ExitTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	ExitTrigger->SetGenerateOverlapEvents(true);

	ExitBeaconMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ExitBeaconMesh"));
	ExitBeaconMesh->SetupAttachment(RootScene);
	ExitBeaconMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ExitBeaconMesh->SetGenerateOverlapEvents(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		ExitBeaconMesh->SetStaticMesh(CubeFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (MatFinder.Succeeded())
	{
		BaseVisualMaterial = MatFinder.Object;
	}

	SynchronizeComponents();
}

void ARoomExitActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SynchronizeComponents();
	UpdateVisualAppearance();
}

void ARoomExitActor::BeginPlay()
{
	Super::BeginPlay();
	SynchronizeComponents();
	UpdateVisualAppearance();
	if (ExitTrigger)
	{
		ExitTrigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &ARoomExitActor::HandleExitBeginOverlap);
	}
}

void ARoomExitActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ExitTrigger)
	{
		ExitTrigger->OnComponentBeginOverlap.RemoveDynamic(this, &ARoomExitActor::HandleExitBeginOverlap);
	}
	Super::EndPlay(EndPlayReason);
}

void ARoomExitActor::SynchronizeComponents()
{
	TriggerExtent.X = FMath::Max(20.0f, TriggerExtent.X);
	TriggerExtent.Y = FMath::Max(20.0f, TriggerExtent.Y);
	TriggerExtent.Z = FMath::Max(20.0f, TriggerExtent.Z);

	if (ExitTrigger)
	{
		ExitTrigger->SetBoxExtent(TriggerExtent);
		ExitTrigger->SetRelativeLocation(FVector(0.0f, 0.0f, TriggerExtent.Z));
	}

	if (ExitBeaconMesh)
	{
		ExitBeaconMesh->SetVisibility(bShowExitVisual, true);
		ExitBeaconMesh->SetRelativeLocation(FVector(0.0f, -20.0f, 8.0f));
		ExitBeaconMesh->SetRelativeScale3D(FVector((TriggerExtent.X * 1.4f) / 100.0f, 0.9f, 0.12f));
	}
}

void ARoomExitActor::UpdateVisualAppearance()
{
	if (!ExitBeaconMesh || HasAnyFlags(RF_ClassDefaultObject))
	{
		return;
	}

	ExitBeaconMesh->SetVisibility(bShowExitVisual, true);
	if (bShowExitVisual && !BeaconMaterial && BaseVisualMaterial)
	{
		BeaconMaterial = UMaterialInstanceDynamic::Create(BaseVisualMaterial, this);
		if (BeaconMaterial)
		{
			BeaconMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.85f, 0.25f, 1.0f));
			ExitBeaconMesh->SetMaterial(0, BeaconMaterial);
		}
	}
}

void ARoomExitActor::HandleExitBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryActivateExit(OtherActor);
}

bool ARoomExitActor::TryActivateExit(AActor* EnteringActor)
{
	AJamPuzzleCharacter* PuzzleChar = Cast<AJamPuzzleCharacter>(EnteringActor);
	const bool bControlledByPlayer = PuzzleChar && (PuzzleChar->IsPlayerControlled() || (PuzzleChar->GetController() && PuzzleChar->GetController()->IsPlayerController()));
	if (!bControlledByPlayer || PuzzleChar->IsTraversingWallStairwell())
	{
		return false;
	}

	if (bRequireGrounded)
	{
		const UCharacterMovementComponent* MoveComp = PuzzleChar->GetCharacterMovement();
		if (!MoveComp || !MoveComp->IsMovingOnGround())
		{
			return false;
		}
	}

	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!RunSub)
	{
		return false;
	}

	return RunSub->TriggerRoomCompletion(this, NextMapName, CompletionBonusPoints);
}
