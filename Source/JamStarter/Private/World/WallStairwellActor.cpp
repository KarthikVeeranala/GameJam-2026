#include "World/WallStairwellActor.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "World/MechanismReceiverComponent.h"

AWallStairwellActor::AWallStairwellActor()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	BottomTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("BottomTrigger"));
	BottomTrigger->SetupAttachment(RootScene);
	BottomTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BottomTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	BottomTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	BottomTrigger->SetGenerateOverlapEvents(true);

	TopTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("TopTrigger"));
	TopTrigger->SetupAttachment(RootScene);
	TopTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TopTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	TopTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TopTrigger->SetGenerateOverlapEvents(true);

	MechanismReceiver = CreateDefaultSubobject<UJamMechanismReceiverComponent>(TEXT("MechanismReceiver"));

	SynchronizeTriggers();
}

void AWallStairwellActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SynchronizeTriggers();
}

void AWallStairwellActor::BeginPlay()
{
	Super::BeginPlay();
	if (MechanismReceiver)
	{
		MechanismReceiver->OnMechanismActivationChanged.AddUniqueDynamic(this, &AWallStairwellActor::HandleMechanismActivationChanged);
	}
	SynchronizeTriggers();
}

void AWallStairwellActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MechanismReceiver)
	{
		MechanismReceiver->OnMechanismActivationChanged.RemoveDynamic(this, &AWallStairwellActor::HandleMechanismActivationChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void AWallStairwellActor::HandleMechanismActivationChanged(bool bIsActivated)
{
	if (UWorld* World = GetWorld())
	{
		if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			JamChar->RefreshWallStairwellHint();
		}
	}
}

bool AWallStairwellActor::IsStairwellAvailable() const
{
	if (!bRequireMechanismActivation)
	{
		return true;
	}
	return MechanismReceiver && MechanismReceiver->IsActivated();
}

void AWallStairwellActor::SynchronizeTriggers()
{
	if (BottomTrigger)
	{
		BottomTrigger->SetBoxExtent(EntryTriggerExtent);
		BottomTrigger->SetRelativeLocation(FVector(0.0f, 0.0f, EntryTriggerExtent.Z));
	}
	if (TopTrigger)
	{
		TopTrigger->SetBoxExtent(EntryTriggerExtent);
		TopTrigger->SetRelativeLocation(TopExitLocalOffset + FVector(0.0f, 0.0f, EntryTriggerExtent.Z));
		const ECollisionEnabled::Type TopCol = bAllowDescendFromTop ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision;
		TopTrigger->SetCollisionEnabled(TopCol);
	}
}

bool AWallStairwellActor::IsActorAtBottomEntry(const AActor* TestActor) const
{
	return IsStairwellAvailable() && IsValid(TestActor) && BottomTrigger && BottomTrigger->IsOverlappingActor(TestActor);
}

bool AWallStairwellActor::IsActorAtTopEntry(const AActor* TestActor) const
{
	return IsStairwellAvailable() && bAllowDescendFromTop && IsValid(TestActor) && TopTrigger && TopTrigger->IsOverlappingActor(TestActor);
}

bool AWallStairwellActor::IsActorAtLockedDoorway(const AActor* TestActor, FVector& OutDoorwayLocation) const
{
	if (IsStairwellAvailable() || !IsValid(TestActor))
	{
		return false;
	}
	if (BottomTrigger && BottomTrigger->IsOverlappingActor(TestActor))
	{
		OutDoorwayLocation = GetBottomThresholdWorld();
		return true;
	}
	if (bAllowDescendFromTop && TopTrigger && TopTrigger->IsOverlappingActor(TestActor))
	{
		OutDoorwayLocation = GetTopThresholdWorld();
		return true;
	}
	return false;
}

void AWallStairwellActor::BuildTraversalPath(bool bAscending, float CapsuleHalfHeight, TArray<FVector>& OutWaypoints) const
{
	OutWaypoints.Reset();
	const FVector BottomFloor = GetBottomThresholdWorld();
	const FVector TopFloor = GetTopThresholdWorld();
	const float CharZOffset = CapsuleHalfHeight + 2.0f;

	const FVector BottomPlay(BottomFloor.X, 0.0f, BottomFloor.Z + CharZOffset);
	const FVector BottomInside(BottomFloor.X, InteriorDepthY, BottomFloor.Z + CharZOffset);
	const FVector TopInside(TopFloor.X, InteriorDepthY, TopFloor.Z + CharZOffset);
	const FVector TopPlay(TopFloor.X, 0.0f, TopFloor.Z + CharZOffset);

	if (bAscending)
	{
		OutWaypoints.Add(BottomPlay);
		OutWaypoints.Add(BottomInside);
		OutWaypoints.Add(TopInside);
		OutWaypoints.Add(TopPlay);
	}
	else
	{
		OutWaypoints.Add(TopPlay);
		OutWaypoints.Add(TopInside);
		OutWaypoints.Add(BottomInside);
		OutWaypoints.Add(BottomPlay);
	}
}
