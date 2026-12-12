#if WITH_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Blueprint/UserWidget.h"
#include "Components/BoxComponent.h"
#include "Core/JamPuzzleGameMode.h"
#include "Core/JamPuzzleTypes.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "UI/JamFallbackHUDWidget.h"
#include "World/PropertyBlock.h"
#include "World/RoomCameraActor.h"
#include "World/RoomExitActor.h"
#include "World/RoomHazardVolume.h"
#include "World/RoomManager.h"
#include "World/WallStairwellActor.h"

namespace Jam1CTestHelpers
{
	static UWorld* FindActiveGameWorld()
	{
		if (GEngine)
		{
			for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
			{
				if ((Ctx.WorldType == EWorldType::PIE || Ctx.WorldType == EWorldType::Game) && Ctx.World())
				{
					return Ctx.World();
				}
			}
		}
		return nullptr;
	}

	static APropertyBlock* SpawnBlock(UWorld* World, const FVector& Loc, EPuzzleGroup Group, FName BlockId, const FVector& Dims = FVector(100.0f, 100.0f, 100.0f))
	{
		APropertyBlock* Block = World->SpawnActorDeferred<APropertyBlock>(
			APropertyBlock::StaticClass(), FTransform(FRotator::ZeroRotator, Loc),
			nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Block)
		{
			Block->ConfigureForTest(Group, BlockId, Dims);
			Block->FinishSpawning(FTransform(FRotator::ZeroRotator, Loc));
		}
		return Block;
	}

	static UBoxComponent* SpawnPermFloor(UWorld* World, const FVector& Center, const FVector& HalfExtent)
	{
		AActor* FloorActor = World->SpawnActor<AActor>(AActor::StaticClass(), Center, FRotator::ZeroRotator);
		UBoxComponent* Box = NewObject<UBoxComponent>(FloorActor, TEXT("PermFloor"));
		Box->SetBoxExtent(HalfExtent);
		Box->SetCollisionProfileName(TEXT("BlockAll"));
		Box->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		FloorActor->SetRootComponent(Box);
		Box->SetWorldLocation(Center);
		Box->RegisterComponent();
		return Box;
	}

	static AActor* FindActorByLabel(UWorld* World, const FString& Label)
	{
		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Actor = *It;
			if (IsValid(Actor) && Actor->GetActorLabel() == Label)
			{
				return Actor;
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamConfigurableCampaignAndFailureInvariantsTest,
	"JamStarter.Sprint1C.ConfigurableCampaignAndFailureInvariants",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamConfigurableCampaignAndFailureInvariantsTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	UJamRunSubsystem* RunSub = World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>();
	TestNotNull(TEXT("RunSubsystem exists"), RunSub);
	if (!RunSub)
	{
		return false;
	}

	// Default campaign configures all 8 verified production chapters (L_Level00..L_Level07).
	TestEqual(TEXT("Default campaign count is 8"), RunSub->GetTotalRoomCount(), 8);

	TArray<FRoomCampaignEntry> CustomCampaign;
	for (int32 i = 0; i < 4; ++i)
	{
		FRoomCampaignEntry E;
		E.MapName = *FString::Printf(TEXT("CustomMap_%d"), i + 1);
		E.RoomId = *FString::Printf(TEXT("Custom_%d"), i + 1);
		E.RoomDisplayName = FText::FromString(FString::Printf(TEXT("Custom Room %d"), i + 1));
		CustomCampaign.Add(E);
	}
	RunSub->ConfigureCampaignRooms(CustomCampaign);
	TestEqual(TEXT("Custom campaign reflects 4 configured rooms"), RunSub->GetTotalRoomCount(), 4);
	RunSub->ResetCampaignRoomsToDefault();
	TestEqual(TEXT("Default production campaign configures 8 rooms"), RunSub->GetTotalRoomCount(), 8);
	RunSub->ConfigureCampaignRooms({});

	// Spawn world + RoomManager + Player for hazard & zero-point invariant checks.
	Jam1CTestHelpers::SpawnPermFloor(World, FVector(0.0f, 0.0f, -50.0f), FVector(600.0f, 150.0f, 50.0f));
	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	RoomMgr->RoomId = TEXT("Room_InvariantTest");
	RoomMgr->RoomDisplayName = FText::FromString(TEXT("Invariant Test Chamber"));

	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());

	TestEqual(TEXT("Room metadata applied"), RunSub->GetCurrentRoomDisplayName().ToString(), FString(TEXT("Invariant Test Chamber")));
	TestEqual(TEXT("Room lifecycle starts Playing"), RunSub->GetRoomLifecycleState(), ERoomLifecycleState::Playing);

	// Zero points alone must NEVER trigger room failure.
	RunSub->DebugSetManipulationPoints(0);
	TestEqual(TEXT("Points now zero"), RunSub->GetManipulationPoints(), 0);
	TestFalse(TEXT("Zero points alone does not set Failed"), RunSub->IsRoomFailed());
	TestEqual(TEXT("Lifecycle remains Playing at 0 points"), RunSub->GetRoomLifecycleState(), ERoomLifecycleState::Playing);

	// Actual hazard trigger sets Failed & locks manipulation.
	ARoomHazardVolume* Hazard = World->SpawnActor<ARoomHazardVolume>(ARoomHazardVolume::StaticClass(), FVector(300.0f, 0.0f, 20.0f), FRotator::ZeroRotator);
	TestTrue(TEXT("Hazard triggers failure on player"), Hazard->TryTriggerHazard(Char));
	TestTrue(TEXT("Room is now Failed"), RunSub->IsRoomFailed());
	TestEqual(TEXT("Failure reason is FellOutOfBounds"), RunSub->GetLastFailureReason(), ERoomFailureReason::FellOutOfBounds);
	TestTrue(TEXT("Manipulation locked on failure"), Char->GetManipulationComponent()->IsManipulationLocked());
	TestTrue(TEXT("Player controller input blocked on failure"), PC->IsGameplayInputBlocked());

	// Duplicate failure call while failed is rejected safely.
	TestFalse(TEXT("Duplicate failure rejected"), RunSub->TriggerRoomFailure(ERoomFailureReason::HazardTriggered, FText::FromString(TEXT("Dup"))));

	// MainMenu returns false safely when unassigned.
	TestFalse(TEXT("ReturnToMainMenu safely returns false with None map"), RunSub->ReturnToMainMenu());

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamLockBitmaskAndStairwellEventsTest,
	"JamStarter.Sprint1C.LockBitmaskAndStairwellEvents",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamLockBitmaskAndStairwellEventsTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	Jam1CTestHelpers::SpawnPermFloor(World, FVector(0.0f, 0.0f, -50.0f), FVector(600.0f, 150.0f, 50.0f));
	World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());

	UManipulationComponent* Manip = Char->GetManipulationComponent();
	TestNotNull(TEXT("ManipulationComponent exists"), Manip);

	// Reason bitmask invariant: clearing one reason must NOT unlock while another reason stays active.
	TestFalse(TEXT("Starts unlocked"), Manip->IsManipulationLocked());
	Manip->SetManipulationLockReason(EManipulationLockReason::CameraOverview, true);
	TestTrue(TEXT("Locked by CameraOverview"), Manip->IsManipulationLocked());
	Manip->SetManipulationLockReason(EManipulationLockReason::Paused, true);
	Manip->SetManipulationLockReason(EManipulationLockReason::WallStairwell, true);
	Manip->SetManipulationLockReason(EManipulationLockReason::Paused, false);
	TestTrue(TEXT("Still locked while Overview & WallStairwell remain"), Manip->IsManipulationLocked());
	Manip->SetManipulationLockReason(EManipulationLockReason::WallStairwell, false);
	TestTrue(TEXT("Still locked while Overview remains"), Manip->IsManipulationLocked());
	Manip->SetManipulationLockReason(EManipulationLockReason::CameraOverview, false);
	TestFalse(TEXT("Unlocked only when all lock reasons clear"), Manip->IsManipulationLocked());

	// Wall stairwell hint & traversal state verification.
	AWallStairwellActor* Stairwell = World->SpawnActor<AWallStairwellActor>(AWallStairwellActor::StaticClass(), FVector(0.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Stairwell->TopExitLocalOffset = FVector(-200.0f, 0.0f, 300.0f);
	World->Tick(LEVELTICK_All, 0.016f);

	TestTrue(TEXT("Character detects bottom stairwell entry"), Stairwell->IsActorAtBottomEntry(Char));
	TestEqual(TEXT("Bottom stairwell hint matches [W]"), Char->GetWallStairwellHintText(), FString(TEXT("[W] Enter Wall Stairs")));
	const FWallStairwellPromptState PromptBefore = Char->GetWallStairwellPromptState();
	TestTrue(TEXT("Wall stairwell prompt reports active doorway"), PromptBefore.bHasPrompt && !PromptBefore.bIsTraversing);
	TestTrue(TEXT("Wall stairwell prompt doorway location matches bottom threshold"), PromptBefore.DoorwayWorldLocation.Equals(Stairwell->GetBottomThresholdWorld(), 1.0f));
	TestTrue(TEXT("Enter ascending wall stairwell"), Char->TryEnterWallStairwell(true));
	TestTrue(TEXT("IsTraversingWallStairwell becomes true"), Char->IsTraversingWallStairwell());
	TestEqual(TEXT("Active traversal hint updates"), Char->GetWallStairwellHintText(), FString(TEXT("Walking Wall Stairs...")));
	TestTrue(TEXT("Manipulation locked during traversal"), Manip->IsManipulationLocked());

	Char->CancelWallStairwellTraversal();
	TestFalse(TEXT("IsTraversingWallStairwell clears on cancel"), Char->IsTraversingWallStairwell());
	TestFalse(TEXT("Manipulation unlocks after stairwell cancel"), Manip->IsManipulationLocked());

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSnapshotRetryPauseAndHUDTest,
	"JamStarter.Sprint1C.SnapshotRetryPauseAndHUD",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSnapshotRetryPauseAndHUDTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	UJamRunSubsystem* RunSub = World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>();
	TestNotNull(TEXT("RunSubsystem"), RunSub);

	// Pre-seed previous-room persistent state in an uncatalogued pre-room sandbox BEFORE entering this room: X = Green, 9 pts remaining.
	RunSub->ConfigureCampaignRooms({});
	RunSub->ResetRunState();
	RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Green);
	TestEqual(TEXT("Pre-room X = Green, 9 pts"), RunSub->GetManipulationPoints(), 9);

	Jam1CTestHelpers::SpawnPermFloor(World, FVector(0.0f, 0.0f, -50.0f), FVector(800.0f, 150.0f, 50.0f));
	APropertyBlock* GreenMovable = Jam1CTestHelpers::SpawnBlock(World, FVector(220.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("Snap_X_Move"));
	APropertyBlock* RedBreakable = Jam1CTestHelpers::SpawnBlock(World, FVector(450.0f, 0.0f, 50.0f), EPuzzleGroup::Triangle, TEXT("Snap_T_Break"));
	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	RoomMgr->RoomObjective = FText::FromString(TEXT("Deliver persistent states across retry"));

	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());

	TestEqual(TEXT("Configurable room objective applied"), RunSub->GetCurrentRoomObjective().ToString(), FString(TEXT("Deliver persistent states across retry")));
	TestEqual(TEXT("Room points spent resets to 0 on room entry even if prior points were spent"), RunSub->GetPointsSpentInCurrentRoom(), 0);

	// Pause/Resume check
	TestTrue(TEXT("RequestPauseGame succeeds"), PC->RequestPauseGame());
	TestTrue(TEXT("Controller & subsystem paused"), PC->IsGamePausedState() && RunSub->IsPaused());
	TestTrue(TEXT("Manipulation locked while paused"), Char->GetManipulationComponent()->IsManipulationLocked());
	TestTrue(TEXT("RequestResumeGame succeeds"), PC->RequestResumeGame());
	TestFalse(TEXT("Controller & subsystem resumed"), PC->IsGamePausedState() || RunSub->IsPaused());
	TestFalse(TEXT("Manipulation unlocked on resume"), Char->GetManipulationComponent()->IsManipulationLocked());

	// Mutate inside current room: spend 1 pt to turn Triangle -> Red, destroy RedBreakable, move GreenMovable, move Char, set tutorial.
	RunSub->RequestTutorialMessage(TEXT("Tut_BreakRed"), FText::FromString(TEXT("Press E to break Red")), 4.0f);
	TestTrue(TEXT("Tutorial active before retry"), RunSub->HasActiveTutorialMessage());
	TestTrue(TEXT("Turn Triangle -> Red inside room (cost 1 -> 8 pts)"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Red));
	TestEqual(TEXT("Points spent in current room tracked as 1"), RunSub->GetPointsSpentInCurrentRoom(), 1);
	RedBreakable->DestroyInstance();
	TestFalse(TEXT("RedBreakable destroyed"), RedBreakable->IsAlive());
	GreenMovable->SetActorLocation(FVector(310.0f, 0.0f, 50.0f));
	Char->SetActorLocation(FVector(150.0f, 0.0f, 92.0f));

	// Retry Room: restores room-entry snapshot without wiping prior room persistence (X stays Green, pts return to 9, Triangle returns to Neutral, RedBreakable resurrects).
	TestTrue(TEXT("RequestRetryRoom succeeds"), PC->RequestRetryRoom());
	TestEqual(TEXT("Points restored to exact room-entry 9 (not refilled to 10)"), RunSub->GetManipulationPoints(), 9);
	TestEqual(TEXT("Points spent in current room reset to 0 on retry"), RunSub->GetPointsSpentInCurrentRoom(), 0);
	TestFalse(TEXT("Tutorial cleared cleanly on retry"), RunSub->HasActiveTutorialMessage());
	TestEqual(TEXT("Prior room X=Green persisted across retry"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Green);
	TestEqual(TEXT("In-room Triangle change reverted to Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Neutral);
	TestTrue(TEXT("Destroyed RedBreakable resurrected on retry"), RedBreakable->IsAlive());
	TestEqual(TEXT("Moved GreenMovable restored to initial X=220"), static_cast<int32>(FMath::RoundToInt(GreenMovable->GetActorLocation().X)), 220);
	TestEqual(TEXT("Character restored to entry X=0"), static_cast<int32>(FMath::RoundToInt(Char->GetActorLocation().X)), 0);

	// Verify completion reward adds to balance WITHOUT reducing recorded room spending.
	TestTrue(TEXT("Spend 1 pt again (spent=1, bal=8)"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Blue));
	TestEqual(TEXT("Spent=1 before completion reward"), RunSub->GetPointsSpentInCurrentRoom(), 1);
	RunSub->SetRequireConfirmationToAdvance(true);
	TestTrue(TEXT("Trigger completion with +2 reward"), RunSub->TriggerRoomCompletion(nullptr, TEXT("CustomNext"), 2));
	TestEqual(TEXT("Balance increased by +2 reward (8 -> 10)"), RunSub->GetManipulationPoints(), 10);
	TestEqual(TEXT("Recorded points spent in room NOT reduced by reward (remains 1)"), RunSub->GetPointsSpentInCurrentRoom(), 1);
	RunSub->SetRequireConfirmationToAdvance(false);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

class FSprint1CE2EStepCommand : public IAutomationLatentCommand
{
public:
	FSprint1CE2EStepCommand(FAutomationTestBase* InTest, int32 InStep)
		: Test(InTest), Step(InStep), Ticks(0)
	{
	}
	virtual bool Update() override;

private:
	FAutomationTestBase* Test;
	int32 Step;
	int32 Ticks;
};

bool FSprint1CE2EStepCommand::Update()
{
	++Ticks;
	UWorld* World = Jam1CTestHelpers::FindActiveGameWorld();
	if (!World)
	{
		if (Ticks > 180)
		{
			Test->AddError(FString::Printf(TEXT("[Sprint1C E2E Step %d] Timed out waiting for active world"), Step));
			return true;
		}
		return false;
	}

	UJamRunSubsystem* RunSub = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
	AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
	AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	if (!RunSub || !RoomMgr || !PC || !Char)
	{
		if (Ticks > 180)
		{
			Test->AddError(FString::Printf(TEXT("[Sprint1C E2E Step %d] Timed out waiting for RunSub/RoomMgr/PC/Char"), Step));
			return true;
		}
		return false;
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);

	if (Step == 1)
	{
		if (LevelName != TEXT("L_ArchitecturePrototype") || RoomMgr->GetRegisteredBlockCount() < 6)
		{
			if (Ticks > 180)
			{
				Test->AddError(FString::Printf(TEXT("[Step 1] Timed out on %s"), *LevelName));
				return true;
			}
			return false;
		}

		// Ensure clean fresh run state against the 2-room prototype slice verified by Sprint 1C
		TArray<FRoomCampaignEntry> ProtoRooms;
		FRoomCampaignEntry ProtoRoom1;
		ProtoRoom1.MapName = TEXT("L_ArchitecturePrototype");
		ProtoRoom1.RoomId = TEXT("Room_01_Chamber");
		ProtoRoom1.RoomDisplayName = FText::FromString(TEXT("Chamber 1: Architectural Slice"));
		ProtoRoom1.RoomObjective = FText::FromString(TEXT("Manipulate linked blocks and reach the upper exit doorway."));
		ProtoRoom1.CompletionRewardPoints = 0;
		ProtoRooms.Add(ProtoRoom1);

		FRoomCampaignEntry ProtoRoom2;
		ProtoRoom2.MapName = TEXT("L_PersistenceTest");
		ProtoRoom2.RoomId = TEXT("Room_02_Persistence");
		ProtoRoom2.RoomDisplayName = FText::FromString(TEXT("Chamber 2: Persistence Verification"));
		ProtoRoom2.RoomObjective = FText::FromString(TEXT("Use persisted group states and reach the final chamber exit."));
		ProtoRoom2.CompletionRewardPoints = 0;
		ProtoRooms.Add(ProtoRoom2);

		RunSub->ConfigureCampaignRooms(ProtoRooms);
		RunSub->StartNewRun(false);

		// Verify Room 1/2 metadata, fallback HUD spawned once, zero duplicate on repeated OnPossess, X->Blue, then hit Arch_RoomExit.
		Test->TestEqual(TEXT("Room 1 Number"), RunSub->GetCurrentRoomNumber(), 1);
		Test->TestEqual(TEXT("Total Rooms is configured 2"), RunSub->GetTotalRoomCount(), 2);
		UUserWidget* InitialHUD = PC->GetGameplayHUDWidget();
		Test->TestNotNull(TEXT("GameplayHUD spawned"), InitialHUD);
		Test->TestTrue(TEXT("GameplayHUD in viewport"), InitialHUD && InitialHUD->IsInViewport());
		PC->Possess(Char);
		Test->TestEqual(TEXT("Repeated OnPossess reuses same HUD without duplicating"), PC->GetGameplayHUDWidget(), InitialHUD);

		Test->TestTrue(TEXT("Switch X -> Blue (10 -> 9 pts)"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue));
		ARoomExitActor* ExitActor = Cast<ARoomExitActor>(Jam1CTestHelpers::FindActorByLabel(World, TEXT("Arch_RoomExit")));
		Test->TestNotNull(TEXT("Arch_RoomExit exists in L_ArchitecturePrototype"), ExitActor);
		if (ExitActor)
		{
			Test->TestTrue(TEXT("Arch_RoomExit activates transition to L_PersistenceTest"), ExitActor->TryActivateExit(Char));
		}
		return true;
	}

	if (Step == 2)
	{
		if (LevelName != TEXT("L_PersistenceTest"))
		{
			if (Ticks > 240)
			{
				Test->AddError(FString::Printf(TEXT("[Step 2] Timed out waiting for L_PersistenceTest (still %s)"), *LevelName));
				return true;
			}
			return false;
		}

		// Verify Room 2/2, persisted X=Blue & 9 pts, hazard failure -> R retry -> PT_RoomExit CampaignComplete -> Replay reset!
		Test->TestEqual(TEXT("Room 2 Number"), RunSub->GetCurrentRoomNumber(), 2);
		Test->TestEqual(TEXT("Persisted X=Blue after Arch_RoomExit transition"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Blue);
		Test->TestEqual(TEXT("Persisted 9 points after Arch_RoomExit transition"), RunSub->GetManipulationPoints(), 9);
		Test->TestNotNull(TEXT("Room 2 HUD spawned cleanly"), PC->GetGameplayHUDWidget());

		ARoomHazardVolume* Hazard = Cast<ARoomHazardVolume>(Jam1CTestHelpers::FindActorByLabel(World, TEXT("PT_Hazard_TestPad")));
		Test->TestNotNull(TEXT("PT_Hazard_TestPad exists in L_PersistenceTest"), Hazard);
		if (Hazard)
		{
			Test->TestTrue(TEXT("PT_Hazard_TestPad triggers room failure"), Hazard->TryTriggerHazard(Char));
			Test->TestEqual(TEXT("Lifecycle Failed"), RunSub->GetRoomLifecycleState(), ERoomLifecycleState::Failed);
		}

		Test->TestTrue(TEXT("RequestRetryRoom restores Playing state"), PC->RequestRetryRoom());
		Test->TestEqual(TEXT("Lifecycle Playing after retry"), RunSub->GetRoomLifecycleState(), ERoomLifecycleState::Playing);
		Test->TestEqual(TEXT("Room 2 entry persistence (9 pts) preserved on retry"), RunSub->GetManipulationPoints(), 9);
		Test->TestEqual(TEXT("Room 2 entry X=Blue preserved on retry"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Blue);

		ARoomExitActor* FinalExit = Cast<ARoomExitActor>(Jam1CTestHelpers::FindActorByLabel(World, TEXT("PT_RoomExit")));
		Test->TestNotNull(TEXT("PT_RoomExit exists in L_PersistenceTest"), FinalExit);
		if (FinalExit)
		{
			Test->TestTrue(TEXT("Final room exit completes campaign"), FinalExit->TryActivateExit(Char));
			Test->TestEqual(TEXT("Lifecycle CampaignCompleted"), RunSub->GetRoomLifecycleState(), ERoomLifecycleState::CampaignCompleted);
			Test->TestTrue(TEXT("Manipulation locked on CampaignCompleted"), Char->GetManipulationComponent()->IsManipulationLocked());
		}

		// StartNewRun(false) verifies fresh run reset (N/N/N, 10 pts).
		RunSub->StartNewRun(false);
		Test->TestEqual(TEXT("StartNewRun resets points to 10"), RunSub->GetManipulationPoints(), 10);
		Test->TestEqual(TEXT("StartNewRun resets X to Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Neutral);
		return true;
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FSprint1CVerticalSliceEndToEndTest,
	"JamStarter.Sprint1C.VerticalSliceEndToEndFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSprint1CVerticalSliceEndToEndTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_ArchitecturePrototype"));
	ADD_LATENT_AUTOMATION_COMMAND(FSprint1CE2EStepCommand(this, 1));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitForSpecifiedMapToLoadCommand(TEXT("L_PersistenceTest")));
	ADD_LATENT_AUTOMATION_COMMAND(FSprint1CE2EStepCommand(this, 2));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

#endif
