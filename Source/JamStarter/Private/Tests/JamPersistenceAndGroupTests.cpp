#if WITH_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Core/JamPuzzleTypes.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Player/JamCharacterMovementComponent.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "World/PropertyBlock.h"
#include "World/RoomCameraActor.h"
#include "World/RoomManager.h"
#include "GameFramework/GameModeBase.h"
#include "Kismet/GameplayStatics.h"
#include "InputMappingContext.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"

namespace JamA2TestHelpers
{
	static APropertyBlock* SpawnPropertyBlock(UWorld* World, const FVector& Loc, EPuzzleGroup Group, FName BlockId, const FVector& Dimensions = FVector(100.0f, 100.0f, 100.0f))
	{
		APropertyBlock* Block = World->SpawnActorDeferred<APropertyBlock>(APropertyBlock::StaticClass(), FTransform(FRotator::ZeroRotator, Loc), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Block)
		{
			Block->ConfigureForTest(Group, BlockId, Dimensions);
			Block->FinishSpawning(FTransform(FRotator::ZeroRotator, Loc));
		}
		return Block;
	}

	static UBoxComponent* SpawnPermanentFloor(UWorld* World, const FVector& Center, const FVector& HalfExtent)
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
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamMilestoneA2GroupPropagationAndInvariantsTest,
	"JamStarter.Sprint1A.A2_GroupsInvariantsAndLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamMilestoneA2GroupPropagationAndInvariantsTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	UJamRunSubsystem* RunSub = World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>();
	TestNotNull(TEXT("UJamRunSubsystem exists"), RunSub);
	if (!RunSub)
	{
		return false;
	}

	// 1. Initial Neutral state (N/N/N)
	TestEqual(TEXT("X starts Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Neutral);
	TestEqual(TEXT("Triangle starts Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Neutral);
	TestEqual(TEXT("Circle starts Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Neutral);

	// 2. Spawn Blocks BEFORE RoomManager (test BeginPlay initialization order!)
	APropertyBlock* BlockX1 = JamA2TestHelpers::SpawnPropertyBlock(World, FVector(0.0f, 0.0f, 100.0f), EPuzzleGroup::X, TEXT("Test_X1"));
	APropertyBlock* BlockX2 = JamA2TestHelpers::SpawnPropertyBlock(World, FVector(500.0f, 0.0f, 100.0f), EPuzzleGroup::X, TEXT("Test_X2"));
	APropertyBlock* BlockT1 = JamA2TestHelpers::SpawnPropertyBlock(World, FVector(200.0f, 0.0f, 100.0f), EPuzzleGroup::Triangle, TEXT("Test_T1"));

	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	TestNotNull(TEXT("RoomManager spawned"), RoomMgr);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	TestEqual(TEXT("RoomManager registered 3 blocks despite Block-first spawn"), RoomMgr->GetRegisteredBlockCount(), 3);

	// Spawn a 4th block AFTER BeginPlay (self-registration path!)
	APropertyBlock* BlockO1 = JamA2TestHelpers::SpawnPropertyBlock(World, FVector(800.0f, 0.0f, 100.0f), EPuzzleGroup::Circle, TEXT("Test_O1"));
	TestNotNull(TEXT("Late block spawned"), BlockO1);
	TestEqual(TEXT("RoomManager registered 4th late block"), RoomMgr->GetRegisteredBlockCount(), 4);

	// 3. Transaction invariants (Neutral rejected, No-op rejected free, cost deducted once per group change)
	const int32 StartPoints = RunSub->GetManipulationPoints();
	TestFalse(TEXT("Cannot select Neutral via TryChangeGroupProperty"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Neutral));
	TestEqual(TEXT("Points unchanged on invalid Neutral"), RunSub->GetManipulationPoints(), StartPoints);

	TestTrue(TEXT("Change X -> Blue"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue));
	TestEqual(TEXT("Cost deducted once for 2 X blocks"), RunSub->GetManipulationPoints(), StartPoints - 1);
	TestEqual(TEXT("BlockX1 is Blue"), BlockX1->GetCurrentProperty(), EPuzzleProperty::Blue);
	TestEqual(TEXT("BlockX2 is Blue"), BlockX2->GetCurrentProperty(), EPuzzleProperty::Blue);
	TestEqual(TEXT("BlockT1 remains Neutral"), BlockT1->GetCurrentProperty(), EPuzzleProperty::Neutral);

	TestFalse(TEXT("No-op Blue -> Blue rejected free"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue));
	TestEqual(TEXT("Points unchanged on no-op"), RunSub->GetManipulationPoints(), StartPoints - 1);

	// 4. Same-color group independence (set Triangle -> Blue, then X -> Red; Triangle stays Blue)
	TestTrue(TEXT("Change T -> Blue"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Blue));
	TestEqual(TEXT("BlockT1 is Blue"), BlockT1->GetCurrentProperty(), EPuzzleProperty::Blue);
	TestTrue(TEXT("Change X -> Red"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Red));
	TestEqual(TEXT("BlockX1 is Red"), BlockX1->GetCurrentProperty(), EPuzzleProperty::Red);
	TestEqual(TEXT("BlockX2 is Red"), BlockX2->GetCurrentProperty(), EPuzzleProperty::Red);
	TestEqual(TEXT("Same-color T stayed Blue independently"), BlockT1->GetCurrentProperty(), EPuzzleProperty::Blue);

	// 5. Individual destruction does not destroy linked sibling or resurrect on property change
	BlockX1->DestroyInstance();
	TestFalse(TEXT("BlockX1 destroyed"), BlockX1->IsAlive());
	TestTrue(TEXT("Sibling BlockX2 remains alive"), BlockX2->IsAlive());
	BlockX1->DestroyInstance(); // Idempotent second call
	TestTrue(TEXT("Change X -> Green"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Green));
	TestFalse(TEXT("Destroyed BlockX1 stays dead after group change"), BlockX1->IsAlive());
	TestEqual(TEXT("Living sibling BlockX2 updated to Green"), BlockX2->GetCurrentProperty(), EPuzzleProperty::Green);

	// 6. Insufficient points protection
	RunSub->DebugSetManipulationPoints(0);
	TestFalse(TEXT("Zero points rejects property change"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Green));
	TestEqual(TEXT("Circle remained Neutral"), BlockO1->GetCurrentProperty(), EPuzzleProperty::Neutral);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamMilestoneA2CrossMapPersistenceTest,
	"JamStarter.Sprint1A.A2_CrossMapPersistenceAndRepeatedTransitions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamMilestoneA2CrossMapPersistenceTest::RunTest(const FString& Parameters)
{
	UGameInstance* SharedGI = NewObject<UGameInstance>(GEngine);
	TestNotNull(TEXT("Created shared GameInstance"), SharedGI);
	if (!SharedGI)
	{
		return false;
	}
	SharedGI->AddToRoot();
	SharedGI->Init();

	UJamRunSubsystem* RunSub = SharedGI->GetSubsystem<UJamRunSubsystem>();
	TestNotNull(TEXT("UJamRunSubsystem initialized"), RunSub);
	if (!RunSub)
	{
		SharedGI->RemoveFromRoot();
		return false;
	}

	auto RunRoomPass = [&](int32 RoomIndex, bool bMutateInRoom, EPuzzleProperty ExpectedX, EPuzzleProperty ExpectedT, EPuzzleProperty ExpectedO)
	{
		UWorld* RoomWorld = UWorld::CreateWorld(EWorldType::Game, false);
		RoomWorld->SetShouldTick(false);
		RoomWorld->AddToRoot();

		FWorldContext& Context = GEngine->CreateNewWorldContext(EWorldType::Game);
		Context.OwningGameInstance = SharedGI;
		RoomWorld->SetGameInstance(SharedGI);
		Context.SetCurrentWorld(RoomWorld);

		FURL URL;
		RoomWorld->SetGameMode(URL);

		ARoomManager* Mgr = RoomWorld->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
		APropertyBlock* BX = JamA2TestHelpers::SpawnPropertyBlock(RoomWorld, FVector(0.0f, 0.0f, 100.0f), EPuzzleGroup::X, TEXT("Room_X"));
		APropertyBlock* BT = JamA2TestHelpers::SpawnPropertyBlock(RoomWorld, FVector(200.0f, 0.0f, 100.0f), EPuzzleGroup::Triangle, TEXT("Room_T"));
		APropertyBlock* BO = JamA2TestHelpers::SpawnPropertyBlock(RoomWorld, FVector(400.0f, 0.0f, 100.0f), EPuzzleGroup::Circle, TEXT("Room_O"));

		RoomWorld->InitializeActorsForPlay(URL);
		RoomWorld->BeginPlay();

		TestEqual(FString::Printf(TEXT("Room %d X inherited"), RoomIndex), BX->GetCurrentProperty(), ExpectedX);
		TestEqual(FString::Printf(TEXT("Room %d T inherited"), RoomIndex), BT->GetCurrentProperty(), ExpectedT);
		TestEqual(FString::Printf(TEXT("Room %d O inherited"), RoomIndex), BO->GetCurrentProperty(), ExpectedO);

		if (bMutateInRoom)
		{
			TestTrue(TEXT("Mutate X->Blue"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue));
			TestTrue(TEXT("Mutate T->Red"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Red));
			TestTrue(TEXT("Mutate O->Green"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Green));
		}

		RoomWorld->EndPlay(EEndPlayReason::LevelTransition);
		RoomWorld->RemoveFromRoot();
		GEngine->DestroyWorldContext(RoomWorld);
		RoomWorld->DestroyWorld(false);
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	};

	// Room 1: Starts N/N/N, changes to B/R/G
	RunRoomPass(1, true, EPuzzleProperty::Neutral, EPuzzleProperty::Neutral, EPuzzleProperty::Neutral);
	// Room 2: Inherits B/R/G
	RunRoomPass(2, false, EPuzzleProperty::Blue, EPuzzleProperty::Red, EPuzzleProperty::Green);
	// Room 3 (repeated transition): Still inherits B/R/G and 7 points remaining (10 - 3)
	RunRoomPass(3, false, EPuzzleProperty::Blue, EPuzzleProperty::Red, EPuzzleProperty::Green);
	TestEqual(TEXT("Balance persisted across 3 rooms"), RunSub->GetManipulationPoints(), 7);

	SharedGI->Shutdown();
	SharedGI->RemoveFromRoot();
	CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamMilestoneA3BlockCollisionIntegrationTest,
	"JamStarter.Sprint1A.A3_PropertyBlockCollisionAndSupportLoss",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamMilestoneA3BlockCollisionIntegrationTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	UJamRunSubsystem* RunSub = World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>();
	ARoomManager* RoomMgr = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	JamA2TestHelpers::SpawnPermanentFloor(World, FVector(0.0f, 0.0f, -50.0f), FVector(4000.0f, 200.0f, 50.0f));

	// Adjacent touching Blue bridge blocks (X = 0..200 and X = 200..400, top at Z = 350)
	APropertyBlock* BridgeA = JamA2TestHelpers::SpawnPropertyBlock(World, FVector(100.0f, 0.0f, 300.0f), EPuzzleGroup::X, TEXT("BridgeA"), FVector(200.0f, 100.0f, 100.0f));
	APropertyBlock* BridgeB = JamA2TestHelpers::SpawnPropertyBlock(World, FVector(300.0f, 0.0f, 300.0f), EPuzzleGroup::X, TEXT("BridgeB"), FVector(200.0f, 100.0f, 100.0f));

	// Separate Red horizontal block (Z = 250..350) + Red sibling (Z = 250..350)
	APropertyBlock* RedPad = JamA2TestHelpers::SpawnPropertyBlock(World, FVector(900.0f, 0.0f, 300.0f), EPuzzleGroup::Triangle, TEXT("RedPad"), FVector(200.0f, 100.0f, 100.0f));
	APropertyBlock* RedSibling = JamA2TestHelpers::SpawnPropertyBlock(World, FVector(1300.0f, 0.0f, 300.0f), EPuzzleGroup::Triangle, TEXT("RedSibling"), FVector(200.0f, 100.0f, 100.0f));

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(50.0f, 0.0f, 450.0f), FRotator::ZeroRotator, SpawnParams);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());

	// Set X -> Blue and walk across seam from BridgeA (X=50) to BridgeB (X=300)
	RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue);
	for (int32 i = 0; i < 45; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestEqual(TEXT("Standing on Blue BridgeA"), Char->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Walking);
	TestTrue(TEXT("At BridgeA top Z~442"), FMath::IsNearlyEqual(Char->GetActorLocation().Z, 442.0f, 5.0f));

	for (int32 i = 0; i < 40; ++i)
	{
		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestEqual(TEXT("Still walking cleanly across Blue seam onto BridgeB"), Char->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Walking);
	TestTrue(TEXT("Crossed seam past X=220"), Char->GetActorLocation().X > 220.0f);

	// Switch X -> Neutral while standing on BridgeB -> immediate static fall-through to floor
	RunSub->DebugSetGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Neutral, true);
	TestEqual(TEXT("Immediate MOVE_Falling on Blue->Neutral"), Char->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Falling);
	for (int32 i = 0; i < 120; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestTrue(TEXT("Fell cleanly through suspended Neutral bridge to floor"), Char->GetActorLocation().Z < 105.0f);
	TestEqual(TEXT("Landed on floor"), Char->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Walking);

	// Red top-contact destruction: set Triangle -> Red, drop onto RedPad (X=900, Top=350)
	RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Red);
	Char->SetActorLocation(FVector(900.0f, 0.0f, 455.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 120; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestFalse(TEXT("RedPad destroyed on top contact"), RedPad->IsAlive());
	TestTrue(TEXT("RedSibling stayed alive"), RedSibling->IsAlive());
	TestTrue(TEXT("Player fell through destroyed RedPad to floor"), Char->GetActorLocation().Z < 105.0f);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamMilestoneA3EdgeCasesAndDiagnosticsTest,
	"JamStarter.Sprint1A.A3_EdgeCasesAndDiagnostics",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamMilestoneA3EdgeCasesAndDiagnosticsTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	if (!World)
	{
		return false;
	}

	// Expect diagnostic errors when testing missing RoomManager, duplicate RoomManager, and duplicate BlockId.
	AddExpectedError(TEXT("could not find ARoomManager"), EAutomationExpectedErrorFlags::Contains, 1);
	AddExpectedError(TEXT("Detected 2 ARoomManager instances"), EAutomationExpectedErrorFlags::Contains, 1);
	AddExpectedError(TEXT("Duplicate BlockId 'DupId'"), EAutomationExpectedErrorFlags::Contains, 1);

	JamA2TestHelpers::SpawnPermanentFloor(World, FVector(0.0f, 0.0f, -50.0f), FVector(4000.0f, 200.0f, 50.0f));

	// 1) Missing RoomManager diagnostic on orphan block
	APropertyBlock* OrphanBlock = JamA2TestHelpers::SpawnPropertyBlock(World, FVector(-1000.0f, 0.0f, 50.0f), EPuzzleGroup::X, TEXT("Orphan_1"));

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AJamPuzzleCharacter* Char = World->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 455.0f), FRotator::ZeroRotator, SpawnParams);

	TestTrue(TEXT("BeginPlayInTestWorld"), WorldWrapper.BeginPlayInTestWorld());
	TestEqual(TEXT("Orphan block stays Neutral without RoomManager"), OrphanBlock->GetCurrentProperty(), EPuzzleProperty::Neutral);

	// 2) Duplicate RoomManager + Duplicate BlockId diagnostics
	ARoomManager* Mgr1 = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	ARoomManager* Mgr2 = World->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	TestNotNull(TEXT("Mgr1 spawned"), Mgr1);
	TestNotNull(TEXT("Mgr2 spawned"), Mgr2);

	// Narrow 60 cm suspended block (X=0, Z=250..350) + duplicate BlockId pair
	APropertyBlock* NarrowBlock = JamA2TestHelpers::SpawnPropertyBlock(World, FVector(0.0f, 0.0f, 300.0f), EPuzzleGroup::X, TEXT("DupId"), FVector(60.0f, 100.0f, 100.0f));
	APropertyBlock* EdgeBlueBlock = JamA2TestHelpers::SpawnPropertyBlock(World, FVector(600.0f, 0.0f, 300.0f), EPuzzleGroup::Circle, TEXT("DupId"), FVector(100.0f, 100.0f, 100.0f));

	UJamRunSubsystem* RunSub = World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>();
	RunSub->TryChangeGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Blue);

	// 3) Mid-overlap Neutral -> Blue switch while falling through narrow 60cm suspended block
	RunSub->DebugSetGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Neutral, true);

	for (int32 i = 0; i < 24; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestTrue(TEXT("Character is mid-overlap inside NarrowBlock before Blue switch"), (Char->GetActorLocation().Z - 90.0f) < 340.0f);
	// Character is now passing through NarrowBlock; switch X -> Blue mid-overlap!
	RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue);
	for (int32 i = 0; i < 90; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestTrue(TEXT("Mid-overlap Neutral->Blue did not trap or crush character"), Char->GetActorLocation().Z < 105.0f);
	TestEqual(TEXT("Landed cleanly on floor after mid-overlap Blue switch"), Char->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Walking);

	// 4) Capsule edge contact on Blue block (center at X=600, halfX=50 -> right edge X=650; land at X=645)
	Char->SetActorLocation(FVector(645.0f, 0.0f, 455.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 45; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	AddInfo(FString::Printf(TEXT("Blue Edge Contact (Edge=650, CapX=%.1f): Z=%.2f Mode=%d"),
		Char->GetActorLocation().X, Char->GetActorLocation().Z, (int32)Char->GetCharacterMovement()->MovementMode.GetValue()));
	TestEqual(TEXT("Capsule edge supported on Blue block"), Char->GetCharacterMovement()->MovementMode.GetValue(), MOVE_Walking);

	// 5) Destruction during overlap (NarrowBlock destroyed while falling through)
	RunSub->DebugSetGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Neutral, true);
	Char->SetActorLocation(FVector(0.0f, 0.0f, 455.0f), false, nullptr, ETeleportType::TeleportPhysics);
	Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
	for (int32 i = 0; i < 12; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	NarrowBlock->DestroyInstance();
	for (int32 i = 0; i < 90; ++i)
	{
		WorldWrapper.TickTestWorld(1.0f / 60.0f);
	}
	TestTrue(TEXT("Destruction during overlap fell cleanly to floor"), Char->GetActorLocation().Z < 105.0f);

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

DEFINE_LATENT_AUTOMATION_COMMAND_THREE_PARAMETER(FVerifyGeneratedMapAndTravelStepCommand, FAutomationTestBase*, Test, FString, ExpectedMapToken, int32, StepAction);

bool FVerifyGeneratedMapAndTravelStepCommand::Update()
{
	UWorld* World = AutomationCommon::GetAnyGameWorld();
	if (!World || !World->HasBegunPlay())
	{
		return false;
	}

	if (!World->GetName().Contains(ExpectedMapToken))
	{
		return false;
	}

	AGameModeBase* GM = World->GetAuthGameMode();
	AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
	AJamPuzzleCharacter* Char = PC ? Cast<AJamPuzzleCharacter>(PC->GetPawn()) : nullptr;
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
	UJamRunSubsystem* RunSub = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;

	if (!GM || !PC || !Char || !RoomMgr || !RunSub)
	{
		return false;
	}

	Test->TestTrue(FString::Printf(TEXT("[%s] GameMode is BP_JamPuzzleGameMode"), *ExpectedMapToken),
		GM->GetClass()->GetName().Contains(TEXT("BP_JamPuzzleGameMode")));
	Test->TestTrue(FString::Printf(TEXT("[%s] Pawn is BP_JamPuzzleCharacter on Y=0"), *ExpectedMapToken),
		Char->GetClass()->GetName().Contains(TEXT("BP_JamPuzzleCharacter")) && FMath::IsNearlyZero(Char->GetActorLocation().Y, 1.0f));
	Test->TestNotNull(FString::Printf(TEXT("[%s] Controller has DefaultMappingContext (IMC_JamPuzzle)"), *ExpectedMapToken),
		PC->DefaultMappingContext.Get());
	Test->TestTrue(FString::Printf(TEXT("[%s] Camera ViewTarget is ARoomCameraActor"), *ExpectedMapToken),
		PC->GetViewTarget() && PC->GetViewTarget()->IsA<ARoomCameraActor>());

	if (ULocalPlayer* LP = PC->GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSub = LP->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			Test->TestTrue(FString::Printf(TEXT("[%s] EnhancedInput has IMC_JamPuzzle active"), *ExpectedMapToken),
				PC->DefaultMappingContext && InputSub->HasMappingContext(PC->DefaultMappingContext));
		}
	}

	if (StepAction == 1)
	{
		// In L_GameplayTest (first visit): verify 11 blocks, set X->Blue, T->Green, O->Red, then OpenLevel L_PersistenceTest
		Test->TestEqual(TEXT("[L_GameplayTest] Registered 11 BP_PropertyBlocks"), RoomMgr->GetRegisteredBlockCount(), 11);
		RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue);
		RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Green);
		RunSub->TryChangeGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Red);
		UGameplayStatics::OpenLevel(World, TEXT("L_PersistenceTest"));
	}
	else if (StepAction == 2)
	{
		// In L_PersistenceTest: verify 3 blocks inherited Blue / Green / Red, mutate Triangle->Red, travel BACK to L_GameplayTest
		Test->TestEqual(TEXT("[L_PersistenceTest] Registered 3 BP_PropertyBlocks"), RoomMgr->GetRegisteredBlockCount(), 3);
		Test->TestEqual(TEXT("PT X inherited Blue"), RoomMgr->GetLivingBlocksForGroup(EPuzzleGroup::X).Num(), 1);
		if (RoomMgr->GetLivingBlocksForGroup(EPuzzleGroup::X).Num() == 1)
		{
			APropertyBlock* BlockX = RoomMgr->GetLivingBlocksForGroup(EPuzzleGroup::X)[0];
			Test->TestEqual(TEXT("[L_PersistenceTest] X block applied Blue"),
				BlockX->GetCurrentProperty(), EPuzzleProperty::Blue);
			UStaticMeshComponent* MeshX = BlockX->FindComponentByClass<UStaticMeshComponent>();
			UMaterialInstanceDynamic* MidX = MeshX ? Cast<UMaterialInstanceDynamic>(MeshX->GetMaterial(0)) : nullptr;
			Test->TestNotNull(TEXT("[L_PersistenceTest] X block has DynamicMaterial"), MidX);
			if (MidX)
			{
				FLinearColor ColorX;
				Test->TestTrue(TEXT("[L_PersistenceTest] X block has Color param"), MidX->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), ColorX));
				Test->TestTrue(TEXT("[L_PersistenceTest] X block rendered Blue"), ColorX.Equals(FLinearColor(0.14f, 0.42f, 0.88f, 1.0f), 0.02f));
			}
		}
		if (RoomMgr->GetLivingBlocksForGroup(EPuzzleGroup::Triangle).Num() == 1)
		{
			APropertyBlock* BlockT = RoomMgr->GetLivingBlocksForGroup(EPuzzleGroup::Triangle)[0];
			Test->TestEqual(TEXT("[L_PersistenceTest] Triangle block applied Green"),
				BlockT->GetCurrentProperty(), EPuzzleProperty::Green);
			UStaticMeshComponent* MeshT = BlockT->FindComponentByClass<UStaticMeshComponent>();
			UMaterialInstanceDynamic* MidT = MeshT ? Cast<UMaterialInstanceDynamic>(MeshT->GetMaterial(0)) : nullptr;
			if (MidT)
			{
				FLinearColor ColorT;
				Test->TestTrue(TEXT("[L_PersistenceTest] T block has Color param"), MidT->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), ColorT));
				Test->TestTrue(TEXT("[L_PersistenceTest] T block rendered Green"), ColorT.Equals(FLinearColor(0.14f, 0.65f, 0.30f, 1.0f), 0.02f));
			}
		}
		if (RoomMgr->GetLivingBlocksForGroup(EPuzzleGroup::Circle).Num() == 1)
		{
			APropertyBlock* BlockO = RoomMgr->GetLivingBlocksForGroup(EPuzzleGroup::Circle)[0];
			Test->TestEqual(TEXT("[L_PersistenceTest] Circle block applied Red"),
				BlockO->GetCurrentProperty(), EPuzzleProperty::Red);
			UStaticMeshComponent* MeshO = BlockO->FindComponentByClass<UStaticMeshComponent>();
			UMaterialInstanceDynamic* MidO = MeshO ? Cast<UMaterialInstanceDynamic>(MeshO->GetMaterial(0)) : nullptr;
			if (MidO)
			{
				FLinearColor ColorO;
				Test->TestTrue(TEXT("[L_PersistenceTest] O block has Color param"), MidO->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), ColorO));
				Test->TestTrue(TEXT("[L_PersistenceTest] O block rendered Red"), ColorO.Equals(FLinearColor(0.82f, 0.16f, 0.16f, 1.0f), 0.02f));
			}
		}

		RunSub->TryChangeGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Red);
		UGameplayStatics::OpenLevel(World, TEXT("L_GameplayTest"));
	}
	else if (StepAction == 3)
	{
		// Returned to L_GameplayTest: verify bidirectional persistence (Triangle == Red, X == Blue, Circle == Red)
		Test->TestEqual(TEXT("[Return L_GameplayTest] X still Blue"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Blue);
		Test->TestEqual(TEXT("[Return L_GameplayTest] Triangle updated to Red"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Red);
		Test->TestEqual(TEXT("[Return L_GameplayTest] Circle still Red"), RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Red);

		const TArray<APropertyBlock*> TriBlocks = RoomMgr->GetLivingBlocksForGroup(EPuzzleGroup::Triangle);
		Test->TestEqual(TEXT("[Return L_GameplayTest] Triangle blocks inherited Red"), TriBlocks.Num(), 3);
		for (APropertyBlock* B : TriBlocks)
		{
			Test->TestEqual(TEXT("Returned Triangle block has Red applied"), B->GetCurrentProperty(), EPuzzleProperty::Red);
		}
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint1APIEGeneratedMapsAndBidirectionalTravelTest,
	"JamStarter.Sprint1A.PIE_GeneratedMapsAndBidirectionalTravel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint1APIEGeneratedMapsAndBidirectionalTravelTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_GameplayTest"));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyGeneratedMapAndTravelStepCommand(this, TEXT("L_GameplayTest"), 1));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitForSpecifiedMapToLoadCommand(TEXT("L_PersistenceTest")));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyGeneratedMapAndTravelStepCommand(this, TEXT("L_PersistenceTest"), 2));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitForSpecifiedMapToLoadCommand(TEXT("L_GameplayTest")));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyGeneratedMapAndTravelStepCommand(this, TEXT("L_GameplayTest"), 3));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

#endif // WITH_AUTOMATION_TESTS
