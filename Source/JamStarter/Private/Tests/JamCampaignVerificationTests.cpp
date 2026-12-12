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
#include "World/PropertyBlock.h"
#include "World/RoomCameraActor.h"
#include "World/RoomExitActor.h"
#include "World/RoomManager.h"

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
}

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

	// Step 1: Audit architectural separation, progressive Blue-only lock, and initial tutorial
	if (StepAction == 1)
	{
		FRoomCampaignEntry L00Entry;
		L00Entry.MapName = TEXT("L_Level00");
		L00Entry.RoomId = TEXT("L00_TheBeginning");
		L00Entry.RoomDisplayName = FText::FromString(TEXT("Level 00: The Beginning"));
		L00Entry.RoomObjective = FText::FromString(TEXT("Transform the X bridge to Blue [2 + LMB] and cross the chasm to the exit."));
		L00Entry.AllowedPropertiesMask = JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Blue);
		L00Entry.CompletionRewardPoints = 1;
		L00Entry.EntryTutorialId = TEXT("Tut_BlueSupport");

		RunSub->ConfigureCampaignRooms({ L00Entry });
		RunSub->ResetRunState();
		RunSub->SetRequireConfirmationToAdvance(false);
		RoomMgr->RestoreEntrySnapshot();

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

		// Audit decorative SM_Arch_* & L00_Decor_* have strict NoCollision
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

		// Verify Blue-only property availability
		Test->TestFalse(TEXT("[L00] Red unavailable"), Manip->SelectProperty(EPuzzleProperty::Red));
		Test->TestFalse(TEXT("[L00] Green unavailable"), Manip->SelectProperty(EPuzzleProperty::Green));
		Test->TestTrue(TEXT("[L00] Blue selectable"), Manip->SelectProperty(EPuzzleProperty::Blue));
		Test->TestEqual(TEXT("[L00] Spawn balance == 10"), RunSub->GetManipulationPoints(), 10);
		return true;
	}

	// Step 10: Negative test — attempt to run/jump across 800 cm chasm while bridge is Neutral -> must fall & fail via KillZ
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
			Test->TestTrue(TEXT("[L00] Failed inside chasm (never reached opposite End slab X < 380, fell below Z < -200)"),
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

	// Step 15: Verify Retry restores spawn position, Neutral bridge, and point balance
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

	// Step 20: Walk within 300 cm of L00_X_Bridge and transform X -> Blue (-1 pt)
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

	// Step 30: Cross 800 cm Blue bridge and enter L00_Exit -> CampaignCompleted +1 reward = 10 pts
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

#endif // WITH_AUTOMATION_TESTS
