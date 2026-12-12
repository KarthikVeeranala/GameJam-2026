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
		: Test(InTest), StepAction(InStepAction), TicksInStep(0), bFlagA(false), bFlagB(false)
	{
	}

	virtual bool Update() override;

private:
	FAutomationTestBase* Test;
	int32 StepAction;
	int32 TicksInStep;
	bool bFlagA;
	bool bFlagB;
};

bool FVerifySprint2B2CampaignCommand::Update()
{
	++TicksInStep;

	UWorld* World = JamCampaignTestHelpers::FindActiveGameWorld();
	if (!World)
	{
		if (TicksInStep > 120)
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
		if (TicksInStep > 120)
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
			if (TicksInStep > 120) { Test->AddError(TEXT("[2B2 L00] Walk timeout")); return true; }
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
		if (TicksInStep > 360)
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
			if (TicksInStep > 180) { Test->AddError(FString::Printf(TEXT("[2B2 L01] Wrong map '%s'"), *LevelName)); return true; }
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
				if (TicksInStep > 120) { Test->AddError(TEXT("[2B2 L01] Timeout approaching BarrierA")); return true; }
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
				if (TicksInStep > 180) { Test->AddError(TEXT("[2B2 L01] Timeout walking to WallStairwell")); return true; }
				return false;
			}
			Test->TestTrue(TEXT("[2B2 L01] Enter WallStairwell [W]"), Char->TryEnterWallStairwell(true));
			bFlagB = true;
			return false;
		}

		if (Char->IsTraversingWallStairwell())
		{
			if (TicksInStep > 400) { Test->AddError(TEXT("[2B2 L01] Timeout inside WallStairwell")); return true; }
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
				if (TicksInStep > 120) { Test->AddError(TEXT("[2B2 L01] Timeout approaching BarrierB")); return true; }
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
		if (TicksInStep > 420)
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
			if (TicksInStep > 180) { Test->AddError(FString::Printf(TEXT("[2B2 L02] Wrong map '%s'"), *LevelName)); return true; }
			return false;
		}

		APropertyBlock* Crate = JamCampaignTestHelpers::FindBlockById(RoomMgr, TEXT("L02_C_Crate"));
		APuzzlePressurePlate* HoldPlate = JamCampaignTestHelpers::FindPlateById(World, TEXT("L02_P_HOLD"));
		APuzzlePressurePlate* LatchPlate = JamCampaignTestHelpers::FindPlateById(World, TEXT("L02_P_LATCH"));
		AMechanicalGateActor* Gate = JamCampaignTestHelpers::FindAnyGate(World);
		AWallStairwellActor* Stair = JamCampaignTestHelpers::FindAnyStairwell(World);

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

		// Phase B: Run & Jump over Green Crate at X=300 -> reach X=900 WallStairwell
		if (!bFlagB)
		{
			if (Char->GetActorLocation().X >= 20.0f && Char->GetActorLocation().X <= 120.0f && Char->GetCharacterMovement()->IsMovingOnGround())
			{
				Char->Jump();
			}
			if (Char->GetActorLocation().X < 890.0f)
			{
				Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				if (TicksInStep > 300)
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
			if (TicksInStep > 1000) { Test->AddError(TEXT("[2B2 L02 Solve] Timeout climbing WallStairwell")); return true; }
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
		if (TicksInStep > 1600)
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

#endif // WITH_AUTOMATION_TESTS
