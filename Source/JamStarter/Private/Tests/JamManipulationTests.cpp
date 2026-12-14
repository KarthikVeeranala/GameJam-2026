#if WITH_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Components/BoxComponent.h"
#include "Core/JamPuzzleTypes.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/ManipulationComponent.h"
#include "UI/JamTutorialModalWidget.h"
#include "World/PropertyBlock.h"
#include "World/RoomCameraActor.h"
#include "World/RoomManager.h"

namespace JamSprint1BTestHelpers
{
	static APropertyBlock* SpawnBlock(UWorld* World, const FVector& Loc, EPuzzleGroup Group, FName BlockId, const FVector& Dims = FVector(100.0f, 100.0f, 100.0f))
	{
		APropertyBlock* Block = World->SpawnActorDeferred<APropertyBlock>(APropertyBlock::StaticClass(), FTransform(FRotator::ZeroRotator, Loc), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Block)
		{
			Block->ConfigureForTest(Group, BlockId, Dims);
			Block->FinishSpawning(FTransform(FRotator::ZeroRotator, Loc));
		}
		return Block;
	}

	static AActor* SpawnPermanentObstacle(UWorld* World, const FVector& Center, const FVector& HalfExtent)
	{
		AActor* Obstacle = World->SpawnActor<AActor>(AActor::StaticClass(), Center, FRotator::ZeroRotator);
		UBoxComponent* Box = NewObject<UBoxComponent>(Obstacle, TEXT("PermObstacle"));
		Box->SetBoxExtent(HalfExtent);
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Obstacle->SetRootComponent(Box);
		Box->SetWorldLocation(Center);
		Box->RegisterComponent();
		return Obstacle;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint1BB1TargetingRangeAndLOSTest,
	"JamStarter.Sprint1B.B1_TargetingRangeAndLOS",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint1BB1TargetingRangeAndLOSTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	JamSprint1BTestHelpers::SpawnPermanentObstacle(World, FVector(0.0f, 0.0f, -50.0f), FVector(2000.0f, 200.0f, 50.0f));
	// Permanent partial wall between Player (X=0) and TallBlock (X=260): stands X=140, Z=0..100
	JamSprint1BTestHelpers::SpawnPermanentObstacle(World, FVector(140.0f, 0.0f, 50.0f), FVector(20.0f, 100.0f, 50.0f));

	World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	// Block partially behind the 100cm wall: center X=260, near face X=210 (<= 300 cm), Z=0..200
	APropertyBlock* TallBlock = JamSprint1BTestHelpers::SpawnBlock(World, FVector(260.0f, 0.0f, 100.0f), EPuzzleGroup::X, TEXT("B1_Tall"), FVector(100.0f, 100.0f, 200.0f));
	// Out-of-range block: elevated at Z=340 (clean LOS above TallBlock Z=200), center X=450, near face X=400 (> 300 cm)
	APropertyBlock* OutOfRangeBlock = JamSprint1BTestHelpers::SpawnBlock(World, FVector(450.0f, 0.0f, 340.0f), EPuzzleGroup::Triangle, TEXT("B1_Far"), FVector(100.0f, 100.0f, 100.0f));
	// Exact range boundary block: near face X=-300 (center X=-350, distance from X=0 to face = 300.0 cm), unobstructed left
	APropertyBlock* BoundaryBlock = JamSprint1BTestHelpers::SpawnBlock(World, FVector(-350.0f, 0.0f, 90.0f), EPuzzleGroup::Circle, TEXT("B1_Boundary"), FVector(100.0f, 100.0f, 100.0f));
	// Blocker block (Z=120..320) + hidden block behind it on negative side (Z=200..300)
	JamSprint1BTestHelpers::SpawnBlock(World, FVector(-150.0f, 0.0f, 220.0f), EPuzzleGroup::X, TEXT("B1_OccludingBlock"), FVector(50.0f, 100.0f, 200.0f));
	APropertyBlock* HiddenBehindBlock = JamSprint1BTestHelpers::SpawnBlock(World, FVector(-250.0f, 0.0f, 250.0f), EPuzzleGroup::Triangle, TEXT("B1_BehindBlock"), FVector(60.0f, 100.0f, 100.0f));

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator, SpawnParams);
	UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
	TestNotNull(TEXT("ManipulationComponent attached"), Manip);
	if (!Manip)
	{
		return false;
	}

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	TestTrue(TEXT("Provisional DirectManipulationRange == 300 cm"), FMath::IsNearlyEqual(Manip->GetDirectManipulationRange(), 300.0f, 0.1f));

	// 1) Mathematical plane intersection rejects near-parallel and behind-camera rays
	FVector PlanePt;
	TestFalse(TEXT("Parallel ray rejected"), UManipulationComponent::IntersectRayWithPlaneY(FVector(0.0f, 1000.0f, 0.0f), FVector(1.0f, 0.0001f, 0.0f), 0.0f, PlanePt));
	TestFalse(TEXT("Behind-ray rejected"), UManipulationComponent::IntersectRayWithPlaneY(FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, 1.0f, 0.0f), 0.0f, PlanePt));
	TestTrue(TEXT("Valid camera ray intersects Y=0"), UManipulationComponent::IntersectRayWithPlaneY(FVector(0.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f), 0.0f, PlanePt));
	TestTrue(TEXT("Intersection Y == 0"), FMath::IsNearlyZero(PlanePt.Y, 0.01f));

	// 2) Aiming cursor at occluded lower half of TallBlock (X=260, Z=40) -> BlockedLOS
	Manip->UpdateTargetingFromWorldRay(FVector(260.0f, 1000.0f, 40.0f), FVector(0.0f, -1.0f, 0.0f));
	TestEqual(TEXT("Lower half sees TallBlock candidate"), Manip->GetTargetBlock(), TallBlock);
	TestFalse(TEXT("Lower half blocked by permanent wall"), Manip->HasValidDirectTarget());
	TestEqual(TEXT("Rejection == BlockedLOS"), Manip->GetTargetRejectionReason(), EManipulationRejectionReason::BlockedLOS);

	// 3) Aiming cursor at unobstructed upper half of TallBlock (X=260, Z=160) -> Valid!
	Manip->UpdateTargetingFromWorldRay(FVector(260.0f, 1000.0f, 160.0f), FVector(0.0f, -1.0f, 0.0f));
	TestEqual(TEXT("Upper half targets TallBlock"), Manip->GetTargetBlock(), TallBlock);
	TestTrue(TEXT("Upper half has clear LOS within 300cm range"), Manip->HasValidDirectTarget());
	TestEqual(TEXT("Rejection == None"), Manip->GetTargetRejectionReason(), EManipulationRejectionReason::None);

	// 4) Out-of-range block at X=450, Z=340 (> 300 cm, clear LOS) -> OutOfRange
	Manip->UpdateTargetingFromWorldRay(FVector(450.0f, 1000.0f, 340.0f), FVector(0.0f, -1.0f, 0.0f));
	TestEqual(TEXT("Out-of-range sees candidate"), Manip->GetTargetBlock(), OutOfRangeBlock);
	TestFalse(TEXT("Out-of-range invalid"), Manip->HasValidDirectTarget());
	TestEqual(TEXT("Rejection == OutOfRange"), Manip->GetTargetRejectionReason(), EManipulationRejectionReason::OutOfRange);

	// 5) Exact 300cm boundary block near face X=-300 -> Valid!
	Manip->UpdateTargetingFromWorldRay(FVector(-350.0f, 1000.0f, 92.0f), FVector(0.0f, -1.0f, 0.0f));
	TestEqual(TEXT("Boundary sees BoundaryBlock"), Manip->GetTargetBlock(), BoundaryBlock);
	TestTrue(TEXT("Exact 300cm face valid"), Manip->HasValidDirectTarget());

	// 6) Block occluded behind another puzzle block -> BlockedLOS
	Manip->UpdateTargetingFromWorldRay(FVector(-250.0f, 1000.0f, 250.0f), FVector(0.0f, -1.0f, 0.0f));
	TestEqual(TEXT("Sees HiddenBehindBlock candidate"), Manip->GetTargetBlock(), HiddenBehindBlock);
	TestFalse(TEXT("Blocked by another living block"), Manip->HasValidDirectTarget());
	TestEqual(TEXT("Rejection == BlockedLOS"), Manip->GetTargetRejectionReason(), EManipulationRejectionReason::BlockedLOS);

	// 7) Destroyed block cannot be targeted
	BoundaryBlock->DestroyInstance();
	Manip->UpdateTargetingFromWorldRay(FVector(-350.0f, 1000.0f, 92.0f), FVector(0.0f, -1.0f, 0.0f));
	TestNull(TEXT("Destroyed block is not targetable"), Manip->GetTargetBlock());
	TestFalse(TEXT("No valid target after destruction"), Manip->HasValidDirectTarget());
	TestEqual(TEXT("Rejection == NoTarget"), Manip->GetTargetRejectionReason(), EManipulationRejectionReason::NoTarget);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint1BB2PreviewConfirmationAndDebitTest,
	"JamStarter.Sprint1B.B2_PreviewConfirmationAndDebit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint1BB2PreviewConfirmationAndDebitTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	UJamRunSubsystem* RunSub = World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>();
	TestNotNull(TEXT("UJamRunSubsystem present"), RunSub);
	if (!RunSub)
	{
		return false;
	}

	JamSprint1BTestHelpers::SpawnPermanentObstacle(World, FVector(0.0f, 0.0f, -50.0f), FVector(2500.0f, 200.0f, 50.0f));
	JamSprint1BTestHelpers::SpawnPermanentObstacle(World, FVector(-140.0f, 0.0f, 50.0f), FVector(20.0f, 100.0f, 150.0f));
	World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

	APropertyBlock* XNear = JamSprint1BTestHelpers::SpawnBlock(World, FVector(200.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("B2_XNear"));
	APropertyBlock* XFar = JamSprint1BTestHelpers::SpawnBlock(World, FVector(900.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("B2_XFar"));
	APropertyBlock* TIndep = JamSprint1BTestHelpers::SpawnBlock(World, FVector(280.0f, 0.0f, 200.0f), EPuzzleGroup::Triangle, TEXT("B2_T"));
	APropertyBlock* OccludedX = JamSprint1BTestHelpers::SpawnBlock(World, FVector(-280.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("B2_XOccluded"));

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator, SpawnParams);
	UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
	TestNotNull(TEXT("ManipulationComponent exists"), Manip);
	if (!Manip)
	{
		return false;
	}

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	TestEqual(TEXT("Provisional starting points == 10"), RunSub->GetManipulationPoints(), 10);

	// 1) Neutral selection is rejected and changes nothing
	TestFalse(TEXT("Neutral selection rejected"), Manip->SelectProperty(EPuzzleProperty::Neutral));

	// 2) Selecting Blue updates preview without mutating authoritative properties or points
	TestTrue(TEXT("Select Blue"), Manip->SelectProperty(EPuzzleProperty::Blue));
	TestEqual(TEXT("Points unchanged by SelectProperty"), RunSub->GetManipulationPoints(), 10);
	TestEqual(TEXT("XNear still Neutral"), XNear->GetCurrentProperty(), EPuzzleProperty::Neutral);

	// 3) Hovering XNear highlights ALL 3 living X blocks across room (including out-of-range XFar and occluded OccludedX)
	Manip->UpdateTargetingFromWorldRay(FVector(200.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	const FManipulationPreviewState PreviewValid = Manip->GetCurrentPreviewState();
	TestTrue(TEXT("Preview is valid change"), PreviewValid.bIsValidChange);
	TestEqual(TEXT("Preview cost == 1"), PreviewValid.PointCost, 1);
	TestEqual(TEXT("Preview living block count == 3"), PreviewValid.AffectedLivingBlockCount, 3);
	TestTrue(TEXT("XNear highlighted"), XNear->IsPreviewHighlighted());
	TestTrue(TEXT("XFar highlighted despite >300cm"), XFar->IsPreviewHighlighted());
	TestTrue(TEXT("OccludedX highlighted via linked propagation"), OccludedX->IsPreviewHighlighted());
	TestFalse(TEXT("TIndep not highlighted"), TIndep->IsPreviewHighlighted());
	TestEqual(TEXT("Points still 10 during preview"), RunSub->GetManipulationPoints(), 10);

	// 4) Moving cursor off target clears stale preview highlights with 0 cost
	Manip->UpdateTargetingFromWorldRay(FVector(-900.0f, 1000.0f, 600.0f), FVector(0.0f, -1.0f, 0.0f));
	TestFalse(TEXT("Preview cleared when aiming empty sky"), XNear->IsPreviewHighlighted());
	TestFalse(TEXT("XFar cleared"), XFar->IsPreviewHighlighted());
	TestFalse(TEXT("Cancel/empty confirm fails free"), Manip->ConfirmManipulation());
	TestEqual(TEXT("Zero cost for missed confirm"), RunSub->GetManipulationPoints(), 10);

	// 5) Re-aim XNear, confirm once -> debits 1 total for all 3 blocks; rapid repeat confirm -> free SameProperty
	Manip->UpdateTargetingFromWorldRay(FVector(200.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("Confirm X->Blue succeeds"), Manip->ConfirmManipulation());
	TestEqual(TEXT("Exact single debit (10 -> 9)"), RunSub->GetManipulationPoints(), 9);
	TestEqual(TEXT("XFar became Blue beyond range"), XFar->GetCurrentProperty(), EPuzzleProperty::Blue);
	TestFalse(TEXT("Highlight cleared after becoming Blue"), XNear->IsPreviewHighlighted());
	TestEqual(TEXT("Preview rejection updated to SameProperty"), Manip->GetCurrentPreviewState().RejectionReason, EManipulationRejectionReason::SameProperty);

	TestFalse(TEXT("Repeat confirm on SameProperty rejected"), Manip->ConfirmManipulation());
	TestEqual(TEXT("Points remain 9 after no-op confirm"), RunSub->GetManipulationPoints(), 9);

	// 6) Same-color group independence (set TIndep to Blue too, then change X to Red -> T stays Blue)
	Manip->UpdateTargetingFromWorldRay(FVector(280.0f, 1000.0f, 200.0f), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("Confirm T->Blue succeeds"), Manip->ConfirmManipulation());
	TestEqual(TEXT("Points == 8"), RunSub->GetManipulationPoints(), 8);

	Manip->SelectProperty(EPuzzleProperty::Red);
	Manip->UpdateTargetingFromWorldRay(FVector(200.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("Confirm X->Red while T is Blue"), Manip->ConfirmManipulation());
	TestEqual(TEXT("XFar became Red"), XFar->GetCurrentProperty(), EPuzzleProperty::Red);
	TestEqual(TEXT("TIndep remained Blue"), TIndep->GetCurrentProperty(), EPuzzleProperty::Blue);

	// 7) Insufficient points: set balance to 0 while hovering -> preview refreshes & confirm rejects free without failing room
	Manip->SelectProperty(EPuzzleProperty::Green);
	TestTrue(TEXT("Preview valid before balance drop"), Manip->GetCurrentPreviewState().bIsValidChange);
	RunSub->DebugSetManipulationPoints(0);
	TestFalse(TEXT("Preview invalidated on balance drop"), Manip->GetCurrentPreviewState().bIsValidChange);
	TestEqual(TEXT("Preview reason == InsufficientPoints"), Manip->GetCurrentPreviewState().RejectionReason, EManipulationRejectionReason::InsufficientPoints);
	TestFalse(TEXT("Confirm rejected when points == 0"), Manip->ConfirmManipulation());
	TestEqual(TEXT("Balance still 0"), RunSub->GetManipulationPoints(), 0);
	TestFalse(TEXT("Zero-point attempt does NOT fail room (P0-2)"), RunSub->IsRoomFailed());
	TestEqual(TEXT("Failure reason remains None (P0-2)"), RunSub->GetLastFailureReason(), ERoomFailureReason::None);
	Manip->UpdateTargetingFromWorldRay(FVector(200.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("Player can still break Red block at 0 points"), Manip->Interact());
	TestFalse(TEXT("XNear destroyed at 0 points"), XNear->IsAlive());

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint1BB3GreenPlatformPushPullTest,
	"JamStarter.Sprint1B.B3_GreenPlatformPushPull",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint1BB3GreenPlatformPushPullTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	UJamRunSubsystem* RunSub = World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>();
	TestNotNull(TEXT("UJamRunSubsystem present"), RunSub);
	if (!RunSub)
	{
		return false;
	}

	// Platform slab spanning X = -450 .. +400 (top Z = 0, pit beyond +400), plus blocking wall at X = -350 (Z=0..300)
	JamSprint1BTestHelpers::SpawnPermanentObstacle(World, FVector(-25.0f, 0.0f, -50.0f), FVector(425.0f, 200.0f, 50.0f));
	JamSprint1BTestHelpers::SpawnPermanentObstacle(World, FVector(-350.0f, 0.0f, 150.0f), FVector(25.0f, 100.0f, 150.0f));
	World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

	APropertyBlock* XFloorCrate = JamSprint1BTestHelpers::SpawnBlock(World, FVector(180.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("B3_FloorCrate"), FVector(100.0f, 100.0f, 100.0f));
	APropertyBlock* XAirSibling = JamSprint1BTestHelpers::SpawnBlock(World, FVector(450.0f, 0.0f, 260.0f), EPuzzleGroup::X, TEXT("B3_AirCrate"), FVector(100.0f, 100.0f, 100.0f));
	APropertyBlock* OBlockStop = JamSprint1BTestHelpers::SpawnBlock(World, FVector(-230.0f, 0.0f, 50.0f), EPuzzleGroup::Circle, TEXT("B3_LeftStop"), FVector(80.0f, 100.0f, 100.0f));

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator, SpawnParams);
	UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
	TestNotNull(TEXT("ManipulationComponent attached"), Manip);
	if (!Manip)
	{
		return false;
	}

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	// Let character settle on floor (IsMovingOnGround)
	for (int32 i = 0; i < 15; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestTrue(TEXT("Player settled on platform ground"), Char->GetCharacterMovement()->IsMovingOnGround());

	const FVector AirSiblingInitialLoc = XAirSibling->GetActorLocation();

	// 1) Turn X -> Green via XFloorCrate and verify unsupported mid-air XAirSibling falls under gravity & CANNOT be grabbed mid-fall
	Manip->SelectProperty(EPuzzleProperty::Green);
	Manip->UpdateTargetingFromWorldRay(FVector(180.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("Confirm X->Green"), Manip->ConfirmManipulation());
	Char->SetActorLocation(FVector(320.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Manip->UpdateTargetingFromWorldRay(FVector(450.0f, 1000.0f, 260.0f), FVector(0.0f, -1.0f, 0.0f));
	TestFalse(TEXT("Unsupported mid-air Green block cannot be grabbed"), Manip->Interact());
	TestFalse(TEXT("Not holding air block"), Manip->IsHoldingBlock());
	for (int32 i = 0; i < 90; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestTrue(TEXT("Unsupported Green XAirSibling fell downward under gravity"), XAirSibling->GetActorLocation().Z < AirSiblingInitialLoc.Z - 200.0f);
	Char->SetActorLocation(FVector(0.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 5; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}

	// 2) Remote laser-aimed Green grab MUST fail when player is not sticking to the block; proximity E grabs without laser aim & snaps flush!
	Manip->UpdateTargetingFromWorldRay(FVector(180.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	TestFalse(TEXT("Remote laser-aimed Green block cannot be grabbed from 88 cm gap"), Manip->Interact());
	TestFalse(TEXT("GetAdjacentGrabbableBlock null when 88 cm away"), Manip->GetAdjacentGrabbableBlock() != nullptr);

	// Walk up next to XFloorCrate (X=72 -> 16 cm side gap) and point mouse cursor in empty sky -> proximity E still grabs & snaps flush (~2 cm gap)!
	Char->SetActorLocation(FVector(72.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 3; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	Manip->UpdateTargetingFromWorldRay(FVector(-900.0f, 1000.0f, 800.0f), FVector(0.0f, -1.0f, 0.0f));
	TestEqual(TEXT("GetAdjacentGrabbableBlock detects XFloorCrate within contact gap"), Manip->GetAdjacentGrabbableBlock(), XFloorCrate);
	TestTrue(TEXT("Proximity E grabs adjacent Green block without cursor aim"), Manip->Interact());
	TestTrue(TEXT("Holding XFloorCrate"), Manip->IsHoldingBlock());
	TestEqual(TEXT("HeldBlock == XFloorCrate"), Manip->GetHeldBlock(), XFloorCrate);
	TestTrue(TEXT("Grab snapped player flush (~2 cm gap at X=86)"), FMath::IsNearlyEqual(Char->GetActorLocation().X, 86.0f, 1.5f));
	TestTrue(TEXT("Grab oriented player facing +X toward crate"), Char->GetActorForwardVector().X > 0.9f);

	// 3) Push right (+X) along platform cleanly -> moves synchronously along platform Z=50
	const float StartPlayerX = Char->GetActorLocation().X;
	const float StartBlockX = XFloorCrate->GetActorLocation().X;
	Manip->MovePlayerAndHeldBlockByDeltaX(120.0f);
	TestTrue(TEXT("Block moved right along platform"), XFloorCrate->GetActorLocation().X > StartBlockX + 80.0f);
	TestTrue(TEXT("Player moved by exact same horizontal delta (attached)"),
		FMath::IsNearlyEqual(Char->GetActorLocation().X - StartPlayerX, XFloorCrate->GetActorLocation().X - StartBlockX, 1.0f));
	TestTrue(TEXT("Block Z stays on platform height (50 cm)"), FMath::IsNearlyEqual(XFloorCrate->GetActorLocation().Z, 50.0f, 0.5f));

	// 4) Pull left (-X) -> Player (at ~+170) hits OBlockStop (at X=-230, halfX=40 -> right edge X=-190; player radius 42 -> min player X >= -148)
	Manip->MovePlayerAndHeldBlockByDeltaX(-500.0f);
	TestTrue(TEXT("Pull stopped cleanly against OBlockStop without clipping"), Char->GetActorLocation().X >= -150.0f);
	TestTrue(TEXT("Block stayed attached at fixed offset right of player"),
		FMath::IsNearlyEqual(XFloorCrate->GetActorLocation().X - Char->GetActorLocation().X, StartBlockX - StartPlayerX, 1.0f));

	// 4b) Regression: Nudge clear of OBlockStop, release, stand flush (~2 cm gap from crate left face), re-grab, and pull LEFT (-X)
	TestTrue(TEXT("Push slightly right clear of OBlockStop before flush pull test"), Manip->MovePlayerAndHeldBlockByDeltaX(80.0f));
	TestTrue(TEXT("Release before flush pull test"), Manip->Interact());
	const float CrateLeftFaceX = XFloorCrate->GetActorLocation().X - 50.0f;
	Char->SetActorLocation(FVector(CrateLeftFaceX - 44.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Manip->UpdateTargetingFromWorldRay(FVector(XFloorCrate->GetActorLocation().X, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("Re-grab crate from flush 2 cm left stance"), Manip->Interact());
	const float FlushPullStartX = XFloorCrate->GetActorLocation().X;
	for (int32 Tick = 0; Tick < 10; ++Tick)
	{
		TestTrue(TEXT("Flush pull LEFT moves both player and crate"), Manip->MoveAttachedBlockAndPlayerHorizontally(-1.0f, 1.0f / 60.0f));
	}
	const float FlushPullDelta = FlushPullStartX - XFloorCrate->GetActorLocation().X;
	TestTrue(TEXT("Flush left pull moved crate significantly left"), FlushPullDelta > 20.0f);
	TestTrue(TEXT("Controlled push-pull speed (<= 300 cm/s)"), (FlushPullDelta / (10.0f / 60.0f)) <= 300.0f);

	// 5) E releases regardless of cursor position, and turning Blue preserves moved position
	Manip->UpdateTargetingFromWorldRay(FVector(-900.0f, 1000.0f, 800.0f), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("Release works even with cursor in empty sky"), Manip->Interact());
	TestFalse(TEXT("Released after E"), Manip->IsHoldingBlock());

	const FVector MovedBeforeBlue = XFloorCrate->GetActorLocation();
	Manip->SelectProperty(EPuzzleProperty::Blue);
	Manip->UpdateTargetingFromWorldRay(FVector(MovedBeforeBlue.X, 1000.0f, MovedBeforeBlue.Z), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("Confirm X->Blue after slide"), Manip->ConfirmManipulation());
	TestTrue(TEXT("Moved position preserved after turning Blue"), XFloorCrate->GetActorLocation().Equals(MovedBeforeBlue, 0.5f));

	// 6) Verify grab rejected when player is airborne or overlapping block
	Manip->SelectProperty(EPuzzleProperty::Green);
	TestTrue(TEXT("Confirm X->Green again"), Manip->ConfirmManipulation());
	Char->SetActorLocation(FVector(0.0f, 0.0f, 220.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Manip->UpdateTargetingFromWorldRay(FVector(MovedBeforeBlue.X, 1000.0f, MovedBeforeBlue.Z), FVector(0.0f, -1.0f, 0.0f));
	TestFalse(TEXT("Airborne player cannot attach platform block"), Manip->Interact());

	// 7) Push XFloorCrate past pit edge X=+400 -> detaches cleanly & falls off platform under gravity while player stays safe
	Char->SetActorLocation(FVector(MovedBeforeBlue.X - 105.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 15; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	Manip->UpdateTargetingFromWorldRay(FVector(MovedBeforeBlue.X, 1000.0f, MovedBeforeBlue.Z), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("Re-grab crate before pushing off pit edge"), Manip->Interact());
	if (Manip->IsHoldingBlock())
	{
		Manip->MovePlayerAndHeldBlockByDeltaX(600.0f);
		for (int32 i = 0; i < 60; ++i)
		{
			WorldWrapper.TickTestWorld(1.0f / 60.0f);
		}
		TestFalse(TEXT("Auto-released when pushed off platform ledge"), Manip->IsHoldingBlock());
		TestTrue(TEXT("XFloorCrate dropped below platform level Z < 30"), XFloorCrate->GetActorLocation().Z < 30.0f);
		TestTrue(TEXT("Player stayed safely on upper platform ground"), Char->GetCharacterMovement()->IsMovingOnGround() && Char->GetActorLocation().Z > 80.0f);
	}

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint1BB4RedInteractAndLifecycleCleanupTest,
	"JamStarter.Sprint1B.B4_RedInteractAndLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint1BB4RedInteractAndLifecycleCleanupTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	UJamRunSubsystem* RunSub = World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>();
	TestNotNull(TEXT("UJamRunSubsystem present"), RunSub);
	if (!RunSub)
	{
		return false;
	}

	JamSprint1BTestHelpers::SpawnPermanentObstacle(World, FVector(0.0f, 0.0f, -50.0f), FVector(2500.0f, 200.0f, 50.0f));
	JamSprint1BTestHelpers::SpawnPermanentObstacle(World, FVector(-200.0f, 0.0f, 125.0f), FVector(25.0f, 100.0f, 125.0f));
	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

	APropertyBlock* RedWallA = JamSprint1BTestHelpers::SpawnBlock(World, FVector(200.0f, 0.0f, 100.0f), EPuzzleGroup::X, TEXT("B4_RedWallA"), FVector(80.0f, 100.0f, 200.0f));
	APropertyBlock* RedSiblingB = JamSprint1BTestHelpers::SpawnBlock(World, FVector(650.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("B4_RedSiblingB"));
	APropertyBlock* RedOccluded = JamSprint1BTestHelpers::SpawnBlock(World, FVector(-300.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("B4_RedOccluded"));
	APropertyBlock* NeutralBlock = JamSprint1BTestHelpers::SpawnBlock(World, FVector(-110.0f, 0.0f, 50.0f), EPuzzleGroup::Triangle, TEXT("B4_NeutralT"));

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator, SpawnParams);
	UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
	TestNotNull(TEXT("ManipulationComponent attached"), Manip);
	if (!Manip)
	{
		return false;
	}

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());

	// 1) Convert X -> Red (points: 10 -> 9)
	Manip->SelectProperty(EPuzzleProperty::Red);
	Manip->UpdateTargetingFromWorldRay(FVector(200.0f, 1000.0f, 100.0f), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("Confirm X->Red"), Manip->ConfirmManipulation());
	TestEqual(TEXT("Balance == 9"), RunSub->GetManipulationPoints(), 9);

	// 2) E on blocked-LOS Red block fails and leaves block alive
	Manip->UpdateTargetingFromWorldRay(FVector(-300.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	TestFalse(TEXT("Blocked LOS Red interact fails"), Manip->Interact());
	TestTrue(TEXT("Occluded Red block stays alive"), RedOccluded->IsAlive());

	// 3) E on out-of-range RedSiblingB (> 300 cm) fails and leaves block alive
	Manip->UpdateTargetingFromWorldRay(FVector(650.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	TestFalse(TEXT("Out-of-range Red interact fails"), Manip->Interact());
	TestTrue(TEXT("Far RedSiblingB stays alive"), RedSiblingB->IsAlive());

	// 4) E on Neutral block fails (InvalidForAction)
	Manip->UpdateTargetingFromWorldRay(FVector(-110.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	TestFalse(TEXT("Neutral block cannot be destroyed by E"), Manip->Interact());
	TestTrue(TEXT("Neutral block stays alive"), NeutralBlock->IsAlive());

	// 5) E on valid direct RedWallA destroys ONLY RedWallA, spends 0 points, clears target, and is idempotent
	Manip->SelectProperty(EPuzzleProperty::Blue);
	Manip->UpdateTargetingFromWorldRay(FVector(200.0f, 1000.0f, 100.0f), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("RedWallA preview highlighted before break"), RedWallA->IsPreviewHighlighted());
	TestTrue(TEXT("RedSiblingB preview highlighted before break"), RedSiblingB->IsPreviewHighlighted());
	TestTrue(TEXT("CanInteractWithTarget true on RedWallA"), Manip->CanInteractWithTarget());

	TestTrue(TEXT("E destroys RedWallA"), Manip->Interact());
	TestFalse(TEXT("RedWallA destroyed"), RedWallA->IsAlive());
	TestFalse(TEXT("Destroyed RedWallA no longer highlighted"), RedWallA->IsPreviewHighlighted());
	TestTrue(TEXT("RedSiblingB stayed alive (single instance break)"), RedSiblingB->IsAlive());
	TestTrue(TEXT("RedOccluded stayed alive"), RedOccluded->IsAlive());
	TestEqual(TEXT("Balance remained 9 (0 cost for physical destruction)"), RunSub->GetManipulationPoints(), 9);
	TestNull(TEXT("Target cleared immediately after RedWallA destruction"), Manip->GetTargetBlock());

	Manip->UpdateTargetingFromWorldRay(FVector(200.0f, 1000.0f, 100.0f), FVector(0.0f, -1.0f, 0.0f));
	TestNull(TEXT("Destroyed RedWallA stays untargetable"), Manip->GetTargetBlock());
	TestFalse(TEXT("Repeat E fails cleanly"), Manip->Interact());
	TestEqual(TEXT("Balance still 9"), RunSub->GetManipulationPoints(), 9);
	TestEqual(TEXT("Living X blocks count dropped to 2"), RoomMgr->GetLivingBlocksForGroup(EPuzzleGroup::X).Num(), 2);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint1BB5CameraFollowAndOverviewLockTest,
	"JamStarter.Sprint1B.B5_FollowCameraAndOverviewLock",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint1BB5CameraFollowAndOverviewLockTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	JamSprint1BTestHelpers::SpawnPermanentObstacle(World, FVector(0.0f, 0.0f, -50.0f), FVector(2000.0f, 200.0f, 50.0f));
	World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	APropertyBlock* Crate = JamSprint1BTestHelpers::SpawnBlock(World, FVector(160.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("B5_Crate"));

	ARoomCameraActor* Cam = World->SpawnActor<ARoomCameraActor>(ARoomCameraActor::StaticClass(), FVector(0.0f, 1250.0f, 170.0f), FRotator(0.0f, -90.0f, 0.0f));
	Cam->RoomMinX = -400.0f;
	Cam->RoomMaxX = 600.0f;
	Cam->OverviewMinX = -500.0f;
	Cam->OverviewMaxX = 800.0f;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator, SpawnParams);
	UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
	TestNotNull(TEXT("Camera and Character ready"), Cam);
	TestNotNull(TEXT("ManipulationComponent ready"), Manip);
	if (!Cam || !Manip)
	{
		return false;
	}

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	for (int32 i = 0; i < 10; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}

	Cam->SetFollowTargetActor(Char, true);
	TestFalse(TEXT("Camera starts in FollowPlayer mode"), Cam->IsInOverviewMode());
	TestTrue(TEXT("Follow camera snaps to closer 2.5D Y distance (~1250 cm)"), FMath::IsNearlyEqual(Cam->GetActorLocation().Y, Cam->FollowDistanceY, 1.0f));

	// Move character past RoomMaxX -> camera desired X clamps cleanly to RoomMaxX (600)
	Char->SetActorLocation(FVector(1200.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	const FVector DesiredFollow = Cam->ComputeDesiredCameraLocation();
	TestTrue(TEXT("Follow camera X clamped at RoomMaxX"), FMath::IsNearlyEqual(DesiredFollow.X, 600.0f, 0.1f));

	// Return character beside Crate (16 cm side gap), select Green, grab Crate, then activate Overview Mode Lock
	Char->SetActorLocation(FVector(55.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	WorldWrapper.TickTestWorld(1.0f / 60.0f);
	Manip->SelectProperty(EPuzzleProperty::Green);
	Manip->UpdateTargetingFromWorldRay(FVector(160.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("Confirm X->Green"), Manip->ConfirmManipulation());
	TestTrue(TEXT("Grab Crate"), Manip->Interact());
	TestTrue(TEXT("Crate held before Overview"), Manip->IsHoldingBlock());

	// Enter Overview mode & lock manipulation
	Cam->SetOverviewMode(true);
	Manip->SetManipulationLocked(true);
	TestTrue(TEXT("Camera now in Overview mode"), Cam->IsInOverviewMode());
	TestTrue(TEXT("Manipulation locked"), Manip->IsManipulationLocked());
	TestFalse(TEXT("Held crate auto-released on entering Overview"), Manip->IsHoldingBlock());
	TestFalse(TEXT("Crate preview cleared in Overview"), Crate->IsPreviewHighlighted());

	// Verify controls/actions rejected while in Overview
	TestFalse(TEXT("SelectProperty blocked in Overview"), Manip->SelectProperty(EPuzzleProperty::Blue));
	TestFalse(TEXT("ConfirmManipulation blocked in Overview"), Manip->ConfirmManipulation());
	TestFalse(TEXT("Interact blocked in Overview"), Manip->Interact());
	TestFalse(TEXT("MoveHeldBlock blocked in Overview"), Manip->MovePlayerAndHeldBlockByDeltaX(100.0f));

	// Mouse scroll wheel pans Overview X cleanly inside [OverviewMinX, OverviewMaxX]
	const FVector DesiredOvStart = Cam->ComputeDesiredCameraLocation();
	TestTrue(TEXT("Overview pulls Y back to OverviewDistanceY"), FMath::IsNearlyEqual(DesiredOvStart.Y, Cam->OverviewDistanceY, 0.5f));
	Cam->PanOverviewByWheel(2.0f);
	const FVector DesiredOvRight = Cam->ComputeDesiredCameraLocation();
	TestTrue(TEXT("Scroll wheel + pans camera right"), DesiredOvRight.X > DesiredOvStart.X);
	Cam->PanOverviewByWheel(-10.0f);
	const FVector DesiredOvMinClamped = Cam->ComputeDesiredCameraLocation();
	TestTrue(TEXT("Scroll wheel - clamps at OverviewMinX (-500)"), FMath::IsNearlyEqual(DesiredOvMinClamped.X, -500.0f, 0.1f));

	// Exit Overview -> returns cleanly to Follow mode and restores manipulation
	Cam->SetOverviewMode(false);
	Manip->SetManipulationLocked(false);
	TestFalse(TEXT("Returned to Follow mode"), Cam->IsInOverviewMode());
	Manip->UpdateTargetingFromWorldRay(FVector(160.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
	TestTrue(TEXT("SelectProperty works again after exiting Overview"), Manip->SelectProperty(EPuzzleProperty::Blue));
	TestTrue(TEXT("Target valid again after exiting Overview"), Manip->HasValidDirectTarget());

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FVerifySprint1BMidHoldMapTravelCommand, FAutomationTestBase*, Test, int32, StepStage);

bool FVerifySprint1BMidHoldMapTravelCommand::Update()
{
	UWorld* World = AutomationCommon::GetAnyGameWorld();
	if (!World || !World->HasBegunPlay())
	{
		return false;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
	AJamPuzzleCharacter* Char = PC ? Cast<AJamPuzzleCharacter>(PC->GetPawn()) : nullptr;
	UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
	UJamRunSubsystem* RunSub = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!Char || !Manip || !RoomMgr || !RunSub)
	{
		return false;
	}

	if (StepStage == 1)
	{
		if (!World->GetName().Contains(TEXT("L_GameplayTest")))
		{
			return false;
		}
		const TArray<APropertyBlock*> XBlocks = RoomMgr->GetLivingBlocksForGroup(EPuzzleGroup::X);
		Test->TestTrue(TEXT("L_GameplayTest has living X blocks"), XBlocks.Num() >= 1);
		// Position player beside GT_X_Narrow on Floor Slab 1
		const APropertyBlock* FirstX = XBlocks.Num() >= 1 ? XBlocks[0] : nullptr;
		const float BesideX = FirstX ? (FirstX->GetActorLocation().X - FirstX->GetBlockDimensions().X * 0.5f - 48.0f) : -800.0f;
		Char->SetActorLocation(FVector(BesideX, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
		Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
		Manip->SelectProperty(EPuzzleProperty::Green);
		Manip->UpdateTargetingFromWorldRay(FVector(-700.0f, 1000.0f, 50.0f), FVector(0.0f, -1.0f, 0.0f));
		Test->TestTrue(TEXT("Valid target GT_X_Narrow in 300cm range"), Manip->HasValidDirectTarget());
		Test->TestTrue(TEXT("Confirm X->Green in PIE"), Manip->ConfirmManipulation());
		Test->TestTrue(TEXT("Grab GT_X_Narrow in PIE"), Manip->Interact());
		Test->TestTrue(TEXT("Holding GT_X_Narrow before map switch"), Manip->IsHoldingBlock());
		Manip->SelectProperty(EPuzzleProperty::Blue);
		UGameplayStatics::OpenLevel(World, TEXT("L_PersistenceTest"));
	}
	else if (StepStage == 2)
	{
		if (!World->GetName().Contains(TEXT("L_PersistenceTest")))
		{
			return false;
		}
		Test->TestEqual(TEXT("Balance persisted (9) after mid-hold OpenLevel"), RunSub->GetManipulationPoints(), 9);
		Test->TestEqual(TEXT("Group X persisted Green after mid-hold OpenLevel"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Green);
		Test->TestFalse(TEXT("New ManipulationComponent in L_PersistenceTest is NOT holding stale block"), Manip->IsHoldingBlock());
		const TArray<APropertyBlock*> PX = RoomMgr->GetLivingBlocksForGroup(EPuzzleGroup::X);
		Test->TestEqual(TEXT("L_PersistenceTest X block count == 1"), PX.Num(), 1);
		if (PX.Num() == 1)
		{
			Test->TestEqual(TEXT("PT_X_1 inherited Green"), PX[0]->GetCurrentProperty(), EPuzzleProperty::Green);
			Test->TestFalse(TEXT("PT_X_1 is not preview highlighted"), PX[0]->IsPreviewHighlighted());
		}
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint1BB4PIEMidHoldAndPreviewTransitionTest,
	"JamStarter.Sprint1B.B4_PIEMapTransitionWithHeldBlockAndPreview",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint1BB4PIEMidHoldAndPreviewTransitionTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_GameplayTest"));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint1BMidHoldMapTravelCommand(this, 1));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitForSpecifiedMapToLoadCommand(TEXT("L_PersistenceTest")));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint1BMidHoldMapTravelCommand(this, 2));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint1BB6OverviewZoomAndUXTest,
	"JamStarter.Sprint1B.B6_OverviewZoomAndNonSpoilerObjectives",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint1BB6OverviewZoomAndUXTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	if (!WorldWrapper.CreateTestWorld(EWorldType::Game))
	{
		return false;
	}
	UWorld* World = WorldWrapper.GetTestWorld();
	ARoomCameraActor* Cam = World->SpawnActor<ARoomCameraActor>(FVector(0.0f, 1250.0f, 120.0f), FRotator(0.0f, -90.0f, 0.0f));
	TestNotNull(TEXT("Camera spawned"), Cam);
	if (!Cam) { return false; }

	Cam->OverviewDistanceY = 3600.0f;
	Cam->OverviewMinDistanceY = 1150.0f;
	Cam->OverviewMaxDistanceY = 4800.0f;
	Cam->OverviewMinX = -400.0f;
	Cam->OverviewMaxX = 400.0f;
	Cam->OverviewZoomStep = 400.0f;
	WorldWrapper.BeginPlayInTestWorld();

	// 1. Overview zoom in / out & zoom-expanded pan bounds
	Cam->SetOverviewMode(true);
	const float StartY = Cam->ComputeDesiredCameraLocation().Y;
	TestTrue(TEXT("Starts at OverviewDistanceY (3600)"), FMath::IsNearlyEqual(StartY, 3600.0f, 0.5f));

	Cam->ZoomOverviewByWheel(2.0f); // Zoom IN 800 cm -> 2800
	const float ZoomedInY = Cam->ComputeDesiredCameraLocation().Y;
	TestTrue(TEXT("Zoom IN pulls Y closer than 3600"), ZoomedInY < 3000.0f && ZoomedInY >= 1150.0f);

	float MinPan = 0.0f, MaxPan = 0.0f;
	Cam->GetEffectiveOverviewPanBounds(MinPan, MaxPan);
	TestTrue(TEXT("Pan bounds widen symmetrically when zoomed in"), MinPan < -400.0f && MaxPan > 400.0f);

	Cam->ZoomOverviewByWheel(-10.0f); // Zoom OUT clamps at OverviewMaxDistanceY (4800)
	TestTrue(TEXT("Zoom OUT clamps at OverviewMaxDistanceY (4800)"), FMath::IsNearlyEqual(Cam->ComputeDesiredCameraLocation().Y, 4800.0f, 0.5f));

	Cam->ZoomOverviewByWheel(20.0f); // Zoom IN clamps at OverviewMinDistanceY (1150)
	TestTrue(TEXT("Zoom IN clamps at OverviewMinDistanceY (1150)"), FMath::IsNearlyEqual(Cam->ComputeDesiredCameraLocation().Y, 1150.0f, 0.5f));

	Cam->SetOverviewMode(false);
	TestTrue(TEXT("Follow distance restored on exit"), FMath::IsNearlyEqual(Cam->ComputeDesiredCameraLocation().Y, Cam->FollowDistanceY, 0.5f));

	// 2. Non-spoiler campaign objectives & tutorial demo asset links
	UGameInstance* GI = World->GetGameInstance();
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (RunSub)
	{
		RunSub->ResetCampaignRoomsToDefault();
		RunSub->ResetTutorialCatalogToDefault();
		for (const FRoomCampaignEntry& Room : RunSub->GetCampaignRooms())
		{
			const FString ObjStr = Room.RoomObjective.ToString();
			TestFalse(TEXT("Objective contains no keybind hint '[1'/'[2'/'[3'/'LMB'"),
				ObjStr.Contains(TEXT("[1")) || ObjStr.Contains(TEXT("[2")) || ObjStr.Contains(TEXT("[3")) || ObjStr.Contains(TEXT("LMB")));
			TestFalse(TEXT("Objective contains no Contradiction walkthrough"), ObjStr.Contains(TEXT("Open Stair A")));
		}
		RunSub->SetTutorialPresentationReady(true);
		TestTrue(TEXT("Tut_BlueSupport triggers cleanly"), RunSub->TriggerTutorial(TEXT("Tut_BlueSupport"), false));
		const FTutorialDefinition BlueDef = RunSub->GetActiveTutorialDefinition();
		TestEqual(TEXT("Tut_BlueSupport active"), BlueDef.TutorialId, FName(TEXT("Tut_BlueSupport")));
		TestTrue(TEXT("Tut_BlueSupport links T_Demo_BlueSupport"), !BlueDef.OptionalMediaAsset.IsNull());
		RunSub->DismissActiveTutorial();
		TestTrue(TEXT("Tut_OverviewMode triggers cleanly"), RunSub->TriggerTutorial(TEXT("Tut_OverviewMode"), false));
		const FTutorialDefinition OvDef = RunSub->GetActiveTutorialDefinition();
		TestTrue(TEXT("Tut_OverviewMode links T_Demo_OverviewMode"), !OvDef.OptionalMediaAsset.IsNull());
		RunSub->DismissActiveTutorial();
	}

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

#endif // WITH_AUTOMATION_TESTS
