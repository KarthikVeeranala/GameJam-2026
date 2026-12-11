#if WITH_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Core/JamPuzzleTypes.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/World.h"
#include "Player/JamCharacterMovementComponent.h"
#include "Player/JamPuzzleCharacter.h"
#include "World/PropertyBlock.h"
#include "World/RoomCameraActor.h"
#include "World/RoomManager.h"

namespace JamTestHelpers
{
	static UBoxComponent* SpawnTestBox(UWorld* World, const FVector& Center, const FVector& HalfExtent, ECollisionEnabled::Type CollisionType, bool bUnwalkable = false, FName Tag = NAME_None)
	{
		AActor* BoxActor = World->SpawnActor<AActor>(AActor::StaticClass(), Center, FRotator::ZeroRotator);
		UBoxComponent* Box = NewObject<UBoxComponent>(BoxActor, TEXT("TestBox"));
		Box->SetBoxExtent(HalfExtent);
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->SetCollisionEnabled(CollisionType);
		Box->CanCharacterStepUpOn = bUnwalkable ? ECB_No : ECB_Yes;
		if (bUnwalkable)
		{
			Box->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.0f));
		}
		if (!Tag.IsNone())
		{
			Box->ComponentTags.Add(Tag);
		}
		BoxActor->SetRootComponent(Box);
		Box->SetWorldLocation(Center);
		Box->RegisterComponent();
		return Box;
	}

	static APropertyBlock* SpawnPropertyBlock(UWorld* World, const FVector& Loc, EPuzzleGroup Group, FName BlockId, const FVector& Dimensions)
	{
		APropertyBlock* Block = World->SpawnActorDeferred<APropertyBlock>(APropertyBlock::StaticClass(), FTransform(FRotator::ZeroRotator, Loc), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Block)
		{
			Block->ConfigureForTest(Group, BlockId, Dimensions);
			Block->FinishSpawning(FTransform(FRotator::ZeroRotator, Loc));
		}
		return Block;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamMilestoneA1FoundationTest,
	"JamStarter.Sprint1A.A1_MovementPlaneCameraAndJump",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamMilestoneA1FoundationTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	// Permanent floor: top at Z = 0, spanning X = [-2000, 4000]
	JamTestHelpers::SpawnTestBox(World, FVector(1000.0f, 0.0f, -50.0f), FVector(3000.0f, 200.0f, 50.0f), ECollisionEnabled::QueryAndPhysics, false);

	// 100 cm platform at X = 1200..1500 (top at Z = 100) to test JumpZ=500 landing
	JamTestHelpers::SpawnTestBox(World, FVector(1350.0f, 0.0f, 50.0f), FVector(150.0f, 150.0f, 50.0f), ECollisionEnabled::QueryAndPhysics, false);

	// 200 cm tall wall at X = 1900..2000 (top at Z = 200) to verify JumpZ=500 cannot clear tall walls
	JamTestHelpers::SpawnTestBox(World, FVector(1950.0f, 0.0f, 100.0f), FVector(50.0f, 150.0f, 100.0f), ECollisionEnabled::QueryAndPhysics, false);

	ARoomCameraActor* Cam = World->SpawnActor<ARoomCameraActor>(ARoomCameraActor::StaticClass(), FVector(0.0f, 1800.0f, 200.0f), FRotator::ZeroRotator);
	TestNotNull(TEXT("RoomCamera spawned"), Cam);
	if (Cam)
	{
		const FVector CamFwd = Cam->GetActorForwardVector();
		const FVector CamRight = Cam->GetActorRightVector();
		AddInfo(FString::Printf(TEXT("Camera Forward=(%.2f, %.2f, %.2f) Right=(%.2f, %.2f, %.2f)"),
			CamFwd.X, CamFwd.Y, CamFwd.Z, CamRight.X, CamRight.Y, CamRight.Z));
		TestTrue(TEXT("Camera faces -Y"), CamFwd.Y < -0.99f);
		TestTrue(TEXT("+X is screen-right"), CamRight.X > 0.99f);
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 75.0f, 92.0f), FRotator::ZeroRotator, SpawnParams);
	TestNotNull(TEXT("Character spawned"), Char);
	if (!Char)
	{
		return false;
	}

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	TestTrue(TEXT("Character snapped to Y=0 on BeginPlay"), FMath::IsNearlyZero(Char->GetActorLocation().Y, 0.1f));
	TestEqual(TEXT("JumpZVelocity is 500"), Char->GetCharacterMovement()->JumpZVelocity, 500.0f);

	for (int32 i = 0; i < 60; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestEqual(TEXT("Grounded on permanent floor"), Char->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Walking);

	// 1) Stationary jump reach (no pre-run)
	const FVector StatJumpStart = Char->GetActorLocation();
	float StatPeakZ = StatJumpStart.Z;
	Char->Jump();
	bool bStatLanded = false;
	for (int32 i = 0; i < 180; ++i)
	{
		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		Char->AddMovementInput(FVector(0.0f, 1.0f, 0.0f), 1.0f); // stray Y
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
		StatPeakZ = FMath::Max(StatPeakZ, Char->GetActorLocation().Z);
		if (i > 5 && Char->GetCharacterMovement()->MovementMode == MOVE_Walking)
		{
			bStatLanded = true;
			break;
		}
	}
	Char->StopJumping();
	const FVector StatJumpEnd = Char->GetActorLocation();
	const float StatHeight = StatPeakZ - StatJumpStart.Z;
	const float StatReach = StatJumpEnd.X - StatJumpStart.X;
	TestTrue(TEXT("Stationary jump landed"), bStatLanded);
	TestTrue(TEXT("Y stayed 0 during stationary jump"), FMath::IsNearlyZero(StatJumpEnd.Y, 0.1f));

	// 2) Full running jump reach (accelerate to max walk speed before jump)
	for (int32 i = 0; i < 60; ++i)
	{
		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	const FVector RunJumpStart = Char->GetActorLocation();
	float RunPeakZ = RunJumpStart.Z;
	Char->Jump();
	bool bRunLanded = false;
	for (int32 i = 0; i < 180; ++i)
	{
		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
		RunPeakZ = FMath::Max(RunPeakZ, Char->GetActorLocation().Z);
		if (i > 5 && Char->GetCharacterMovement()->MovementMode == MOVE_Walking)
		{
			bRunLanded = true;
			break;
		}
	}
	Char->StopJumping();
	const FVector RunJumpEnd = Char->GetActorLocation();
	const float RunHeight = RunPeakZ - RunJumpStart.Z;
	const float RunReach = RunJumpEnd.X - RunJumpStart.X;

	AddInfo(FString::Printf(TEXT("Measured Jump (JumpZ=500): Height=%.1f cm | StationaryReach=%.1f cm | RunningReach=%.1f cm | FinalY=%.3f"),
		RunHeight, StatReach, RunReach, RunJumpEnd.Y));
	TestTrue(TEXT("Jump height > 100 cm to clear 100cm platforms"), RunHeight > 105.0f);
	TestTrue(TEXT("Running jump landed"), bRunLanded);

	// 3) Verify running jump landing onto 100 cm platform (X = 1200..1500, top at Z=100)
	Char->SetActorLocation(FVector(900.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 20; ++i)
	{
		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	Char->Jump();
	for (int32 i = 0; i < 90; ++i)
	{
		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
		if (i > 5 && Char->GetCharacterMovement()->MovementMode == MOVE_Walking)
		{
			break;
		}
	}
	Char->StopJumping();
	TestTrue(TEXT("Running jump landed atop 100 cm platform"), Char->GetActorLocation().Z > 180.0f && Char->GetActorLocation().X > 1180.0f);

	// 4) Verify 200 cm tall wall (X = 1900..2000) blocks jumping over
	Char->SetActorLocation(FVector(1800.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	Char->Jump();
	for (int32 i = 0; i < 90; ++i)
	{
		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	Char->StopJumping();
	TestTrue(TEXT("Blocked by 200 cm wall (X < 1900)"), Char->GetActorLocation().X < 1880.0f);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamApproachACollisionExperimentTest,
	"JamStarter.Sprint1A.Experiment_ApproachA_UnwalkableSlopeOnly",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamApproachACollisionExperimentTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	JamTestHelpers::SpawnTestBox(World, FVector(0.0f, 0.0f, -50.0f), FVector(2000.0f, 200.0f, 50.0f), ECollisionEnabled::QueryAndPhysics, false);
	JamTestHelpers::SpawnTestBox(World, FVector(0.0f, 0.0f, 300.0f), FVector(150.0f, 100.0f, 50.0f), ECollisionEnabled::QueryAndPhysics, true);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 460.0f), FRotator::ZeroRotator, SpawnParams);
	if (!Char)
	{
		return false;
	}

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	for (int32 i = 0; i < 120; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}

	const FVector FinalLoc = Char->GetActorLocation();
	AddInfo(FString::Printf(TEXT("Approach A Suspended Unwalkable (Block Top=350): FinalZ=%.2f cm | VelZ=%.2f | Mode=%d"),
		FinalLoc.Z, Char->GetCharacterMovement()->Velocity.Z, (int32)Char->GetCharacterMovement()->MovementMode.GetValue()));

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamApproachBFloorSlideAndSuspendedTest,
	"JamStarter.Sprint1A.Experiment_ApproachB_EdgeSlideAndSuspended",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamApproachBFloorSlideAndSuspendedTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	UJamRunSubsystem* RunSub = World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>();

	// Permanent floor top at Z = 0
	JamTestHelpers::SpawnTestBox(World, FVector(1000.0f, 0.0f, -50.0f), FVector(4000.0f, 200.0f, 50.0f), ECollisionEnabled::QueryAndPhysics, false);

	// 1) Suspended wide Neutral bridge (X=0, Z=250..350)
	JamTestHelpers::SpawnPropertyBlock(World, FVector(0.0f, 0.0f, 300.0f), EPuzzleGroup::X, TEXT("Susp_X"), FVector(400.0f, 100.0f, 100.0f));

	// 2) Open floor-resting block (X=800, Z=0..100, edges at 750 and 850)
	APropertyBlock* FloorOpenBlock = JamTestHelpers::SpawnPropertyBlock(World, FVector(800.0f, 0.0f, 50.0f), EPuzzleGroup::Triangle, TEXT("FloorOpen_T"), FVector(100.0f, 100.0f, 100.0f));

	// 3) Floor-resting block with left edge obstructed by permanent wall (X=1600, wall at X=1450..1550)
	JamTestHelpers::SpawnTestBox(World, FVector(1500.0f, 0.0f, 100.0f), FVector(50.0f, 150.0f, 100.0f), ECollisionEnabled::QueryAndPhysics, false);
	JamTestHelpers::SpawnPropertyBlock(World, FVector(1600.0f, 0.0f, 50.0f), EPuzzleGroup::Triangle, TEXT("FloorLeftBlocked_T"), FVector(100.0f, 100.0f, 100.0f));

	// 4) Floor-resting block with BOTH edges obstructed (walls at 2250..2350 and 2450..2550, block at 2400)
	JamTestHelpers::SpawnTestBox(World, FVector(2300.0f, 0.0f, 100.0f), FVector(50.0f, 150.0f, 100.0f), ECollisionEnabled::QueryAndPhysics, false);
	JamTestHelpers::SpawnTestBox(World, FVector(2500.0f, 0.0f, 100.0f), FVector(50.0f, 150.0f, 100.0f), ECollisionEnabled::QueryAndPhysics, false);
	JamTestHelpers::SpawnPropertyBlock(World, FVector(2400.0f, 0.0f, 50.0f), EPuzzleGroup::Triangle, TEXT("FloorBothBlocked_T"), FVector(100.0f, 100.0f, 100.0f));

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 460.0f), FRotator::ZeroRotator, SpawnParams);
	TestNotNull(TEXT("Character spawned"), Char);
	if (!Char)
	{
		return false;
	}

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());

	// Case 1: Suspended bridge unchanged fall-through
	for (int32 i = 0; i < 120; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestTrue(TEXT("Suspended Neutral bridge still allows fall-through"), Char->GetActorLocation().Z < 105.0f);
	TestEqual(TEXT("Grounded below suspended bridge"), Char->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Walking);

	// Case 2A: Floor-resting center-tie drop (X = 800 exact center -> deterministically slides -X past 750 - 42 = 708)
	Char->SetActorLocation(FVector(800.0f, 0.0f, 250.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 120; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	AddInfo(FString::Printf(TEXT("Floor-Resting Center-Tie Slide: FinalLoc=(%.2f, %.2f, %.2f) | Mode=%d"),
		Char->GetActorLocation().X, Char->GetActorLocation().Y, Char->GetActorLocation().Z, (int32)Char->GetCharacterMovement()->MovementMode.GetValue()));
	TestTrue(TEXT("Center tie slid deterministically to -X edge (X < 715)"), Char->GetActorLocation().X < 715.0f);
	TestTrue(TEXT("Landed on floor Z < 105"), Char->GetActorLocation().Z < 105.0f);
	TestEqual(TEXT("Grounded on floor after edge slide"), Char->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Walking);

	// Case 2B: Floor-resting off-center +X drop (X = 815 -> slides +X past 850 + 42 = 892)
	Char->SetActorLocation(FVector(815.0f, 0.0f, 250.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 120; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	AddInfo(FString::Printf(TEXT("Floor-Resting +X Slide: FinalLoc=(%.2f, %.2f, %.2f) | Mode=%d"),
		Char->GetActorLocation().X, Char->GetActorLocation().Y, Char->GetActorLocation().Z, (int32)Char->GetCharacterMovement()->MovementMode.GetValue()));
	TestTrue(TEXT("Off-center +X slid to +X edge (X > 885)"), Char->GetActorLocation().X > 885.0f);
	TestTrue(TEXT("Landed on floor Z < 105"), Char->GetActorLocation().Z < 105.0f);

	// Case 3: Left edge obstructed -> fallback to +X edge (X=1600 -> slides past 1650 + 42 = 1692)
	Char->SetActorLocation(FVector(1600.0f, 0.0f, 250.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 120; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	AddInfo(FString::Printf(TEXT("Floor-Resting Left-Blocked Fallback Slide: FinalLoc=(%.2f, %.2f, %.2f)"),
		Char->GetActorLocation().X, Char->GetActorLocation().Y, Char->GetActorLocation().Z));
	TestTrue(TEXT("Left-blocked block fell back cleanly to +X edge (X > 1685)"), Char->GetActorLocation().X > 1685.0f);
	TestTrue(TEXT("Landed on floor Z < 105"), Char->GetActorLocation().Z < 105.0f);

	// Case 4: Both edges obstructed -> aborts cleanly without clipping/teleporting
	Char->SetActorLocation(FVector(2400.0f, 0.0f, 250.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 90; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	AddInfo(FString::Printf(TEXT("Floor-Resting Both-Blocked Abort: FinalLoc=(%.2f, %.2f, %.2f) | Sliding=%s"),
		Char->GetActorLocation().X, Char->GetActorLocation().Y, Char->GetActorLocation().Z,
		Char->GetJamMovementComponent()->IsPerformingFloorRestingEdgeSlide() ? TEXT("True") : TEXT("False")));
	TestFalse(TEXT("Aborted slide when both edges obstructed"), Char->GetJamMovementComponent()->IsPerformingFloorRestingEdgeSlide());
	TestTrue(TEXT("Did not clip through flanking walls"), Char->GetActorLocation().X > 2350.0f && Char->GetActorLocation().X < 2450.0f);

	// Case 5: Property switch Neutral -> Blue mid-slide cancels slide and stands cleanly
	Char->SetActorLocation(FVector(800.0f, 0.0f, 250.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 24; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Blue);
	for (int32 i = 0; i < 45; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestFalse(TEXT("Slide canceled when block became Blue"), Char->GetJamMovementComponent()->IsPerformingFloorRestingEdgeSlide());
	TestEqual(TEXT("Standing on newly Blue floor-resting block"), Char->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Walking);
	TestTrue(TEXT("Standing atop FloorOpenBlock Z ~ 192"), FloorOpenBlock->GetCurrentProperty() == EPuzzleProperty::Blue && Char->GetActorLocation().Z > 185.0f);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

#endif // WITH_AUTOMATION_TESTS
