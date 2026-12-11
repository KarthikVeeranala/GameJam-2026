#include "World/WallStairwellActor.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"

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
	SynchronizeTriggers();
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
	return IsValid(TestActor) && BottomTrigger && BottomTrigger->IsOverlappingActor(TestActor);
}

bool AWallStairwellActor::IsActorAtTopEntry(const AActor* TestActor) const
{
	return bAllowDescendFromTop && IsValid(TestActor) && TopTrigger && TopTrigger->IsOverlappingActor(TestActor);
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
