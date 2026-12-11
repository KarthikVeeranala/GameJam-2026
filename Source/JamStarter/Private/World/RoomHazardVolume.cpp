#include "World/RoomHazardVolume.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/JamPuzzleCharacter.h"
#include "UObject/ConstructorHelpers.h"

ARoomHazardVolume::ARoomHazardVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	FailureMessage = FText::FromString(TEXT("Fell Into Hazard Pit — Press R to Retry"));

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	HazardBox = CreateDefaultSubobject<UBoxComponent>(TEXT("HazardBox"));
	HazardBox->SetupAttachment(RootScene);
	HazardBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	HazardBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	HazardBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	HazardBox->SetGenerateOverlapEvents(true);

	HazardVisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HazardVisualMesh"));
	HazardVisualMesh->SetupAttachment(RootScene);
	HazardVisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HazardVisualMesh->SetGenerateOverlapEvents(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		HazardVisualMesh->SetStaticMesh(CubeFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (MatFinder.Succeeded())
	{
		BaseVisualMaterial = MatFinder.Object;
	}

	SynchronizeComponents();
}

void ARoomHazardVolume::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SynchronizeComponents();
	UpdateVisualAppearance();
}

void ARoomHazardVolume::BeginPlay()
{
	Super::BeginPlay();
	SynchronizeComponents();
	UpdateVisualAppearance();
	if (HazardBox)
	{
		HazardBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ARoomHazardVolume::HandleHazardBeginOverlap);
	}
}

void ARoomHazardVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (HazardBox)
	{
		HazardBox->OnComponentBeginOverlap.RemoveDynamic(this, &ARoomHazardVolume::HandleHazardBeginOverlap);
	}
	Super::EndPlay(EndPlayReason);
}

void ARoomHazardVolume::SynchronizeComponents()
{
	HazardExtent.X = FMath::Max(20.0f, HazardExtent.X);
	HazardExtent.Y = FMath::Max(20.0f, HazardExtent.Y);
	HazardExtent.Z = FMath::Max(10.0f, HazardExtent.Z);

	if (HazardBox)
	{
		HazardBox->SetBoxExtent(HazardExtent);
	}

	if (HazardVisualMesh)
	{
		HazardVisualMesh->SetVisibility(bShowHazardVisual, true);
		HazardVisualMesh->SetRelativeScale3D(HazardExtent * 2.0f / 100.0f);
	}
}

void ARoomHazardVolume::UpdateVisualAppearance()
{
	if (!HazardVisualMesh || HasAnyFlags(RF_ClassDefaultObject))
	{
		return;
	}

	HazardVisualMesh->SetVisibility(bShowHazardVisual, true);
	if (bShowHazardVisual && !HazardMaterial && BaseVisualMaterial)
	{
		HazardMaterial = UMaterialInstanceDynamic::Create(BaseVisualMaterial, this);
		if (HazardMaterial)
		{
			HazardMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.85f, 0.12f, 0.08f, 1.0f));
			HazardVisualMesh->SetMaterial(0, HazardMaterial);
		}
	}
}

void ARoomHazardVolume::HandleHazardBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	TryTriggerHazard(OtherActor);
}

bool ARoomHazardVolume::TryTriggerHazard(AActor* EnteringActor)
{
	AJamPuzzleCharacter* PuzzleChar = Cast<AJamPuzzleCharacter>(EnteringActor);
	const bool bControlledByPlayer = PuzzleChar && (PuzzleChar->IsPlayerControlled() || (PuzzleChar->GetController() && PuzzleChar->GetController()->IsPlayerController()));
	if (!bControlledByPlayer)
	{
		return false;
	}

	UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!RunSub)
	{
		return false;
	}

	return RunSub->TriggerRoomFailure(FailureReason, FailureMessage);
}
