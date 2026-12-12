#if WITH_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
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
#include "World/RoomManager.h"
#include "World/WallStairwellActor.h"

namespace JamArchTestHelpers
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

	static AStaticMeshActor* FindStaticMeshByLabel(UWorld* World, const FString& Label)
	{
		for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
		{
			AStaticMeshActor* SMA = *It;
			if (IsValid(SMA) && SMA->GetActorLabel() == Label)
			{
				return SMA;
			}
		}
		return nullptr;
	}
}

class FVerifyArchitecturePrototypeCommand : public IAutomationLatentCommand
{
public:
	FVerifyArchitecturePrototypeCommand(FAutomationTestBase* InTest, int32 InStepAction)
		: Test(InTest), StepAction(InStepAction), TicksInStep(0)
	{
	}

	virtual bool Update() override;

private:
	FAutomationTestBase* Test;
	int32 StepAction;
	int32 TicksInStep;
};

bool FVerifyArchitecturePrototypeCommand::Update()
{
	++TicksInStep;

	UWorld* World = JamArchTestHelpers::FindActiveGameWorld();
	if (!World)
	{
		if (TicksInStep > 120)
		{
			Test->AddError(FString::Printf(TEXT("[Step %d] Timed out waiting for active game world"), StepAction));
			return true;
		}
		return false;
	}

	UGameInstance* GI = World->GetGameInstance();
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
	if (!RunSub || !RoomMgr)
	{
		if (TicksInStep > 120)
		{
			Test->AddError(FString::Printf(TEXT("[Step %d] Timed out waiting for RunSub/RoomMgr"), StepAction));
			return true;
		}
		return false;
	}

	if (StepAction == 100)
	{
		UGameplayStatics::OpenLevel(World, TEXT("L_ArchitecturePrototype"));
		return true;
	}

	if (RoomMgr->GetRegisteredBlockCount() < 6)
	{
		if (TicksInStep > 120)
		{
			Test->AddError(FString::Printf(TEXT("[Step %d] Timed out with %d blocks"), StepAction, RoomMgr->GetRegisteredBlockCount()));
			return true;
		}
		return false;
	}

	AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	if (!Char)
	{
		if (TicksInStep > 120)
		{
			Test->AddError(FString::Printf(TEXT("[Step %d] Timed out waiting for PlayerCharacter"), StepAction));
			return true;
		}
		return false;
	}
	UManipulationComponent* Manip = Char->GetManipulationComponent();
	if (!Manip)
	{
		return false;
	}

	// StepAction 1: Static geometry, camera, LOS, and initial Left Entry setup
	if (StepAction == 1)
	{
		RunSub->ConfigureCampaignRooms({});
		RunSub->ResetRunState();

		Test->TestEqual(TEXT("[L_ArchitecturePrototype] 6 puzzle blocks registered"), RoomMgr->GetRegisteredBlockCount(), 6);
		APropertyBlock* XControl = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_X_Control"));
		APropertyBlock* XBridge = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_X_Bridge"));
		APropertyBlock* TDoor = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_T_DoorBarrier"));
		APropertyBlock* TRecess = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_T_RecessSibling"));
		APropertyBlock* OPush = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_O_PushCrate"));
		APropertyBlock* OUpper = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_O_UpperSibling"));
		Test->TestNotNull(TEXT("Arch_X_Control present"), XControl);
		Test->TestNotNull(TEXT("Arch_X_Bridge present"), XBridge);
		Test->TestNotNull(TEXT("Arch_T_DoorBarrier present"), TDoor);
		Test->TestNotNull(TEXT("Arch_T_RecessSibling present"), TRecess);
		Test->TestNotNull(TEXT("Arch_O_PushCrate present"), OPush);
		Test->TestNotNull(TEXT("Arch_O_UpperSibling present"), OUpper);
		if (!XControl || !XBridge || !TDoor || !TRecess || !OPush || !OUpper)
		{
			return true;
		}

		for (APropertyBlock* B : { XControl, XBridge, TDoor, TRecess, OPush, OUpper })
		{
			Test->TestEqual(TEXT("Block starts Neutral"), B->GetCurrentProperty(), EPuzzleProperty::Neutral);
		}

		ARoomCameraActor* Cam = nullptr;
		for (TActorIterator<ARoomCameraActor> It(World); It; ++It)
		{
			Cam = *It;
			break;
		}
		Test->TestNotNull(TEXT("Arch_RoomCamera present"), Cam);
		if (Cam)
		{
			Test->TestTrue(TEXT("Camera follows player in 2.5D mode"), Cam->bFollowTarget);
			Test->TestTrue(TEXT("Camera FollowDistanceY == 1250"), FMath::IsNearlyEqual(Cam->FollowDistanceY, 1250.0f, 1.0f));
			Cam->SetOverviewMode(true);
			const FVector OverviewLoc = Cam->ComputeDesiredCameraLocation();
			Test->TestTrue(TEXT("Overview camera pulls back > 2500 cm"), OverviewLoc.Y > 2500.0f);
			Cam->SetOverviewMode(false);
		}

		int32 VisualOnlyCount = 0;
		for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
		{
			AStaticMeshActor* SMA = *It;
			if (!IsValid(SMA))
			{
				continue;
			}
			const FString Label = SMA->GetActorLabel();
			UStaticMeshComponent* SMC = SMA->GetStaticMeshComponent();
			if (!SMC)
			{
				continue;
			}

			const bool bIsVisualOnly = Label.Contains(TEXT("_Tread_")) || Label.Contains(TEXT("_Body_"))
				|| Label.StartsWith(TEXT("Arch_Back")) || Label.StartsWith(TEXT("Recess_"))
				|| Label.StartsWith(TEXT("Arch_Ceiling")) || Label.StartsWith(TEXT("Arch_Skylight"))
				|| Label.StartsWith(TEXT("Arch_ForeApron")) || Label.Contains(TEXT("_JambBack_"))
				|| Label.Contains(TEXT("_TrimCap")) || Label.Contains(TEXT("_InnerStep_"))
				|| Label.Contains(TEXT("_CutawayFacade_")) || Label.Contains(TEXT("_BottomDoor_"))
				|| Label.Contains(TEXT("_TopDoor_"));
			if (bIsVisualOnly)
			{
				++VisualOnlyCount;
				Test->TestEqual(
					*FString::Printf(TEXT("Visual actor '%s' has NoCollision"), *Label),
					SMC->GetCollisionEnabled(),
					ECollisionEnabled::NoCollision);
			}
		}
		Test->TestTrue(TEXT("Visual-only depth/tread actors audited (> 25)"), VisualOnlyCount > 25);

		AStaticMeshActor* LeftRamp = JamArchTestHelpers::FindStaticMeshByLabel(World, TEXT("Stair_LeftGallery_RampCollider"));
		AStaticMeshActor* RightRamp = JamArchTestHelpers::FindStaticMeshByLabel(World, TEXT("Stair_CenterRight_RampCollider"));
		Test->TestNotNull(TEXT("Stair_LeftGallery_RampCollider present"), LeftRamp);
		Test->TestNotNull(TEXT("Stair_CenterRight_RampCollider present"), RightRamp);

		const float WalkableCos = Char->GetCharacterMovement()->GetWalkableFloorZ();
		if (LeftRamp && RightRamp)
		{
			Test->TestTrue(TEXT("Left stair ramp hidden in game + walkable angle"),
				LeftRamp->IsHidden() && LeftRamp->GetActorUpVector().Z > WalkableCos);
			Test->TestTrue(TEXT("Right stair ramp hidden in game + walkable angle"),
				RightRamp->IsHidden() && RightRamp->GetActorUpVector().Z > WalkableCos);
		}

		FCollisionQueryParams VisParams(SCENE_QUERY_STAT(ArchLOSCheck), false, Char);
		FHitResult Hit;
		const bool bBgHit = World->LineTraceSingleByChannel(
			Hit, FVector(-800.0f, -150.0f, 300.0f), FVector(-600.0f, -150.0f, 300.0f), ECC_Visibility, VisParams);
		Test->TestFalse(TEXT("Background visual alcove geometry does NOT block ECC_Visibility"), bBgHit);

		const bool bBaffleBlocked = World->LineTraceSingleByChannel(
			Hit, FVector(-180.0f, 0.0f, 80.0f), FVector(-180.0f, 0.0f, 450.0f), ECC_Visibility, VisParams);
		Test->TestTrue(TEXT("Perm_OverheadLOSBaffle_Center blocks vertical ECC_Visibility"), bBaffleBlocked);

		// Place character at top of Stair_LeftGallery (-1030, Z=212) to descend across real PIE frames
		Char->SetActorLocation(FVector(-1030.0f, 0.0f, 212.0f), false, nullptr, ETeleportType::TeleportPhysics);
		Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		return true;
	}

	// StepAction 10: Walk right down Stair_LeftGallery via real PIE ticks
	if (StepAction == 10)
	{
		if (TicksInStep == 1 || TicksInStep == 30 || TicksInStep == 60)
		{
			UE_LOG(LogTemp, Display, TEXT("[ArchTest Step10] Tick=%d Loc=(%.1f, %.1f, %.1f) VelX=%.1f Mode=%d Ctrl=%s"),
				TicksInStep, Char->GetActorLocation().X, Char->GetActorLocation().Y, Char->GetActorLocation().Z,
				Char->GetVelocity().X, (int32)Char->GetCharacterMovement()->MovementMode.GetValue(),
				Char->GetController() ? *Char->GetController()->GetName() : TEXT("NULL"));
		}
		if (Char->GetActorLocation().X < -660.0f && TicksInStep < 100)
		{
			Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
			Test->TestTrue(TEXT("Descent stays on FixedPlaneY=0"), FMath::Abs(Char->GetActorLocation().Y) < 0.05f);
			return false;
		}
		UE_LOG(LogTemp, Display, TEXT("[ArchTest Step10 End] Tick=%d Loc=(%.1f, %.1f, %.1f) Grounded=%d"),
			TicksInStep, Char->GetActorLocation().X, Char->GetActorLocation().Y, Char->GetActorLocation().Z,
			Char->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0);
		Test->TestTrue(TEXT("Player descended left stair staying grounded"), Char->GetCharacterMovement()->IsMovingOnGround());
		Test->TestTrue(TEXT("Player reached lower gallery elevation (~90 cm)"), Char->GetActorLocation().Z < 105.0f);
		Test->TestFalse(TEXT("Walking past wall doorway with A/D does NOT auto-enter stairwell"), Char->IsTraversingWallStairwell());

		// Trigger wall stairwell ascent (W) from bottom doorway (-660, 0)
		Test->TestTrue(TEXT("[W] TryEnterWallStairwell(true) enters stairwell"), Char->TryEnterWallStairwell(true));
		Test->TestTrue(TEXT("Character entered wall stairwell state"), Char->IsTraversingWallStairwell());
		Test->TestTrue(TEXT("Manipulation locked inside wall stairwell"), Manip->IsManipulationLocked());
		return true;
	}

	// StepAction 12: Traverse up inside wall behind cutaway facade -> emerge on Perm_Balcony_LeftUpper (Z=+345) -> press S to descend
	if (StepAction == 12)
	{
		if (Char->IsTraversingWallStairwell() && TicksInStep < 180)
		{
			return false;
		}
		Test->TestFalse(TEXT("Completed upward wall stairwell walk"), Char->IsTraversingWallStairwell());
		Test->TestTrue(TEXT("Emerged onto Z=+345 LeftUpper Balcony"), Char->GetActorLocation().Z > 410.0f && Char->GetActorLocation().X < -850.0f);
		Test->TestTrue(TEXT("Snapped cleanly back to Y=0 on upper platform"), FMath::Abs(Char->GetActorLocation().Y) < 0.05f);
		Test->TestTrue(TEXT("Grounded on Perm_Balcony_LeftUpper"), Char->GetCharacterMovement()->IsMovingOnGround());
		Test->TestFalse(TEXT("Manipulation unlocked upon emerging"), Manip->IsManipulationLocked());

		// Descend back down via top doorway (S)
		Test->TestTrue(TEXT("[S] TryEnterWallStairwell(false) descends from upper balcony"), Char->TryEnterWallStairwell(false));
		return true;
	}

	// StepAction 13: Complete downward wall stairwell walk back to Z=0 -> turn X->Blue & bridge test
	if (StepAction == 13)
	{
		if (Char->IsTraversingWallStairwell() && TicksInStep < 180)
		{
			return false;
		}
		Test->TestFalse(TEXT("Completed downward wall stairwell walk"), Char->IsTraversingWallStairwell());
		Test->TestTrue(TEXT("Returned to Z=0 LowerGallery"), Char->GetActorLocation().Z < 105.0f && FMath::Abs(Char->GetActorLocation().Y) < 0.05f);
		Test->TestTrue(TEXT("Grounded on LowerGallery after descent"), Char->GetCharacterMovement()->IsMovingOnGround());

		// Turn X -> Blue via Arch_X_Control, verify Arch_X_Bridge inherits Blue
		APropertyBlock* XControl = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_X_Control"));
		APropertyBlock* XBridge = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_X_Bridge"));
		Manip->SelectProperty(EPuzzleProperty::Blue);
		Manip->UpdateTargetingFromWorldRay(FVector(-560.0f, 1000.0f, 40.0f), FVector(0.0f, -1.0f, 0.0f));
		Test->TestTrue(TEXT("Confirm X->Blue via Arch_X_Control"), Manip->ConfirmManipulation());
		if (XControl && XBridge)
		{
			Test->TestEqual(TEXT("Arch_X_Control became Blue"), XControl->GetCurrentProperty(), EPuzzleProperty::Blue);
			Test->TestEqual(TEXT("Arch_X_Bridge propagated Blue"), XBridge->GetCurrentProperty(), EPuzzleProperty::Blue);
		}

		// Teleport onto Blue Arch_X_Bridge to settle
		Char->SetActorLocation(FVector(-180.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
		Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		return true;
	}

	// StepAction 15: Verify Blue bridge support, then stage at bottom of Stair_CenterRight
	if (StepAction == 15)
	{
		if (Char->GetCharacterMovement()->IsFalling() && TicksInStep < 60)
		{
			return false;
		}
		Test->TestTrue(TEXT("Blue Arch_X_Bridge provides solid top support"),
			Char->GetCharacterMovement()->IsMovingOnGround() && Char->GetActorLocation().Z > 75.0f);

		Char->SetActorLocation(FVector(160.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
		Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
		return true;
	}

	// StepAction 20: Walk right up Stair_CenterRight (+220 -> +460, Z=0 -> +120) onto flat doorway landing (+480) via real PIE ticks
	if (StepAction == 20)
	{
		if (Char->GetActorLocation().X < 480.0f && TicksInStep < 90)
		{
			Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
			Test->TestTrue(TEXT("Ascent stays on FixedPlaneY=0"), FMath::Abs(Char->GetActorLocation().Y) < 0.05f);
			return false;
		}
		UE_LOG(LogTemp, Display, TEXT("[ArchTest Step20 End] Tick=%d Loc=(%.1f, %.1f, %.1f) Grounded=%d"),
			TicksInStep, Char->GetActorLocation().X, Char->GetActorLocation().Y, Char->GetActorLocation().Z,
			Char->GetCharacterMovement()->IsMovingOnGround() ? 1 : 0);
		Test->TestTrue(TEXT("Player ascended right staircase cleanly onto Z=120 terrace"),
			Char->GetCharacterMovement()->IsMovingOnGround() && Char->GetActorLocation().X >= 470.0f && Char->GetActorLocation().Z > 205.0f);

		// Triangle -> Red propagation + single-instance Red doorway break
		APropertyBlock* TDoor = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_T_DoorBarrier"));
		APropertyBlock* TRecess = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_T_RecessSibling"));
		Manip->SelectProperty(EPuzzleProperty::Red);
		Manip->UpdateTargetingFromWorldRay(FVector(600.0f, 1000.0f, 220.0f), FVector(0.0f, -1.0f, 0.0f));
		Test->TestTrue(TEXT("Confirm Triangle->Red"), Manip->ConfirmManipulation());
		if (TRecess)
		{
			Test->TestEqual(TEXT("Arch_T_RecessSibling propagated Red"), TRecess->GetCurrentProperty(), EPuzzleProperty::Red);
		}
		Test->TestTrue(TEXT("Break only Arch_T_DoorBarrier with E"), Manip->Interact());
		if (TDoor && TRecess)
		{
			Test->TestFalse(TEXT("Door barrier destroyed"), TDoor->IsAlive());
			Test->TestTrue(TEXT("Recess Triangle sibling remained alive"), TRecess->IsAlive());
		}
		return true;
	}

	// StepAction 30: Walk through opened doorway (X=480 -> X=690) + Circle Green push/pull + persistence transition
	if (StepAction == 30)
	{
		if (Char->GetActorLocation().X < 690.0f && TicksInStep < 60)
		{
			Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
			return false;
		}
		Test->TestTrue(TEXT("Player walked through unblocked architectural doorway"), Char->GetActorLocation().X >= 680.0f);

		APropertyBlock* OPush = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_O_PushCrate"));
		APropertyBlock* OUpper = JamArchTestHelpers::FindBlockById(RoomMgr, TEXT("Arch_O_UpperSibling"));
		Manip->SelectProperty(EPuzzleProperty::Green);
		Manip->UpdateTargetingFromWorldRay(FVector(820.0f, 1000.0f, 170.0f), FVector(0.0f, -1.0f, 0.0f));
		Test->TestTrue(TEXT("Confirm Circle->Green"), Manip->ConfirmManipulation());
		if (OUpper)
		{
			Test->TestEqual(TEXT("Arch_O_UpperSibling propagated Green"), OUpper->GetCurrentProperty(), EPuzzleProperty::Green);
		}
		if (OPush)
		{
			Char->SetActorLocation(FVector(OPush->GetActorLocation().X - OPush->GetBlockDimensions().X * 0.5f - 52.0f, 0.0f, Char->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
			Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
		}
		Test->TestTrue(TEXT("Grab Arch_O_PushCrate with E"), Manip->Interact());
		Manip->MovePlayerAndHeldBlockByDeltaX(320.0f);
		if (OPush)
		{
			Test->TestTrue(TEXT("Pushed Circle crate right up against UpperDestination step without clipping (> 1000, <= 1032)"),
				OPush->GetActorLocation().X > 1000.0f && OPush->GetActorLocation().X <= 1032.0f);
			Manip->MovePlayerAndHeldBlockByDeltaX(-40.0f);
			Test->TestTrue(TEXT("Pulled Circle crate left along terrace"), OPush->GetActorLocation().X < 1000.0f);
		}
		Test->TestTrue(TEXT("Released Circle crate"), Manip->Interact());
		Test->TestEqual(TEXT("Exact point balance after 3 group changes (10 - 3 = 7)"), RunSub->GetManipulationPoints(), 7);

		UGameplayStatics::OpenLevel(World, TEXT("L_GameplayTest"));
		return true;
	}

	// StepAction 2: Verify L_ArchitecturePrototype reopened cleanly
	if (StepAction == 2)
	{
		Test->TestTrue(TEXT("L_ArchitecturePrototype reopened cleanly"),
			UGameplayStatics::GetCurrentLevelName(World, true) == TEXT("L_ArchitecturePrototype"));
		Test->TestEqual(TEXT("Reopened persistent Circle state remained Green"),
			RunSub->GetGroupProperty(EPuzzleGroup::Circle), EPuzzleProperty::Green);
		Test->TestEqual(TEXT("Reopened block count == 6"), RoomMgr->GetRegisteredBlockCount(), 6);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamSprint1B5ArchitecturePrototypeValidationTest,
	"JamStarter.Sprint1B5.ArchitecturePrototypeValidation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamSprint1B5ArchitecturePrototypeValidationTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_ArchitecturePrototype"));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyArchitecturePrototypeCommand(this, 1));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyArchitecturePrototypeCommand(this, 10));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyArchitecturePrototypeCommand(this, 12));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyArchitecturePrototypeCommand(this, 13));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyArchitecturePrototypeCommand(this, 15));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyArchitecturePrototypeCommand(this, 20));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyArchitecturePrototypeCommand(this, 30));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitForSpecifiedMapToLoadCommand(TEXT("L_GameplayTest")));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyArchitecturePrototypeCommand(this, 100));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitForSpecifiedMapToLoadCommand(TEXT("L_ArchitecturePrototype")));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyArchitecturePrototypeCommand(this, 2));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

#endif // WITH_AUTOMATION_TESTS
