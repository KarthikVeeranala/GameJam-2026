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
#include "Player/JamCharacterMovementComponent.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "World/MechanicalGateActor.h"
#include "World/MechanismReceiverComponent.h"
#include "World/PropertyBlock.h"
#include "World/PuzzlePressurePlate.h"
#include "World/RoomCameraActor.h"
#include "World/RoomManager.h"
#include "World/TutorialTriggerVolume.h"
#include "World/WallStairwellActor.h"

namespace Jam1DTestHelpers
{
	static APropertyBlock* SpawnBlock(UWorld* World, const FVector& Loc, EPuzzleGroup Group, FName BlockId, const FVector& Dims = FVector(100.0f, 100.0f, 100.0f), bool bCanLock = false, uint8 LockMask = 0)
	{
		APropertyBlock* Block = World->SpawnActorDeferred<APropertyBlock>(
			APropertyBlock::StaticClass(), FTransform(FRotator::ZeroRotator, Loc),
			nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Block)
		{
			Block->ConfigureForTest(Group, BlockId, Dims);
			Block->ConfigureLockingForTest(bCanLock, LockMask);
			Block->FinishSpawning(FTransform(FRotator::ZeroRotator, Loc));
		}
		return Block;
	}

	static APuzzlePressurePlate* SpawnPlate(UWorld* World, const FVector& TopSurfaceLoc, FName PlateId, EPressurePlateMode Mode, float TimedDuration = 3.0f)
	{
		APuzzlePressurePlate* Plate = World->SpawnActorDeferred<APuzzlePressurePlate>(
			APuzzlePressurePlate::StaticClass(), FTransform(FRotator::ZeroRotator, TopSurfaceLoc),
			nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Plate)
		{
			Plate->ConfigurePlateForTest(PlateId, Mode, TimedDuration, FVector(120.0f, 100.0f, 16.0f));
			Plate->FinishSpawning(FTransform(FRotator::ZeroRotator, TopSurfaceLoc));
		}
		return Plate;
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

	static void AimAtLocation(UManipulationComponent* Manip, const FVector& TargetWorld)
	{
		const FVector CamLoc(TargetWorld.X, 1250.0f, TargetWorld.Z);
		const FVector CamDir = (TargetWorld - CamLoc).GetSafeNormal();
		Manip->UpdateTargetingFromWorldRay(CamLoc, CamDir);
	}

	static void StepWorld(FTestWorldWrapper& WorldWrapper, float TotalSeconds, float SubStep = 0.05f)
	{
		float Remaining = FMath::Max(0.0f, TotalSeconds);
		while (Remaining > KINDA_SMALL_NUMBER)
		{
			const float Dt = FMath::Min(SubStep, Remaining);
			WorldWrapper.TickTestWorld(Dt);
			Remaining -= Dt;
		}
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamD1ProgressivePropertyAvailabilityTest,
	"JamStarter.Sprint1D.D1_ProgressivePropertyAvailability",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamD1ProgressivePropertyAvailabilityTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	UJamRunSubsystem* RunSub = World ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!World || !RunSub) { return false; }

	// Configure Levels 0 (Blue), 1 (Blue|Red), 2 (All)
	TArray<FRoomCampaignEntry> Campaign;
	{
		FRoomCampaignEntry L0;
		L0.MapName = TEXT("Map_L0");
		L0.RoomId = TEXT("L0");
		L0.AllowedPropertiesMask = JamPuzzleUtils::BlueOnlyPropertiesMask;
		Campaign.Add(L0);

		FRoomCampaignEntry L1;
		L1.MapName = TEXT("Map_L1");
		L1.RoomId = TEXT("L1");
		L1.AllowedPropertiesMask = JamPuzzleUtils::BlueAndRedPropertiesMask;
		Campaign.Add(L1);

		FRoomCampaignEntry L2;
		L2.MapName = TEXT("Map_L2");
		L2.RoomId = TEXT("L2");
		L2.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
		Campaign.Add(L2);
	}
	RunSub->ConfigureCampaignRooms(Campaign);
	RunSub->ResetRunState();

	Jam1DTestHelpers::SpawnPermFloor(World, FVector(0.0f, 0.0f, -50.0f), FVector(800.0f, 150.0f, 50.0f));
	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	RoomMgr->bOverrideAllowedProperties = true;
	RoomMgr->AllowedPropertiesOverrideMask = JamPuzzleUtils::BlueOnlyPropertiesMask;

	APropertyBlock* BlockX = Jam1DTestHelpers::SpawnBlock(World, FVector(160.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("D1_X"));
	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	UManipulationComponent* Manip = Char->GetManipulationComponent();
	TestNotNull(TEXT("Manip exists"), Manip);

	// Level 0 Blue-only checks
	TestTrue(TEXT("Blue unlocked"), RunSub->IsPropertyUnlocked(EPuzzleProperty::Blue));
	TestFalse(TEXT("Red locked"), RunSub->IsPropertyUnlocked(EPuzzleProperty::Red));
	TestFalse(TEXT("Green locked"), RunSub->IsPropertyUnlocked(EPuzzleProperty::Green));
	TestEqual(TEXT("Default legal selection is Blue"), Manip->GetSelectedProperty(), EPuzzleProperty::Blue);
	TestFalse(TEXT("Select Red rejected"), Manip->SelectProperty(EPuzzleProperty::Red));
	TestFalse(TEXT("Select Green rejected"), Manip->SelectProperty(EPuzzleProperty::Green));
	TestFalse(TEXT("Select Neutral rejected"), Manip->SelectProperty(EPuzzleProperty::Neutral));

	EManipulationRejectionReason RejectReason = EManipulationRejectionReason::None;
	int32 Cost = 0;
	TestFalse(TEXT("Direct Red transaction rejected"), RunSub->CanChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Red, RejectReason, Cost));
	TestEqual(TEXT("Rejection is PropertyUnavailable"), RejectReason, EManipulationRejectionReason::PropertyUnavailable);
	TestFalse(TEXT("Direct TryChangeGroupProperty Red rejected"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Red));

	// Retry preserves Blue-only availability
	Jam1DTestHelpers::AimAtLocation(Manip, BlockX->GetActorLocation());
	TestTrue(TEXT("Confirm Blue succeeds"), Manip->ConfirmManipulation());
	TestTrue(TEXT("Retry succeeds"), RunSub->RequestRetryCurrentRoom());
	TestTrue(TEXT("Still Blue-only after retry"), RunSub->IsPropertyUnlocked(EPuzzleProperty::Blue) && !RunSub->IsPropertyUnlocked(EPuzzleProperty::Red));

	// Progress to L1 (Blue|Red) via NotifyRoomEntered
	RoomMgr->bOverrideAllowedProperties = false;
	RunSub->NotifyRoomEntered(RoomMgr, TEXT("Map_L1"), TEXT("L1"), FText::GetEmpty());
	TestTrue(TEXT("Red unlocked in L1"), RunSub->IsPropertyUnlocked(EPuzzleProperty::Red));
	TestFalse(TEXT("Green still locked in L1"), RunSub->IsPropertyUnlocked(EPuzzleProperty::Green));
	TestTrue(TEXT("Select Red succeeds in L1"), Manip->SelectProperty(EPuzzleProperty::Red));

	// Progress to L2 (All)
	RunSub->NotifyRoomEntered(RoomMgr, TEXT("Map_L2"), TEXT("L2"), FText::GetEmpty());
	TestTrue(TEXT("Green unlocked in L2"), RunSub->IsPropertyUnlocked(EPuzzleProperty::Green));
	TestTrue(TEXT("Select Green succeeds in L2"), Manip->SelectProperty(EPuzzleProperty::Green));

	// New run resets back to L0 Blue-only and falls back SelectedProperty Green -> Blue
	RunSub->ResetRunState();
	TestTrue(TEXT("L0 reset to Blue only"), RunSub->IsPropertyUnlocked(EPuzzleProperty::Blue) && !RunSub->IsPropertyUnlocked(EPuzzleProperty::Green));
	TestEqual(TEXT("SelectedProperty fell back cleanly to Blue"), Manip->GetSelectedProperty(), EPuzzleProperty::Blue);

	RunSub->ResetCampaignRoomsToDefault();
	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamD2PropertyLockingAndAtomicTransactionsTest,
	"JamStarter.Sprint1D.D2_PropertyLockingAndAtomicTransactions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamD2PropertyLockingAndAtomicTransactionsTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	UJamRunSubsystem* RunSub = World ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!World || !RunSub) { return false; }

	RunSub->ResetCampaignRoomsToDefault();
	RunSub->ResetRunState();

	Jam1DTestHelpers::SpawnPermFloor(World, FVector(0.0f, 0.0f, -50.0f), FVector(1000.0f, 150.0f, 50.0f));
	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

	// Group X: Lockable on Blue only, plus unlocked sibling X2, plus solo-locked Y block (Group Triangle lockable on Green)
	APropertyBlock* XLockBlue = Jam1DTestHelpers::SpawnBlock(World, FVector(160.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("D2_XLock"), FVector(100.0f, 100.0f, 100.0f), true, JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Blue));
	APropertyBlock* XSibling = Jam1DTestHelpers::SpawnBlock(World, FVector(320.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("D2_XSib"), FVector(100.0f, 100.0f, 100.0f), false, 0);
	APropertyBlock* TLockGreen = Jam1DTestHelpers::SpawnBlock(World, FVector(-140.0f, 0.0f, 50.0f), EPuzzleGroup::Triangle, TEXT("D2_TLockG"), FVector(100.0f, 100.0f, 100.0f), true, JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Green));

	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	UManipulationComponent* Manip = Char->GetManipulationComponent();
	TestNotNull(TEXT("Manip exists"), Manip);

	// Initialization never accidentally locks blocks
	TestFalse(TEXT("XLockBlue unlocked at init"), XLockBlue->IsPropertyLocked());
	TestFalse(TEXT("TLockGreen unlocked at init"), TLockGreen->IsPropertyLocked());

	// Track committed payload
	FManipulationCommittedInfo LastCommitted;
	int32 CommitEvents = 0;

	// Ineligible change (X -> Red) changes both blocks without locking XLockBlue
	TestTrue(TEXT("Select Red"), Manip->SelectProperty(EPuzzleProperty::Red));
	Jam1DTestHelpers::AimAtLocation(Manip, XLockBlue->GetActorLocation());
	TestEqual(TEXT("Preview unlocked=2"), Manip->GetCurrentPreviewState().UnlockedAffectedBlockCount, 2);
	TestEqual(TEXT("Preview locked=0"), Manip->GetCurrentPreviewState().LockedUnaffectedBlockCount, 0);
	TestEqual(TEXT("Preview newlyLocking=0"), Manip->GetCurrentPreviewState().NewlyLockingBlockCount, 0);
	TestTrue(TEXT("Confirm X -> Red"), Manip->ConfirmManipulation());
	TestFalse(TEXT("XLockBlue still unlocked after Red"), XLockBlue->IsPropertyLocked());
	TestEqual(TEXT("XSibling is Red"), XSibling->GetCurrentProperty(), EPuzzleProperty::Red);

	// Eligible change (X -> Blue) transforms both AND permanently locks XLockBlue into Blue
	TestTrue(TEXT("Select Blue"), Manip->SelectProperty(EPuzzleProperty::Blue));
	Jam1DTestHelpers::AimAtLocation(Manip, XLockBlue->GetActorLocation());
	TestEqual(TEXT("Preview newlyLocking=1"), Manip->GetCurrentPreviewState().NewlyLockingBlockCount, 1);
	TestTrue(TEXT("Confirm X -> Blue"), Manip->ConfirmManipulation());
	TestTrue(TEXT("XLockBlue locked on Blue"), XLockBlue->IsPropertyLocked());
	TestEqual(TEXT("LockedProperty is Blue"), XLockBlue->GetLockedProperty(), EPuzzleProperty::Blue);
	TestFalse(TEXT("XSibling remains unlocked"), XSibling->IsPropertyLocked());
	TestEqual(TEXT("XLockBlue TopSupport active"), XLockBlue->GetTopSupportCollider()->GetCollisionEnabled(), ECollisionEnabled::QueryAndPhysics);

	// Target locked Blue block XLockBlue to change Group X -> Red: legal! XLockBlue stays Blue, XSibling turns Red
	TestTrue(TEXT("Select Red again"), Manip->SelectProperty(EPuzzleProperty::Red));
	Jam1DTestHelpers::AimAtLocation(Manip, XLockBlue->GetActorLocation());
	FManipulationPreviewState PreviewAfterLock = Manip->GetCurrentPreviewState();
	TestTrue(TEXT("Locked target remains valid change"), PreviewAfterLock.bIsValidChange);
	TestEqual(TEXT("Preview GroupProperty is Blue"), PreviewAfterLock.GroupProperty, EPuzzleProperty::Blue);
	TestEqual(TEXT("Preview TargetEffectiveProperty is Blue"), PreviewAfterLock.TargetEffectiveProperty, EPuzzleProperty::Blue);
	TestTrue(TEXT("Preview bIsTargetLocked is true"), PreviewAfterLock.bIsTargetLocked);
	TestEqual(TEXT("UnlockedAffectedBlockCount=1"), PreviewAfterLock.UnlockedAffectedBlockCount, 1);
	TestEqual(TEXT("LockedUnaffectedBlockCount=1"), PreviewAfterLock.LockedUnaffectedBlockCount, 1);
	TestTrue(TEXT("Confirm X -> Red targeting locked block"), Manip->ConfirmManipulation());
	TestEqual(TEXT("Authoritative Group X is Red"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Red);
	TestEqual(TEXT("XLockBlue stayed Blue"), XLockBlue->GetCurrentProperty(), EPuzzleProperty::Blue);
	TestEqual(TEXT("XSibling changed to Red"), XSibling->GetCurrentProperty(), EPuzzleProperty::Red);

	// Group-based SameProperty validation: X is Red while XLockBlue is locked Blue -> targeting XLockBlue with Blue MUST be legal!
	TestTrue(TEXT("Select Blue while X is Red"), Manip->SelectProperty(EPuzzleProperty::Blue));
	Jam1DTestHelpers::AimAtLocation(Manip, XLockBlue->GetActorLocation());
	TestTrue(TEXT("Changing Group X Red->Blue via Blue-locked block is valid"), Manip->GetCurrentPreviewState().bIsValidChange);
	TestTrue(TEXT("Confirm X->Blue via Blue-locked block"), Manip->ConfirmManipulation());
	TestEqual(TEXT("Authoritative X is Blue"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Blue);

	// Held locked Green block stays held across non-Green group transitions! Also test 0-unlocked-block transaction legality!
	TestTrue(TEXT("Select Green"), Manip->SelectProperty(EPuzzleProperty::Green));
	Jam1DTestHelpers::AimAtLocation(Manip, TLockGreen->GetActorLocation());
	TestTrue(TEXT("Confirm Triangle -> Green (locks TLockGreen)"), Manip->ConfirmManipulation());
	TestTrue(TEXT("TLockGreen is locked Green"), TLockGreen->IsPropertyLocked() && TLockGreen->GetCurrentProperty() == EPuzzleProperty::Green);
	// Move beside TLockGreen (-140, halfX=50 -> right face -90; X=-38 -> 10 cm gap) then grab!
	Char->SetActorLocation(FVector(-38.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	TestTrue(TEXT("Grab locked Green block via E"), Manip->Interact());
	TestTrue(TEXT("Now holding TLockGreen"), Manip->GetHeldBlock() == TLockGreen);

	// Target locked TLockGreen with Red: 0 unlocked blocks remain, transaction is LEGAL and costs 1 pt, TLockGreen stays held!
	TestTrue(TEXT("Select Red for 0-unlocked-block test"), Manip->SelectProperty(EPuzzleProperty::Red));
	Jam1DTestHelpers::AimAtLocation(Manip, TLockGreen->GetActorLocation());
	const FManipulationPreviewState ZeroUnlockedPreview = Manip->GetCurrentPreviewState();
	TestTrue(TEXT("0-unlocked-block transaction is legal"), ZeroUnlockedPreview.bIsValidChange);
	TestEqual(TEXT("UnlockedAffected=0"), ZeroUnlockedPreview.UnlockedAffectedBlockCount, 0);
	TestEqual(TEXT("LockedUnaffected=1"), ZeroUnlockedPreview.LockedUnaffectedBlockCount, 1);
	const int32 PointsBeforeZeroUnlocked = RunSub->GetManipulationPoints();
	TestTrue(TEXT("Confirm Triangle->Red with 0 unlocked blocks"), Manip->ConfirmManipulation());
	TestEqual(TEXT("Authoritative Triangle became Red"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Red);
	TestEqual(TEXT("Charged 1 point"), RunSub->GetManipulationPoints(), PointsBeforeZeroUnlocked - 1);
	TestEqual(TEXT("Locked Green block stayed Green and STILL HELD"), Manip->GetHeldBlock(), TLockGreen);
	Manip->ReleaseHeldBlock();

	// Red destruction on unlocked/locked block works, and retry restores unlocked state & existence!
	XSibling->SetActorLocation(FVector(360.0f, 0.0f, 50.0f));
	Char->SetActorLocation(FVector(260.0f, 0.0f, 92.0f));
	TestTrue(TEXT("Select Red to change X->Red so XSibling is Red"), Manip->SelectProperty(EPuzzleProperty::Red));
	Jam1DTestHelpers::AimAtLocation(Manip, XSibling->GetActorLocation());
	TestTrue(TEXT("Confirm X->Red"), Manip->ConfirmManipulation());
	TestTrue(TEXT("Break Red XSibling via E"), Manip->Interact());
	TestFalse(TEXT("XSibling destroyed"), XSibling->IsAlive());

	// Retry restores unlocked state, Neutral group tuple, and block existence
	TestTrue(TEXT("Retry room restores everything"), RunSub->RequestRetryCurrentRoom());
	TestFalse(TEXT("XLockBlue lock cleared on retry"), XLockBlue->IsPropertyLocked());
	TestFalse(TEXT("TLockGreen lock cleared on retry"), TLockGreen->IsPropertyLocked());
	TestTrue(TEXT("XSibling restored alive on retry"), XSibling->IsAlive());
	TestEqual(TEXT("Group X restored Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Neutral);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamD3PressurePlatesHoldLatchTimedTest,
	"JamStarter.Sprint1D.D3_FlushPressurePlatesHoldLatchTimed",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamD3PressurePlatesHoldLatchTimedTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	UJamRunSubsystem* RunSub = World ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!World || !RunSub) { return false; }

	RunSub->ResetCampaignRoomsToDefault();
	RunSub->ResetRunState();

	// Flush floor split around plate pockets so plate tops sit strictly flush at Z = 0
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(-200.0f, 0.0f, -40.0f), FVector(140.0f, 120.0f, 40.0f)); // X=-340..-60
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(0.0f, 0.0f, -48.0f), FVector(60.0f, 120.0f, 32.0f));     // pocket X=-60..60 (-80..-16)
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(160.0f, 0.0f, -40.0f), FVector(100.0f, 120.0f, 40.0f));  // X=60..260
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(320.0f, 0.0f, -48.0f), FVector(60.0f, 120.0f, 32.0f));   // pocket X=260..380
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(500.0f, 0.0f, -40.0f), FVector(120.0f, 120.0f, 40.0f));  // X=380..620

	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	APuzzlePressurePlate* HoldPlate = Jam1DTestHelpers::SpawnPlate(World, FVector(0.0f, 0.0f, 0.0f), TEXT("Plate_Hold"), EPressurePlateMode::Hold);
	APuzzlePressurePlate* TimedPlate = Jam1DTestHelpers::SpawnPlate(World, FVector(320.0f, 0.0f, 0.0f), TEXT("Plate_Timed"), EPressurePlateMode::Timed, 1.0f);
	APuzzlePressurePlate* LatchPlate = Jam1DTestHelpers::SpawnPlate(World, FVector(-260.0f, 0.0f, 0.0f), TEXT("Plate_Latch"), EPressurePlateMode::Latch);

	APropertyBlock* O1 = Jam1DTestHelpers::SpawnBlock(World, FVector(-140.0f, 0.0f, 50.0f), EPuzzleGroup::Circle, TEXT("D3_O1"));
	APropertyBlock* XLockG = Jam1DTestHelpers::SpawnBlock(World, FVector(150.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("D3_XLockG"), FVector(100.0f, 100.0f, 100.0f), true, JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Green));
	APropertyBlock* TimedExtra = Jam1DTestHelpers::SpawnBlock(World, FVector(520.0f, 0.0f, 50.0f), EPuzzleGroup::Triangle, TEXT("D3_TimedB"));

	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(-260.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	UManipulationComponent* Manip = Char->GetManipulationComponent();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);

	// Latch plate ignores spawn placement until grounded/stepped on, or activates once player stands on it in play:
	// Move Char slightly / step onto LatchPlate and tick so overlap evaluates
	Char->SetActorLocation(FVector(-260.0f, 0.0f, 90.5f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("Player grounded on Latch plate activates it"), LatchPlate->IsPlateActive());
	Char->SetActorLocation(FVector(-100.0f, 0.0f, 90.5f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("Latch stays active after player departs"), LatchPlate->IsPlateActive());

	// Hold plate: player cannot activate Hold plate
	Char->SetActorLocation(FVector(0.0f, 0.0f, 90.5f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestFalse(TEXT("Player cannot activate Hold plate"), HoldPlate->IsPlateActive());

	// Push O1 (Circle -> Green) onto flush Hold plate cleanly across seam!
	Char->SetActorLocation(FVector(-240.0f, 0.0f, 90.5f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("Turn Circle Green"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Green));
	Jam1DTestHelpers::AimAtLocation(Manip, O1->GetActorLocation());
	TestTrue(TEXT("Grab Green O1"), Manip->Interact());
	TestTrue(TEXT("Push O1 +140 cm across flush plate boundary"), Manip->MovePlayerAndHeldBlockByDeltaX(140.0f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("HoldPlate active with Green O1"), HoldPlate->IsPlateActive());
	// Also test pulling back cleanly (-X direction) and pushing back on
	TestTrue(TEXT("Pull O1 -140 cm back off plate"), Manip->MovePlayerAndHeldBlockByDeltaX(-140.0f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestFalse(TEXT("HoldPlate deactivates when final Green occupant leaves"), HoldPlate->IsPlateActive());
	TestTrue(TEXT("Push O1 back onto HoldPlate"), Manip->MovePlayerAndHeldBlockByDeltaX(140.0f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("HoldPlate re-activates"), HoldPlate->IsPlateActive());
	Manip->ReleaseHeldBlock();

	// Second Green occupant (locked Green XLockG) sits on HoldPlate: switching Circle -> Red leaves HoldPlate active!
	XLockG->SetActorLocation(FVector(20.0f, 0.0f, 50.0f));
	TestTrue(TEXT("Turn X Green (locks XLockG)"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Green));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("Circle -> Red leaves HoldPlate active while locked Green XLockG remains"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Red));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("HoldPlate still active via locked Green XLockG"), HoldPlate->IsPlateActive());
	TestTrue(TEXT("Turn X -> Blue: locked XLockG stays Green so HoldPlate STILL active"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("HoldPlate still active even when X group is Blue"), HoldPlate->IsPlateActive());

	// Destroying O1 / moving XLockG off deactivates HoldPlate
	XLockG->DestroyInstance();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestFalse(TEXT("HoldPlate deactivates after final Green block destroyed"), HoldPlate->IsPlateActive());

	// TIMED PLATE tests:
	// 1) Stationary block placed on TimedPlate while Neutral/Blue, then turned Green -> activates once!
	TimedExtra->SetActorLocation(FVector(320.0f, 0.0f, 50.0f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestFalse(TEXT("TimedPlate inactive for Neutral block"), TimedPlate->IsPlateActive());
	TestTrue(TEXT("Turn Triangle Green on stationary occupant -> activates once"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Green));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("TimedPlate active"), TimedPlate->IsPlateActive());

	// Pause freezes TimedPlate countdown
	const float TimeBeforePause = TimedPlate->GetRemainingTime();
	RunSub->RequestPause();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.6f);
	TestTrue(TEXT("Pause froze RemainingTime"), FMath::IsNearlyEqual(TimedPlate->GetRemainingTime(), TimeBeforePause, 0.02f));
	RunSub->RequestResume();

	// Secondary occupant on TimedPlate during active countdown must NOT refresh or queue re-activation
	O1->RestoreFromEntrySnapshot(FTransform(FRotator::ZeroRotator, FVector(330.0f, 0.0f, 50.0f)), EPuzzleProperty::Green);
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.2f);
	TestTrue(TEXT("Countdown continued without refresh"), TimedPlate->GetRemainingTime() < TimeBeforePause);
	Jam1DTestHelpers::StepWorld(WorldWrapper, 1.0f);
	TestFalse(TEXT("TimedPlate expired and did NOT queue auto-reactivation for secondary occupant"), TimedPlate->IsPlateActive());

	// Stationary Green -> Blue -> Green must NOT rearm!
	TestTrue(TEXT("Triangle Green -> Blue"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Blue));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("Triangle Blue -> Green"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Green));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestFalse(TEXT("Stationary Green->Blue->Green did NOT rearm TimedPlate"), TimedPlate->IsPlateActive());

	// Physical exit then return DOES rearm TimedPlate!
	TimedExtra->SetActorLocation(FVector(520.0f, 0.0f, 50.0f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TimedExtra->SetActorLocation(FVector(320.0f, 0.0f, 50.0f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("Physical exit and re-entry rearmed TimedPlate"), TimedPlate->IsPlateActive());

	// Retry resets latches, timers, and blocks cleanly
	TestTrue(TEXT("Retry room resets Latch and Timed"), RunSub->RequestRetryCurrentRoom());
	TestFalse(TEXT("LatchPlate reset on retry"), LatchPlate->IsPlateActive());
	TestFalse(TEXT("TimedPlate reset on retry"), TimedPlate->IsPlateActive());
	TestFalse(TEXT("HoldPlate reset on retry"), HoldPlate->IsPlateActive());

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamD4GatesAndControlledStairwellsTest,
	"JamStarter.Sprint1D.D4_MechanicalGatesAndControlledStairwells",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamD4GatesAndControlledStairwellsTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	UJamRunSubsystem* RunSub = World ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!World || !RunSub) { return false; }

	RunSub->ResetCampaignRoomsToDefault();
	RunSub->ResetRunState();

	Jam1DTestHelpers::SpawnPermFloor(World, FVector(0.0f, 0.0f, -50.0f), FVector(1200.0f, 150.0f, 50.0f));
	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

	APuzzlePressurePlate* PlateA = Jam1DTestHelpers::SpawnPlate(World, FVector(-300.0f, 0.0f, 0.0f), TEXT("D4_P1"), EPressurePlateMode::Hold);
	APuzzlePressurePlate* PlateB = Jam1DTestHelpers::SpawnPlate(World, FVector(-100.0f, 0.0f, 0.0f), TEXT("D4_P2"), EPressurePlateMode::Timed, 0.5f);

	// Gate 1: AND (PlateA + PlateB); Gate 2: OR (PlateA | PlateB)
	AMechanicalGateActor* GateAND = World->SpawnActor<AMechanicalGateActor>(AMechanicalGateActor::StaticClass(), FVector(200.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	GateAND->ConfigureGateForTest(TEXT("Gate_AND"), FVector(40.0f, 180.0f, 240.0f), 240.0f, 0.0f);
	GateAND->GetMechanismReceiver()->ConfigureInputsForTest(TEXT("Gate_AND"), EMechanismConditionMode::AllActive, { PlateA, PlateB });

	AMechanicalGateActor* GateOR = World->SpawnActor<AMechanicalGateActor>(AMechanicalGateActor::StaticClass(), FVector(420.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	GateOR->ConfigureGateForTest(TEXT("Gate_OR"), FVector(40.0f, 180.0f, 240.0f), 240.0f, 0.0f);
	GateOR->GetMechanismReceiver()->ConfigureInputsForTest(TEXT("Gate_OR"), EMechanismConditionMode::AnyActive, { PlateA, PlateB });

	// Controlled Wall Stairwell (requires PlateB Timed so we can test mid-climb expiry!)
	AWallStairwellActor* CtrlStair = World->SpawnActor<AWallStairwellActor>(AWallStairwellActor::StaticClass(), FVector(-500.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	CtrlStair->bRequireMechanismActivation = true;
	CtrlStair->GetMechanismReceiver()->ConfigureInputsForTest(TEXT("Stair_Timed"), EMechanismConditionMode::AllActive, { PlateB });

	APropertyBlock* BlockA = Jam1DTestHelpers::SpawnBlock(World, FVector(-300.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("D4_BA"));
	APropertyBlock* BlockB = Jam1DTestHelpers::SpawnBlock(World, FVector(-100.0f, 0.0f, 50.0f), EPuzzleGroup::Circle, TEXT("D4_BB"));
	APropertyBlock* FarTarget = Jam1DTestHelpers::SpawnBlock(World, FVector(280.0f, 0.0f, 50.0f), EPuzzleGroup::Triangle, TEXT("D4_FarLOS"));

	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(80.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	UManipulationComponent* Manip = Char->GetManipulationComponent();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);

	// Closed gate blocks ECC_Visibility LOS to FarTarget (player at X=80, GateAND at X=200, FarTarget at X=280)
	Jam1DTestHelpers::AimAtLocation(Manip, FarTarget->GetActorLocation());
	TestFalse(TEXT("Closed GateAND blocks laser LOS"), Manip->HasValidDirectTarget());
	TestFalse(TEXT("GateAND closed"), GateAND->IsPhysicallyOpenOrTraversable());

	// Activate PlateA only -> OR gate opens, AND gate stays Closed
	TestTrue(TEXT("Activate PlateA (X -> Green)"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Green));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("GateOR opened by single plate"), GateOR->IsPhysicallyOpenOrTraversable());
	TestFalse(TEXT("GateAND still closed until PlateB also active"), GateAND->IsPhysicallyOpenOrTraversable());

	// Disabled stairwell rejects W entry
	Char->SetActorLocation(FVector(-500.0f, 0.0f, 90.5f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestFalse(TEXT("Disabled stairwell unavailable"), CtrlStair->IsStairwellAvailable());
	TestFalse(TEXT("Disabled stairwell prompt bIsAvailable=false"), Char->GetWallStairwellPromptState().bIsAvailable);
	TestFalse(TEXT("Disabled stairwell rejects W entry"), Char->TryEnterWallStairwell(true));

	// Activate PlateB (Circle -> Green) -> GateAND opens AND CtrlStair unlocks!
	TestTrue(TEXT("Activate PlateB (Circle -> Green)"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Green));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("GateAND now open"), GateAND->IsPhysicallyOpenOrTraversable());
	TestTrue(TEXT("CtrlStair now available"), CtrlStair->IsStairwellAvailable());

	// Enter stairwell while PlateB active, then let PlateB expire mid-climb -> character completes climb safely to Y=0!
	TestTrue(TEXT("Enter CtrlStair while active"), Char->TryEnterWallStairwell(true));
	TestTrue(TEXT("Character traversing stairwell"), Char->IsTraversingWallStairwell());
	for (int32 Step = 0; Step < 60 && Char->IsTraversingWallStairwell(); ++Step)
	{
		Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	}
	TestFalse(TEXT("Timed PlateB expired after climb"), PlateB->IsPlateActive());
	TestFalse(TEXT("Stairwell finished safely even after mechanism deactivated mid-climb"), Char->IsTraversingWallStairwell());
	TestTrue(TEXT("Character returned safely to Y=0"), FMath::IsNearlyZero(Char->GetActorLocation().Y, 0.5f));
	TestTrue(TEXT("Character collision restored"), Char->GetActorEnableCollision());

	// Test ClosingBlocked safe obstruction: reactivate PlateB to open GateAND, stand inside GateAND doorway X=200, let Timed expire!
	BlockB->SetActorLocation(FVector(-600.0f, 0.0f, 50.0f)); // exit PlateB
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	BlockB->SetActorLocation(FVector(-100.0f, 0.0f, 50.0f)); // re-enter PlateB
	Char->SetActorLocation(FVector(200.0f, 0.0f, 90.5f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("GateAND open with Char inside doorway"), GateAND->IsPhysicallyOpenOrTraversable());
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.6f); // PlateB expires while Char stands at X=200
	TestEqual(TEXT("GateAND entered ClosingBlocked safely instead of crushing"), GateAND->GetGateState(), EMechanismGateState::ClosingBlocked);
	TestTrue(TEXT("Doorway remains traversable while ClosingBlocked"), GateAND->IsPhysicallyOpenOrTraversable());

	// Step clear -> GateAND closes cleanly and blocks LOS again!
	Char->SetActorLocation(FVector(80.0f, 0.0f, 90.5f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestEqual(TEXT("GateAND closed cleanly once doorway cleared"), GateAND->GetGateState(), EMechanismGateState::Closed);

	// Retry restores closed gates & stairwell lock
	TestTrue(TEXT("Retry resets mechanisms"), RunSub->RequestRetryCurrentRoom());
	TestEqual(TEXT("GateAND Closed on retry"), GateAND->GetGateState(), EMechanismGateState::Closed);
	TestEqual(TEXT("GateOR Closed on retry"), GateOR->GetGateState(), EMechanismGateState::Closed);
	TestFalse(TEXT("CtrlStair locked on retry"), CtrlStair->IsStairwellAvailable());

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamD5TutorialLifecycleAndModalReplayTest,
	"JamStarter.Sprint1D.D5_TutorialLifecycleAndModalReplay",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamD5TutorialLifecycleAndModalReplayTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	UJamRunSubsystem* RunSub = World ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!World || !RunSub) { return false; }

	RunSub->ResetCampaignRoomsToDefault();
	RunSub->ResetTutorialCatalogToDefault();
	RunSub->ResetRunState();

	Jam1DTestHelpers::SpawnPermFloor(World, FVector(0.0f, 0.0f, -50.0f), FVector(800.0f, 150.0f, 50.0f));
	World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	ATutorialTriggerVolume* TutVol = World->SpawnActor<ATutorialTriggerVolume>(ATutorialTriggerVolume::StaticClass(), FVector(220.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	TutVol->ConfigureForTest(TEXT("Tut_PropertyLocking"), FVector(80.0f, 100.0f, 120.0f));

	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	UManipulationComponent* Manip = Char->GetManipulationComponent();

	// Readiness gate safety check: when HUD modal presentation is NOT ready, TriggerTutorial degrades to non-blocking banner (no deadlock!)
	RunSub->SetTutorialPresentationReady(false);
	TestTrue(TEXT("Unready TriggerTutorial returns true via safe banner fallback"), RunSub->TriggerTutorial(TEXT("Tut_BlueSupport"), false));
	TestFalse(TEXT("Did not lock into invisible modal"), RunSub->IsTutorialModalActive());
	TestTrue(TEXT("Recorded Tut_BlueSupport as introduced"), RunSub->HasTutorialBeenIntroduced(TEXT("Tut_BlueSupport")));
	TestTrue(TEXT("Fallback banner active"), RunSub->HasActiveTutorialMessage());
	RunSub->ClearTutorialMessage(NAME_None);

	// Now enable presentation readiness -> overlapping trigger volume opens modal, pauses simulation, locks TutorialModal!
	RunSub->SetTutorialPresentationReady(true);
	Char->SetActorLocation(FVector(220.0f, 0.0f, 90.5f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("TriggerVolume activated modal tutorial"), RunSub->IsTutorialModalActive());
	TestEqual(TEXT("Active tutorial is Tut_PropertyLocking"), RunSub->GetActiveTutorialDefinition().TutorialId, FName(TEXT("Tut_PropertyLocking")));
	TestTrue(TEXT("World paused while modal tutorial displayed"), RunSub->IsPaused());
	TestTrue(TEXT("Manipulation locked via TutorialModal"), Manip->HasManipulationLockReason(EManipulationLockReason::TutorialModal));

	// Dismissing tutorial resumes gameplay safely
	TestTrue(TEXT("DismissActiveTutorial succeeds"), RunSub->DismissActiveTutorial());
	TestFalse(TEXT("Modal cleared"), RunSub->IsTutorialModalActive());
	TestFalse(TEXT("Pause resumed"), RunSub->IsPaused());
	TestFalse(TEXT("TutorialModal lock cleared"), Manip->HasManipulationLockReason(EManipulationLockReason::TutorialModal));

	// Retry must NOT force replay of introduced tutorial (even if standing near trigger)
	TestTrue(TEXT("Retry room"), RunSub->RequestRetryCurrentRoom());
	TestTrue(TEXT("Tut_PropertyLocking remains in replayable list after retry"), RunSub->HasTutorialBeenIntroduced(TEXT("Tut_PropertyLocking")));
	TestFalse(TEXT("Non-forced re-trigger skipped after retry"), RunSub->TriggerTutorial(TEXT("Tut_PropertyLocking"), false));
	TestEqual(TEXT("2 replayable tutorials recorded"), RunSub->GetReplayableTutorials().Num(), 2);

	// Pause Menu replay flow: Pause first -> ReplayTutorial -> Dismiss -> stays PAUSED (returns to Pause Menu!)
	TestTrue(TEXT("Pause via controller"), PC->RequestPauseGame());
	TestTrue(TEXT("Paused before replay"), PC->IsGamePausedState());
	TestTrue(TEXT("ReplayTutorial from Pause Menu"), RunSub->ReplayTutorial(TEXT("Tut_PropertyLocking")));
	TestTrue(TEXT("Tutorial modal active"), RunSub->IsTutorialModalActive());
	TestTrue(TEXT("Dismiss replay from Pause Menu"), RunSub->DismissActiveTutorial());
	TestTrue(TEXT("Still Paused after dismissing Pause-Menu tutorial replay"), PC->IsGamePausedState());
	PC->RequestResumeGame();

	// New run resets introduced tutorial history
	RunSub->ResetRunState();
	TestFalse(TEXT("Introduced history cleared on ResetRunState"), RunSub->HasTutorialBeenIntroduced(TEXT("Tut_PropertyLocking")));
	TestEqual(TEXT("Replayable list empty on new run"), RunSub->GetReplayableTutorials().Num(), 0);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamD6CubeGravityStairCarryJumpOverAndLedgeDropTest,
	"JamStarter.Sprint1D.D6_CubeGravityStairCarryJumpOverAndLedgeDrop",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamD6CubeGravityStairCarryJumpOverAndLedgeDropTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	UJamRunSubsystem* RunSub = World ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!World || !RunSub) { return false; }

	RunSub->ResetCampaignRoomsToDefault();
	RunSub->ResetRunState();

	// Lower floor (-900..+600, top Z=0 with flush Hold plate pocket at X=480) + 26.57 deg staircase (X=0..240, Z=0..120) + Upper Terrace (X=240..420, top Z=120)
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(-450.0f, 0.0f, -40.0f), FVector(450.0f, 140.0f, 40.0f)); // -900..0, top Z=0
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(210.0f, 0.0f, -40.0f), FVector(210.0f, 140.0f, 40.0f));  // 0..420, top Z=0
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(480.0f, 0.0f, -48.0f), FVector(60.0f, 140.0f, 32.0f));   // pocket 420..540
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(700.0f, 0.0f, -40.0f), FVector(160.0f, 140.0f, 40.0f));  // 540..860, top Z=0
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(330.0f, 0.0f, 100.0f), FVector(90.0f, 140.0f, 20.0f));   // Upper shelf 240..420, top Z=120

	// 26.57 deg ramp connecting (0, 0) -> (240, 120)
	{
		const FVector Dir(240.0f, 0.0f, 120.0f);
		const float SlopeLen = Dir.Size();
		const FVector DirN = Dir / SlopeLen;
		const FVector NormN(-DirN.Z, 0.0f, DirN.X);
		const FRotator RampRot = FRotationMatrix::MakeFromXZ(DirN, NormN).Rotator();
		const FVector RampCenter = FVector(120.0f, 0.0f, 60.0f) - NormN * 20.0f;

		AActor* RampActor = World->SpawnActor<AActor>(AActor::StaticClass(), RampCenter, RampRot);
		UBoxComponent* RampBox = NewObject<UBoxComponent>(RampActor, TEXT("RampBox"));
		RampBox->SetBoxExtent(FVector(SlopeLen * 0.5f, 120.0f, 20.0f));
		RampBox->SetCollisionProfileName(TEXT("BlockAll"));
		RampBox->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		RampActor->SetRootComponent(RampBox);
		RampBox->RegisterComponent();
		RampBox->SetWorldLocationAndRotation(RampCenter, RampRot);
	}

	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	APuzzlePressurePlate* LowerHoldPlate = Jam1DTestHelpers::SpawnPlate(World, FVector(480.0f, 0.0f, 0.0f), TEXT("D6_LowerHold"), EPressurePlateMode::Hold);
	AWallStairwellActor* WallStair = World->SpawnActor<AWallStairwellActor>(AWallStairwellActor::StaticClass(), FVector(-480.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	WallStair->TopExitLocalOffset = FVector(780.0f, 0.0f, 120.0f); // Exits onto Upper shelf (X=300, Z=120)
	WallStair->bRequireMechanismActivation = false;

	APropertyBlock* CubeX = Jam1DTestHelpers::SpawnBlock(World, FVector(-280.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("D6_Cube"));
	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(-460.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	UManipulationComponent* Manip = Char->GetManipulationComponent();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.1f);

	// 1) Turn X -> Green and jump OVER grounded Green cube from running start -> right side (> -210)
	TestTrue(TEXT("Turn X Green"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Green));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("Grounded Green cube enabled TopSupportCollider for jump-over"), CubeX->GetTopSupportCollider()->IsCollisionEnabled());

	// Unpossess headless PlayerController (no ULocalPlayer in TestWorld) during simulated AddMovementInput/Jump so CharacterMovementComponent consumes input like A1
	PC->UnPossess();
	Char->GetCharacterMovement()->bRunPhysicsWithNoController = true;
	// Run up from X=-820 so full walk speed (~555 cm/s) + Jump near X ~ -560 puts jump apex (127.5 cm) right over 100 cm CubeX (-330..-230)!
	Char->SetActorLocation(FVector(-820.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 36; ++i)
	{
		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	const FVector JumpTakeoffLoc = Char->GetActorLocation();
	Char->Jump();
	float PeakZ = JumpTakeoffLoc.Z;
	for (int32 i = 0; i < 90; ++i)
	{
		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
		PeakZ = FMath::Max(PeakZ, Char->GetActorLocation().Z);
	}
	Char->StopJumping();
	AddInfo(FString::Printf(TEXT("D6 JumpOver: Takeoff=(%.1f, %.1f) PeakZ=%.1f Final=(%.1f, %.1f)"),
		JumpTakeoffLoc.X, JumpTakeoffLoc.Z, PeakZ, Char->GetActorLocation().X, Char->GetActorLocation().Z));
	TestTrue(TEXT("Jumped cleanly over Green cube to right side (X > -210)"), Char->GetActorLocation().X > -210.0f);
	TestFalse(TEXT("No EdgeSlide restriction applied to Green cube"), Char->GetJamMovementComponent()->IsPerformingFloorRestingEdgeSlide());
	PC->Possess(Char);

	// 2) Grab Green CubeX and carry UP & DOWN ordinary ramp stairs (X=0..240, Z=0..120)
	Char->SetActorLocation(FVector(-385.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.15f);
	Jam1DTestHelpers::AimAtLocation(Manip, CubeX->GetActorLocation());
	TestTrue(TEXT("Grab Green CubeX"), Manip->Interact());
	TestTrue(TEXT("Carry CubeX up 26.57 deg staircase (+600 cm)"), Manip->MovePlayerAndHeldBlockByDeltaX(600.0f));
	TestTrue(TEXT("CubeX climbed onto upper ramp/shelf (Z > 120)"), CubeX->GetActorLocation().Z > 120.0f);

	// Push CubeX off right ledge of upper shelf (X=420) onto LowerHoldPlate (X=480, Z=0)!
	TestTrue(TEXT("Push CubeX off upper shelf edge X=420"), Manip->MovePlayerAndHeldBlockByDeltaX(220.0f));
	TestFalse(TEXT("Auto-released CubeX over sheer ledge"), Manip->IsHoldingBlock());
	Jam1DTestHelpers::StepWorld(WorldWrapper, 1.2f);
	TestTrue(TEXT("CubeX fell under gravity down to lower floor Z ~ 50"), CubeX->GetActorLocation().Z < 65.0f && CubeX->GetActorLocation().Z > 40.0f);
	TestTrue(TEXT("Landed CubeX still alive and settled"), !CubeX->IsFallingUnderGravity());

	// 3) Carry a held Green cube THROUGH [W] wall stairwell!
	Manip->ReleaseHeldBlock();
	CubeX->RestoreFromEntrySnapshot(FTransform(FRotator::ZeroRotator, FVector(-380.0f, 0.0f, 50.0f)), EPuzzleProperty::Green);
	Char->SetActorLocation(FVector(-490.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.15f);
	Jam1DTestHelpers::AimAtLocation(Manip, CubeX->GetActorLocation());
	TestTrue(TEXT("Grab CubeX near WallStairwell entrance"), Manip->Interact());
	TestTrue(TEXT("Enter WallStairwell while STILL holding Green cube"), Char->TryEnterWallStairwell(true));
	TestTrue(TEXT("Still holding CubeX inside wall stairwell"), Manip->IsHoldingBlock());

	for (int32 i = 0; i < 120 && Char->IsTraversingWallStairwell(); ++i)
	{
		WorldWrapper.TickTestWorld(0.05f);
	}
	TestFalse(TEXT("Finished ascending wall stairwell"), Char->IsTraversingWallStairwell());
	TestTrue(TEXT("Player arrived on upper shelf (Z > 180)"), Char->GetActorLocation().Z > 180.0f);
	TestTrue(TEXT("Carried CubeX arrived on upper shelf (Z > 140)"), CubeX->GetActorLocation().Z > 140.0f);
	TestTrue(TEXT("Still holding carried CubeX after exiting stairwell"), Manip->IsHoldingBlock());
	Manip->ReleaseHeldBlock();

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamD7MultiGreenAndNoLaunchTest,
	"JamStarter.Sprint1D.D7_MultiGreenChainPushStackAndNoLaunch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamD7MultiGreenAndNoLaunchTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	UJamRunSubsystem* RunSub = World ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!World || !RunSub) { return false; }

	RunSub->ResetCampaignRoomsToDefault();
	RunSub->ResetRunState();

	// Upper platform (-400..+360, top Z=0) + drop zone to lower floor (-400..+900, top Z=-200)
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(-20.0f, 0.0f, -20.0f), FVector(380.0f, 140.0f, 20.0f));
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(250.0f, 0.0f, -240.0f), FVector(650.0f, 140.0f, 40.0f));

	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	APropertyBlock* CubeX = Jam1DTestHelpers::SpawnBlock(World, FVector(-100.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("D7_GreenX"));
	APropertyBlock* CubeO = Jam1DTestHelpers::SpawnBlock(World, FVector(30.0f, 0.0f, 50.0f), EPuzzleGroup::Circle, TEXT("D7_GreenO"));
	APropertyBlock* BlueWall = Jam1DTestHelpers::SpawnBlock(World, FVector(310.0f, 0.0f, 50.0f), EPuzzleGroup::Triangle, TEXT("D7_BlueStop"));

	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(-202.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	Char->GetCharacterMovement()->bRunPhysicsWithNoController = true;

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	UManipulationComponent* Manip = Char->GetManipulationComponent();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.1f);

	// 1) Turn X & Circle -> Green, Triangle -> Blue (different groups!)
	TestTrue(TEXT("X -> Green"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Green));
	TestTrue(TEXT("Circle -> Green"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Green));
	TestTrue(TEXT("Triangle -> Blue"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Blue));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);

	// Grab X and push right into Circle -> BOTH Green blocks move together despite different groups, stopping against BlueWall!
	TestTrue(TEXT("Grab Green CubeX beside left face"), Manip->Interact());
	const float StartX = CubeX->GetActorLocation().X;
	const float StartO = CubeO->GetActorLocation().X;
	TestTrue(TEXT("Push CubeX +180 cm into CubeO"), Manip->MovePlayerAndHeldBlockByDeltaX(180.0f));
	TestTrue(TEXT("CubeX advanced right"), CubeX->GetActorLocation().X > StartX + 100.0f);
	TestTrue(TEXT("CubeO (different group Circle) pushed forward together"), CubeO->GetActorLocation().X > StartO + 100.0f);
	// Further push stops cleanly against BlueWall (X=310, left=260 -> CubeO center <= 210, CubeX center <= 110)
	Manip->MovePlayerAndHeldBlockByDeltaX(200.0f);
	TestTrue(TEXT("Non-Green BlueWall stopped Green train cleanly without clipping"), CubeO->GetActorLocation().X >= 205.0f && CubeO->GetActorLocation().X <= 212.0f);

	// 2) Push front Green CubeO over platform ledge X=360 after moving BlueWall out of the way -> CubeO drops while CubeX stays safe!
	TestTrue(TEXT("Turn Triangle -> Red and destroy BlueWall"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Red));
	BlueWall->DestroyInstance();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("Push CubeO past platform edge X=360"), Manip->MovePlayerAndHeldBlockByDeltaX(210.0f));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 1.2f);
	TestTrue(TEXT("Pushed front Green CubeO fell to lower floor (Z < -120)"), CubeO->GetActorLocation().Z < -120.0f);
	TestTrue(TEXT("Held CubeX stayed safely on upper platform"), CubeX->GetActorLocation().Z > 40.0f);
	TestTrue(TEXT("Player stayed safely on upper platform"), Char->GetActorLocation().Z > 80.0f);
	Manip->ReleaseHeldBlock();

	// 3) Stacked Green piggyback: restore Circle atop X -> pushing/pulling bottom X carries top Circle synchronously!
	CubeX->RestoreFromEntrySnapshot(FTransform(FRotator::ZeroRotator, FVector(-80.0f, 0.0f, 50.0f)), EPuzzleProperty::Green);
	CubeO->RestoreFromEntrySnapshot(FTransform(FRotator::ZeroRotator, FVector(-80.0f, 0.0f, 150.0f)), EPuzzleProperty::Green);
	Char->SetActorLocation(FVector(-182.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.1f);
	TestTrue(TEXT("Grab bottom CubeX"), Manip->Interact());
	TestTrue(TEXT("Push stacked pair +100 cm"), Manip->MovePlayerAndHeldBlockByDeltaX(100.0f));
	TestTrue(TEXT("Stacked CubeO rode synchronously right with CubeX"), FMath::IsNearlyEqual(CubeO->GetActorLocation().X, CubeX->GetActorLocation().X, 4.0f));
	TestTrue(TEXT("Pull stacked pair -60 cm"), Manip->MovePlayerAndHeldBlockByDeltaX(-60.0f));
	TestTrue(TEXT("Stacked CubeO rode synchronously left with CubeX"), FMath::IsNearlyEqual(CubeO->GetActorLocation().X, CubeX->GetActorLocation().X, 4.0f));
	Manip->ReleaseHeldBlock();

	// 4) Anti-fly-away safety: Falling Green block directly over player pauses cleanly above capsule without launching player!
	Char->SetActorLocation(FVector(100.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	CubeO->RestoreFromEntrySnapshot(FTransform(FRotator::ZeroRotator, FVector(100.0f, 0.0f, 340.0f)), EPuzzleProperty::Green);
	Jam1DTestHelpers::StepWorld(WorldWrapper, 1.0f);
	TestTrue(TEXT("Player not launched vertically under falling Green cube"), FMath::Abs(Char->GetActorLocation().Z - 92.0f) < 5.0f);
	TestTrue(TEXT("Player X did not fly sideways under falling Green cube"), FMath::Abs(Char->GetActorLocation().X - 100.0f) < 5.0f);
	TestTrue(TEXT("Player Z velocity not launched upward"), Char->GetCharacterMovement()->Velocity.Z <= 575.0f);
	TestTrue(TEXT("Falling Green cube paused safely above player head"), CubeO->GetActorLocation().Z >= 225.0f);

	// Step clear -> CubeO finishes falling cleanly to floor
	Char->SetActorLocation(FVector(-250.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Jam1DTestHelpers::StepWorld(WorldWrapper, 1.0f);
	TestTrue(TEXT("CubeO landed cleanly on floor after player stepped clear"), CubeO->GetActorLocation().Z < 60.0f && !CubeO->IsFallingUnderGravity());

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamD8MechanismRevealAndDoorHighlightTest,
	"JamStarter.Sprint1D.D8_MechanismCameraRevealDoorHighlightAndTimedPause",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamD8MechanismRevealAndDoorHighlightTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	UJamRunSubsystem* RunSub = World ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!World || !RunSub) { return false; }

	RunSub->ResetCampaignRoomsToDefault();
	RunSub->ResetRunState();

	Jam1DTestHelpers::SpawnPermFloor(World, FVector(500.0f, 0.0f, -20.0f), FVector(1200.0f, 160.0f, 18.0f));
	World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

	ARoomCameraActor* Cam = World->SpawnActor<ARoomCameraActor>(ARoomCameraActor::StaticClass(), FVector(-200.0f, 1250.0f, 80.0f), FRotator(0.0f, -90.0f, 0.0f));
	Cam->RoomMinX = -400.0f;
	Cam->RoomMaxX = 1500.0f;
	Cam->RevealHoldSeconds = 0.6f;
	Cam->RevealInterpSpeed = 10.0f;
	Cam->RevealReturnInterpSpeed = 12.0f;
	Cam->MaxRevealPanSeconds = 0.8f;

	APuzzlePressurePlate* TimedPlate = Jam1DTestHelpers::SpawnPlate(World, FVector(0.0f, 0.0f, 0.0f), TEXT("Plate_TimedDoor"), EPressurePlateMode::Timed, 2.0f);
	APuzzlePressurePlate* GatePlate = Jam1DTestHelpers::SpawnPlate(World, FVector(300.0f, 0.0f, 0.0f), TEXT("Plate_Gate"), EPressurePlateMode::Latch, 0.0f);
	APropertyBlock* CubeX = Jam1DTestHelpers::SpawnBlock(World, FVector(0.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("D8_CubeX"));

	AWallStairwellActor* Door = World->SpawnActor<AWallStairwellActor>(AWallStairwellActor::StaticClass(), FVector(900.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Door->bRequireMechanismActivation = true;
	Door->GetMechanismReceiver()->ConfigureInputsForTest(TEXT("Mech_Door"), EMechanismConditionMode::AnyActive, { TimedPlate });

	AMechanicalGateActor* Gate = World->SpawnActor<AMechanicalGateActor>(AMechanicalGateActor::StaticClass(), FVector(1250.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Gate->ConfigureGateForTest(TEXT("Mech_Gate"), FVector(40.0f, 100.0f, 200.0f), 200.0f, 160.0f);
	Gate->GetMechanismReceiver()->ConfigureInputsForTest(TEXT("Mech_Gate"), EMechanismConditionMode::AnyActive, { GatePlate });

	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(-200.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	Char->GetCharacterMovement()->bRunPhysicsWithNoController = true;
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	Cam->SetFollowTargetActor(Char, true);
	UManipulationComponent* Manip = Char->GetManipulationComponent();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.1f);

	TestFalse(TEXT("Door initially locked"), Door->IsStairwellAvailable());
	TestTrue(TEXT("Locked door visual starts Red (blend == 0.0)"), FMath::IsNearlyEqual(Door->GetLockVisualGreenBlend(), 0.0f, 0.01f));
	TestEqual(TEXT("Camera starts in FollowPlayer"), Cam->GetCameraMode(), ERoomCameraMode::FollowPlayer);

	ARoomCameraActor::SetAllowMechanismRevealInTests(true);

	// Step 1: Turn stationary CubeX on TimedPlate -> Green => unlocks Door + blends Red->Green + Camera pans + Timed countdown pauses!
	TestTrue(TEXT("Turn X -> Green on TimedPlate"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Green));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	if (CubeX && !TimedPlate->GetPlateStateInfo().bIsActive)
	{
		CubeX->SetActorLocation(FVector(0.0f, 0.0f, 50.0f), false, nullptr, ETeleportType::TeleportPhysics);
		Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	}

	TestTrue(TEXT("Door unlocked immediately functionally"), Door->IsStairwellAvailable());
	TestTrue(TEXT("Camera entered MechanismReveal"), Cam->IsMechanismRevealActive());
	TestTrue(TEXT("Manipulation locked during MechanismReveal"), Manip->HasManipulationLockReason(EManipulationLockReason::MechanismReveal));
	TestTrue(TEXT("PlayerController input blocked during MechanismReveal"), PC->IsGameplayInputBlocked());

	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.55f);
	TestTrue(TEXT("Camera panned right toward Door"), Cam->GetActorLocation().X > 250.0f);
	TestTrue(TEXT("Door visual transitioning toward Green"), Door->GetLockVisualGreenBlend() > 0.2f);
	TestTrue(TEXT("Timed plate countdown paused during camera reveal"), TimedPlate->GetPlateStateInfo().RemainingTime >= 1.95f);

	// Step 2: Finish hold + return pan -> Camera restores FollowPlayer, Door finishes Green, Timed plate resumes counting!
	Jam1DTestHelpers::StepWorld(WorldWrapper, 1.9f);
	TestFalse(TEXT("Camera exited MechanismReveal back to FollowPlayer"), Cam->IsMechanismRevealActive());
	TestEqual(TEXT("Camera mode back to FollowPlayer"), Cam->GetCameraMode(), ERoomCameraMode::FollowPlayer);
	TestTrue(TEXT("Door visual finished full Red -> Green transition"), FMath::IsNearlyEqual(Door->GetLockVisualGreenBlend(), 1.0f, 0.02f));
	TestFalse(TEXT("MechanismReveal manipulation lock released"), Manip->HasManipulationLockReason(EManipulationLockReason::MechanismReveal));
	TestFalse(TEXT("PlayerController input unlocked after reveal"), PC->IsGameplayInputBlocked());
	TestTrue(TEXT("Timed plate resumed counting down after reveal returned"), TimedPlate->GetPlateStateInfo().RemainingTime < 1.75f);

	// Step 3: Step onto Latch GatePlate -> Gate opens + Camera pans to Gate!
	Char->SetActorLocation(FVector(300.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.45f);
	TestTrue(TEXT("Camera entered MechanismReveal for Gate opening"), Cam->IsMechanismRevealActive());
	TestTrue(TEXT("Camera panned toward Gate"), Cam->GetActorLocation().X > 500.0f);
	TestTrue(TEXT("Gate is opening or open"), Gate->GetGateState() == EMechanismGateState::Opening || Gate->GetGateState() == EMechanismGateState::Open);

	Jam1DTestHelpers::StepWorld(WorldWrapper, 1.9f);
	TestFalse(TEXT("Camera returned cleanly after Gate reveal"), Cam->IsMechanismRevealActive());

	ARoomCameraActor::SetAllowMechanismRevealInTests(false);
	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamReleasePhaseAGateZeroEnergyHistoryTest,
	"JamStarter.ReleaseV110.PhaseA_GateRetryZeroEnergyAndHistory",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamReleasePhaseAGateZeroEnergyHistoryTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	UJamRunSubsystem* RunSub = World ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!World || !RunSub) { return false; }

	// Setup 3-chamber campaign for P0-3 backtrack & history verification
	TArray<FRoomCampaignEntry> Campaign;
	for (int32 i = 0; i < 3; ++i)
	{
		FRoomCampaignEntry E;
		E.MapName = FName(*FString::Printf(TEXT("Untitled_%d"), i));
		E.RoomId = FName(*FString::Printf(TEXT("R%d"), i));
		E.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
		E.CompletionRewardPoints = 1;
		Campaign.Add(E);
	}
	RunSub->ConfigureCampaignRooms(Campaign);
	RunSub->ResetRunState();

	Jam1DTestHelpers::SpawnPermFloor(World, FVector(200.0f, 0.0f, -20.0f), FVector(1200.0f, 160.0f, 20.0f));
	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

	APuzzlePressurePlate* HoldPlate = Jam1DTestHelpers::SpawnPlate(World, FVector(120.0f, 0.0f, 0.0f), TEXT("P_GateHold"), EPressurePlateMode::Hold);
	APuzzlePressurePlate* LatchPlate = Jam1DTestHelpers::SpawnPlate(World, FVector(-200.0f, 0.0f, 0.0f), TEXT("P_InstantLatch"), EPressurePlateMode::Latch);

	// Smooth gate (OpenCloseSpeed = 240) + Instant gate (OpenCloseSpeed = 0)
	AMechanicalGateActor* SmoothGate = World->SpawnActor<AMechanicalGateActor>(AMechanicalGateActor::StaticClass(), FVector(300.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	SmoothGate->ConfigureGateForTest(TEXT("Mech_SmoothGate"), FVector(40.0f, 120.0f, 200.0f), 220.0f, 240.0f);
	SmoothGate->GetMechanismReceiver()->ConfigureInputsForTest(TEXT("Mech_SmoothGate"), EMechanismConditionMode::AnyActive, { HoldPlate });

	AMechanicalGateActor* InstantGate = World->SpawnActor<AMechanicalGateActor>(AMechanicalGateActor::StaticClass(), FVector(650.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	InstantGate->ConfigureGateForTest(TEXT("Mech_InstantGate"), FVector(40.0f, 120.0f, 200.0f), 220.0f, 0.0f);
	InstantGate->GetMechanismReceiver()->ConfigureInputsForTest(TEXT("Mech_InstantGate"), EMechanismConditionMode::AnyActive, { LatchPlate });

	APropertyBlock* BeyondGateBlock = Jam1DTestHelpers::SpawnBlock(World, FVector(460.0f, 0.0f, 50.0f), EPuzzleGroup::Triangle, TEXT("PA_Beyond"));
	APropertyBlock* HoldCube = Jam1DTestHelpers::SpawnBlock(World, FVector(120.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("PA_CubeX"));

	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	UManipulationComponent* Manip = Char->GetManipulationComponent();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);

	// 1) Closed gates must block laser targeting & visibility trace before retry
	Manip->SelectProperty(EPuzzleProperty::Blue);
	Jam1DTestHelpers::AimAtLocation(Manip, BeyondGateBlock->GetActorLocation());
	TestFalse(TEXT("Closed SmoothGate blocks laser targeting to BeyondGateBlock"), Manip->HasValidDirectTarget());

	auto DoesRayHitGate = [&](const AMechanicalGateActor* GateActor, float GateX)
	{
		FHitResult Hit;
		FCollisionQueryParams Params(SCENE_QUERY_STAT(TestGateRay), false, Char);
		World->LineTraceSingleByChannel(Hit, FVector(GateX - 80.0f, 0.0f, 90.0f), FVector(GateX + 80.0f, 0.0f, 90.0f), ECC_Visibility, Params);
		return Hit.bBlockingHit && Hit.GetActor() == GateActor;
	};
	TestTrue(TEXT("SmoothGate leaf blocks visibility trace when closed"), DoesRayHitGate(SmoothGate, 300.0f));
	TestTrue(TEXT("InstantGate leaf blocks visibility trace when closed"), DoesRayHitGate(InstantGate, 650.0f));

	// 2) InstantGate opens synchronously -> NoCollision immediately; Retry closes SmoothGate & restores collision immediately!
	Char->SetActorLocation(FVector(-200.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestEqual(TEXT("InstantGate opened"), InstantGate->GetGateState(), EMechanismGateState::Open);
	TestFalse(TEXT("InstantGate leaf NoCollision when open"), DoesRayHitGate(InstantGate, 650.0f));

	Char->SetActorLocation(FVector(0.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	TestTrue(TEXT("Turn X -> Green to open SmoothGate"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Green));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 1.1f);
	TestEqual(TEXT("SmoothGate opened"), SmoothGate->GetGateState(), EMechanismGateState::Open);
	TestFalse(TEXT("SmoothGate leaf NoCollision when open"), DoesRayHitGate(SmoothGate, 300.0f));

	// Trigger Retry! P0-1 requires BOTH closed state AND restored leaf collision immediately after Retry!
	TestTrue(TEXT("RetryCurrentRoom succeeds"), RunSub->RequestRetryCurrentRoom());
	TestEqual(TEXT("SmoothGate state restored Closed on Retry"), SmoothGate->GetGateState(), EMechanismGateState::Closed);
	TestTrue(TEXT("SmoothGate leaf collision restored immediately on Retry (blocks ray)"), DoesRayHitGate(SmoothGate, 300.0f));
	TestEqual(TEXT("InstantGate state restored Closed on Retry"), InstantGate->GetGateState(), EMechanismGateState::Closed);
	TestTrue(TEXT("InstantGate leaf collision restored immediately on Retry (blocks ray)"), DoesRayHitGate(InstantGate, 650.0f));

	// Also test ClosingBlocked obstruction smooth retraction + Retry while obstructed
	RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Green);
	Jam1DTestHelpers::StepWorld(WorldWrapper, 1.1f);
	TestEqual(TEXT("SmoothGate open again"), SmoothGate->GetGateState(), EMechanismGateState::Open);
	Char->SetActorLocation(FVector(300.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue); // release HoldPlate while player stands inside gate
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestEqual(TEXT("SmoothGate enters ClosingBlocked when player stands inside"), SmoothGate->GetGateState(), EMechanismGateState::ClosingBlocked);
	TestFalse(TEXT("ClosingBlocked keeps doorway NoCollision"), DoesRayHitGate(SmoothGate, 300.0f));
	TestTrue(TEXT("Retry while obstructed recovers cleanly"), RunSub->RequestRetryCurrentRoom());
	TestEqual(TEXT("SmoothGate closed after obstructed Retry"), SmoothGate->GetGateState(), EMechanismGateState::Closed);
	TestTrue(TEXT("SmoothGate collision restored after obstructed Retry"), DoesRayHitGate(SmoothGate, 300.0f));

	// 3) P0-2 Zero Resonance Energy: non-failing rejection, no-op check, Red break / Green move allowed, Retry restores points!
	Char->SetActorLocation(FVector(15.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Manip->SelectProperty(EPuzzleProperty::Green);
	Jam1DTestHelpers::AimAtLocation(Manip, HoldCube->GetActorLocation());
	TestTrue(TEXT("Transform X -> Green spends 1 pt"), Manip->ConfirmManipulation());
	RunSub->DebugSetManipulationPoints(0);

	// No-op transform at 0 pts stays SameProperty
	TestFalse(TEXT("SameProperty transform rejected free at 0 pts"), Manip->ConfirmManipulation());
	TestFalse(TEXT("Room stays active after no-op at 0 pts"), RunSub->IsRoomFailed());

	// Unaffordable transform at 0 pts rejects cleanly WITHOUT failing chamber!
	Manip->SelectProperty(EPuzzleProperty::Red);
	TestFalse(TEXT("Unaffordable X -> Red rejected at 0 pts"), Manip->ConfirmManipulation());
	TestEqual(TEXT("Balance unchanged at 0 pts"), RunSub->GetManipulationPoints(), 0);
	TestFalse(TEXT("Zero-energy unaffordable click NEVER fails room"), RunSub->IsRoomFailed());
	TestEqual(TEXT("HoldCube remains Green at 0 pts"), HoldCube->GetCurrentProperty(), EPuzzleProperty::Green);
	TestTrue(TEXT("Player can still grab Green HoldCube at 0 pts"), Manip->Interact());
	TestTrue(TEXT("Player still holds Green block at 0 pts"), Manip->IsHoldingBlock());
	Manip->ReleaseHeldBlock();

	TestTrue(TEXT("Retry restores entry energy (10 pts)"), RunSub->RequestRetryCurrentRoom());
	TestEqual(TEXT("Restored 10 pts"), RunSub->GetManipulationPoints(), 10);

	// 4) P0-3 ReturnToPreviousRoom clears completion/failure flags & invalidates stale future history
	RunSub->ResetRunState();
	RunSub->NotifyRoomEntered(RoomMgr, TEXT("Untitled_0"), TEXT("R0"), FText::FromString(TEXT("Room 0"))); // Room 0: 10 pts
	TestTrue(TEXT("Room 0: X -> Blue (9 pts)"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue));
	TestTrue(TEXT("Complete Room 0 (+1 -> 10 pts)"), RunSub->TriggerRoomCompletion(nullptr, NAME_None, 1));
	RunSub->NotifyRoomEntered(RoomMgr, TEXT("Untitled_1"), TEXT("R1"), FText::FromString(TEXT("Room 1"))); // Room 1 first visit: 10 pts, (B, N, N)
	TestTrue(TEXT("Room 1: spend 2 pts (T->Red, T->Green => 8 pts)"),
		RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Red) &&
		RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Green));
	TestTrue(TEXT("Complete Room 1 (+1 -> 9 pts)"), RunSub->TriggerRoomCompletion(nullptr, NAME_None, 1));
	RunSub->NotifyRoomEntered(RoomMgr, TEXT("Untitled_2"), TEXT("R2"), FText::FromString(TEXT("Room 2"))); // Room 2 first visit stored: 9 pts, (B, G, N)
	TestEqual(TEXT("Room 2 first entry has 9 pts"), RunSub->GetManipulationPoints(), 9);

	// Backtrack from Room 2 -> Room 1, verify flags cleared, solve Room 1 spending only 1 pt (+1 reward = 10 pts!)
	TestTrue(TEXT("RequestReturnToPreviousRoom from R2 -> R1"), RunSub->RequestReturnToPreviousRoom());
	TestEqual(TEXT("Back in Room 1"), RunSub->GetCurrentRoomIndex(), 1);
	TestEqual(TEXT("Room 1 entry restored 10 pts"), RunSub->GetManipulationPoints(), 10);
	TestFalse(TEXT("Room 1 not completed after backtrack"), RunSub->IsRoomCompleted());
	TestFalse(TEXT("Room 1 not failed after backtrack"), RunSub->IsRoomFailed());
	RunSub->NotifyRoomEntered(RoomMgr, TEXT("Untitled_1"), TEXT("R1"), FText::FromString(TEXT("Room 1")));
	TestTrue(TEXT("Room 1 revisit: spend 1 pt T->Blue (9 pts)"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Blue));
	TestTrue(TEXT("Complete Room 1 again (+1 -> 10 pts)"), RunSub->TriggerRoomCompletion(nullptr, NAME_None, 1));

	// Re-enter Room 2 -> must overwrite stale 9pt/(B,G,N) snapshot with 10pt/(B,B,N)!
	RunSub->NotifyRoomEntered(RoomMgr, TEXT("Untitled_2"), TEXT("R2"), FText::FromString(TEXT("Room 2")));
	TestEqual(TEXT("Room 2 revisit entry updated to 10 pts"), RunSub->GetManipulationPoints(), 10);
	TestEqual(TEXT("Room 2 Triangle updated to Blue"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Blue);
	// Now Retry/Backtrack to Room 2 after advancing to index 2 -> must stay 10 pts & Blue (not stale 9 pts & Green!)
	TestTrue(TEXT("Retry Room 2 keeps updated 10pt/(B,B,N) snapshot"), RunSub->RequestRetryCurrentRoom());
	TestEqual(TEXT("Room 2 Retry retains 10 pts"), RunSub->GetManipulationPoints(), 10);
	TestEqual(TEXT("Room 2 Retry retains Triangle=Blue"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Blue);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamReleasePhaseAGreenStairwellSafetyTest,
	"JamStarter.ReleaseV110.PhaseA_GreenStairwellSafetySupportAndHitch",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamReleasePhaseAGreenStairwellSafetyTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	UJamRunSubsystem* RunSub = World ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!World || !RunSub) { return false; }

	RunSub->ResetCampaignRoomsToDefault();
	RunSub->ResetRunState();

	// Lower floor (-900..+500, Z=0) & Upper terrace (-450..+500, Z=300)
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(-200.0f, 0.0f, -20.0f), FVector(700.0f, 160.0f, 20.0f));
	Jam1DTestHelpers::SpawnPermFloor(World, FVector(25.0f, 0.0f, 280.0f), FVector(475.0f, 160.0f, 20.0f));
	World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);

	AWallStairwellActor* Stairwell = World->SpawnActor<AWallStairwellActor>(AWallStairwellActor::StaticClass(), FVector(0.0f, 0.0f, 0.0f), FRotator::ZeroRotator);
	Stairwell->TopExitLocalOffset = FVector(0.0f, 0.0f, 300.0f);

	// Block BOTH sides of the upper doorway using other blocks so carrying CubeX up has no safe exit spot initially!
	APropertyBlock* UpperLeftObst = Jam1DTestHelpers::SpawnBlock(World, FVector(-95.0f, 0.0f, 350.0f), EPuzzleGroup::Triangle, TEXT("PA_ObstL"));
	APropertyBlock* UpperRightObst = Jam1DTestHelpers::SpawnBlock(World, FVector(95.0f, 0.0f, 350.0f), EPuzzleGroup::Triangle, TEXT("PA_ObstR"));
	APropertyBlock* LowerGreenX = Jam1DTestHelpers::SpawnBlock(World, FVector(95.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("PA_GreenX"));
	APropertyBlock* BlueWallStop = Jam1DTestHelpers::SpawnBlock(World, FVector(340.0f, 0.0f, 50.0f), EPuzzleGroup::Circle, TEXT("PA_BlueStop"));

	AJamPuzzlePlayerController* PC = World->SpawnActor<AJamPuzzlePlayerController>(AJamPuzzlePlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 92.0f), FRotator::ZeroRotator);
	Char->GetCharacterMovement()->bRunPhysicsWithNoController = true;
	PC->Possess(Char);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	UManipulationComponent* Manip = Char->GetManipulationComponent();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.08f);

	TestTrue(TEXT("X -> Green"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Green));
	TestTrue(TEXT("Triangle -> Blue"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Blue));
	TestTrue(TEXT("Circle -> Blue"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Blue));
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);

	// 1) Hitch resilience: Grab LowerGreenX & simulate large 0.45s frame hitch pushing toward BlueWallStop -> bounded substeps advance safely without clipping!
	TestTrue(TEXT("Grab LowerGreenX"), Manip->Interact());
	TestTrue(TEXT("Hitch push (dt=0.45s) moves cleanly"), Manip->MoveAttachedBlockAndPlayerHorizontally(1.0f, 0.45f));
	TestTrue(TEXT("LowerGreenX stopped before BlueWallStop without overlap"), LowerGreenX->GetActorLocation().X <= 240.5f);

	// Pull back to doorway X=0 and test blocked stairwell destination rejection!
	Char->SetActorLocation(FVector(0.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
	LowerGreenX->SetActorLocation(FVector(96.0f, 0.0f, 50.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestFalse(TEXT("Stairwell entry rejected when both exit doorway sides blocked"), Char->TryEnterWallStairwell(true));
	TestFalse(TEXT("Not traversing after obstructed stairwell rejection"), Char->IsTraversingWallStairwell());
	TestTrue(TEXT("LowerGreenX still held outside doorway"), Manip->IsHoldingBlock());

	// 2) Clear left exit obstacle -> stairwell entry succeeds and places LowerGreenX on left clear side (-96, Z=350)!
	UpperLeftObst->DestroyInstance();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("Stairwell entry succeeds once one exit side clears"), Char->TryEnterWallStairwell(true));
	for (int32 i = 0; i < 80 && Char->IsTraversingWallStairwell(); ++i)
	{
		WorldWrapper.TickTestWorld(0.05f);
	}
	TestFalse(TEXT("Finished stairwell climb"), Char->IsTraversingWallStairwell());
	TestTrue(TEXT("Carried Green block placed cleanly on clear upper left side (X < -50, Z > 320)"),
		LowerGreenX->GetActorLocation().X < -50.0f && LowerGreenX->GetActorLocation().Z > 320.0f);
	TestTrue(TEXT("Carried Green block does not overlap UpperRightObst"), LowerGreenX->GetActorLocation().X < 0.0f && UpperRightObst->IsAlive());
	Manip->ReleaseHeldBlock();

	// 3) Support loss when Green block wakes gravity under standing character (at X=-650 clear of upper terrace)
	// Unpossess so headless TestWorld (no LocalPlayer) ticks CharacterMovement gravity via bRunPhysicsWithNoController=true.
	PC->UnPossess();
	APropertyBlock* DropSupport = Jam1DTestHelpers::SpawnBlock(World, FVector(-650.0f, 0.0f, 50.0f), EPuzzleGroup::Circle, TEXT("PA_Supp"));
	DropSupport->ApplyProperty(EPuzzleProperty::Blue);
	APropertyBlock* GreenRider = Jam1DTestHelpers::SpawnBlock(World, FVector(-650.0f, 0.0f, 150.0f), EPuzzleGroup::X, TEXT("PA_Rider"));
	GreenRider->ApplyProperty(EPuzzleProperty::Green);
	Char->SetActorLocation(FVector(-650.0f, 0.0f, 294.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	Char->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.25f);
	TestTrue(FString::Printf(TEXT("Character landed cleanly on GreenRider before support loss (CharZ=%.1f RiderZ=%.1f Mode=%d RiderFall=%d)"),
		Char->GetActorLocation().Z, GreenRider->GetActorLocation().Z,
		static_cast<int32>(Char->GetCharacterMovement()->MovementMode), GreenRider->IsFallingUnderGravity() ? 1 : 0),
		Char->GetCharacterMovement()->IsMovingOnGround());
	const FString BaseBefore = GetNameSafe(Char->GetMovementBase());
	DropSupport->DestroyInstance();
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.15f);
	TestTrue(TEXT("GreenRider started falling after support destroyed"), GreenRider->IsFallingUnderGravity());
	TestTrue(FString::Printf(TEXT("Standing character lost floor support and began falling (BaseBefore=%s BaseNow=%s Mode=%d CharZ=%.1f RiderZ=%.1f)"),
		*BaseBefore, *GetNameSafe(Char->GetMovementBase()), static_cast<int32>(Char->GetCharacterMovement()->MovementMode),
		Char->GetActorLocation().Z, GreenRider->GetActorLocation().Z),
		Char->GetCharacterMovement()->IsFalling());

	// 4) Red rising-edge overlap then landing on BodyCollider destroys Red block reliably
	APropertyBlock* RedLandingBlock = Jam1DTestHelpers::SpawnBlock(World, FVector(-820.0f, 0.0f, 50.0f), EPuzzleGroup::Triangle, TEXT("PA_RedLand"));
	RedLandingBlock->ApplyProperty(EPuzzleProperty::Red);
	Char->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Char->GetCharacterMovement()->Velocity = FVector(0.0f, 0.0f, 180.0f); // enters RedTopTrigger while still rising
	Char->SetActorLocation(FVector(-820.0f, 0.0f, 191.5f), false, nullptr, ETeleportType::TeleportPhysics);
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.05f);
	TestTrue(TEXT("RedLandingBlock survives while character rises upward"), RedLandingBlock->IsAlive());
	Jam1DTestHelpers::StepWorld(WorldWrapper, 0.50f); // apex -> falls & impacts BodyCollider
	TestFalse(FString::Printf(TEXT("RedLandingBlock destroyed upon landing after rising through trigger (CharZ=%.1f VelZ=%.1f Mode=%d)"),
		Char->GetActorLocation().Z, Char->GetCharacterMovement()->Velocity.Z, static_cast<int32>(Char->GetCharacterMovement()->MovementMode)),
		RedLandingBlock->IsAlive());

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

#endif // WITH_AUTOMATION_TESTS
