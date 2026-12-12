#include "World/TutorialTriggerVolume.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Player/JamPuzzleCharacter.h"

ATutorialTriggerVolume::ATutorialTriggerVolume()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	TriggerBox = CreateDefaultSubobject<UBoxComponent>(TEXT("TriggerBox"));
	TriggerBox->SetupAttachment(RootScene);
	TriggerBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TriggerBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	TriggerBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TriggerBox->SetGenerateOverlapEvents(true);

	SynchronizeVolume();
}

void ATutorialTriggerVolume::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SynchronizeVolume();
}

void ATutorialTriggerVolume::BeginPlay()
{
	Super::BeginPlay();
	SynchronizeVolume();

	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &ATutorialTriggerVolume::HandleTriggerBeginOverlap);
	}
}

void ATutorialTriggerVolume::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (TriggerBox)
	{
		TriggerBox->OnComponentBeginOverlap.RemoveDynamic(this, &ATutorialTriggerVolume::HandleTriggerBeginOverlap);
	}
	Super::EndPlay(EndPlayReason);
}

#if WITH_AUTOMATION_TESTS
void ATutorialTriggerVolume::ConfigureForTest(FName InTutorialId, const FVector& InExtent)
{
	TutorialId = InTutorialId;
	TriggerExtent = InExtent;
	SynchronizeVolume();
}
#endif

void ATutorialTriggerVolume::SynchronizeVolume()
{
	if (TriggerBox)
	{
		TriggerBox->SetBoxExtent(TriggerExtent);
		TriggerBox->SetRelativeLocation(FVector(0.0f, 0.0f, TriggerExtent.Z));
	}
}

void ATutorialTriggerVolume::HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (TutorialId.IsNone())
	{
		return;
	}

	const AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(OtherActor);
	if (!JamChar || OtherComp != JamChar->GetRootComponent())
	{
		return;
	}

	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!RunSub)
	{
		return;
	}

	if (bOnlyTriggerWhilePlaying && RunSub->GetRoomLifecycleState() != ERoomLifecycleState::Playing)
	{
		return;
	}

	RunSub->TriggerTutorial(TutorialId, false);
}
