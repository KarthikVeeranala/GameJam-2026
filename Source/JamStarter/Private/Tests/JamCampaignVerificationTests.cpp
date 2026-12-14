#if WITH_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/JamPuzzleTypes.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/ManipulationComponent.h"
#include "World/MechanicalGateActor.h"
#include "World/PropertyBlock.h"
#include "World/PuzzlePressurePlate.h"
#include "World/RoomCameraActor.h"
#include "World/RoomExitActor.h"
#include "World/RoomManager.h"
#include "World/WallStairwellActor.h"

namespace JamCampaignTestHelpers
{
	static bool HasElapsedSeconds(double& InOutStartSec, double LimitSec)
	{
		const double Now = FPlatformTime::Seconds();
		if (InOutStartSec < 0.0)
		{
			InOutStartSec = Now;
		}
		return (Now - InOutStartSec) >= LimitSec;
	}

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

	static APropertyBlock* FindBlockById(ARoomManager* RoomMgr, FName BlockId)
	{
		if (!RoomMgr)
		{
			return nullptr;
		}
		for (int32 G = 0; G < 3; ++G)
		{
			const TArray<APropertyBlock*> Blocks = RoomMgr->GetLivingBlocksForGroup(static_cast<EPuzzleGroup>(G));
			for (APropertyBlock* B : Blocks)
			{
				if (IsValid(B) && B->GetBlockId() == BlockId)
				{
					return B;
				}
			}
		}
		return nullptr;
	}

	static APuzzlePressurePlate* FindPlateById(UWorld* World, FName PlateId)
	{
		for (TActorIterator<APuzzlePressurePlate> It(World); It; ++It)
		{
			if (IsValid(*It) && It->PlateId == PlateId)
			{
				return *It;
			}
		}
		return nullptr;
	}

	static AMechanicalGateActor* FindAnyGate(UWorld* World)
	{
		for (TActorIterator<AMechanicalGateActor> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				return *It;
			}
		}
		return nullptr;
	}

	static AWallStairwellActor* FindAnyStairwell(UWorld* World)
	{
		for (TActorIterator<AWallStairwellActor> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				return *It;
			}
		}
		return nullptr;
	}

	static AWallStairwellActor* FindStairwellNearBottomX(UWorld* World, float BottomX)
	{
		for (TActorIterator<AWallStairwellActor> It(World); It; ++It)
		{
			if (IsValid(*It) && FMath::Abs((*It)->GetBottomThresholdWorld().X - BottomX) <= 45.0f)
			{
				return *It;
			}
		}
		return nullptr;
	}

	static TArray<FRoomCampaignEntry> BuildSprint2B2CampaignEntries()
	{
		TArray<FRoomCampaignEntry> Rooms;

		FRoomCampaignEntry L00;
		L00.MapName = TEXT("L_Level00");
		L00.RoomId = TEXT("L00_TheBeginning");
		L00.RoomDisplayName = FText::FromString(TEXT("Level 00: The Beginning"));
		L00.AllowedPropertiesMask = JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Blue);
		L00.CompletionRewardPoints = 1;
		L00.EntryTutorialId = TEXT("Tut_BlueSupport");
		Rooms.Add(L00);

		FRoomCampaignEntry L01;
		L01.MapName = TEXT("L_Level01");
		L01.RoomId = TEXT("L01_SealedPassage");
		L01.RoomDisplayName = FText::FromString(TEXT("Level 01: The Sealed Passage"));
		L01.AllowedPropertiesMask = JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Red) | JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Blue);
		L01.CompletionRewardPoints = 1;
		Rooms.Add(L01);

		FRoomCampaignEntry L02;
		L02.MapName = TEXT("L_Level02");
		L02.RoomId = TEXT("L02_TheMechanism");
		L02.RoomDisplayName = FText::FromString(TEXT("Level 02: The Mechanism"));
		L02.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
		L02.CompletionRewardPoints = 1;
		Rooms.Add(L02);

		return Rooms;
	}

	static TArray<FRoomCampaignEntry> BuildSprint2B3CampaignEntries()
	{
		TArray<FRoomCampaignEntry> Rooms = BuildSprint2B2CampaignEntries();

		FRoomCampaignEntry L03;
		L03.MapName = TEXT("L_Level03");
		L03.RoomId = TEXT("L03_TheContradiction");
		L03.RoomDisplayName = FText::FromString(TEXT("Level 03: The Contradiction"));
		L03.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
		L03.CompletionRewardPoints = 1;
		Rooms.Add(L03);

		FRoomCampaignEntry L04;
		L04.MapName = TEXT("L_Level04");
		L04.RoomId = TEXT("L04_PointOfNoReturn");
		L04.RoomDisplayName = FText::FromString(TEXT("Level 04: Point of No Return"));
		L04.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
		L04.CompletionRewardPoints = 1;
		Rooms.Add(L04);

		FRoomCampaignEntry L05;
		L05.MapName = TEXT("L_Level05");
		L05.RoomId = TEXT("L05_TheCounterweight");
		L05.RoomDisplayName = FText::FromString(TEXT("Level 05: The Counterweight"));
		L05.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
		L05.CompletionRewardPoints = 1;
		Rooms.Add(L05);

		return Rooms;
	}

	static TArray<FRoomCampaignEntry> BuildSprint2B4CampaignEntries()
	{
		TArray<FRoomCampaignEntry> Rooms = BuildSprint2B3CampaignEntries();

		FRoomCampaignEntry L06;
		L06.MapName = TEXT("L_Level06");
		L06.RoomId = TEXT("L06_TheFork");
		L06.RoomDisplayName = FText::FromString(TEXT("Level 06: The Fork"));
		L06.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
		L06.CompletionRewardPoints = 1;
		Rooms.Add(L06);

		FRoomCampaignEntry L07;
		L07.MapName = TEXT("L_Level07");
		L07.RoomId = TEXT("L07_TheIrreversible");
		L07.RoomDisplayName = FText::FromString(TEXT("Level 07: The Irreversible"));
		L07.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
		L07.CompletionRewardPoints = 0;
		Rooms.Add(L07);

		return Rooms;
	}
}

// =============================================================================
// Level 00 Standalone Verification (Blue-only + Chasm Fail + Retry + Completion)
// =============================================================================

class FVerifyLevel00Command : public IAutomationLatentCommand
{
public:
	FVerifyLevel00Command(FAutomationTestBase* InTest, int32 InStepAction)
		: Test(InTest), StepAction(InStepAction), TicksInStep(0), bJumpedInStep(false)
	{
	}

	virtual bool Update() override;

private:
	FAutomationTestBase* Test;
	int32 StepAction;
	int32 TicksInStep;
	bool bJumpedInStep;
};

bool FVerifyLevel00Command::Update()
{
	++TicksInStep;

	UWorld* World = JamCampaignTestHelpers::FindActiveGameWorld();
	if (!World)
	{
		if (TicksInStep > 120)
		{
			Test->AddError(FString::Printf(TEXT("[L00 Step %d] Timed out waiting for active game world"), StepAction));
			return true;
		}
		return false;
	}

	UGameInstance* GI = World->GetGameInstance();
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
	AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;

	if (!RunSub || !RoomMgr || !Char || !Manip || RoomMgr->GetRegisteredBlockCount() < 1)
	{
		if (TicksInStep > 120)
		{
			Test->AddError(FString::Printf(TEXT("[L00 Step %d] Timed out waiting for L_Level00 actors"), StepAction));
			return true;
		}
		return false;
	}

	if (StepAction == 1)
	{
		FRoomCampaignEntry L00Entry = JamCampaignTestHelpers::BuildSprint2B2CampaignEntries()[0];
		RunSub->ConfigureCampaignRooms({ L00Entry });
		RunSub->ResetRunState();
		RunSub->SetRequireConfirmationToAdvance(false);
		RoomMgr->RestoreEntrySnapshot();

		for (TActorIterator<ARoomExitActor> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				It->NextMapName = NAME_None; // Keep standalone L00 test self-contained
			}
		}

		if (RunSub->IsTutorialModalActive())
		{
			RunSub->DismissActiveTutorial();
		}

		APropertyBlock* Bridge = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L00_X_Bridge"));
		Test->TestNotNull(TEXT("[L00] L00_X_Bridge present"), Bridge);
		if (Bridge)
		{
			Test->TestEqual(TEXT("[L00] Bridge starts Neutral"), Bridge->GetCurrentProperty(), EPuzzleProperty::Neutral);
		}

		int32 DecorAudited = 0;
		for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
		{
			AStaticMeshActor* SMA = *It;
			if (!IsValid(SMA) || !SMA->GetStaticMeshComponent())
			{
				continue;
			}
			const FString Label = SMA->GetActorLabel();
			if (Label.StartsWith(TEXT("L00_Decor_")))
			{
				++DecorAudited;
				Test->TestEqual(
					*FString::Printf(TEXT("[L00] Decor '%s' has NoCollision"), *Label),
					SMA->GetStaticMeshComponent()->GetCollisionEnabled(),
					ECollisionEnabled::NoCollision);
			}
		}
		Test->TestTrue(TEXT("[L00] Architectural decor audited (>= 12 actors)"), DecorAudited >= 12);

		Test->TestFalse(TEXT("[L00] Red unavailable"), Manip->SelectProperty(EPuzzleProperty::Red));
		Test->TestFalse(TEXT("[L00] Green unavailable"), Manip->SelectProperty(EPuzzleProperty::Green));
		Test->TestTrue(TEXT("[L00] Blue selectable"), Manip->SelectProperty(EPuzzleProperty::Blue));
		Test->TestEqual(TEXT("[L00] Spawn balance == 10"), RunSub->GetManipulationPoints(), 10);
		return true;
	}

	if (StepAction == 10)
	{
		if (RunSub->IsTutorialModalActive())
		{
			RunSub->DismissActiveTutorial();
		}

		if (RunSub->GetRoomLifecycleState() == ERoomLifecycleState::Failed)
		{
			Test->AddInfo(FString::Printf(TEXT("[L00] Step 10 Chasm Failure Loc=(%.1f, %.1f)"), Char->GetActorLocation().X, Char->GetActorLocation().Z));
			Test->TestEqual(TEXT("[L00] Neutral chasm fall triggers FellOutOfBounds"), RunSub->GetLastFailureReason(), ERoomFailureReason::FellOutOfBounds);
			Test->TestTrue(TEXT("[L00] Failed inside chasm (never reached opposite End slab X < 380, Z < -200)"),
				Char->GetActorLocation().X < 380.0f && Char->GetActorLocation().Z < -200.0f);
			return true;
		}

		if (Char->GetActorLocation().X > -460.0f && !bJumpedInStep)
		{
			Char->Jump();
			bJumpedInStep = true;
		}
		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);

		if (TicksInStep > 300)
		{
			Test->AddError(FString::Printf(TEXT("[L00] Timed out waiting for chasm fall failure (Pos=%.1f, %.1f)"),
				Char->GetActorLocation().X, Char->GetActorLocation().Z));
			return true;
		}
		return false;
	}

	if (StepAction == 15)
	{
		Test->TestTrue(TEXT("[L00] RequestRetryCurrentRoom succeeds"), RunSub->RequestRetryCurrentRoom());
		if (RunSub->IsTutorialModalActive())
		{
			RunSub->DismissActiveTutorial();
		}
		Test->TestEqual(TEXT("[L00] Retry restored Playing state"), RunSub->GetRoomLifecycleState(), ERoomLifecycleState::Playing);
		Test->TestTrue(TEXT("[L00] Retry restored player near spawn X ~ -750"), FMath::Abs(Char->GetActorLocation().X - (-750.0f)) < 25.0f);
		Test->TestEqual(TEXT("[L00] Retry restored 10 points"), RunSub->GetManipulationPoints(), 10);
		if (APropertyBlock* Bridge = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L00_X_Bridge")))
		{
			Test->TestEqual(TEXT("[L00] Retry kept L00_X_Bridge Neutral"), Bridge->GetCurrentProperty(), EPuzzleProperty::Neutral);
		}
		return true;
	}

	if (StepAction == 20)
	{
		if (Char->GetActorLocation().X < -470.0f)
		{
			Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
			if (TicksInStep > 120)
			{
				Test->AddError(TEXT("[L00] Timed out walking toward chasm edge"));
				return true;
			}
			return false;
		}

		Test->TestTrue(TEXT("[L00] Select Blue"), Manip->SelectProperty(EPuzzleProperty::Blue));
		Manip->UpdateTargetingFromWorldRay(FVector(-320.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
		Test->TestTrue(TEXT("[L00] Valid laser target on L00_X_Bridge within 300 cm"), Manip->HasValidDirectTarget());
		Test->TestTrue(TEXT("[L00] Confirm X -> Blue"), Manip->ConfirmManipulation());
		Test->TestEqual(TEXT("[L00] Group X became Blue"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Blue);
		Test->TestEqual(TEXT("[L00] Spent 1 pt -> 9 remaining before exit"), RunSub->GetManipulationPoints(), 9);
		Test->TestEqual(TEXT("[L00] Room spending == 1"), RunSub->GetPointsSpentInCurrentRoom(), 1);
		if (APropertyBlock* Bridge = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L00_X_Bridge")))
		{
			Test->TestTrue(TEXT("[L00] Blue bridge enabled TopSupportCollider"), Bridge->GetTopSupportCollider()->IsCollisionEnabled());
		}
		return true;
	}

	if (StepAction == 30)
	{
		if (RunSub->GetRoomLifecycleState() == ERoomLifecycleState::CampaignCompleted)
		{
			Test->AddInfo(FString::Printf(TEXT("[L00] Step 30 Completion Loc=(%.1f, %.1f)"), Char->GetActorLocation().X, Char->GetActorLocation().Z));
			Test->TestTrue(TEXT("[L00] Crossed onto end slab and touched L00_Exit trigger (X >= 625)"), Char->GetActorLocation().X >= 625.0f);
			Test->TestEqual(TEXT("[L00] Exit tuple X == Blue"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Blue);
			Test->TestEqual(TEXT("[L00] Exit tuple Triangle == Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Neutral);
			Test->TestEqual(TEXT("[L00] Exit tuple Circle == Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Neutral);
			Test->TestEqual(TEXT("[L00] Exit balance with +1 completion reward == 10"), RunSub->GetManipulationPoints(), 10);
			return true;
		}

		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		Test->TestTrue(TEXT("[L00] Player stays supported on Z=0 bridge/floor (Z >= 75)"), Char->GetActorLocation().Z >= 75.0f);

		if (TicksInStep > 360)
		{
			Test->AddError(FString::Printf(TEXT("[L00] Timed out crossing bridge to L00_Exit (Pos=%.1f, %.1f, State=%d)"),
				Char->GetActorLocation().X, Char->GetActorLocation().Z, (int32)RunSub->GetRoomLifecycleState()));
			return true;
		}
		return false;
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint2BLevel00VerificationTest,
	"JamStarter.Sprint2B.L00_TheBeginningVerification",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint2BLevel00VerificationTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_Level00"));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyLevel00Command(this, 1));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyLevel00Command(this, 10));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyLevel00Command(this, 15));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyLevel00Command(this, 20));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyLevel00Command(this, 30));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

// =============================================================================
// Sprint 2B.2 End-to-End 3-Level Campaign Verification (L00 -> L01 -> L02)
// =============================================================================

class FVerifySprint2B2CampaignCommand : public IAutomationLatentCommand
{
public:
	FVerifySprint2B2CampaignCommand(FAutomationTestBase* InTest, int32 InStepAction)
		: Test(InTest), StepAction(InStepAction), TicksInStep(0), bFlagA(false), bFlagB(false), StepStartSec(-1.0)
	{
	}

	virtual bool Update() override;

private:
	FAutomationTestBase* Test;
	int32 StepAction;
	int32 TicksInStep;
	bool bFlagA;
	bool bFlagB;
	double StepStartSec;
};

bool FVerifySprint2B2CampaignCommand::Update()
{
	++TicksInStep;
	if (StepStartSec < 0.0)
	{
		StepStartSec = FPlatformTime::Seconds();
	}
	const double StepElapsed = FPlatformTime::Seconds() - StepStartSec;

	UWorld* World = JamCampaignTestHelpers::FindActiveGameWorld();
	if (!World)
	{
		if (StepElapsed > 10.0)
		{
			Test->AddError(FString::Printf(TEXT("[2B2 Step %d] Timed out waiting for World"), StepAction));
			return true;
		}
		return false;
	}

	UGameInstance* GI = World->GetGameInstance();
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
	AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;

	if (!RunSub || !RoomMgr || !Char || !Manip || RoomMgr->GetRegisteredBlockCount() < 1)
	{
		if (StepElapsed > 10.0)
		{
			Test->AddError(FString::Printf(TEXT("[2B2 Step %d] Timed out waiting for level actors"), StepAction));
			return true;
		}
		return false;
	}

	if (RunSub->IsTutorialModalActive())
	{
		RunSub->DismissActiveTutorial();
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);

	// Step 100: L00 init + solve (X->Blue, -1pt) -> transition to L_Level01 (+1pt = 10)
	if (StepAction == 100)
	{
		if (!bFlagA)
		{
			RunSub->ConfigureCampaignRooms(JamCampaignTestHelpers::BuildSprint2B2CampaignEntries());
			RunSub->ResetRunState();
			RunSub->SetRequireConfirmationToAdvance(false);
			RoomMgr->RestoreEntrySnapshot();
			if (RunSub->IsTutorialModalActive())
			{
				RunSub->DismissActiveTutorial();
			}
			bFlagA = true;
		}

		if (Char->GetActorLocation().X < -470.0f && !bFlagB)
		{
			Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
			if (StepElapsed > 10.0) { Test->AddError(TEXT("[2B2 L00] Walk timeout")); return true; }
			return false;
		}

		if (!bFlagB)
		{
			Test->TestTrue(TEXT("[2B2 L00] Select Blue"), Manip->SelectProperty(EPuzzleProperty::Blue));
			Manip->UpdateTargetingFromWorldRay(FVector(-320.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B2 L00] Confirm X -> Blue"), Manip->ConfirmManipulation());
			bFlagB = true;
		}

		// Wait cleanly for RoomExitActor's OpenLevel(L_Level01) to finish loading inside PIE
		if (LevelName == TEXT("L_Level01"))
		{
			return true;
		}

		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		if (StepElapsed > 20.0)
		{
			Test->AddError(FString::Printf(TEXT("[2B2 L00] Timed out crossing bridge to L00_Exit (Level=%s, X=%.1f)"), *LevelName, Char->GetActorLocation().X));
			return true;
		}
		return false;
	}

	// Step 200: L01 verification — inherited Blue X, Green unavailable, barrier blocks jump, Triangle->Red (-1), break A, W stairwell, break B, cross X -> L02
	if (StepAction == 200)
	{
		if (LevelName != TEXT("L_Level01"))
		{
			if (StepElapsed > 15.0) { Test->AddError(FString::Printf(TEXT("[2B2 L01] Wrong map '%s'"), *LevelName)); return true; }
			return false;
		}

		Test->TestEqual(TEXT("[2B2 L01] Inherited points == 10"), RunSub->GetManipulationPoints(), 10);
		Test->TestEqual(TEXT("[2B2 L01] Inherited Group X == Blue"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Blue);
		Test->TestEqual(TEXT("[2B2 L01] Group Triangle == Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Neutral);
		Test->TestFalse(TEXT("[2B2 L01] Green still locked/unavailable"), Manip->SelectProperty(EPuzzleProperty::Green));
		Test->TestTrue(TEXT("[2B2 L01] Red unlocked/selectable"), Manip->SelectProperty(EPuzzleProperty::Red));
		Test->TestTrue(TEXT("[2B2 L01] Blue unlocked/selectable"), Manip->SelectProperty(EPuzzleProperty::Blue));

		APropertyBlock* BarrierA = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L01_T_BarrierA"));
		APropertyBlock* BarrierB = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L01_T_BarrierB"));
		APropertyBlock* XBridge = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L01_X_Bridge"));
		Test->TestNotNull(TEXT("[2B2 L01] BarrierA present"), BarrierA);
		Test->TestNotNull(TEXT("[2B2 L01] BarrierB present"), BarrierB);
		Test->TestNotNull(TEXT("[2B2 L01] L01_X_Bridge present"), XBridge);
		if (XBridge)
		{
			Test->TestEqual(TEXT("[2B2 L01] L01_X_Bridge inherited Blue immediately"), XBridge->GetCurrentProperty(), EPuzzleProperty::Blue);
		}
		return true;
	}

	// Step 210: Walk up to BarrierA, prove jump blocked, turn Triangle->Red, break A, enter W stairwell -> exit upper gallery
	if (StepAction == 210)
	{
		if (!bFlagA)
		{
			APropertyBlock* BarrierA = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L01_T_BarrierA"));
			APropertyBlock* BarrierB = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L01_T_BarrierB"));
			if (!BarrierA || !BarrierB)
			{
				Test->AddError(TEXT("[2B2 L01] Missing BarrierA or BarrierB before break"));
				return true;
			}
			if (Char->GetActorLocation().X < -960.0f)
			{
				Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				if (StepElapsed > 10.0) { Test->AddError(TEXT("[2B2 L01] Timeout approaching BarrierA")); return true; }
				return false;
			}
			Test->TestTrue(TEXT("[2B2 L01] BarrierA blocks passage before breaking (X < -900)"), Char->GetActorLocation().X < -900.0f);
			Manip->SelectProperty(EPuzzleProperty::Red);
			Manip->UpdateTargetingFromWorldRay(BarrierA->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B2 L01] Confirm Triangle -> Red on BarrierA"), Manip->ConfirmManipulation());
			Test->TestEqual(TEXT("[2B2 L01] BarrierB propagated Red"), BarrierB->GetCurrentProperty(), EPuzzleProperty::Red);
			Test->TestTrue(TEXT("[2B2 L01] E breaks BarrierA"), Manip->Interact());
			Test->TestFalse(TEXT("[2B2 L01] BarrierA destroyed"), BarrierA->IsAlive());
			Test->TestTrue(TEXT("[2B2 L01] Linked BarrierB stayed alive"), BarrierB->IsAlive());
			bFlagA = true;
			return false;
		}

		// Walk right to WallStairwell bottom (-550, 0, 0) and ascend [W]
		if (!bFlagB)
		{
			if (Char->GetActorLocation().X < -560.0f)
			{
				Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				if (StepElapsed > 12.0) { Test->AddError(TEXT("[2B2 L01] Timeout walking to WallStairwell")); return true; }
				return false;
			}
			Test->TestTrue(TEXT("[2B2 L01] Enter WallStairwell [W]"), Char->TryEnterWallStairwell(true));
			bFlagB = true;
			return false;
		}

		if (Char->IsTraversingWallStairwell())
		{
			if (StepElapsed > 15.0) { Test->AddError(TEXT("[2B2 L01] Timeout inside WallStairwell")); return true; }
			return false;
		}

		Test->TestTrue(TEXT("[2B2 L01] Exited onto Upper gallery (Z > 460, X < -1150)"),
			Char->GetActorLocation().Z > 460.0f && Char->GetActorLocation().X < -1150.0f);
		return true;
	}

	// Step 220: Upper gallery -> break BarrierB (0 pt), walk across inherited Blue X bridge -> L01_Exit -> L_Level02
	if (StepAction == 220)
	{
		APropertyBlock* BarrierB = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L01_T_BarrierB"));
		if (!bFlagA && BarrierB && BarrierB->IsAlive())
		{
			if (Char->GetActorLocation().X < -960.0f)
			{
				Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				if (StepElapsed > 10.0) { Test->AddError(TEXT("[2B2 L01] Timeout approaching BarrierB")); return true; }
				return false;
			}
			Manip->UpdateTargetingFromWorldRay(BarrierB->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B2 L01] E breaks BarrierB (0 pt)"), Manip->Interact());
			Test->TestFalse(TEXT("[2B2 L01] BarrierB destroyed"), BarrierB->IsAlive());
			Test->TestEqual(TEXT("[2B2 L01] Still 9 pts before L01_Exit"), RunSub->GetManipulationPoints(), 9);
			bFlagA = true;
			return false;
		}

		if (LevelName == TEXT("L_Level02"))
		{
			return true;
		}

		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		Test->TestTrue(TEXT("[2B2 L01] Player supported on Z=400 upper lane (Z >= 475)"), Char->GetActorLocation().Z >= 475.0f);
		if (StepElapsed > 20.0)
		{
			Test->AddError(FString::Printf(TEXT("[2B2 L01] Timeout crossing X bridge to L01_Exit (Level=%s, Pos=%.1f, %.1f)"),
				*LevelName, Char->GetActorLocation().X, Char->GetActorLocation().Z));
			return true;
		}
		return false;
	}

	// Step 300: L02 arrival check + Retry check + contact Green push/pull + jump-over + stairwell + Latch gate + completion!
	if (StepAction == 300)
	{
		if (LevelName != TEXT("L_Level02"))
		{
			if (StepElapsed > 15.0) { Test->AddError(FString::Printf(TEXT("[2B2 L02] Wrong map '%s'"), *LevelName)); return true; }
			return false;
		}

		APropertyBlock* Crate = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L02_C_Crate"));
		APuzzlePressurePlate* HoldPlate = JamCampaignTestHelpers::FindPlateById(World, TEXT("L02_P_HOLD"));
		APuzzlePressurePlate* LatchPlate = JamCampaignTestHelpers::FindPlateById(World, TEXT("L02_P_LATCH"));
		AMechanicalGateActor* Gate = JamCampaignTestHelpers::FindAnyGate(World);
		AWallStairwellActor* Stair = JamCampaignTestHelpers::FindAnyStairwell(World);
		for (TActorIterator<ARoomExitActor> It(World); It; ++It)
		{
			It->NextMapName = NAME_None;
		}

		Test->TestEqual(TEXT("[2B2 L02] Inherited points == 10 (+1 from L01)"), RunSub->GetManipulationPoints(), 10);
		Test->TestEqual(TEXT("[2B2 L02] Inherited Group X == Blue"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Blue);
		Test->TestEqual(TEXT("[2B2 L02] Inherited Group Triangle == Red"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Red);
		Test->TestEqual(TEXT("[2B2 L02] Group Circle starts Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Neutral);
		Test->TestTrue(TEXT("[2B2 L02] All 3 properties unlocked (Green selectable)"), Manip->SelectProperty(EPuzzleProperty::Green));

		Test->TestNotNull(TEXT("[2B2 L02] Crate present"), Crate);
		Test->TestNotNull(TEXT("[2B2 L02] HoldPlate present"), HoldPlate);
		Test->TestNotNull(TEXT("[2B2 L02] LatchPlate present"), LatchPlate);
		Test->TestNotNull(TEXT("[2B2 L02] Gate present"), Gate);
		Test->TestNotNull(TEXT("[2B2 L02] Stairwell present"), Stair);
		if (!Crate || !HoldPlate || !LatchPlate || !Gate || !Stair) { return true; }

		Test->TestFalse(TEXT("[2B2 L02] WallStairwell initially locked"), Stair->IsStairwellAvailable());
		Test->TestFalse(TEXT("[2B2 L02] ExitGate initially closed"), Gate->IsPhysicallyOpenOrTraversable());

		// Transform Circle -> Green at range, prove remote grab rejected, then contact-grab, push onto HoldPlate, and test Retry!
		Char->SetActorLocation(FVector(-620.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
		if (RunSub->IsTutorialModalActive()) { RunSub->DismissActiveTutorial(); }
		Manip->SelectProperty(EPuzzleProperty::Green);
		Manip->UpdateTargetingFromWorldRay(Crate->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
		Test->TestTrue(TEXT("[2B2 L02] Confirm Circle -> Green (-1 pt)"), Manip->ConfirmManipulation());
		Test->TestFalse(TEXT("[2B2 L02] Remote Green grab rejected from 78 cm gap"), Manip->Interact());

		// Step flush to left face (-450 - 50 - 42 - 12 = -554 -> 12 cm gap) and grab without cursor aim!
		Char->SetActorLocation(FVector(-554.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
		if (RunSub->IsTutorialModalActive()) { RunSub->DismissActiveTutorial(); }
		Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
		Manip->UpdateTargetingFromWorldRay(FVector(-900.0f, 1000.0f, 800.0f), FVector(0.0f, -1.0f, 0.0f));
		Test->TestTrue(TEXT("[2B2 L02] Proximity E grabs Green crate"), Manip->Interact());
		Test->TestTrue(TEXT("[2B2 L02] Push Crate onto L02_P_HOLD (X=300)"), Manip->MovePlayerAndHeldBlockByDeltaX(750.0f));
		Manip->ReleaseHeldBlock();
		Test->TestTrue(TEXT("[2B2 L02] HoldPlate active when Green crate rests on X=300"), HoldPlate->IsPlateActive());
		Test->TestTrue(TEXT("[2B2 L02] WallStairwell unlocked by HoldPlate"), Stair->IsStairwellAvailable());

		// Verify Retry resets L02 cleanly to inherited entry state (B/R/N, 10 pts)
		Test->TestTrue(TEXT("[2B2 L02] RequestRetryCurrentRoom succeeds"), RunSub->RequestRetryCurrentRoom());
		Test->TestEqual(TEXT("[2B2 L02] Retry restored points == 10"), RunSub->GetManipulationPoints(), 10);
		Test->TestEqual(TEXT("[2B2 L02] Retry restored Circle == Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Neutral);
		Test->TestTrue(TEXT("[2B2 L02] Retry restored Crate to X=-450"), FMath::Abs(Crate->GetActorLocation().X - (-450.0f)) < 2.0f);
		Test->TestFalse(TEXT("[2B2 L02] Retry deactivated HoldPlate"), HoldPlate->IsPlateActive());
		Test->TestFalse(TEXT("[2B2 L02] Retry re-locked WallStairwell"), Stair->IsStairwellAvailable());
		return true;
	}

	// Step 310: Execute final solve of L02 (Circle->Green, push onto HoldPlate, jump OVER Green crate, climb W stairwell, step LatchPlate, exit)
	if (StepAction == 310)
	{
		APropertyBlock* Crate = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L02_C_Crate"));
		APuzzlePressurePlate* HoldPlate = JamCampaignTestHelpers::FindPlateById(World, TEXT("L02_P_HOLD"));
		APuzzlePressurePlate* LatchPlate = JamCampaignTestHelpers::FindPlateById(World, TEXT("L02_P_LATCH"));
		AMechanicalGateActor* Gate = JamCampaignTestHelpers::FindAnyGate(World);
		AWallStairwellActor* Stair = JamCampaignTestHelpers::FindAnyStairwell(World);
		for (TActorIterator<ARoomExitActor> It(World); It; ++It)
		{
			It->NextMapName = NAME_None;
		}
		if (!Crate || !HoldPlate || !LatchPlate || !Gate || !Stair) { return true; }

		if (!bFlagA)
		{
			Char->SetActorLocation(FVector(-620.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			if (RunSub->IsTutorialModalActive()) { RunSub->DismissActiveTutorial(); }
			Manip->SelectProperty(EPuzzleProperty::Green);
			Manip->UpdateTargetingFromWorldRay(Crate->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B2 L02 Solve] Confirm Circle -> Green"), Manip->ConfirmManipulation());

			Char->SetActorLocation(FVector(-554.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			if (RunSub->IsTutorialModalActive()) { RunSub->DismissActiveTutorial(); }
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			Test->TestTrue(TEXT("[2B2 L02 Solve] Grab Green crate"), Manip->Interact());
			Test->TestTrue(TEXT("[2B2 L02 Solve] Push Crate onto HoldPlate"), Manip->MovePlayerAndHeldBlockByDeltaX(750.0f));
			Manip->ReleaseHeldBlock();
			Test->TestTrue(TEXT("[2B2 L02 Solve] HoldPlate active & Stairwell unlocked"), HoldPlate->IsPlateActive() && Stair->IsStairwellAvailable());

			// Position for clean run + Jump OVER Green crate (X=300, [-250..350]?? crate at 300 is [250..350])
			Char->SetActorLocation(FVector(-120.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			bFlagA = true;
			return false;
		}

		// Phase B: Run & Jump over Green Crate at X=300 (apex ~168cm ahead -> jump near X=110..220) -> reach X=900 WallStairwell
		if (!bFlagB)
		{
			if (Char->GetActorLocation().X >= 110.0f && Char->GetActorLocation().X <= 220.0f && Char->GetCharacterMovement()->IsMovingOnGround())
			{
				Char->Jump();
			}
			if (Char->GetActorLocation().X < 890.0f)
			{
				Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				if (StepElapsed > 15.0)
				{
					Test->AddError(FString::Printf(TEXT("[2B2 L02 Solve] Timeout jumping crate/walking to stairwell (X=%.1f)"), Char->GetActorLocation().X));
					return true;
				}
				return false;
			}
			Test->TestTrue(TEXT("[2B2 L02 Solve] Enter unlocked WallStairwell [W]"), Char->TryEnterWallStairwell(true));
			bFlagB = true;
			return false;
		}

		if (Char->IsTraversingWallStairwell())
		{
			if (StepElapsed > 25.0) { Test->AddError(TEXT("[2B2 L02 Solve] Timeout climbing WallStairwell")); return true; }
			return false;
		}

		// Phase C: Upper gallery -> walk right across L02_P_LATCH (X=0) -> open gate (X=750) -> L02_Exit (X=1050)
		if (RunSub->GetRoomLifecycleState() == ERoomLifecycleState::CampaignCompleted)
		{
			Test->TestTrue(TEXT("[2B2 L02 Solve] LatchPlate active"), LatchPlate->IsPlateActive());
			Test->TestTrue(TEXT("[2B2 L02 Solve] ExitGate opened"), Gate->IsPhysicallyOpenOrTraversable());
			Test->TestEqual(TEXT("[2B2 L02 Solve] Final Group X == Blue"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Blue);
			Test->TestEqual(TEXT("[2B2 L02 Solve] Final Group Triangle == Red"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Red);
			Test->TestEqual(TEXT("[2B2 L02 Solve] Final Group Circle == Green"), RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Green);
			Test->TestEqual(TEXT("[2B2 L02 Solve] Final Points == 10 (10 - 1 + 1 per room across 3 rooms)"), RunSub->GetManipulationPoints(), 10);
			return true;
		}

		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		if (StepElapsed > 35.0)
		{
			Test->AddError(FString::Printf(TEXT("[2B2 L02 Solve] Timeout walking upper gallery to L02_Exit (Pos=%.1f, %.1f, Latch=%d, Gate=%d, State=%d)"),
				Char->GetActorLocation().X, Char->GetActorLocation().Z,
				LatchPlate->IsPlateActive() ? 1 : 0,
				Gate->IsPhysicallyOpenOrTraversable() ? 1 : 0,
				(int32)RunSub->GetRoomLifecycleState()));
			return true;
		}
		return false;
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint2B2CampaignFlowVerificationTest,
	"JamStarter.Sprint2B.L00ToL02_CampaignFlowVerification",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint2B2CampaignFlowVerificationTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_Level00"));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint2B2CampaignCommand(this, 100));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint2B2CampaignCommand(this, 200));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint2B2CampaignCommand(this, 210));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint2B2CampaignCommand(this, 220));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint2B2CampaignCommand(this, 300));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint2B2CampaignCommand(this, 310));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

// =============================================================================
// Sprint 2B.3 End-to-End Advanced Flow Verification (L03 -> L04 -> L05)
// =============================================================================

class FVerifySprint2B3CampaignCommand : public IAutomationLatentCommand
{
public:
	FVerifySprint2B3CampaignCommand(FAutomationTestBase* InTest, int32 InStepAction)
		: Test(InTest), StepAction(InStepAction), TicksInStep(0), Phase(0), SavedTimeSec(0.0f), StepStartSec(-1.0)
	{
	}

	virtual bool Update() override;

private:
	FAutomationTestBase* Test;
	int32 StepAction;
	int32 TicksInStep;
	int32 Phase;
	float SavedTimeSec;
	double StepStartSec;
};

bool FVerifySprint2B3CampaignCommand::Update()
{
	++TicksInStep;
	if (StepStartSec < 0.0)
	{
		StepStartSec = FPlatformTime::Seconds();
	}
	const double StepElapsed = FPlatformTime::Seconds() - StepStartSec;

	UWorld* World = JamCampaignTestHelpers::FindActiveGameWorld();
	if (!World)
	{
		if (StepElapsed > 10.0)
		{
			Test->AddError(FString::Printf(TEXT("[2B3 Step %d] Timed out waiting for World"), StepAction));
			return true;
		}
		return false;
	}

	UGameInstance* GI = World->GetGameInstance();
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
	AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;

	if (!RunSub || !RoomMgr || !Char || !Manip || RoomMgr->GetRegisteredBlockCount() < 1)
	{
		if (StepElapsed > 10.0)
		{
			Test->AddError(FString::Printf(TEXT("[2B3 Step %d] Timed out waiting for level actors"), StepAction));
			return true;
		}
		return false;
	}

	if (RunSub->IsTutorialModalActive())
	{
		RunSub->DismissActiveTutorial();
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);

	// Step 400: L03 setup + Circle->Hold + Stair A -> T_Bridge Blue -> cross -> T_Control Red -> Stair B -> Break T_Barrier -> cross X -> L04
	if (StepAction == 400)
	{
		if (Phase == 0)
		{
			RunSub->ConfigureCampaignRooms(JamCampaignTestHelpers::BuildSprint2B3CampaignEntries());
			RunSub->ResetRunState();
			RunSub->SetRequireConfirmationToAdvance(false);
			RunSub->DebugSetGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue);
			RunSub->DebugSetGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Red);
			RunSub->DebugSetGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Green);
			RunSub->DebugSetManipulationPoints(10);
			RunSub->NotifyRoomEntered(RoomMgr, FName(TEXT("L_Level03")), RoomMgr->RoomId, RoomMgr->RoomDisplayName, RoomMgr->RoomObjective);
			if (RunSub->IsTutorialModalActive()) { RunSub->DismissActiveTutorial(); }

			AWallStairwellActor* StairA = JamCampaignTestHelpers::FindStairwellNearBottomX(World, -650.0f);
			Test->TestNotNull(TEXT("[2B3 L03] StairA exists"), StairA);
			if (StairA)
			{
				Test->TestFalse(TEXT("[2B3 L03] StairA initially locked before Hold plate"), StairA->IsStairwellAvailable());
			}

			APropertyBlock* Crate = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L03_C_01"));
			APuzzlePressurePlate* Hold = JamCampaignTestHelpers::FindPlateById(World, TEXT("L03_P_HOLD"));
			Test->TestNotNull(TEXT("[2B3 L03] Crate L03_C_01 present"), Crate);
			Test->TestNotNull(TEXT("[2B3 L03] Hold plate L03_P_HOLD present"), Hold);
			if (!Crate || !Hold || !StairA) { return true; }

			// Grab C_01 (-1550) from left (-1654), push +500 onto Hold (-1050), release
			Char->SetActorLocation(FVector(-1654.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			Test->TestTrue(TEXT("[2B3 L03] Grab Circle C_01"), Manip->Interact());
			Test->TestTrue(TEXT("[2B3 L03] Push Circle onto L03_P_HOLD"), Manip->MovePlayerAndHeldBlockByDeltaX(250.0f) && Manip->MovePlayerAndHeldBlockByDeltaX(250.0f));
			Manip->ReleaseHeldBlock();
			Test->TestTrue(TEXT("[2B3 L03] Hold plate active & StairA unlocked"), Hold->IsPlateActive() && StairA->IsStairwellAvailable());

			// Position at StairA bottom (-650) & ascend [W]
			Char->SetActorLocation(FVector(-650.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Test->TestTrue(TEXT("[2B3 L03] Enter StairA [W]"), Char->TryEnterWallStairwell(true));
			Phase = 1;
			return false;
		}

		if (Phase == 1)
		{
			if (Char->IsTraversingWallStairwell())
			{
				if (TicksInStep > 600) { Test->AddError(TEXT("[2B3 L03] Timeout climbing StairA")); return true; }
				return false;
			}
			Test->TestTrue(TEXT("[2B3 L03] Emerged upper left (-1250, 492)"), Char->GetActorLocation().Z > 460.0f && Char->GetActorLocation().X < -1150.0f);

			APropertyBlock* TBridge = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L03_T_01"));
			Test->TestNotNull(TEXT("[2B3 L03] L03_T_01 present"), TBridge);
			if (!TBridge) { return true; }

			Char->SetActorLocation(FVector(-520.0f, 0.0f, 492.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Manip->SelectProperty(EPuzzleProperty::Blue);
			Manip->UpdateTargetingFromWorldRay(FVector(-320.0f, 1000.0f, 350.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B3 L03] Turn Triangle -> Blue (-1 pt)"), Manip->ConfirmManipulation());
			Test->TestEqual(TEXT("[2B3 L03] Points == 9 after Triangle->Blue"), RunSub->GetManipulationPoints(), 9);
			Phase = 2;
			return false;
		}

		if (Phase == 2)
		{
			// Walk across L03_T_01 onto UpperRight (>= 620)
			if (Char->GetActorLocation().X < 620.0f)
			{
				Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				Test->TestTrue(TEXT("[2B3 L03] Supported crossing Blue T_Bridge (Z >= 475)"), Char->GetActorLocation().Z >= 475.0f);
				if (TicksInStep > 950) { Test->AddError(TEXT("[2B3 L03] Timeout crossing TBridge")); return true; }
				return false;
			}
			APropertyBlock* TControl = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L03_T_02"));
			APropertyBlock* TBarrier = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L03_T_03"));
			if (!TControl || !TBarrier) { return true; }
			Manip->SelectProperty(EPuzzleProperty::Red);
			Manip->UpdateTargetingFromWorldRay(TControl->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B3 L03] Turn Triangle -> Red on L03_T_02 (-1 pt)"), Manip->ConfirmManipulation());
			Test->TestEqual(TEXT("[2B3 L03] L03_T_03 Barrier propagated Red"), TBarrier->GetCurrentProperty(), EPuzzleProperty::Red);
			Test->TestEqual(TEXT("[2B3 L03] Points == 8"), RunSub->GetManipulationPoints(), 8);

			// Descend StairB (600, 400 -> 800, 0)
			Char->SetActorLocation(FVector(600.0f, 0.0f, 492.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Test->TestTrue(TEXT("[2B3 L03] Enter StairB [S]"), Char->TryEnterWallStairwell(false));
			Phase = 3;
			return false;
		}

		if (Phase == 3)
		{
			if (Char->IsTraversingWallStairwell())
			{
				if (TicksInStep > 1300) { Test->AddError(TEXT("[2B3 L03] Timeout descending StairB")); return true; }
				return false;
			}
			APropertyBlock* TBarrier = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L03_T_03"));
			if (TBarrier && TBarrier->IsAlive())
			{
				if (Char->GetActorLocation().X < 960.0f)
				{
					Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
					if (TicksInStep > 1500) { Test->AddError(TEXT("[2B3 L03] Timeout walking to Barrier")); return true; }
					return false;
				}
				Manip->UpdateTargetingFromWorldRay(TBarrier->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
				Test->TestTrue(TEXT("[2B3 L03] E shatters L03_T_03 Barrier"), Manip->Interact());
				Test->TestFalse(TEXT("[2B3 L03] L03_T_03 destroyed"), TBarrier->IsAlive());
				Phase = 4;
				return false;
			}
			Phase = 4;
			return false;
		}

		// Phase 4: Walk across inherited-Blue L03_X_01 -> L03_Exit -> L_Level04
		if (LevelName == TEXT("L_Level04"))
		{
			return true;
		}
		Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
		if (TicksInStep > 2400)
		{
			Test->AddError(FString::Printf(TEXT("[2B3 L03] Timeout crossing X to L03_Exit (Level=%s, X=%.1f, Z=%.1f)"), *LevelName, Char->GetActorLocation().X, Char->GetActorLocation().Z));
			return true;
		}
		return false;
	}

	// Step 500: L04 verification — PropertyLocking (Blue lock retains after Red flip), inclined flight carry down to Timed plate, sprint return before 12s timeout -> L05
	if (StepAction == 500)
	{
		if (LevelName != TEXT("L_Level04") && Phase == 0)
		{
			if (TicksInStep > 180) { Test->AddError(FString::Printf(TEXT("[2B3 L04] Expected L_Level04, got %s"), *LevelName)); return true; }
			return false;
		}

		if (Phase == 0)
		{
			Test->TestEqual(TEXT("[2B3 L04] Inherited points == 9 (+1 from L03)"), RunSub->GetManipulationPoints(), 9);
			Test->TestEqual(TEXT("[2B3 L04] Inherited Group X == Blue"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Blue);
			Test->TestEqual(TEXT("[2B3 L04] Inherited Group Triangle == Red"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Red);
			Test->TestEqual(TEXT("[2B3 L04] Inherited Group Circle == Green"), RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Green);

			APropertyBlock* TBridge = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L04_T_Bridge"));
			AMechanicalGateActor* Gate = JamCampaignTestHelpers::FindAnyGate(World);
			Test->TestNotNull(TEXT("[2B3 L04] TBridge present"), TBridge);
			Test->TestNotNull(TEXT("[2B3 L04] ExitGate present"), Gate);
			if (Gate) { Test->TestFalse(TEXT("[2B3 L04] ExitGate initially closed"), Gate->IsPhysicallyOpenOrTraversable()); }

			Test->TestTrue(TEXT("[2B3 L04] Enter StairA (-1290,0)"), Char->TryEnterWallStairwell(true));
			Phase = 1;
			return false;
		}

		if (Phase == 1)
		{
			if (Char->IsTraversingWallStairwell())
			{
				if (TicksInStep > 600) { Test->AddError(TEXT("[2B3 L04] Timeout climbing StairA")); return true; }
				return false;
			}
			APropertyBlock* TBridge = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L04_T_Bridge"));
			APropertyBlock* TControl = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L04_T_Control"));
			APropertyBlock* TBarrier = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L04_T_Barrier"));
			if (!TBridge || !TControl || !TBarrier) { return true; }

			Char->SetActorLocation(FVector(-520.0f, 0.0f, 492.0f), false, nullptr, ETeleportType::TeleportPhysics);
			if (RunSub->IsTutorialModalActive()) { RunSub->DismissActiveTutorial(); }
			Manip->SelectProperty(EPuzzleProperty::Blue);
			Manip->UpdateTargetingFromWorldRay(FVector(-320.0f, 1000.0f, 350.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B3 L04] Turn Triangle -> Blue locks L04_T_Bridge (-1 pt)"), Manip->ConfirmManipulation());
			Test->TestTrue(TEXT("[2B3 L04] L04_T_Bridge is now permanently locked"), TBridge->IsPropertyLocked());
			Test->TestEqual(TEXT("[2B3 L04] L04_T_Bridge locked at Blue"), TBridge->GetLockedProperty(), EPuzzleProperty::Blue);

			// Cross to UpperRight, flip Triangle -> Red: Bridge MUST remain Blue!
			Char->SetActorLocation(FVector(850.0f, 0.0f, 492.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Manip->SelectProperty(EPuzzleProperty::Red);
			Manip->UpdateTargetingFromWorldRay(TControl->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B3 L04] Turn Triangle -> Red on L04_T_Control (-1 pt)"), Manip->ConfirmManipulation());
			Test->TestEqual(TEXT("[2B3 L04] Locked TBridge stayed Blue after Triangle->Red"), TBridge->GetCurrentProperty(), EPuzzleProperty::Blue);
			Test->TestEqual(TEXT("[2B3 L04] Unlocked TBarrier changed to Red"), TBarrier->GetCurrentProperty(), EPuzzleProperty::Red);
			Test->TestEqual(TEXT("[2B3 L04] Points == 7"), RunSub->GetManipulationPoints(), 7);

			// Descend StairB (600, 400 -> 750, 0)
			Char->SetActorLocation(FVector(600.0f, 0.0f, 492.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Test->TestTrue(TEXT("[2B3 L04] Descend StairB [S]"), Char->TryEnterWallStairwell(false));
			Phase = 2;
			return false;
		}

		if (Phase == 2)
		{
			if (Char->IsTraversingWallStairwell())
			{
				if (TicksInStep > 1000) { Test->AddError(TEXT("[2B3 L04] Timeout descending StairB")); return true; }
				return false;
			}
			APropertyBlock* TBarrier = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L04_T_Barrier"));
			if (TBarrier && TBarrier->IsAlive())
			{
				if (Char->GetActorLocation().X < 870.0f)
				{
					Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
					return false;
				}
				Manip->UpdateTargetingFromWorldRay(TBarrier->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
				Test->TestTrue(TEXT("[2B3 L04] E shatters L04_T_Barrier"), Manip->Interact());
				Test->TestFalse(TEXT("[2B3 L04] L04_T_Barrier destroyed"), TBarrier->IsAlive());
				Phase = 3;
				return false;
			}
			Phase = 3;
			return false;
		}

		if (Phase == 3)
		{
			// Physically walk UP all 3 inclined staircase flights (1680..2880, Z=0->600), jump OVER Green L04_C_Crate (2980) onto far right side (X >= 3065)
			if (Char->GetActorLocation().X >= 2820.0f && Char->GetActorLocation().X <= 2875.0f && Char->GetCharacterMovement()->IsMovingOnGround())
			{
				Char->Jump();
			}
			if (Char->GetActorLocation().X < 3065.0f || !Char->GetCharacterMovement()->IsMovingOnGround())
			{
				if (Char->GetActorLocation().X < 3120.0f)
				{
					Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				}
				if (TicksInStep > 2400)
				{
					Test->AddError(FString::Printf(TEXT("[2B3 L04] Timeout ascending Workshop stairs (Pos=%.1f, %.1f)"),
						Char->GetActorLocation().X, Char->GetActorLocation().Z));
					return true;
				}
				return false;
			}
			Test->TestTrue(TEXT("[2B3 L04] Reached Elevated Workshop Z=600 floor via continuous ramp (Z >= 680)"), Char->GetActorLocation().Z >= 680.0f);

			APropertyBlock* Crate = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L04_C_Crate"));
			APuzzlePressurePlate* TimedPlate = JamCampaignTestHelpers::FindPlateById(World, TEXT("L04_P_TIMED"));
			AMechanicalGateActor* Gate = JamCampaignTestHelpers::FindAnyGate(World);
			if (!Crate || !TimedPlate || !Gate) { return true; }

			// Grab Crate from right face (2980 + 50 + 42 + 10 = 3082) and pull/push -1500 cm down 3 flights to TimedPlate (1480)
			Char->SetActorLocation(FVector(3082.0f, 0.0f, 692.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			Test->TestTrue(TEXT("[2B3 L04] Grab Circle Crate in Workshop"), Manip->Interact());
			bool bMovedOk = true;
			for (int32 s = 0; s < 6; ++s)
			{
				bMovedOk = Manip->MovePlayerAndHeldBlockByDeltaX(-250.0f) && bMovedOk;
			}
			Test->TestTrue(TEXT("[2B3 L04] Carried Circle Crate 1500 cm down 3 inclined flights to TimedPlate"), bMovedOk);
			Manip->ReleaseHeldBlock();
			Test->TestTrue(TEXT("[2B3 L04] Crate landed near TimedPlate (X ~ 1480)"), FMath::Abs(Crate->GetActorLocation().X - 1480.0f) < 35.0f);
			Test->TestTrue(TEXT("[2B3 L04] TimedPlate activated & Gate opened"), TimedPlate->IsPlateActive() && Gate->IsPhysicallyOpenOrTraversable());

			// Start live return sprint from TimedPlate!
			SavedTimeSec = World->GetTimeSeconds();
			Char->SetActorLocation(FVector(1620.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
			Phase = 4;
			return false;
		}

		if (Phase == 4)
		{
			// Run left & jump over Crate at 1480 -> reach StairB bottom (750)
			if (Char->GetActorLocation().X <= 1590.0f && Char->GetActorLocation().X >= 1520.0f && Char->GetCharacterMovement()->IsMovingOnGround())
			{
				Char->Jump();
			}
			if (Char->GetActorLocation().X > 760.0f)
			{
				Char->AddMovementInput(FVector(-1.0f, 0.0f, 0.0f), 1.0f);
				if (TicksInStep > 2400) { Test->AddError(TEXT("[2B3 L04] Timeout returning to StairB")); return true; }
				return false;
			}
			Test->TestTrue(TEXT("[2B3 L04] Enter StairB [W] on timed return"), Char->TryEnterWallStairwell(true));
			Phase = 5;
			return false;
		}

		if (Phase == 5)
		{
			if (Char->IsTraversingWallStairwell())
			{
				if (TicksInStep > 2800) { Test->AddError(TEXT("[2B3 L04] Timeout climbing StairB on timed return")); return true; }
				return false;
			}
			if (LevelName == TEXT("L_Level05"))
			{
				Test->AddInfo(FString::Printf(TEXT("[2B3 L04] Timed gate sprint completed in %.2f s (< 12.0s budget)"),
					FMath::Max(0.0f, SavedTimeSec > 0.0f ? (World->GetTimeSeconds() - SavedTimeSec) : 0.0f)));
				return true;
			}
			Char->AddMovementInput(FVector(-1.0f, 0.0f, 0.0f), 1.0f);
			if (TicksInStep > 3600)
			{
				AMechanicalGateActor* Gate = JamCampaignTestHelpers::FindAnyGate(World);
				APuzzlePressurePlate* TimedPlate = JamCampaignTestHelpers::FindPlateById(World, TEXT("L04_P_TIMED"));
				Test->AddError(FString::Printf(TEXT("[2B3 L04] Timeout sprinting across bridge through Timed gate to Exit (Pos=%.1f, %.1f, TimedActive=%d, GateOpen=%d)"),
					Char->GetActorLocation().X, Char->GetActorLocation().Z,
					(TimedPlate && TimedPlate->IsPlateActive()) ? 1 : 0,
					(Gate && Gate->IsPhysicallyOpenOrTraversable()) ? 1 : 0));
				return true;
			}
			return false;
		}
	}

	// Step 600: L05 verification — Stair ramp carry + X->Green + Cross-group chain push + Real UE gravity drop to Hold B + Hold A + AND stairwell + Triangle->Blue -> Final Complete!
	if (StepAction == 600)
	{
		if (LevelName != TEXT("L_Level05") && Phase == 0)
		{
			if (TicksInStep > 180) { Test->AddError(FString::Printf(TEXT("[2B3 L05] Expected L_Level05, got %s"), *LevelName)); return true; }
			return false;
		}

		if (Phase == 0)
		{
			Test->TestEqual(TEXT("[2B3 L05] Inherited points == 8 (+1 from L04)"), RunSub->GetManipulationPoints(), 8);
			Test->TestEqual(TEXT("[2B3 L05] Inherited X == Blue"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Blue);
			Test->TestEqual(TEXT("[2B3 L05] Inherited Triangle == Red"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Red);
			Test->TestEqual(TEXT("[2B3 L05] Inherited Circle == Green"), RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Green);

			APropertyBlock* CrateC = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L05_C_01"));
			APropertyBlock* BlockX = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L05_X_01"));
			AWallStairwellActor* StairA = JamCampaignTestHelpers::FindAnyStairwell(World);
			for (TActorIterator<ARoomExitActor> It(World); It; ++It)
			{
				It->NextMapName = NAME_None;
			}
			Test->TestNotNull(TEXT("[2B3 L05] CrateC present"), CrateC);
			Test->TestNotNull(TEXT("[2B3 L05] BlockX present"), BlockX);
			Test->TestNotNull(TEXT("[2B3 L05] StairA present"), StairA);
			if (!CrateC || !BlockX || !StairA) { return true; }

			Test->TestFalse(TEXT("[2B3 L05] AND Stairwell initially locked"), StairA->IsStairwellAvailable());

			// Grab inherited Green CrateC (-2900) and push up 2 inclined flights (-2600..-1800) to -1650 (Z=450)
			Char->SetActorLocation(FVector(-3004.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			Test->TestTrue(TEXT("[2B3 L05] Grab Green CrateC"), Manip->Interact());
			bool bUpOk = true;
			for (int32 s = 0; s < 5; ++s)
			{
				bUpOk = Manip->MovePlayerAndHeldBlockByDeltaX(250.0f) && bUpOk;
			}
			Test->TestTrue(TEXT("[2B3 L05] Carried CrateC up 2 inclined flights onto Z=400 gallery"), bUpOk);
			Manip->ReleaseHeldBlock();
			Test->TestTrue(TEXT("[2B3 L05] CrateC landed cleanly on Z=400 gallery (Z ~ 450)"), CrateC->GetActorLocation().Z >= 445.0f && CrateC->GetActorLocation().X > -1700.0f);

			// Aim BlockX (-500, 450) and turn X -> Green (-1 pt -> 7)
			Char->SetActorLocation(FVector(-700.0f, 0.0f, 492.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Manip->SelectProperty(EPuzzleProperty::Green);
			Manip->UpdateTargetingFromWorldRay(BlockX->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B3 L05] Turn X -> Green (-1 pt)"), Manip->ConfirmManipulation());
			Test->TestEqual(TEXT("[2B3 L05] Points == 7"), RunSub->GetManipulationPoints(), 7);

			// Real cross-group chain push! Place CrateC on left of BlockX (-620) and push right so CrateC pushes BlockX over X=0 cliff edge!
			// First bring CrateC behind BlockX (-620), then push both right so BlockX passes X=+55 (gravity drops it 400 cm into CatchWall -> Hold B!) and CrateC rests at Hold A (-90)!
			Char->SetActorLocation(FVector(CrateC->GetActorLocation().X - 102.0f, 0.0f, 492.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			Test->TestTrue(TEXT("[2B3 L05] Re-grab CrateC for chain push"), Manip->Interact());
			Manip->MovePlayerAndHeldBlockByDeltaX((-620.0f) - CrateC->GetActorLocation().X);
			Manip->MovePlayerAndHeldBlockByDeltaX(250.0f);
			Manip->MovePlayerAndHeldBlockByDeltaX(250.0f);
			Manip->MovePlayerAndHeldBlockByDeltaX(80.0f); // CrateC -> ~ -40 (right face +10, BlockX pushed to ~ +60 -> clears Gallery edge X=0!)
			Manip->MovePlayerAndHeldBlockByDeltaX(-50.0f); // Pull CrateC cleanly to center Hold A (~ -90)
			Manip->ReleaseHeldBlock();

			SavedTimeSec = 0.0f;
			Phase = 1;
			return false;
		}

		if (Phase == 1)
		{
			SavedTimeSec += 1.0f;
			if (SavedTimeSec < 90.0f)
			{
				return false; // Wait ~1.5s real PIE physics ticks for BlockX to freefall 400 cm into Hold B!
			}

			APropertyBlock* BlockX = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L05_X_01"));
			APuzzlePressurePlate* HoldA = JamCampaignTestHelpers::FindPlateById(World, TEXT("L05_P_HOLDA"));
			APuzzlePressurePlate* HoldB = JamCampaignTestHelpers::FindPlateById(World, TEXT("L05_P_HOLDB"));
			AWallStairwellActor* StairA = JamCampaignTestHelpers::FindAnyStairwell(World);
			for (TActorIterator<ARoomExitActor> It(World); It; ++It)
			{
				It->NextMapName = NAME_None;
			}
			if (!BlockX || !HoldA || !HoldB || !StairA) { return true; }

			Test->AddInfo(FString::Printf(TEXT("[2B3 L05 GravityDrop] BlockX final=(%.1f, %.1f) HoldA=%d HoldB=%d Stair=%d"),
				BlockX->GetActorLocation().X, BlockX->GetActorLocation().Z,
				HoldA->IsPlateActive() ? 1 : 0, HoldB->IsPlateActive() ? 1 : 0, StairA->IsStairwellAvailable() ? 1 : 0));

			Test->TestTrue(TEXT("[2B3 L05] Dropped BlockX settled on Z=0 LowerReceiver (Z < 65)"), BlockX->GetActorLocation().Z < 65.0f && BlockX->GetActorLocation().X > 0.0f);
			Test->TestTrue(TEXT("[2B3 L05] HoldA active under CrateC"), HoldA->IsPlateActive());
			Test->TestTrue(TEXT("[2B3 L05] HoldB active under fallen BlockX"), HoldB->IsPlateActive());
			Test->TestTrue(TEXT("[2B3 L05] AND gate unlocked WallStairwell_A"), StairA->IsStairwellAvailable());

			Char->SetActorLocation(FVector(-1450.0f, 0.0f, 492.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Test->TestTrue(TEXT("[2B3 L05] Enter Stairwell [W] to UpperFinal"), Char->TryEnterWallStairwell(true));
			Phase = 2;
			return false;
		}

		if (Phase == 2)
		{
			if (Char->IsTraversingWallStairwell())
			{
				if (TicksInStep > 600) { Test->AddError(TEXT("[2B3 L05] Timeout climbing vertical Stairwell")); return true; }
				return false;
			}
			Test->TestTrue(TEXT("[2B3 L05] Emerged on UpperFinal Z=800 (Z >= 860)"), Char->GetActorLocation().Z >= 860.0f);

			APropertyBlock* TBridge = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L05_T_01"));
			if (!TBridge) { return true; }
			Char->SetActorLocation(FVector(-850.0f, 0.0f, 892.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Manip->SelectProperty(EPuzzleProperty::Blue);
			Manip->UpdateTargetingFromWorldRay(FVector(-720.0f, 1000.0f, 750.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B3 L05] Turn Triangle -> Blue (-1 pt -> 6)"), Manip->ConfirmManipulation());
			Phase = 3;
			return false;
		}

		if (Phase == 3)
		{
			if (RunSub->GetRoomLifecycleState() == ERoomLifecycleState::CampaignCompleted)
			{
				Test->TestEqual(TEXT("[2B3 L05] Final X == Green"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Green);
				Test->TestEqual(TEXT("[2B3 L05] Final Triangle == Blue"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Blue);
				Test->TestEqual(TEXT("[2B3 L05] Final Circle == Green"), RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Green);
				Test->TestEqual(TEXT("[2B3 L05] Final Balance == 7 pts (+1 reward)"), RunSub->GetManipulationPoints(), 7);
				return true;
			}
			Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
			Test->TestTrue(TEXT("[2B3 L05] Supported crossing final Z=800 bridge (Z >= 865)"), Char->GetActorLocation().Z >= 865.0f);
			if (TicksInStep > 1600)
			{
				Test->AddError(FString::Printf(TEXT("[2B3 L05] Timeout reaching L05_Exit (Pos=%.1f, %.1f)"), Char->GetActorLocation().X, Char->GetActorLocation().Z));
				return true;
			}
			return false;
		}
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint2B3CampaignFlowVerificationTest,
	"JamStarter.Sprint2B.L03ToL05_AdvancedFlowVerification",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint2B3CampaignFlowVerificationTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_Level03"));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint2B3CampaignCommand(this, 400));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint2B3CampaignCommand(this, 500));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint2B3CampaignCommand(this, 600));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

// =============================================================================
// Sprint 2B.4 L06->L07 Dual-Route Verification (Stacking + Retry + Property Locking)
// =============================================================================

DEFINE_LATENT_AUTOMATION_COMMAND_TWO_PARAMETER(FVerifySprint2B4CampaignCommand, FAutomationTestBase*, Test, int32, StepAction);

bool FVerifySprint2B4CampaignCommand::Update()
{
	static int32 Phase = 0;
	static int32 TicksInStep = 0;
	static int32 LastStepAction = -1;
	static bool bJumped = false;
	static int32 WaitTicks = 0;
	static double StepStartSec = -1.0;
	static double WaitStartSec = -1.0;
	static double SimWaitSec = 0.0;

	if (LastStepAction != StepAction)
	{
		LastStepAction = StepAction;
		Phase = 0;
		TicksInStep = 0;
		bJumped = false;
		WaitTicks = 0;
		StepStartSec = FPlatformTime::Seconds();
		WaitStartSec = StepStartSec;
		SimWaitSec = 0.0;
	}
	if (StepStartSec < 0.0)
	{
		StepStartSec = FPlatformTime::Seconds();
		WaitStartSec = StepStartSec;
	}
	++TicksInStep;
	const double StepElapsed = FPlatformTime::Seconds() - StepStartSec;

	UWorld* World = JamCampaignTestHelpers::FindActiveGameWorld();
	if (!World)
	{
		if (StepElapsed > 12.0) { Test->AddError(FString::Printf(TEXT("[2B4 Step %d] Timeout waiting for World"), StepAction)); return true; }
		return false;
	}

	UGameInstance* GI = World->GetGameInstance();
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
	AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;

	if (!RunSub || !RoomMgr || !Char || !Manip || RoomMgr->GetRegisteredBlockCount() < 1)
	{
		if (StepElapsed > 12.0) { Test->AddError(FString::Printf(TEXT("[2B4 Step %d] Timeout waiting for level actors"), StepAction)); return true; }
		return false;
	}
	if (RunSub->IsTutorialModalActive()) { RunSub->DismissActiveTutorial(); }

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);

	// Step 700: L06 Optimized Stack (0 cost) -> Retry -> L06 Direct (2 cost) -> Transition to L_Level07
	if (StepAction == 700)
	{
		if (Phase == 0)
		{
			RunSub->ConfigureCampaignRooms(JamCampaignTestHelpers::BuildSprint2B4CampaignEntries());
			RunSub->ResetRunState();
			RunSub->SetRequireConfirmationToAdvance(false);
			RunSub->DebugSetGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Green);
			RunSub->DebugSetGroupProperty(EPuzzleGroup::Triangle, EPuzzleProperty::Blue);
			RunSub->DebugSetGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Green);
			RunSub->DebugSetManipulationPoints(7);
			RunSub->NotifyRoomEntered(RoomMgr, FName(TEXT("L_Level06")), RoomMgr->RoomId, RoomMgr->RoomDisplayName, RoomMgr->RoomObjective);
			if (RunSub->IsTutorialModalActive()) { RunSub->DismissActiveTutorial(); }

			AWallStairwellActor* DirectStair = JamCampaignTestHelpers::FindStairwellNearBottomX(World, 1900.0f);
			Test->TestNotNull(TEXT("[2B4 L06] Direct stairwell present"), DirectStair);
			if (DirectStair)
			{
				Test->TestFalse(TEXT("[2B4 L06] Direct stairwell initially locked (L06_T_Act starts Blue)"), DirectStair->IsStairwellAvailable());
			}

			// Anti-shortcut check: single StoneStep (-460, Z=100) cannot jump to ExitTerrace (-300, Z=300)
			Char->SetActorLocation(FVector(-460.0f, 0.0f, 192.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			Char->Jump();
			WaitTicks = 0;
			SimWaitSec = 0.0;
			WaitStartSec = FPlatformTime::Seconds();
			Phase = 1;
			return false;
		}

		if (Phase == 1)
		{
			++WaitTicks;
			SimWaitSec += FMath::Clamp(World->GetDeltaSeconds(), 0.001f, 0.1f);
			Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
			Test->TestTrue(TEXT("[2B4 L06] StoneStep alone cannot reach Z=300 ExitTerrace"), Char->GetActorLocation().Z < 350.0f);
			if (SimWaitSec < 1.0) { return false; }

			// Execute Optimized Stack Route (Cost = 0): position Circle left side, push off Workshop edge onto X (-1700)
			Char->StopJumping();
			Char->GetCharacterMovement()->StopMovementImmediately();
			Char->SetActorLocation(FVector(-2144.0f, 0.0f, 292.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			Test->TestTrue(TEXT("[2B4 L06] Grab Green Circle Rider on Workshop"), Manip->Interact());
			Manip->MovePlayerAndHeldBlockByDeltaX(250.0f);
			Manip->MovePlayerAndHeldBlockByDeltaX(50.0f);
			Manip->ReleaseHeldBlock();

			WaitTicks = 0;
			SimWaitSec = 0.0;
			WaitStartSec = FPlatformTime::Seconds();
			Phase = 2;
			return false;
		}

		if (Phase == 2)
		{
			++WaitTicks;
			SimWaitSec += FMath::Clamp(World->GetDeltaSeconds(), 0.001f, 0.1f);
			if (SimWaitSec < 1.4) { return false; } // Wait for gravity drop stack (~100 cm fall)

			APropertyBlock* BaseX = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L06_X_StackBase"));
			APropertyBlock* RiderC = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L06_C_Rider"));
			Test->TestNotNull(TEXT("[2B4 L06] BaseX present"), BaseX);
			Test->TestNotNull(TEXT("[2B4 L06] RiderC present"), RiderC);
			if (!BaseX || !RiderC) { return true; }

			Test->AddInfo(FString::Printf(TEXT("[2B4 L06 DropStack] BaseX=(%.1f, %.1f) RiderC=(%.1f, %.1f)"),
				BaseX->GetActorLocation().X, BaseX->GetActorLocation().Z, RiderC->GetActorLocation().X, RiderC->GetActorLocation().Z));
			Test->TestTrue(TEXT("[2B4 L06] RiderC landed stacked atop BaseX (Z ~ 150)"),
				RiderC->GetActorLocation().Z >= 145.0f && FMath::Abs(RiderC->GetActorLocation().X - BaseX->GetActorLocation().X) < 35.0f);

			// Grab BaseX from right side (-1556) and pull entire 2-cube stack +950 cm to -750 (leaving clearance left of StoneStep -540)
			Char->StopJumping();
			Char->GetCharacterMovement()->StopMovementImmediately();
			Char->SetActorLocation(FVector(BaseX->GetActorLocation().X + 144.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			Test->TestTrue(TEXT("[2B4 L06] Grab BaseX right face to pull stack"), Manip->Interact());
			for (int32 s = 0; s < 3; ++s)
			{
				Test->TestTrue(TEXT("[2B4 L06] Pull stack chunk +250 cm"), Manip->MovePlayerAndHeldBlockByDeltaX(250.0f));
			}
			Test->TestTrue(TEXT("[2B4 L06] Pull stack final +200 cm"), Manip->MovePlayerAndHeldBlockByDeltaX(200.0f));
			Manip->ReleaseHeldBlock();

			Test->AddInfo(FString::Printf(TEXT("[2B4 L06 PullStack] BaseX=(%.1f, %.1f) RiderC=(%.1f, %.1f)"),
				BaseX->GetActorLocation().X, BaseX->GetActorLocation().Z, RiderC->GetActorLocation().X, RiderC->GetActorLocation().Z));
			Test->TestTrue(TEXT("[2B4 L06] Stacked RiderC rode cleanly with pulled BaseX near X=-750"),
				FMath::Abs(BaseX->GetActorLocation().X + 750.0f) < 35.0f && FMath::Abs(RiderC->GetActorLocation().X - BaseX->GetActorLocation().X) < 35.0f && RiderC->GetActorLocation().Z >= 145.0f);

			// Physical jump test: StoneStep (-435, Z=192) -> jump left early at -485 onto Stack (-750, Z=200 top)
			Char->StopJumping();
			Char->GetCharacterMovement()->StopMovementImmediately();
			Char->SetActorLocation(FVector(-435.0f, 0.0f, 192.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			bJumped = false;
			WaitTicks = 0;
			WaitStartSec = FPlatformTime::Seconds();
			Phase = 3;
			return false;
		}

		if (Phase == 3)
		{
			++WaitTicks;
			if (!bJumped || Char->GetActorLocation().X > -735.0f)
			{
				Char->AddMovementInput(FVector(-1.0f, 0.0f, 0.0f), 1.0f);
			}
			if (!bJumped && Char->GetActorLocation().X <= -480.0f && Char->GetCharacterMovement()->IsMovingOnGround())
			{
				Char->Jump();
				bJumped = true;
			}
			if (bJumped && Char->GetCharacterMovement()->IsMovingOnGround() && Char->GetActorLocation().Z >= 285.0f && Char->GetActorLocation().X <= -650.0f)
			{
				// Now jump right across gap from Stack (-820, Z=292) onto ExitTerrace (-300, Z=300 top)!
				Char->StopJumping();
				Char->GetCharacterMovement()->StopMovementImmediately();
				Char->SetActorLocation(FVector(-820.0f, 0.0f, 292.0f), false, nullptr, ETeleportType::TeleportPhysics);
				Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
				bJumped = false;
				WaitTicks = 0;
				WaitStartSec = FPlatformTime::Seconds();
				Phase = 4;
				return false;
			}
			if ((FPlatformTime::Seconds() - WaitStartSec) > 8.0)
			{
				Test->AddError(FString::Printf(TEXT("[2B4 L06] Timeout jumping StoneStep -> Stack (Pos=%.1f, %.1f)"), Char->GetActorLocation().X, Char->GetActorLocation().Z));
				return true;
			}
			return false;
		}

		if (Phase == 4)
		{
			++WaitTicks;
			Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
			if (!bJumped && Char->GetActorLocation().X >= -675.0f)
			{
				Char->Jump();
				bJumped = true;
			}
			if (bJumped && Char->GetCharacterMovement()->IsMovingOnGround() && Char->GetActorLocation().Z >= 385.0f && Char->GetActorLocation().X >= -300.0f)
			{
				Test->TestEqual(TEXT("[2B4 L06 Optimized] Zero cost exit terrace reach preserves 7 pts"), RunSub->GetManipulationPoints(), 7);

				// Retry in-place and run L06 Direct Route (Cost = 2 -> Exit 6 pts -> L_Level07)!
				Test->TestTrue(TEXT("[2B4 L06] Retry restores room before Direct route"), RunSub->RequestRetryCurrentRoom());
				WaitTicks = 0;
				WaitStartSec = FPlatformTime::Seconds();
				Phase = 5;
				return false;
			}
			if ((FPlatformTime::Seconds() - WaitStartSec) > 8.0)
			{
				Test->AddError(FString::Printf(TEXT("[2B4 L06] Timeout jumping Stack -> ExitTerrace (Pos=%.1f, %.1f)"), Char->GetActorLocation().X, Char->GetActorLocation().Z));
				return true;
			}
			return false;
		}

		if (Phase == 5)
		{
			APropertyBlock* BarrierT = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L06_T_Barrier"));
			APropertyBlock* ActT = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L06_T_Act"));
			APuzzlePressurePlate* HoldP = JamCampaignTestHelpers::FindPlateById(World, TEXT("L06_P_HOLD"));
			AWallStairwellActor* DirectStair = JamCampaignTestHelpers::FindStairwellNearBottomX(World, 1900.0f);
			APropertyBlock* BaseX = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L06_X_StackBase"));
			APropertyBlock* RiderC = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L06_C_Rider"));
			if (!BarrierT || !ActT || !HoldP || !DirectStair || !BaseX || !RiderC) { return true; }

			Test->TestTrue(TEXT("[2B4 L06 Retry] RiderC restored onto Workshop"), RiderC->GetActorLocation().Z >= 245.0f);
			Test->TestTrue(TEXT("[2B4 L06 Retry] BaseX restored to -1700"), FMath::Abs(BaseX->GetActorLocation().X + 1700.0f) < 10.0f);
			Test->TestEqual(TEXT("[2B4 L06 Retry] Balance restored to 7 pts"), RunSub->GetManipulationPoints(), 7);

			// Stand left of L06_T_Barrier (1200, 92) -> Triangle -> Red (-1 pt -> 6) -> Break BarrierT
			Char->SetActorLocation(FVector(1200.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Manip->SelectProperty(EPuzzleProperty::Red);
			Manip->UpdateTargetingFromWorldRay(BarrierT->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B4 L06 Direct] Turn Triangle -> Red (-1 pt)"), Manip->ConfirmManipulation());
			Test->TestTrue(TEXT("[2B4 L06 Direct] Break T_Barrier [E]"), Manip->Interact());
			Test->TestFalse(TEXT("[2B4 L06 Direct] T_Barrier destroyed"), BarrierT->IsAlive());
			Test->TestFalse(TEXT("[2B4 L06 Direct] Hold still inactive while T_Act is Red"), HoldP->IsPlateActive());

			// Cross destroyed pocket to L06_T_Act (2080, 92) -> Triangle -> Green (-1 pt -> 5) -> Hold auto-activates Direct Stairwell!
			Char->SetActorLocation(FVector(2080.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Manip->SelectProperty(EPuzzleProperty::Green);
			Manip->UpdateTargetingFromWorldRay(ActT->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B4 L06 Direct] Turn Triangle -> Green (-1 pt)"), Manip->ConfirmManipulation());
			Test->TestTrue(TEXT("[2B4 L06 Direct] P_HOLD auto-activated under stationary T_Act"), HoldP->IsPlateActive());
			Test->TestTrue(TEXT("[2B4 L06 Direct] Direct stairwell unlocked"), DirectStair->IsStairwellAvailable());

			Char->SetActorLocation(FVector(1900.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Test->TestTrue(TEXT("[2B4 L06 Direct] Enter Direct stairwell [W]"), Char->TryEnterWallStairwell(true));
			Phase = 6;
			return false;
		}

		if (Phase == 6)
		{
			if (Char->IsTraversingWallStairwell())
			{
				if (StepElapsed > 25.0) { Test->AddError(TEXT("[2B4 L06 Direct] Timeout climbing Direct stairwell")); return true; }
				return false;
			}
			if (LevelName == TEXT("L_Level07"))
			{
				return true;
			}
			Char->AddMovementInput(FVector(-1.0f, 0.0f, 0.0f), 1.0f);
			if (StepElapsed > 35.0)
			{
				Test->AddError(FString::Printf(TEXT("[2B4 L06 Direct] Timeout reaching L06_Exit (Pos=%.1f, %.1f)"), Char->GetActorLocation().X, Char->GetActorLocation().Z));
				return true;
			}
			return false;
		}
	}

	// Step 800: L07 Dual-Route verification (Direct Cost 3 + Retry + Optimized Blue-Lock Cost 2 -> Final Clear)
	if (StepAction == 800)
	{
		if (LevelName != TEXT("L_Level07") && Phase == 0)
		{
			if (StepElapsed > 15.0) { Test->AddError(FString::Printf(TEXT("[2B4 L07] Expected L_Level07, got %s"), *LevelName)); return true; }
			return false;
		}

		if (Phase == 0)
		{
			Test->TestEqual(TEXT("[2B4 L07] Inherited points == 6 (7 - 2 + 1 reward)"), RunSub->GetManipulationPoints(), 6);
			Test->TestEqual(TEXT("[2B4 L07] Inherited X == Green"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Green);
			Test->TestEqual(TEXT("[2B4 L07] Inherited Triangle == Green"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Green);
			Test->TestEqual(TEXT("[2B4 L07] Inherited Circle == Green"), RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Green);

			++WaitTicks;
			SimWaitSec += FMath::Clamp(World->GetDeltaSeconds(), 0.001f, 0.1f);
			if (SimWaitSec < 0.45) { return false; } // Verify initial Green bridge stays supported on shoulders cleanly

			APropertyBlock* XBridge = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L07_X_02"));
			APropertyBlock* XBarrier = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L07_X_01"));
			APropertyBlock* CBarrier = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L07_C_01"));
			APropertyBlock* CrateC = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L07_C_02"));
			APuzzlePressurePlate* HoldB = JamCampaignTestHelpers::FindPlateById(World, TEXT("L07_P_HOLD"));
			AWallStairwellActor* StairB = JamCampaignTestHelpers::FindStairwellNearBottomX(World, -200.0f);
			Test->TestNotNull(TEXT("[2B4 L07] XBridge present"), XBridge);
			Test->TestNotNull(TEXT("[2B4 L07] XBarrier present"), XBarrier);
			Test->TestNotNull(TEXT("[2B4 L07] CBarrier present"), CBarrier);
			Test->TestNotNull(TEXT("[2B4 L07] CrateC present"), CrateC);
			Test->TestNotNull(TEXT("[2B4 L07] HoldB present"), HoldB);
			Test->TestNotNull(TEXT("[2B4 L07] StairB present"), StairB);
			if (!XBridge || !XBarrier || !CBarrier || !CrateC || !HoldB || !StairB) { return true; }

			Test->TestTrue(TEXT("[2B4 L07] Initial Green XBridge stayed supported on shoulders"),
				XBridge->GetActorLocation().Z >= 385.0f && !XBridge->IsPropertyLocked());
			Test->TestFalse(TEXT("[2B4 L07] StairB initially locked"), StairB->IsStairwellAvailable());

			// Direct Recovery Route (Cost = 3): X->Red (locks bridge Red!), break X_01, Circle->Red, break C_01, Circle->Green, push C_02 -> Hold (-370) -> Stair B
			Char->SetActorLocation(FVector(-2550.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Manip->SelectProperty(EPuzzleProperty::Red);
			Manip->UpdateTargetingFromWorldRay(XBarrier->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B4 L07 Direct] Turn X -> Red (-1 pt -> 5)"), Manip->ConfirmManipulation());
			Test->TestTrue(TEXT("[2B4 L07 Direct] Bridge locked Red permanently!"),
				XBridge->IsPropertyLocked() && XBridge->GetCurrentProperty() == EPuzzleProperty::Red);
			Test->TestTrue(TEXT("[2B4 L07 Direct] Break X_01 [E]"), Manip->Interact());
			Test->TestFalse(TEXT("[2B4 L07 Direct] X_01 destroyed"), XBarrier->IsAlive());

			// Cross pocket to C_01 -> Circle -> Red (-1 pt -> 4), break C_01
			Char->SetActorLocation(FVector(-1350.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Manip->SelectProperty(EPuzzleProperty::Red);
			Manip->UpdateTargetingFromWorldRay(CBarrier->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B4 L07 Direct] Turn Circle -> Red (-1 pt -> 4)"), Manip->ConfirmManipulation());
			Test->TestTrue(TEXT("[2B4 L07 Direct] Break C_01 [E]"), Manip->Interact());

			// Cross to C_02 (-1020) -> Circle -> Green (-1 pt -> 3) -> Grab C_02 -> Push +530 onto L07_P_HOLD (-370)
			Char->SetActorLocation(FVector(-1020.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Manip->SelectProperty(EPuzzleProperty::Green);
			Manip->UpdateTargetingFromWorldRay(CrateC->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B4 L07 Direct] Turn Circle -> Green (-1 pt -> 3)"), Manip->ConfirmManipulation());
			Char->SetActorLocation(FVector(-994.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			Test->TestTrue(TEXT("[2B4 L07 Direct] Grab CrateC"), Manip->Interact());
			Manip->MovePlayerAndHeldBlockByDeltaX(250.0f);
			Manip->MovePlayerAndHeldBlockByDeltaX(250.0f);
			Manip->MovePlayerAndHeldBlockByDeltaX(30.0f);
			Manip->ReleaseHeldBlock();

			Test->TestTrue(TEXT("[2B4 L07 Direct] HoldB active under CrateC"), HoldB->IsPlateActive());
			Test->TestTrue(TEXT("[2B4 L07 Direct] StairB unlocked"), StairB->IsStairwellAvailable());

			// Jump over CrateC (-370) under L07_X_02 (Z=340) from running start (-560) to reach StairB (-200)!
			Char->SetActorLocation(FVector(-560.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			bJumped = false;
			WaitTicks = 0;
			WaitStartSec = FPlatformTime::Seconds();
			Phase = 1;
			return false;
		}

		if (Phase == 1)
		{
			++WaitTicks;
			Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
			if (!bJumped && Char->GetActorLocation().X >= -495.0f)
			{
				Char->Jump();
				bJumped = true;
			}
			if (bJumped && Char->GetCharacterMovement()->IsMovingOnGround() && Char->GetActorLocation().X >= -250.0f)
			{
				Char->SetActorLocation(FVector(-200.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
				Test->TestTrue(TEXT("[2B4 L07 Direct] Enter StairB [W]"), Char->TryEnterWallStairwell(true));
				WaitTicks = 0;
				WaitStartSec = FPlatformTime::Seconds();
				Phase = 2;
				return false;
			}
			if ((FPlatformTime::Seconds() - WaitStartSec) > 8.0)
			{
				Test->AddError(FString::Printf(TEXT("[2B4 L07 Direct] Timeout jumping over C_02 under bridge (Pos=%.1f, %.1f)"), Char->GetActorLocation().X, Char->GetActorLocation().Z));
				return true;
			}
			return false;
		}

		if (Phase == 2)
		{
			if (Char->IsTraversingWallStairwell())
			{
				if (StepElapsed > 25.0) { Test->AddError(TEXT("[2B4 L07 Direct] Timeout climbing StairB")); return true; }
				return false;
			}
			Test->TestTrue(TEXT("[2B4 L07 Direct] Emerged on UpperRight Z=440 (Z >= 510)"), Char->GetActorLocation().Z >= 510.0f);
			Test->TestEqual(TEXT("[2B4 L07 Direct] Points == 3 after Direct Recovery"), RunSub->GetManipulationPoints(), 3);

			// Retry L_Level07 to verify lock reset & run Optimized Blue-Lock Route (Cost = 2 -> Exit 4 pts)!
			Test->TestTrue(TEXT("[2B4 L07] Retry resets lock and balance"), RunSub->RequestRetryCurrentRoom());
			Phase = 3;
			return false;
		}

		if (Phase == 3)
		{
			APropertyBlock* XBridge = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L07_X_02"));
			APropertyBlock* XBarrier = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L07_X_01"));
			AWallStairwellActor* StairA = JamCampaignTestHelpers::FindStairwellNearBottomX(World, -1950.0f);
			if (!XBridge || !XBarrier || !StairA) { return true; }

			Test->TestEqual(TEXT("[2B4 L07 Retry] Points restored to 6"), RunSub->GetManipulationPoints(), 6);
			Test->TestFalse(TEXT("[2B4 L07 Retry] XBridge lock cleared on retry"), XBridge->IsPropertyLocked());
			Test->TestEqual(TEXT("[2B4 L07 Retry] XBridge restored to Green"), XBridge->GetCurrentProperty(), EPuzzleProperty::Green);
			Test->TestTrue(TEXT("[2B4 L07 Retry] XBarrier restored alive"), XBarrier->IsAlive());

			// Optimized Blue-Lock Route (Cost = 2): X -> Blue (locks XBridge Blue!), then X -> Red (breaks X_01, XBridge stays Blue!)
			Char->SetActorLocation(FVector(-2550.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Manip->SelectProperty(EPuzzleProperty::Blue);
			Manip->UpdateTargetingFromWorldRay(XBarrier->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B4 L07 Optimized] Turn X -> Blue (-1 pt -> 5)"), Manip->ConfirmManipulation());
			Test->TestTrue(TEXT("[2B4 L07 Optimized] Remote XBridge locked Blue!"),
				XBridge->IsPropertyLocked() && XBridge->GetCurrentProperty() == EPuzzleProperty::Blue);

			Manip->SelectProperty(EPuzzleProperty::Red);
			Manip->UpdateTargetingFromWorldRay(XBarrier->GetActorLocation() + FVector(0.0f, 1000.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("[2B4 L07 Optimized] Turn X -> Red (-1 pt -> 4)"), Manip->ConfirmManipulation());
			Test->TestEqual(TEXT("[2B4 L07 Optimized] Locked XBridge stayed Blue while X became Red!"),
				XBridge->GetCurrentProperty(), EPuzzleProperty::Blue);
			Test->TestTrue(TEXT("[2B4 L07 Optimized] Break X_01 [E]"), Manip->Interact());

			Char->SetActorLocation(FVector(-1950.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Test->TestTrue(TEXT("[2B4 L07 Optimized] Enter StairA [W]"), Char->TryEnterWallStairwell(true));
			Phase = 4;
			return false;
		}

		if (Phase == 4)
		{
			if (Char->IsTraversingWallStairwell())
			{
				if (StepElapsed > 30.0) { Test->AddError(TEXT("[2B4 L07 Optimized] Timeout climbing StairA")); return true; }
				return false;
			}
			Test->TestTrue(TEXT("[2B4 L07 Optimized] Emerged on UpperLeft Z=440 (Z >= 510)"), Char->GetActorLocation().Z >= 510.0f);
			Char->SetActorLocation(FVector(-620.0f, 0.0f, 532.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
			Phase = 5;
			return false;
		}

		if (Phase == 5)
		{
			if (RunSub->GetRoomLifecycleState() == ERoomLifecycleState::CampaignCompleted)
			{
				Test->TestEqual(TEXT("[2B4 L07 Final] Points == 4 (6 - 2 + 0)"), RunSub->GetManipulationPoints(), 4);
				Test->TestEqual(TEXT("[2B4 L07 Final] X == Red"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Red);
				Test->TestEqual(TEXT("[2B4 L07 Final] Triangle == Green"), RunSub->GetGroupProperty(EPuzzleGroup::Triangle), EPuzzleProperty::Green);
				Test->TestEqual(TEXT("[2B4 L07 Final] Circle == Green"), RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Green);
				return true;
			}
			Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
			Test->TestTrue(TEXT("[2B4 L07 Final] Supported crossing locked Blue XBridge (Z >= 515)"), Char->GetActorLocation().Z >= 515.0f);
			if (StepElapsed > 40.0)
			{
				Test->AddError(FString::Printf(TEXT("[2B4 L07 Final] Timeout crossing Blue XBridge to L07_Exit (Pos=%.1f, %.1f)"),
					Char->GetActorLocation().X, Char->GetActorLocation().Z));
				return true;
			}
			return false;
		}
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint2B4CampaignFlowVerificationTest,
	"JamStarter.Sprint2B.L06ToL07_DualRouteVerification",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint2B4CampaignFlowVerificationTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_Level06"));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint2B4CampaignCommand(this, 700));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifySprint2B4CampaignCommand(this, 800));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

#endif // WITH_AUTOMATION_TESTS
