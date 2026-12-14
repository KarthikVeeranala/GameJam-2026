#if WITH_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamPuzzleTypes.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/Font.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "Slate/SlateBrushAsset.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "UnrealClient.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "UI/JamCampaignCompleteScreenWidget.h"
#include "UI/JamControlsScreenWidget.h"
#include "UI/JamFailureScreenWidget.h"
#include "UI/JamFallbackHUDWidget.h"
#include "UI/JamGameHUDWidget.h"
#include "UI/JamGroupStatusWidget.h"
#include "UI/JamMainMenuMode.h"
#include "UI/JamMainMenuWidget.h"
#include "UI/JamPauseMenuWidget.h"
#include "UI/JamPropertySlotWidget.h"
#include "UI/JamRoomCompleteScreenWidget.h"
#include "UI/JamSettingsWidget.h"
#include "UI/JamTutorialHintWidget.h"
#include "UI/JamTutorialLibraryWidget.h"
#include "UI/JamTutorialModalWidget.h"
#include "UI/JamUIPresentationHelpers.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "World/MechanicalGateActor.h"
#include "World/PuzzlePressurePlate.h"
#include "World/RoomExitActor.h"
#include "World/RoomHazardVolume.h"
#include "World/PropertyBlock.h"
#include "World/RoomManager.h"
#include "World/WallStairwellActor.h"

namespace JamUI2BTestHelpers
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
}

class FUI2BProductionHUDStepCommand : public IAutomationLatentCommand
{
public:
	FUI2BProductionHUDStepCommand(FAutomationTestBase* InTest, int32 InStep)
		: Test(InTest), Step(InStep), Ticks(0), bShotDone(false), ShotTicks(0)
	{
	}
	virtual bool Update() override;

private:
	FAutomationTestBase* Test;
	int32 Step;
	int32 Ticks;
	bool bShotDone;
	int32 ShotTicks;
};

bool FUI2BProductionHUDStepCommand::Update()
{
	++Ticks;
	UWorld* World = JamUI2BTestHelpers::FindActiveGameWorld();
	if (!World)
	{
		if (Ticks > 240)
		{
			Test->AddError(FString::Printf(TEXT("[UI2B Step %d] Timed out waiting for PIE world"), Step));
			return true;
		}
		return false;
	}

	UJamRunSubsystem* RunSub = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
	AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
	AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	if (!RunSub || !RoomMgr || !PC || !Char || !PC->GetGameplayHUDWidget())
	{
		if (Ticks > 240)
		{
			Test->AddError(FString::Printf(TEXT("[UI2B Step %d] Timed out waiting for HUD / gameplay actors"), Step));
			return true;
		}
		return false;
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);
	UJamGameHUDWidget* HUD = Cast<UJamGameHUDWidget>(PC->GetGameplayHUDWidget());
	if (!HUD)
	{
		Test->AddError(TEXT("Production HUD widget is not a UJamGameHUDWidget"));
		return true;
	}

	if (Step == 1)
	{
		if (LevelName != TEXT("L_ArchitecturePrototype") || RoomMgr->GetRegisteredBlockCount() < 6)
		{
			if (Ticks > 240)
			{
				Test->AddError(FString::Printf(TEXT("[Step 1] Timed out on %s"), *LevelName));
				return true;
			}
			return false;
		}

		// Configure 2-room UI2B prototype slice cleanly for HUD Room 01/02 -> 02/02 checks
		TArray<FRoomCampaignEntry> UI2ProtoRooms;
		FRoomCampaignEntry UI2R1;
		UI2R1.MapName = TEXT("L_ArchitecturePrototype");
		UI2R1.RoomId = TEXT("Room_01_Chamber");
		UI2R1.RoomDisplayName = FText::FromString(TEXT("Chamber 1: Architectural Slice"));
		UI2R1.RoomObjective = FText::FromString(TEXT("Manipulate linked blocks and reach the upper exit doorway."));
		UI2R1.CompletionRewardPoints = 0;
		UI2ProtoRooms.Add(UI2R1);

		FRoomCampaignEntry UI2R2;
		UI2R2.MapName = TEXT("L_PersistenceTest");
		UI2R2.RoomId = TEXT("Room_02_Persistence");
		UI2R2.RoomDisplayName = FText::FromString(TEXT("Chamber 2: Persistence Verification"));
		UI2R2.RoomObjective = FText::FromString(TEXT("Use persisted group states and reach the final chamber exit."));
		UI2R2.CompletionRewardPoints = 0;
		UI2ProtoRooms.Add(UI2R2);
		RunSub->ConfigureCampaignRooms(UI2ProtoRooms);
		RunSub->NotifyRoomEntered(RoomMgr, TEXT("L_ArchitecturePrototype"), RoomMgr->RoomId, RoomMgr->RoomDisplayName, RoomMgr->RoomObjective);

		// Verify BP_JamPuzzlePlayerController spawned WBP_GameHUD (and NOT UJamFallbackHUDWidget)
		Test->TestFalse(TEXT("Fallback HUD is NOT spawned when GameplayHUDWidgetClass is set"), HUD->IsA(UJamFallbackHUDWidget::StaticClass()));
		Test->TestTrue(TEXT("Production WBP_GameHUD in viewport"), HUD->IsInViewport());

		UCanvasPanel* RootCanvas = Cast<UCanvasPanel>(HUD->GetWidgetFromName(TEXT("RootCanvas")));
		Test->TestNotNull(TEXT("RootCanvas bound"), RootCanvas);
		Test->TestEqual(TEXT("RootCanvas is SelfHitTestInvisible"), RootCanvas ? RootCanvas->GetVisibility() : ESlateVisibility::Visible, ESlateVisibility::SelfHitTestInvisible);

		UTextBlock* TxtRoomNum = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_RoomNumber")));
		UTextBlock* TxtRoomName = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_RoomName")));
		UTextBlock* TxtPts = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_PointsRemainingValue")));
		UTextBlock* TxtSpent = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_PointsSpentRoom")));
		UTextBlock* TxtDelta = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_PointDelta")));

		Test->TestEqual(TEXT("Room 01 / 02 shown"), TxtRoomNum->GetText().ToString(), FString(TEXT("ROOM 01 / 02")));
		Test->TestFalse(TEXT("Room name non-empty"), TxtRoomName->GetText().IsEmpty());
		Test->TestEqual(TEXT("Points 10"), TxtPts->GetText().ToString(), FString(TEXT("10")));
		Test->TestEqual(TEXT("Spent 00 SPENT THIS ROOM"), TxtSpent->GetText().ToString(), FString(TEXT("00 SPENT THIS ROOM")));
		Test->TestEqual(TEXT("Point delta collapsed initially"), TxtDelta->GetVisibility(), ESlateVisibility::Collapsed);

		// Aim directly at Arch_X_Control using world ray
		APropertyBlock* BlockX = nullptr;
		for (TActorIterator<APropertyBlock> It(World); It; ++It)
		{
			if (It->GetGroup() == EPuzzleGroup::X && It->IsAlive())
			{
				BlockX = *It;
				break;
			}
		}
		Test->TestNotNull(TEXT("Found living X block in L_ArchitecturePrototype"), BlockX);
		if (!BlockX)
		{
			return true;
		}

		UManipulationComponent* Manip = Char->GetManipulationComponent();
		Test->TestTrue(TEXT("SelectProperty(Blue)"), Manip->SelectProperty(EPuzzleProperty::Blue));
		Test->TestEqual(TEXT("SelectProperty does not change Group X"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Neutral);

		// Ensure character within 300cm direct range of BlockX for targeting test
		Char->SetActorLocation(BlockX->GetActorLocation() + FVector(-140.0f, 0.0f, 20.0f), false, nullptr, ETeleportType::TeleportPhysics);
		const FVector RayOrigin = BlockX->GetActorLocation() + FVector(0.0f, 400.0f, 0.0f);
		Manip->UpdateTargetingFromWorldRay(RayOrigin, FVector(0.0f, -1.0f, 0.0f));
		Test->TestTrue(TEXT("Direct target valid on BlockX"), Manip->HasValidDirectTarget());

		UBorder* BorderPreview = Cast<UBorder>(HUD->GetWidgetFromName(TEXT("Border_PreviewOuter")));
		UTextBlock* TxtPvTarget = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_PreviewTarget")));
		UTextBlock* TxtPvTrans = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_PreviewTransition")));
		UTextBlock* TxtPvDet = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_PreviewDetails")));

		const FString ShotDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_UI_SHOT_DIR"));
		if (!ShotDir.IsEmpty() && !bShotDone)
		{
			if (GEngine && ShotTicks == 0)
			{
				GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
			}
			++ShotTicks;
			if (ShotTicks == 10)
			{
				FScreenshotRequest::RequestScreenshot(FPaths::Combine(ShotDir, TEXT("ui2b_genuine_viewport.png")), true, false);
			}
			if (ShotTicks >= 25)
			{
				bShotDone = true;
			}
			return false;
		}

		Test->TestEqual(TEXT("Preview panel visible"), BorderPreview->GetVisibility(), ESlateVisibility::SelfHitTestInvisible);
		Test->TestEqual(TEXT("Preview target Group X"), TxtPvTarget->GetText().ToString(), FString(TEXT("TARGET: GROUP X")));
		Test->TestEqual(TEXT("Preview GREY -> BLUE"), TxtPvTrans->GetText().ToString(), FString(TEXT("GREY -> BLUE")));
		Test->TestTrue(TEXT("Preview shows 2 BLOCKS AFFECTED & COST: 1 POINT"),
			TxtPvDet->GetText().ToString().Contains(TEXT("2 BLOCKS AFFECTED")) && TxtPvDet->GetText().ToString().Contains(TEXT("COST: 1 POINT")));

		// Confirm manipulation -> verify structured committed feedback, chip, and deduction
		Test->TestTrue(TEXT("ConfirmManipulation succeeds"), Manip->ConfirmManipulation());
		Test->TestEqual(TEXT("Remaining 09"), TxtPts->GetText().ToString(), FString(TEXT("09")));
		Test->TestEqual(TEXT("Spent 01 SPENT THIS ROOM"), TxtSpent->GetText().ToString(), FString(TEXT("01 SPENT THIS ROOM")));
		Test->TestEqual(TEXT("Point delta -1 visible"), TxtDelta->GetVisibility(), ESlateVisibility::HitTestInvisible);
		Test->TestEqual(TEXT("Point delta text -1"), TxtDelta->GetText().ToString(), FString(TEXT("-1")));

		UJamGroupStatusWidget* ChipX = Cast<UJamGroupStatusWidget>(HUD->GetWidgetFromName(TEXT("Chip_GroupX")));
		UTextBlock* ChipXProp = ChipX ? Cast<UTextBlock>(ChipX->GetWidgetFromName(TEXT("Txt_PropertyName"))) : nullptr;
		Test->TestEqual(TEXT("Chip_GroupX updates to BLUE"), ChipXProp ? ChipXProp->GetText().ToString() : TEXT(""), FString(TEXT("BLUE")));

		UTextBlock* TxtFeedback = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_FeedbackBanner")));
		Test->TestTrue(TEXT("Committed banner shows block count"),
			TxtFeedback->GetText().ToString().Contains(TEXT("GROUP X -> BLUE")) && TxtFeedback->GetText().ToString().Contains(TEXT("2 blocks changed")));

		// Overview toggle
		UBorder* BorderOverview = Cast<UBorder>(HUD->GetWidgetFromName(TEXT("Border_OverviewOuter")));
		UBorder* BorderSelector = Cast<UBorder>(HUD->GetWidgetFromName(TEXT("Border_SelectorOuter")));
		PC->ToggleCameraOverview();
		Test->TestEqual(TEXT("Overview bar visible"), BorderOverview->GetVisibility(), ESlateVisibility::SelfHitTestInvisible);
		Test->TestEqual(TEXT("Selector collapsed in overview"), BorderSelector->GetVisibility(), ESlateVisibility::Collapsed);
		PC->ToggleCameraOverview();
		Test->TestEqual(TEXT("Selector restored after overview"), BorderSelector->GetVisibility(), ESlateVisibility::SelfHitTestInvisible);

		// Pause / Resume modal (uses dedicated WBP_PauseMenu inside WBP_GameHUD)
		UBorder* ModalBackdrop = Cast<UBorder>(HUD->GetWidgetFromName(TEXT("Border_ModalBackdrop")));
		UJamPauseMenuWidget* PauseMenu = Cast<UJamPauseMenuWidget>(HUD->GetWidgetFromName(TEXT("PauseMenuWidget")));
		UJamFailureScreenWidget* FailScreen = Cast<UJamFailureScreenWidget>(HUD->GetWidgetFromName(TEXT("FailureScreenWidget")));
		Test->TestNotNull(TEXT("PauseMenuWidget bound"), PauseMenu);
		Test->TestNotNull(TEXT("FailureScreenWidget bound"), FailScreen);
		Test->TestTrue(TEXT("Pause opens modal"), PC->RequestPauseGame());
		Test->TestEqual(TEXT("ModalBackdrop visible"), ModalBackdrop->GetVisibility(), ESlateVisibility::Visible);
		Test->TestEqual(TEXT("PauseMenuWidget visible"), PauseMenu ? PauseMenu->GetVisibility() : ESlateVisibility::Collapsed, ESlateVisibility::Visible);
		Test->TestTrue(TEXT("Resume closes modal"), PC->RequestResumeGame());
		Test->TestEqual(TEXT("ModalBackdrop collapsed"), ModalBackdrop->GetVisibility(), ESlateVisibility::Collapsed);

		// Failure & in-place Retry clears delta & restores room-entry state
		Test->TestTrue(TEXT("Trigger failure"), RunSub->TriggerRoomFailure(ERoomFailureReason::FellOutOfBounds, FText::FromString(TEXT("Fell into pit."))));
		Test->TestEqual(TEXT("FailureScreenWidget visible"), FailScreen ? FailScreen->GetVisibility() : ESlateVisibility::Collapsed, ESlateVisibility::Visible);
		Test->TestTrue(TEXT("RequestRetryRoom restores"), PC->RequestRetryRoom());
		Test->TestEqual(TEXT("Retry collapses modal"), ModalBackdrop->GetVisibility(), ESlateVisibility::Collapsed);
		Test->TestEqual(TEXT("Retry restores 10 pts"), TxtPts->GetText().ToString(), FString(TEXT("10")));
		Test->TestEqual(TEXT("Retry restores 00 SPENT"), TxtSpent->GetText().ToString(), FString(TEXT("00 SPENT THIS ROOM")));
		Test->TestEqual(TEXT("Retry restores Group X GREY"), ChipXProp->GetText().ToString(), FString(TEXT("GREY")));
		Test->TestEqual(TEXT("Retry hides delta badge"), TxtDelta->GetVisibility(), ESlateVisibility::Collapsed);

		// Tutorial hook
		UJamTutorialHintWidget* Tut = Cast<UJamTutorialHintWidget>(HUD->GetWidgetFromName(TEXT("Banner_TutorialHint")));
		RunSub->RequestTutorialMessage(TEXT("UI2B_Tut"), FText::FromString(TEXT("Linked symbols share properties.")), 0.0f);
		Test->TestEqual(TEXT("Tutorial banner shown"), Tut->GetVisibility(), ESlateVisibility::SelfHitTestInvisible);
		RunSub->ClearTutorialMessage(TEXT("UI2B_Tut"));
		Test->TestEqual(TEXT("Tutorial banner cleared"), Tut->GetVisibility(), ESlateVisibility::Collapsed);

		// Spend 1 pt cleanly & travel to L_PersistenceTest via OpenLevel (retry restored Char to PlayerStart, so step within range)
		Char->SetActorLocation(BlockX->GetActorLocation() + FVector(-140.0f, 0.0f, 20.0f), false, nullptr, ETeleportType::TeleportPhysics);
		Manip->UpdateTargetingFromWorldRay(RayOrigin, FVector(0.0f, -1.0f, 0.0f));
		Test->TestTrue(TEXT("Commit Blue before map travel"), Manip->ConfirmManipulation());
		UGameplayStatics::OpenLevel(World, TEXT("L_PersistenceTest"));
		return true;
	}

	if (Step == 2)
	{
		if (LevelName != TEXT("L_PersistenceTest"))
		{
			if (Ticks > 240)
			{
				Test->AddError(FString::Printf(TEXT("[Step 2] Timed out waiting for L_PersistenceTest (current=%s)"), *LevelName));
				return true;
			}
			return false;
		}

		// Verify new room HUD spawned cleanly, preserved 09 pts & X:BLUE, reset room spending to 00
		UTextBlock* TxtRoomNum = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_RoomNumber")));
		UTextBlock* TxtPts = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_PointsRemainingValue")));
		UTextBlock* TxtSpent = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_PointsSpentRoom")));
		UJamGroupStatusWidget* ChipX = Cast<UJamGroupStatusWidget>(HUD->GetWidgetFromName(TEXT("Chip_GroupX")));
		UTextBlock* ChipXProp = ChipX ? Cast<UTextBlock>(ChipX->GetWidgetFromName(TEXT("Txt_PropertyName"))) : nullptr;

		Test->TestEqual(TEXT("Room 02 / 02 after map travel"), TxtRoomNum->GetText().ToString(), FString(TEXT("ROOM 02 / 02")));
		Test->TestEqual(TEXT("Persisted 09 pts"), TxtPts->GetText().ToString(), FString(TEXT("09")));
		Test->TestEqual(TEXT("New room spent reset to 00"), TxtSpent->GetText().ToString(), FString(TEXT("00 SPENT THIS ROOM")));
		Test->TestEqual(TEXT("Persisted Chip_GroupX BLUE"), ChipXProp->GetText().ToString(), FString(TEXT("BLUE")));

		// Complete campaign & verify Campaign Complete screen
		Test->TestTrue(TEXT("Trigger final room completion"), RunSub->TriggerRoomCompletion(nullptr, NAME_None, 0));
		UBorder* ModalBackdrop = Cast<UBorder>(HUD->GetWidgetFromName(TEXT("Border_ModalBackdrop")));
		UJamCampaignCompleteScreenWidget* CampScreen = Cast<UJamCampaignCompleteScreenWidget>(HUD->GetWidgetFromName(TEXT("CampaignCompleteScreenWidget")));
		Test->TestEqual(TEXT("Campaign Complete modal visible"), ModalBackdrop->GetVisibility(), ESlateVisibility::Visible);
		Test->TestEqual(TEXT("CampaignCompleteScreenWidget visible"), CampScreen ? CampScreen->GetVisibility() : ESlateVisibility::Collapsed, ESlateVisibility::Visible);

		RunSub->ResetRunState();
		return true;
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamProductionHUDRuntimeAndLifecycleTest,
	"JamStarter.UI2B.ProductionHUDRuntimeAndLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FJamProductionHUDRuntimeAndLifecycleTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_ArchitecturePrototype"));
	ADD_LATENT_AUTOMATION_COMMAND(FUI2BProductionHUDStepCommand(this, 1));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitForSpecifiedMapToLoadCommand(TEXT("L_PersistenceTest")));
	ADD_LATENT_AUTOMATION_COMMAND(FUI2BProductionHUDStepCommand(this, 2));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamPresentationAssetSwapTest,
	"JamStarter.UI2B.ConfigurablePresentationReplacement",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamPresentationAssetSwapTest::RunTest(const FString& Parameters)
{
	UClass* HUDClass = LoadClass<UJamGameHUDWidget>(
		nullptr, TEXT("/Game/UI/Widgets/HUD/WBP_GameHUD.WBP_GameHUD_C"));
	TestNotNull(TEXT("WBP_GameHUD class loads"), HUDClass);
	if (!HUDClass)
	{
		return false;
	}

	UTexture2D* SwapTex = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineMaterials/DefaultWhiteGrid.DefaultWhiteGrid"));
	USlateBrushAsset* SwapBrushAsset = LoadObject<USlateBrushAsset>(nullptr, TEXT("/Game/UI/Style/SB_HUD_Keycap.SB_HUD_Keycap"));
	UFont* RobotoFont = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	TestNotNull(TEXT("Swap texture loads"), SwapTex);
	TestNotNull(TEXT("Swap SlateBrushAsset loads"), SwapBrushAsset);
	TestNotNull(TEXT("Roboto font loads"), RobotoFont);
	if (!SwapTex || !SwapBrushAsset || !RobotoFont)
	{
		return false;
	}

	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld presentation"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	TestTrue(TEXT("BeginPlay presentation"), WorldWrapper.BeginPlayInTestWorld());

	UJamGameHUDWidget* HUD = CreateWidget<UJamGameHUDWidget>(World, HUDClass);
	TestNotNull(TEXT("CreateWidget WBP_GameHUD"), HUD);
	if (!HUD)
	{
		return false;
	}

	// Verify swapping CustomBackgroundTexture, Margin, Opacity, Padding, Font, Icons, Color, and BrushAsset updates Slate widgets cleanly
	HUD->bUseOverridePanelBrush = false;
	HUD->CustomBackgroundTexture = SwapTex;
	HUD->PanelNineSliceMargin = FMargin(0.35f);
	HUD->PanelOpacity = 0.85f;
	HUD->ContentPadding = FMargin(18.0f, 12.0f, 18.0f, 12.0f);
	HUD->HeadingFont = FSlateFontInfo(RobotoFont, 22, TEXT("Bold"));
	HUD->RedColor = FLinearColor(0.95f, 0.12f, 0.30f, 1.0f);
	HUD->GroupIcon_X = SwapTex;
	HUD->PropertyIcon_Red = SwapTex;
	HUD->SelectorSelectedBrushAsset = SwapBrushAsset;
	HUD->ApplyPresentationDefaults();

	UBorder* RoomOuter = Cast<UBorder>(HUD->GetWidgetFromName(TEXT("Border_RoomInfoOuter")));
	UBorder* RoomInner = Cast<UBorder>(HUD->GetWidgetFromName(TEXT("Border_RoomInfoInner")));
	UTextBlock* TxtRoomNum = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_RoomNumber")));
	UJamGroupStatusWidget* ChipX = Cast<UJamGroupStatusWidget>(HUD->GetWidgetFromName(TEXT("Chip_GroupX")));
	UImage* ChipXIcon = ChipX ? Cast<UImage>(ChipX->GetWidgetFromName(TEXT("Img_GroupIcon"))) : nullptr;
	UJamPropertySlotWidget* SlotRed = Cast<UJamPropertySlotWidget>(HUD->GetWidgetFromName(TEXT("Slot_Red")));
	UImage* SlotRedIcon = SlotRed ? Cast<UImage>(SlotRed->GetWidgetFromName(TEXT("Img_PropertyIcon"))) : nullptr;
	UBorder* SlotRedSwatch = SlotRed ? Cast<UBorder>(SlotRed->GetWidgetFromName(TEXT("Border_Swatch"))) : nullptr;

	TestEqual(TEXT("Custom texture applied to Border_RoomInfoOuter"), RoomOuter->Background.GetResourceObject(), static_cast<UObject*>(SwapTex));
	TestTrue(TEXT("9-slice margin applied"), FMath::IsNearlyEqual(RoomOuter->Background.Margin.Left, 0.35f, 0.001f));
	TestTrue(TEXT("PanelOpacity applied"), FMath::IsNearlyEqual(RoomOuter->GetRenderOpacity(), 0.85f, 0.001f));
	TestTrue(TEXT("ContentPadding applied"), FMath::IsNearlyEqual(RoomInner->GetPadding().Left, 18.0f, 0.01f));
	TestEqual(TEXT("HeadingFont size updated to 22"), FMath::RoundToInt(TxtRoomNum->GetFont().Size), 22);
	TestEqual(TEXT("GroupIcon_X becomes visible with swapped texture"), ChipXIcon->GetVisibility(), ESlateVisibility::HitTestInvisible);
	TestEqual(TEXT("PropertyIcon_Red becomes visible with swapped texture"), SlotRedIcon->GetVisibility(), ESlateVisibility::HitTestInvisible);
	TestTrue(TEXT("Custom RedColor propagated to Slot_Red swatch"), FMath::IsNearlyEqual(SlotRedSwatch->GetBrushColor().R, 0.95f, 0.01f));
	TestEqual(TEXT("SelectedFrameBrushAsset propagated to Slot_Red"), SlotRed->SelectedFrameBrushAsset.Get(), SwapBrushAsset);

	return true;
}

// =============================================================================
// UI.3 / UI.4 Full Menu, Controls, Pause, Failure, Completion & Replay Lifecycle Tests
// =============================================================================

class FUI3MenuFlowStepCommand : public IAutomationLatentCommand
{
public:
	FUI3MenuFlowStepCommand(FAutomationTestBase* InTest, int32 InStep)
		: Test(InTest), Step(InStep), Ticks(0), SubPhase(0), WaitTicks(0)
	{
	}
	virtual bool Update() override;

private:
	bool MaybeWaitAndCapture(UWorld* World, const FString& FileName)
	{
		const FString ShotDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_UI3_SHOT_DIR"));
		if (ShotDir.IsEmpty())
		{
			return true;
		}
		if (GEngine && WaitTicks == 0)
		{
			GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
		}
		++WaitTicks;
		if (WaitTicks == 8)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::Combine(ShotDir, FileName), true, false);
		}
		if (WaitTicks >= 18)
		{
			WaitTicks = 0;
			return true;
		}
		return false;
	}

	FAutomationTestBase* Test;
	int32 Step;
	int32 Ticks;
	int32 SubPhase;
	int32 WaitTicks;
};

bool FUI3MenuFlowStepCommand::Update()
{
	++Ticks;
	UWorld* World = JamUI2BTestHelpers::FindActiveGameWorld();
	if (!World)
	{
		if (Ticks > 240)
		{
			Test->AddError(FString::Printf(TEXT("[UI3 Step %d] Timed out waiting for game world"), Step));
			return true;
		}
		return false;
	}

	UGameInstance* GI = World->GetGameInstance();
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!RunSub)
	{
		return false;
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);

	if (Step == 1)
	{
		if (LevelName != TEXT("L_MainMenu"))
		{
			if (Ticks > 240)
			{
				Test->AddError(FString::Printf(TEXT("[UI3 Step 1] Timed out waiting for L_MainMenu (current=%s)"), *LevelName));
				return true;
			}
			return false;
		}

		AJamMainMenuPlayerController* MenuPC = Cast<AJamMainMenuPlayerController>(UGameplayStatics::GetPlayerController(World, 0));
		UJamMainMenuWidget* MenuWidget = MenuPC ? Cast<UJamMainMenuWidget>(MenuPC->GetMainMenuWidget()) : nullptr;
		if (!MenuPC || !MenuWidget)
		{
			if (Ticks > 240)
			{
				Test->AddError(TEXT("[UI3 Step 1] Timed out waiting for AJamMainMenuPlayerController / WBP_MainMenu"));
				return true;
			}
			return false;
		}

		if (SubPhase == 0)
		{
			TArray<UUserWidget*> FoundMenus;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, FoundMenus, UJamMainMenuWidget::StaticClass(), true);
			TArray<UUserWidget*> FoundHUDs;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, FoundHUDs, UJamGameHUDWidget::StaticClass(), true);
			Test->TestEqual(TEXT("Exactly 1 MainMenu widget spawned"), FoundMenus.Num(), 1);
			Test->TestEqual(TEXT("Zero GameHUD widgets in MainMenu"), FoundHUDs.Num(), 0);
			Test->TestTrue(TEXT("RunSub registered L_MainMenu"), RunSub->HasMainMenuMap());
			Test->TestEqual(TEXT("MainMenu title SMALL BEGINNINGS"),
				MenuWidget->Txt_GameTitle ? MenuWidget->Txt_GameTitle->GetText().ToString() : TEXT(""),
				FString(TEXT("SMALL BEGINNINGS")));
			Test->TestFalse(TEXT("Controls initially collapsed on Main Menu"), MenuWidget->IsControlsScreenOpen());
			SubPhase = 1;
		}

		if (SubPhase == 1)
		{
			if (!MaybeWaitAndCapture(World, TEXT("01_main_menu.png")))
			{
				return false;
			}
			MenuWidget->ShowControlsScreen(true);
			Test->TestTrue(TEXT("Controls opens from Main Menu"), MenuWidget->IsControlsScreenOpen());
			if (UJamControlsScreenWidget* Ctrl = MenuWidget->ControlsScreenHost)
			{
				const FString ManipBody = Ctrl->Txt_ManipulationBody ? Ctrl->Txt_ManipulationBody->GetText().ToString() : TEXT("");
				const FString UtilBody = Ctrl->Txt_UtilityBody ? Ctrl->Txt_UtilityBody->GetText().ToString() : TEXT("");
				Test->TestTrue(TEXT("Controls reads dynamic 300 cm range & 1 pt cost"), ManipBody.Contains(TEXT("300 cm")) && ManipBody.Contains(TEXT("1 pt")));
				Test->TestFalse(TEXT("Controls omits non-Shipping [M] debug binding"), UtilBody.Contains(TEXT("[M]")));
			}
			SubPhase = 2;
		}

		if (SubPhase == 2)
		{
			if (!MaybeWaitAndCapture(World, TEXT("02_main_menu_controls.png")))
			{
				return false;
			}
			// Verify Esc closes Controls back to Main Menu cleanly without quitting
			if (FSlateApplication::IsInitialized())
			{
				const FKeyEvent EscDown(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
				const FKeyEvent EscUp(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
				FSlateApplication::Get().ProcessKeyDownEvent(EscDown);
				FSlateApplication::Get().ProcessKeyUpEvent(EscUp);
				Test->TestFalse(TEXT("Esc closed Controls back to Main Menu"), MenuWidget->IsControlsScreenOpen());
				// Pressing Esc again on root Main Menu stays cleanly in Main Menu
				FSlateApplication::Get().ProcessKeyDownEvent(EscDown);
				FSlateApplication::Get().ProcessKeyUpEvent(EscUp);
				Test->TestFalse(TEXT("Root Main Menu Esc leaves Controls closed and stays active"), MenuWidget->IsControlsScreenOpen());
			}
			else if (MenuWidget->ControlsScreenHost)
			{
				MenuWidget->ControlsScreenHost->OnControlsClosed.Broadcast();
			}
			Test->TestFalse(TEXT("Controls closed back to Main Menu"), MenuWidget->IsControlsScreenOpen());
			// Configure the 2-room UI3 prototype target so Play/Replay test transitions between L_ArchitecturePrototype & L_PersistenceTest cleanly
			TArray<FRoomCampaignEntry> UIProtoRooms;
			FRoomCampaignEntry UIProtoRoom1;
			UIProtoRoom1.MapName = TEXT("L_ArchitecturePrototype");
			UIProtoRoom1.RoomId = TEXT("Room_01_Chamber");
			UIProtoRoom1.RoomDisplayName = FText::FromString(TEXT("Chamber 1: Architectural Slice"));
			UIProtoRoom1.RoomObjective = FText::FromString(TEXT("Manipulate linked blocks and reach the upper exit doorway."));
			UIProtoRoom1.CompletionRewardPoints = 0;
			UIProtoRooms.Add(UIProtoRoom1);

			FRoomCampaignEntry UIProtoRoom2;
			UIProtoRoom2.MapName = TEXT("L_PersistenceTest");
			UIProtoRoom2.RoomId = TEXT("Room_02_Persistence");
			UIProtoRoom2.RoomDisplayName = FText::FromString(TEXT("Chamber 2: Persistence Verification"));
			UIProtoRoom2.RoomObjective = FText::FromString(TEXT("Use persisted group states and reach the final chamber exit."));
			UIProtoRoom2.CompletionRewardPoints = 0;
			UIProtoRooms.Add(UIProtoRoom2);
			RunSub->ConfigureCampaignRooms(UIProtoRooms);

			MenuWidget->TriggerPlayAction();
			return true;
		}
		return false;
	}

	if (Step == 2)
	{
		if (LevelName != TEXT("L_ArchitecturePrototype"))
		{
			if (Ticks > 240)
			{
				Test->AddError(FString::Printf(TEXT("[UI3 Step 2] Timed out waiting for L_ArchitecturePrototype (current=%s)"), *LevelName));
				return true;
			}
			return false;
		}

		ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
		AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
		AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
		UJamGameHUDWidget* HUD = PC ? Cast<UJamGameHUDWidget>(PC->GetGameplayHUDWidget()) : nullptr;
		if (!RoomMgr || RoomMgr->GetRegisteredBlockCount() < 6 || !PC || !Char || !HUD)
		{
			if (Ticks > 240)
			{
				Test->AddError(TEXT("[UI3 Step 2] Timed out waiting for Room 1 actors / HUD"));
				return true;
			}
			return false;
		}

		UJamPauseMenuWidget* PauseW = Cast<UJamPauseMenuWidget>(HUD->GetWidgetFromName(TEXT("PauseMenuWidget")));
		UJamFailureScreenWidget* FailW = Cast<UJamFailureScreenWidget>(HUD->GetWidgetFromName(TEXT("FailureScreenWidget")));
		UJamRoomCompleteScreenWidget* RoomCompleteW = Cast<UJamRoomCompleteScreenWidget>(HUD->GetWidgetFromName(TEXT("RoomCompleteScreenWidget")));
		UManipulationComponent* Manip = Char->GetManipulationComponent();
		Test->TestNotNull(TEXT("PauseMenuWidget exists"), PauseW);
		Test->TestNotNull(TEXT("FailureScreenWidget exists"), FailW);
		Test->TestNotNull(TEXT("RoomCompleteScreenWidget exists"), RoomCompleteW);
		if (!PauseW || !FailW || !RoomCompleteW || !Manip)
		{
			return true;
		}

		if (SubPhase == 0)
		{
			// Confirm MainMenu widget was torn down across map travel and fresh run started cleanly
			TArray<UUserWidget*> LeftoverMenus;
			UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, LeftoverMenus, UJamMainMenuWidget::StaticClass(), true);
			Test->TestEqual(TEXT("MainMenu torn down on map travel"), LeftoverMenus.Num(), 0);
			Test->TestEqual(TEXT("Fresh run starts at 10 pts"), RunSub->GetManipulationPoints(), 10);
			Test->TestEqual(TEXT("Fresh run starts Group X Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Neutral);

			Test->TestTrue(TEXT("Open Pause Menu"), PC->RequestPauseGame());
			Test->TestTrue(TEXT("Gameplay input blocked behind Pause"), PC->IsGameplayInputBlocked());
			Test->TestTrue(TEXT("Manipulation locked behind Pause"), Manip->IsManipulationLocked());
			Test->TestEqual(TEXT("PauseMenuWidget visible"), PauseW->GetVisibility(), ESlateVisibility::Visible);
			SubPhase = 1;
		}

		if (SubPhase == 1)
		{
			if (!MaybeWaitAndCapture(World, TEXT("03_pause_menu.png")))
			{
				return false;
			}
			PauseW->ShowControlsSubScreen(true);
			Test->TestTrue(TEXT("Controls sub-screen open in Pause"), PauseW->IsControlsSubScreenOpen());
			Test->TestTrue(TEXT("Opening Controls keeps game paused"), PC->IsGamePausedState());
			SubPhase = 2;
		}

		if (SubPhase == 2)
		{
			if (!MaybeWaitAndCapture(World, TEXT("04_pause_controls.png")))
			{
				return false;
			}
			if (FSlateApplication::IsInitialized())
			{
				const FKeyEvent EscDown(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
				const FKeyEvent EscUp(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
				FSlateApplication::Get().ProcessKeyDownEvent(EscDown);
				FSlateApplication::Get().ProcessKeyUpEvent(EscUp);
			}
			else if (PauseW->ControlsScreenHost)
			{
				PauseW->ControlsScreenHost->OnControlsClosed.Broadcast();
			}
			Test->TestFalse(TEXT("Esc closed Controls inside Pause"), PauseW->IsControlsSubScreenOpen());
			Test->TestTrue(TEXT("Esc closing Pause->Controls keeps game paused"), PC->IsGamePausedState());

			PauseW->ShowConfirmAbandonDialog(true);
			Test->TestTrue(TEXT("Abandon confirmation visible before leaving run"), PauseW->IsConfirmAbandonOpen());
			SubPhase = 3;
		}

		if (SubPhase == 3)
		{
			if (!MaybeWaitAndCapture(World, TEXT("05_pause_confirm_abandon.png")))
			{
				return false;
			}
			if (FSlateApplication::IsInitialized())
			{
				const FKeyEvent EscDown(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
				const FKeyEvent EscUp(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
				FSlateApplication::Get().ProcessKeyDownEvent(EscDown);
				FSlateApplication::Get().ProcessKeyUpEvent(EscUp);
				Test->TestFalse(TEXT("Esc cancelled Abandon confirmation"), PauseW->IsConfirmAbandonOpen());
				Test->TestTrue(TEXT("Cancelling Abandon via Esc keeps game paused"), PC->IsGamePausedState());

				// Pressing Esc again on Root Pause Menu resumes gameplay cleanly via IA_Pause
				FSlateApplication::Get().ProcessKeyDownEvent(EscDown);
				FSlateApplication::Get().ProcessKeyUpEvent(EscUp);
				Test->TestFalse(TEXT("Root Pause Esc resumes gameplay"), PC->IsGamePausedState());
			}
			else
			{
				PauseW->ShowConfirmAbandonDialog(false);
				Test->TestTrue(TEXT("Resume closes Pause & clears input block"), PC->RequestResumeGame());
			}
			Test->TestFalse(TEXT("Gameplay input unlocked after Resume"), PC->IsGameplayInputBlocked());

			// Pause -> Retry test (verify points spent before Pause restore cleanly)
			Test->TestTrue(TEXT("Spend 1 pt (X->Blue)"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue));
			Test->TestTrue(TEXT("Pause before Retry"), PC->RequestPauseGame());
			PauseW->OnRetryRequested.Broadcast();
			Test->TestFalse(TEXT("Pause Retry unpauses cleanly"), PC->IsGamePausedState());
			Test->TestEqual(TEXT("Pause Retry restores 10 pts"), RunSub->GetManipulationPoints(), 10);
			Test->TestEqual(TEXT("Pause Retry restores Group X Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Neutral);

			// Zero points alone never triggers failure
			RunSub->DebugSetManipulationPoints(0);
			Test->TestFalse(TEXT("Zero points alone never triggers failure"), RunSub->IsRoomFailed());
			RunSub->DebugSetManipulationPoints(10);

			// Spend 1 pt then trigger Hazard Failure -> Failure Screen -> Retry Room
			Test->TestTrue(TEXT("Spend 1 pt before Failure"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue));
			Test->TestTrue(TEXT("Trigger Hazard Failure"), RunSub->TriggerRoomFailure(ERoomFailureReason::FellOutOfBounds, FText::FromString(TEXT("Fell into pit."))));
			Test->TestEqual(TEXT("FailureScreenWidget visible"), FailW->GetVisibility(), ESlateVisibility::Visible);
			Test->TestTrue(TEXT("Failure shows actual reason type"),
				FailW->Txt_FailureReasonType && FailW->Txt_FailureReasonType->GetText().ToString().Contains(TEXT("FELL INTO HAZARD PIT")));
			SubPhase = 4;
		}

		if (SubPhase == 4)
		{
			if (!MaybeWaitAndCapture(World, TEXT("06_failure_screen.png")))
			{
				return false;
			}
			FailW->OnRetryRequested.Broadcast();
			Test->TestEqual(TEXT("Failure Retry restores Playing"), RunSub->GetRoomLifecycleState(), ERoomLifecycleState::Playing);
			Test->TestEqual(TEXT("Failure Retry restores 10 pts"), RunSub->GetManipulationPoints(), 10);

			// Optional Room Completion Confirmation test -> Continue to Room 2
			RunSub->SetRequireConfirmationToAdvance(true);
			Test->TestTrue(TEXT("Spend 1 pt before Room 1 exit"), RunSub->TryChangeGroupProperty(EPuzzleGroup::X, EPuzzleProperty::Blue));
			Test->TestTrue(TEXT("Complete Room 1 in confirmation mode"), RunSub->TriggerRoomCompletion(nullptr, NAME_None, 0));
			Test->TestEqual(TEXT("RoomCompleteScreenWidget visible in confirmation mode"), RoomCompleteW->GetVisibility(), ESlateVisibility::Visible);
			Test->TestTrue(TEXT("RoomComplete shows spent 01 & remaining 09"),
				RoomCompleteW->Txt_PointsSpentValue && RoomCompleteW->Txt_PointsSpentValue->GetText().ToString().Contains(TEXT("01")) &&
				RoomCompleteW->Txt_PointsRemainingValue && RoomCompleteW->Txt_PointsRemainingValue->GetText().ToString().Contains(TEXT("09")));
			Test->TestEqual(TEXT("Reward hidden when 0"), RoomCompleteW->Txt_RewardEarned ? RoomCompleteW->Txt_RewardEarned->GetVisibility() : ESlateVisibility::Collapsed, ESlateVisibility::Collapsed);
			SubPhase = 5;
		}

		if (SubPhase == 5)
		{
			if (!MaybeWaitAndCapture(World, TEXT("07_room_complete.png")))
			{
				return false;
			}
			RoomCompleteW->OnContinueRequested.Broadcast();
			return true;
		}
		return false;
	}

	if (Step == 3)
	{
		if (LevelName != TEXT("L_PersistenceTest"))
		{
			if (Ticks > 240)
			{
				Test->AddError(FString::Printf(TEXT("[UI3 Step 3] Timed out waiting for L_PersistenceTest (current=%s)"), *LevelName));
				return true;
			}
			return false;
		}

		AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
		UJamGameHUDWidget* HUD = PC ? Cast<UJamGameHUDWidget>(PC->GetGameplayHUDWidget()) : nullptr;
		UJamCampaignCompleteScreenWidget* CampW = HUD ? Cast<UJamCampaignCompleteScreenWidget>(HUD->GetWidgetFromName(TEXT("CampaignCompleteScreenWidget"))) : nullptr;
		if (!PC || !HUD || !CampW)
		{
			if (Ticks > 240)
			{
				Test->AddError(TEXT("[UI3 Step 3] Timed out waiting for L_PersistenceTest HUD"));
				return true;
			}
			return false;
		}

		if (SubPhase == 0)
		{
			// Restore default immediate advance setting cleanly
			RunSub->SetRequireConfirmationToAdvance(false);
			Test->TestEqual(TEXT("Room 2/2 persisted 9 pts"), RunSub->GetManipulationPoints(), 9);
			Test->TestTrue(TEXT("Trigger final Room 2 completion"), RunSub->TriggerRoomCompletion(nullptr, NAME_None, 0));
			Test->TestEqual(TEXT("CampaignCompleteScreenWidget visible"), CampW->GetVisibility(), ESlateVisibility::Visible);
			Test->TestTrue(TEXT("CampaignComplete shows 02 chambers & 09 pts"),
				CampW->Txt_RoomsCompletedValue && CampW->Txt_RoomsCompletedValue->GetText().ToString().Contains(TEXT("02")) &&
				CampW->Txt_FinalPointsValue && CampW->Txt_FinalPointsValue->GetText().ToString().Contains(TEXT("09")));
			SubPhase = 1;
		}

		if (SubPhase == 1)
		{
			if (!MaybeWaitAndCapture(World, TEXT("08_campaign_complete.png")))
			{
				return false;
			}
			// Final Room -> Campaign Completion -> Play Again -> Fresh Room 1
			CampW->OnReplayRequested.Broadcast();
			return true;
		}
		return false;
	}

	if (Step == 4)
	{
		if (LevelName != TEXT("L_ArchitecturePrototype"))
		{
			if (Ticks > 240)
			{
				Test->AddError(FString::Printf(TEXT("[UI3 Step 4] Timed out returning to L_ArchitecturePrototype after Replay (current=%s)"), *LevelName));
				return true;
			}
			return false;
		}

		AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
		UJamGameHUDWidget* HUD = PC ? Cast<UJamGameHUDWidget>(PC->GetGameplayHUDWidget()) : nullptr;
		if (!PC || !HUD)
		{
			return false;
		}

		// Verify Replay reset campaign cleanly AND Return to Main Menu returns to L_MainMenu
		Test->TestEqual(TEXT("Replay reset balance to 10"), RunSub->GetManipulationPoints(), 10);
		Test->TestEqual(TEXT("Replay reset Group X Neutral"), RunSub->GetGroupProperty(EPuzzleGroup::X), EPuzzleProperty::Neutral);
		Test->TestTrue(TEXT("ReturnToMainMenu succeeds from Replay run"), RunSub->ReturnToMainMenu());
		return true;
	}

	if (Step == 5)
	{
		if (LevelName != TEXT("L_MainMenu"))
		{
			if (Ticks > 240)
			{
				Test->AddError(FString::Printf(TEXT("[UI3 Step 5] Timed out returning to L_MainMenu (current=%s)"), *LevelName));
				return true;
			}
			return false;
		}

		TArray<UUserWidget*> LeftoverHUDs;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World, LeftoverHUDs, UJamGameHUDWidget::StaticClass(), true);
		Test->TestEqual(TEXT("GameHUD torn down when returning to Main Menu"), LeftoverHUDs.Num(), 0);
		return true;
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamUI3MenuLifecycleAndFullFlowTest,
	"JamStarter.UI3.MenuLifecycleAndFullFlow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FJamUI3MenuLifecycleAndFullFlowTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_MainMenu"));
	ADD_LATENT_AUTOMATION_COMMAND(FUI3MenuFlowStepCommand(this, 1));
	ADD_LATENT_AUTOMATION_COMMAND(FUI3MenuFlowStepCommand(this, 2));
	ADD_LATENT_AUTOMATION_COMMAND(FUI3MenuFlowStepCommand(this, 3));
	ADD_LATENT_AUTOMATION_COMMAND(FUI3MenuFlowStepCommand(this, 4));
	ADD_LATENT_AUTOMATION_COMMAND(FUI3MenuFlowStepCommand(this, 5));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamUI3ConfigurableMenuPresentationTest,
	"JamStarter.UI3.ConfigurableMenuPresentation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamUI3ConfigurableMenuPresentationTest::RunTest(const FString& Parameters)
{
	UTexture2D* SwapTex = LoadObject<UTexture2D>(nullptr, TEXT("/Engine/EngineMaterials/DefaultWhiteGrid.DefaultWhiteGrid"));
	USlateBrushAsset* SwapBrush = LoadObject<USlateBrushAsset>(nullptr, TEXT("/Game/UI/Style/SB_HUD_SelectorSelected.SB_HUD_SelectorSelected"));
	UFont* RobotoFont = LoadObject<UFont>(nullptr, TEXT("/Engine/EngineFonts/Roboto.Roboto"));
	TestNotNull(TEXT("Swap texture"), SwapTex);
	TestNotNull(TEXT("Swap brush"), SwapBrush);
	TestNotNull(TEXT("Roboto font"), RobotoFont);
	if (!SwapTex || !SwapBrush || !RobotoFont)
	{
		return false;
	}

	FTestWorldWrapper WorldWrapper;
	TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game));
	UWorld* World = WorldWrapper.GetTestWorld();
	TestTrue(TEXT("BeginPlay"), WorldWrapper.BeginPlayInTestWorld());

	UClass* MainMenuCls = LoadClass<UJamMainMenuWidget>(nullptr, TEXT("/Game/UI/Widgets/Menus/WBP_MainMenu.WBP_MainMenu_C"));
	UClass* FailCls = LoadClass<UJamFailureScreenWidget>(nullptr, TEXT("/Game/UI/Widgets/Menus/WBP_FailureScreen.WBP_FailureScreen_C"));
	UClass* RoomCompCls = LoadClass<UJamRoomCompleteScreenWidget>(nullptr, TEXT("/Game/UI/Widgets/Menus/WBP_RoomCompleteScreen.WBP_RoomCompleteScreen_C"));
	UClass* CampCompCls = LoadClass<UJamCampaignCompleteScreenWidget>(nullptr, TEXT("/Game/UI/Widgets/Menus/WBP_CampaignCompleteScreen.WBP_CampaignCompleteScreen_C"));
	TestNotNull(TEXT("WBP_MainMenu loads"), MainMenuCls);
	TestNotNull(TEXT("WBP_FailureScreen loads"), FailCls);
	TestNotNull(TEXT("WBP_RoomCompleteScreen loads"), RoomCompCls);
	TestNotNull(TEXT("WBP_CampaignCompleteScreen loads"), CampCompCls);
	if (!MainMenuCls || !FailCls || !RoomCompCls || !CampCompCls)
	{
		return false;
	}

	UJamMainMenuWidget* MenuW = CreateWidget<UJamMainMenuWidget>(World, MainMenuCls);
	MenuW->GameTitleText = FText::FromString(TEXT("RENAMED JAM TITLE"));
	MenuW->BackgroundTexture = SwapTex;
	MenuW->CustomPanelTexture = SwapTex;
	MenuW->ButtonHoverBrushAsset = SwapBrush;
	MenuW->TitleFont = FSlateFontInfo(RobotoFont, 30, TEXT("Bold"));
	MenuW->ApplyPresentationDefaults();

	TestEqual(TEXT("Custom GameTitleText applied"), MenuW->Txt_GameTitle->GetText().ToString(), FString(TEXT("RENAMED JAM TITLE")));
	TestEqual(TEXT("Img_Background becomes visible with texture"), MenuW->Img_Background->GetVisibility(), ESlateVisibility::HitTestInvisible);
	TestEqual(TEXT("CustomPanelTexture applied to Border_MainCardOuter"), MenuW->Border_MainCardOuter->Background.GetResourceObject(), static_cast<UObject*>(SwapTex));
	TestTrue(TEXT("Custom ButtonHoverBrushAsset applied to Btn_Play"), FMath::IsNearlyEqual(MenuW->Btn_Play->GetStyle().Hovered.OutlineSettings.Width, SwapBrush->Brush.OutlineSettings.Width, 0.01f));

	UJamFailureScreenWidget* FailW = CreateWidget<UJamFailureScreenWidget>(World, FailCls);
	FailW->FailureHeadingText = FText::FromString(TEXT("CUSTOM FAIL HEADING"));
	FailW->FailureIconTexture = SwapTex;
	FailW->FailureAccentColor = FLinearColor(0.95f, 0.2f, 0.2f, 1.0f);
	FailW->ApplyPresentationDefaults();
	TestEqual(TEXT("Custom failure heading applied"), FailW->Txt_FailureHeading->GetText().ToString(), FString(TEXT("CUSTOM FAIL HEADING")));
	TestEqual(TEXT("FailureIcon visible when set"), FailW->Img_FailureIcon->GetVisibility(), ESlateVisibility::HitTestInvisible);

	// Escape navigation hierarchy verification (MainMenu Controls -> MainMenu, Root MainMenu no-op, Pause Controls -> Pause, Abandon -> Pause, Root Pause -> Unhandled for IA_Pause)
	UClass* PauseCls = LoadClass<UJamPauseMenuWidget>(nullptr, TEXT("/Game/UI/Widgets/Menus/WBP_PauseMenu.WBP_PauseMenu_C"));
	TestNotNull(TEXT("WBP_PauseMenu loads"), PauseCls);
	if (!PauseCls)
	{
		return false;
	}
	UJamPauseMenuWidget* PauseW = CreateWidget<UJamPauseMenuWidget>(World, PauseCls);
	TestNotNull(TEXT("CreateWidget PauseMenu"), PauseW);
	if (!PauseW)
	{
		return false;
	}

	// Build Slate widgets & trigger NativeConstruct BEFORE testing interactive Esc transitions
	TSharedRef<SWidget> MenuSlate = MenuW->TakeWidget();
	TSharedRef<SWidget> PauseSlate = PauseW->TakeWidget();
	TSharedPtr<SWidget> MenuCtrlSlate = MenuW->ControlsScreenHost ? MenuW->ControlsScreenHost->TakeWidget() : TSharedPtr<SWidget>();
	TSharedPtr<SWidget> PauseCtrlSlate = PauseW->ControlsScreenHost ? PauseW->ControlsScreenHost->TakeWidget() : TSharedPtr<SWidget>();

	const FKeyEvent EscEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
	MenuW->ShowControlsScreen(true);
	if (MenuCtrlSlate.IsValid())
	{
		const FReply CtrlEscReply = MenuCtrlSlate->OnKeyDown(FGeometry(), EscEvent);
		TestTrue(TEXT("ControlsScreen handles Esc"), CtrlEscReply.IsEventHandled());
		TestFalse(TEXT("Esc closes MainMenu Controls cleanly"), MenuW->IsControlsScreenOpen());
	}
	const FReply RootMainEscReply = MenuSlate->OnKeyDown(FGeometry(), EscEvent);
	TestTrue(TEXT("Root MainMenu swallows Esc safely without quitting"), RootMainEscReply.IsEventHandled());

	PauseW->ShowControlsSubScreen(true);
	if (PauseCtrlSlate.IsValid())
	{
		const FReply PauseCtrlEscReply = PauseCtrlSlate->OnKeyDown(FGeometry(), EscEvent);
		TestTrue(TEXT("Pause ControlsScreen handles Esc"), PauseCtrlEscReply.IsEventHandled());
		TestFalse(TEXT("Esc closes Pause Controls cleanly"), PauseW->IsControlsSubScreenOpen());
	}
	PauseW->ShowConfirmAbandonDialog(true);
	const FReply AbandonEscReply = PauseSlate->OnKeyDown(FGeometry(), EscEvent);
	TestTrue(TEXT("Pause ConfirmAbandon handles Esc"), AbandonEscReply.IsEventHandled());
	TestFalse(TEXT("Esc cancels Abandon confirmation cleanly"), PauseW->IsConfirmAbandonOpen());

	const FReply RootPauseEscReply = PauseSlate->OnKeyDown(FGeometry(), EscEvent);
	TestTrue(TEXT("Root Pause handles Esc cleanly to request authoritative Resume without double-toggling"), RootPauseEscReply.IsEventHandled());

	return true;
}

// =============================================================================
// UI.4B + UI.5A Advanced Mechanics HUD, Modal Tutorials, Plates/Gates & Audio Tests
// =============================================================================

namespace JamUI4BTestHelpers
{
	static int32 CountRecordsByTag(const UJamAudioSubsystem* AudioSub, FName Tag)
	{
		if (!AudioSub)
		{
			return 0;
		}
		int32 Count = 0;
		for (const FJamAudioPlaybackRecord& Rec : AudioSub->GetRecentPlaybackRecords())
		{
			if (Rec.EventTag == Tag)
			{
				++Count;
			}
		}
		return Count;
	}
}

class FUI4BAdvancedHUDCommand : public IAutomationLatentCommand
{
public:
	FUI4BAdvancedHUDCommand(FAutomationTestBase* InTest)
		: Test(InTest)
	{
	}
	virtual bool Update() override;

private:
	FAutomationTestBase* Test = nullptr;
	int32 Ticks = 0;
	int32 Phase = 0;
	int32 WaitTicks = 0;
	bool bPhaseActionDone = false;
	float PausedRemainingCheck = -1.0f;
	TWeakObjectPtr<APropertyBlock> TempGreenWeight;
	TWeakObjectPtr<APuzzlePressurePlate> CachedTimedPlate;
};

bool FUI4BAdvancedHUDCommand::Update()
{
	++Ticks;
	UWorld* World = JamUI2BTestHelpers::FindActiveGameWorld();
	if (!World)
	{
		if (Ticks > 240)
		{
			Test->AddError(TEXT("[UI4B] Timed out waiting for PIE world"));
			return true;
		}
		return false;
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);
	if (LevelName != TEXT("L_AdvancedMechanismsTest"))
	{
		if (Ticks > 240)
		{
			Test->AddError(FString::Printf(TEXT("[UI4B] Timed out waiting for L_AdvancedMechanismsTest (got %s)"), *LevelName));
			return true;
		}
		return false;
	}

	UJamRunSubsystem* RunSub = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
	AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
	AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	UJamGameHUDWidget* HUD = PC ? Cast<UJamGameHUDWidget>(PC->GetGameplayHUDWidget()) : nullptr;
	if (!RunSub || !RoomMgr || !PC || !Char || !HUD || !Char->GetManipulationComponent())
	{
		if (Ticks > 240)
		{
			Test->AddError(TEXT("[UI4B] Timed out waiting for L_AdvancedMechanismsTest HUD & actors"));
			return true;
		}
		return false;
	}

	UManipulationComponent* Manip = Char->GetManipulationComponent();
	UJamPropertySlotWidget* SlotRed = Cast<UJamPropertySlotWidget>(HUD->GetWidgetFromName(TEXT("Slot_Red")));
	UJamPropertySlotWidget* SlotBlue = Cast<UJamPropertySlotWidget>(HUD->GetWidgetFromName(TEXT("Slot_Blue")));
	UJamPropertySlotWidget* SlotGreen = Cast<UJamPropertySlotWidget>(HUD->GetWidgetFromName(TEXT("Slot_Green")));
	UJamTutorialModalWidget* TutModal = Cast<UJamTutorialModalWidget>(HUD->GetWidgetFromName(TEXT("TutorialModalWidget")));
	UJamPauseMenuWidget* PauseW = Cast<UJamPauseMenuWidget>(HUD->GetWidgetFromName(TEXT("PauseMenuWidget")));
	UBorder* TimedOuter = Cast<UBorder>(HUD->GetWidgetFromName(TEXT("Border_TimedPlatesOuter")));
	UTextBlock* TimedList = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_TimedPlatesList")));
	UTextBlock* FeedbackTxt = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_FeedbackBanner")));
	UTextBlock* PvTarget = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_PreviewTarget")));
	UTextBlock* PvDet = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_PreviewDetails")));

	const FString ShotDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_UI4B_SHOT_DIR"));
	auto CaptureShot = [&ShotDir, World, this](const FString& FileName) -> bool
	{
		if (ShotDir.IsEmpty())
		{
			return true;
		}
		if (GEngine && WaitTicks == 0)
		{
			GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
		}
		++WaitTicks;
		if (WaitTicks == 8)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::Combine(ShotDir, FileName), true, false);
		}
		if (WaitTicks >= 18)
		{
			WaitTicks = 0;
			return true;
		}
		return false;
	};

	if (Phase == 0)
	{
		if (!bPhaseActionDone)
		{
			RunSub->ResetRunState();
			RunSub->ResetTutorialCatalogToDefault();
			PC->RequestRetryRoom();

			Test->TestTrue(TEXT("Tutorial presentation readiness active when WBP_GameHUD mounted"), RunSub->IsTutorialPresentationReady());
			Test->TestNotNull(TEXT("TutorialModalWidget bound"), TutModal);
			Test->TestNotNull(TEXT("Border_TimedPlatesOuter bound"), TimedOuter);

			// 1. Progressive property availability
			RunSub->SetCurrentAllowedPropertiesMask(JamPuzzleUtils::BlueOnlyPropertiesMask);
			Test->TestTrue(TEXT("Slot_Blue available"), SlotBlue && SlotBlue->IsPropertyAvailable());
			Test->TestFalse(TEXT("Slot_Red locked"), SlotRed && SlotRed->IsPropertyAvailable());
			Test->TestFalse(TEXT("Slot_Green locked"), SlotGreen && SlotGreen->IsPropertyAvailable());
			Test->TestFalse(TEXT("Selecting locked Red rejected"), Manip->SelectProperty(EPuzzleProperty::Red));
			Test->TestEqual(TEXT("Selected property remains legal Blue"), Manip->GetSelectedProperty(), EPuzzleProperty::Blue);
			bPhaseActionDone = true;
		}

		if (!CaptureShot(TEXT("ui4b_01_progressive_lock_hud.png")))
		{
			return false;
		}

		// Unlock all properties -> verify transient unlock feedback
		RunSub->SetCurrentAllowedPropertiesMask(JamPuzzleUtils::AllPropertiesMask);
		Test->TestTrue(TEXT("Slot_Red unlocked"), SlotRed && SlotRed->IsPropertyAvailable());
		Test->TestTrue(TEXT("Slot_Green unlocked"), SlotGreen && SlotGreen->IsPropertyAvailable());
		Test->TestTrue(TEXT("Property unlock banner shown"), FeedbackTxt && FeedbackTxt->GetText().ToString().Contains(TEXT("PROPERTY UNLOCKED")));
		Phase = 1;
		bPhaseActionDone = false;
	}

	if (Phase == 1)
	{
		if (!bPhaseActionDone)
		{
			// 2. Property Locking preview + commit + Group vs Effective distinction
			APropertyBlock* LockableBlock = nullptr;
			for (TActorIterator<APropertyBlock> It(World); It; ++It)
			{
				if (It->IsAlive() && It->CanPermanentlyLockProperty())
				{
					LockableBlock = *It;
					break;
				}
			}
			Test->TestNotNull(TEXT("Found lockable block in L_AdvancedMechanismsTest"), LockableBlock);
			if (LockableBlock)
			{
				Test->TestTrue(TEXT("Select Blue"), Manip->SelectProperty(EPuzzleProperty::Blue));
				Char->SetActorLocation(FVector(-660.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
				const FVector RayOrigin = LockableBlock->GetActorLocation() + FVector(0.0f, 400.0f, 0.0f);
				Manip->UpdateTargetingFromWorldRay(RayOrigin, FVector(0.0f, -1.0f, 0.0f));
				Test->TestTrue(TEXT("Lockable target valid"), Manip->HasValidDirectTarget());
				Test->TestTrue(TEXT("Preview mentions WILL LOCK"), PvDet && PvDet->GetText().ToString().Contains(TEXT("WILL LOCK")));
			}
			bPhaseActionDone = true;
		}

		if (!CaptureShot(TEXT("ui4b_02_lock_preview.png")))
		{
			return false;
		}

		APropertyBlock* LockableBlock = nullptr;
		for (TActorIterator<APropertyBlock> It(World); It; ++It)
		{
			if (It->IsAlive() && It->CanPermanentlyLockProperty())
			{
				LockableBlock = *It;
				break;
			}
		}
		if (LockableBlock)
		{
			Char->SetActorLocation(FVector(-660.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
			const FVector RayOrigin = LockableBlock->GetActorLocation() + FVector(0.0f, 400.0f, 0.0f);
			Manip->UpdateTargetingFromWorldRay(RayOrigin, FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("Commit Blue triggers lock"), Manip->ConfirmManipulation());
			Test->TestTrue(TEXT("LockableBlock now permanently locked"), LockableBlock->IsPropertyLocked());

			// Target locked block again with Red selected -> verify Group vs Effective distinction
			Test->TestTrue(TEXT("Select Red"), Manip->SelectProperty(EPuzzleProperty::Red));
			Manip->UpdateTargetingFromWorldRay(RayOrigin, FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("Preview target notes BLOCK LOCKED"), PvTarget && PvTarget->GetText().ToString().Contains(TEXT("BLOCK LOCKED")));
			Test->TestTrue(TEXT("Preview details note LOCKED UNAFFECTED"), PvDet && PvDet->GetText().ToString().Contains(TEXT("LOCKED UNAFFECTED")));
		}
		Phase = 2;
		bPhaseActionDone = false;
	}

	if (Phase == 2)
	{
		if (!bPhaseActionDone)
		{
			// 3. Timed pressure plate HUD countdown + Pause freeze + Latch + Gate ClosingBlocked
			APuzzlePressurePlate* TimedPlate = nullptr;
			APuzzlePressurePlate* LatchPlate = nullptr;
			AMechanicalGateActor* AnyGate = nullptr;
			for (TActorIterator<APuzzlePressurePlate> It(World); It; ++It)
			{
				if (It->GetPlateMode() == EPressurePlateMode::Timed && !TimedPlate) TimedPlate = *It;
				if (It->GetPlateMode() == EPressurePlateMode::Latch && !LatchPlate) LatchPlate = *It;
			}
			for (TActorIterator<AMechanicalGateActor> It(World); It; ++It)
			{
				AnyGate = *It;
				break;
			}

			CachedTimedPlate = TimedPlate;
			Test->TestEqual(TEXT("Timed plates HUD collapsed initially"), TimedOuter ? TimedOuter->GetVisibility() : ESlateVisibility::Visible, ESlateVisibility::Collapsed);
			if (TimedPlate)
			{
				APropertyBlock* TempGreen = World->SpawnActorDeferred<APropertyBlock>(APropertyBlock::StaticClass(), FTransform(TimedPlate->GetActorLocation() + FVector(0.0f, 0.0f, 52.0f)), nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
				if (TempGreen)
				{
					TempGreen->ConfigureForTest(EPuzzleGroup::Circle, TEXT("UI4B_TimedWeight"), FVector(100.0f, 100.0f, 100.0f));
					TempGreen->FinishSpawning(FTransform(TimedPlate->GetActorLocation() + FVector(0.0f, 0.0f, 52.0f)));
					TempGreenWeight = TempGreen;
					Test->TestTrue(TEXT("Turn Circle Green for Timed plate"), RunSub->TryChangeGroupProperty(EPuzzleGroup::Circle, EPuzzleProperty::Green) || RunSub->GetGroupProperty(EPuzzleGroup::Circle) == EPuzzleProperty::Green);
					TimedPlate->RequestEvaluatePlateState();
					HUD->RefreshAllFromAuthoritativeState();
					Test->TestTrue(TEXT("Timed plate activated"), TimedPlate->IsPlateActive());
					Test->TestEqual(TEXT("Timed plates HUD visible when active"), TimedOuter ? TimedOuter->GetVisibility() : ESlateVisibility::Collapsed, ESlateVisibility::SelfHitTestInvisible);
					Test->TestTrue(TEXT("Timed HUD lists PlateId & seconds"), TimedList && TimedList->GetText().ToString().Contains(TEXT("s /")));
					PausedRemainingCheck = TimedPlate->GetRemainingTime();
				}
			}
			if (AnyGate)
			{
				AnyGate->OnGateStateChanged.Broadcast(AnyGate, EMechanismGateState::ClosingBlocked);
				Test->TestTrue(TEXT("ClosingBlocked banner shown"), FeedbackTxt && FeedbackTxt->GetText().ToString().Contains(TEXT("GATE BLOCKED")));
			}
			if (LatchPlate)
			{
				LatchPlate->OnPlateStateChanged.Broadcast(LatchPlate, LatchPlate->GetPlateStateInfo());
			}
			bPhaseActionDone = true;
		}

		if (!CaptureShot(TEXT("ui4b_03_timed_plate_countdown.png")))
		{
			return false;
		}

		if (APropertyBlock* Temp = TempGreenWeight.Get())
		{
			Temp->Destroy();
			TempGreenWeight.Reset();
		}

		// 4. Trigger Modal Tutorial (verify Paused + Visible + Missing Media OK)
		Test->TestTrue(TEXT("Trigger Tut_BlueSupport modal"), RunSub->TriggerTutorial(TEXT("Tut_BlueSupport"), false));
		Test->TestTrue(TEXT("Tutorial modal active"), RunSub->IsTutorialModalActive());
		Test->TestTrue(TEXT("Gameplay paused by tutorial modal"), RunSub->IsPaused());
		if (APuzzlePressurePlate* TimedPlate = CachedTimedPlate.Get())
		{
			if (PausedRemainingCheck > 0.0f)
			{
				Test->TestTrue(TEXT("Timed plate freezes while tutorial modal active"), TimedPlate->GetRemainingTime() <= PausedRemainingCheck + 0.05f);
			}
		}
		Test->TestEqual(TEXT("TutorialModalWidget visible"), TutModal ? TutModal->GetVisibility() : ESlateVisibility::Collapsed, ESlateVisibility::Visible);
		Test->TestTrue(TEXT("Tutorial presents real-gameplay flipbook demo"), TutModal && TutModal->HasMediaPreviewActive());
		Phase = 3;
		bPhaseActionDone = false;
	}

	if (Phase == 3)
	{
		if (!CaptureShot(TEXT("ui4b_04_tutorial_modal.png")))
		{
			return false;
		}

		// Dismiss gameplay tutorial via Esc -> must unpause cleanly!
		if (TutModal)
		{
			const FKeyEvent EscEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
			const FReply TutReply = TutModal->TakeWidget()->OnKeyDown(FGeometry(), EscEvent);
			Test->TestTrue(TEXT("Tutorial modal Esc handled"), TutReply.IsEventHandled());
		}
		else
		{
			RunSub->DismissActiveTutorial();
		}
		Test->TestFalse(TEXT("Tutorial dismissed"), RunSub->IsTutorialModalActive());
		Test->TestFalse(TEXT("Game unpaused cleanly after tutorial dismissal"), RunSub->IsPaused());
		Test->TestFalse(TEXT("Manipulation unlocked after tutorial dismissal"), Manip->IsManipulationLocked());

		// Open Pause Menu -> verify Tutorial Library shows ONLY introduced tutorials (1, not unintroduced 5)
		Test->TestTrue(TEXT("Pause for Tutorial Library"), PC->RequestPauseGame());
		Test->TestEqual(TEXT("Replayable tutorial count == 1"), RunSub->GetReplayableTutorials().Num(), 1);
		if (PauseW)
		{
			PauseW->ShowTutorialLibraryScreen(true);
			Test->TestTrue(TEXT("TutorialLibraryHost open in Pause"), PauseW->IsTutorialLibraryOpen());
		}
		Phase = 4;
		bPhaseActionDone = false;
	}

	if (Phase == 4)
	{
		if (!CaptureShot(TEXT("ui4b_05_pause_tutorial_library.png")))
		{
			return false;
		}

		if (PauseW)
		{
			PauseW->ShowTutorialLibraryScreen(false);
			Test->TestTrue(TEXT("Replay Tut_BlueSupport from Pause"), RunSub->ReplayTutorial(TEXT("Tut_BlueSupport")));
			Test->TestTrue(TEXT("Replay tutorial active"), RunSub->IsTutorialModalActive());
			const FKeyEvent EscEvent(EKeys::Escape, FModifierKeysState(), 0, false, 0, 0);
			if (TutModal)
			{
				TutModal->TakeWidget()->OnKeyDown(FGeometry(), EscEvent);
			}
			Test->TestFalse(TEXT("Replay tutorial dismissed"), RunSub->IsTutorialModalActive());
			Test->TestTrue(TEXT("Game STAYS PAUSED after Pause replay dismissal"), PC->IsGamePausedState());
			Test->TestEqual(TEXT("PauseMenuWidget restored after replay"), PauseW->GetVisibility(), ESlateVisibility::Visible);
			PauseW->ShowTutorialLibraryScreen(false);
		}

		PC->RequestResumeGame();
		RunSub->ResetRunState();
		return true;
	}

	return false;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamUI4BAdvancedMechanicsHUDTest,
	"JamStarter.UI4B.AdvancedMechanicsHUD",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FJamUI4BAdvancedMechanicsHUDTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_AdvancedMechanismsTest"));
	ADD_LATENT_AUTOMATION_COMMAND(FUI4BAdvancedHUDCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

class FUI5AAudioLifecycleCommand : public IAutomationLatentCommand
{
public:
	FUI5AAudioLifecycleCommand(FAutomationTestBase* InTest, int32 InStep)
		: Test(InTest), Step(InStep)
	{
	}
	virtual bool Update() override;

private:
	FAutomationTestBase* Test = nullptr;
	int32 Step = 1;
	int32 Ticks = 0;
};

bool FUI5AAudioLifecycleCommand::Update()
{
	++Ticks;
	UWorld* World = JamUI2BTestHelpers::FindActiveGameWorld();
	if (!World)
	{
		if (Ticks > 240)
		{
			Test->AddError(FString::Printf(TEXT("[UI5A Step %d] Timed out waiting for world"), Step));
			return true;
		}
		return false;
	}

	UJamRunSubsystem* RunSub = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UJamRunSubsystem>() : nullptr;
	UJamAudioSubsystem* AudioSub = World->GetGameInstance() ? World->GetGameInstance()->GetSubsystem<UJamAudioSubsystem>() : nullptr;
	AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
	AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	if (!RunSub || !AudioSub || !PC || !Char || !Char->GetManipulationComponent())
	{
		if (Ticks > 240)
		{
			Test->AddError(FString::Printf(TEXT("[UI5A Step %d] Timed out waiting for subsystems/actors"), Step));
			return true;
		}
		return false;
	}

	const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);

	if (Step == 1)
	{
		if (LevelName != TEXT("L_ArchitecturePrototype"))
		{
			if (Ticks > 240)
			{
				Test->AddError(TEXT("[UI5A] Timed out waiting for L_ArchitecturePrototype"));
				return true;
			}
			return false;
		}

		// Configure 2-room prototype slice for UI5A final-room CampaignClear audio deduplication test
		TArray<FRoomCampaignEntry> UI5ProtoRooms;
		FRoomCampaignEntry UI5R1;
		UI5R1.MapName = TEXT("L_ArchitecturePrototype");
		UI5R1.RoomId = TEXT("Room_01_Chamber");
		UI5R1.CompletionRewardPoints = 0;
		UI5ProtoRooms.Add(UI5R1);

		FRoomCampaignEntry UI5R2;
		UI5R2.MapName = TEXT("L_PersistenceTest");
		UI5R2.RoomId = TEXT("Room_02_Persistence");
		UI5R2.CompletionRewardPoints = 0;
		UI5ProtoRooms.Add(UI5R2);
		RunSub->ConfigureCampaignRooms(UI5ProtoRooms);
		RunSub->NotifyRoomEntered(ARoomManager::FindForWorld(World), TEXT("L_ArchitecturePrototype"), TEXT("Room_01_Chamber"), FText::GetEmpty());

		// 1. Ambient started ONCE on entry without unintended gameplay SFX
		Test->TestTrue(TEXT("Chamber ambient active on entry"), AudioSub->HasActiveChamberAmbient());
		Test->TestTrue(TEXT("Ambient started at least once"), AudioSub->GetAmbientStartCount() >= 1);

		const int32 AmbientBeforeRetry = AudioSub->GetAmbientStartCount();
		AudioSub->ResetDiagnostics();

		// 2. Retry must NOT trigger Confirm, Grab, Release, Destroy, RoomClear, RoomFail, or duplicate ambient
		Test->TestTrue(TEXT("RetryRoom succeeds cleanly"), PC->RequestRetryRoom());
		Test->TestEqual(TEXT("Zero ConfirmManipulation audio during Retry"), JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("ConfirmManipulation")), 0);
		Test->TestEqual(TEXT("Zero GreenRelease audio during Retry"), JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("GreenRelease")), 0);
		Test->TestEqual(TEXT("Zero RedDestroy audio during Retry"), JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("RedDestroy")), 0);
		Test->TestEqual(TEXT("Zero RoomClear audio during Retry"), JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("RoomClear")), 0);
		Test->TestEqual(TEXT("Ambient start count did NOT reset/stack across Retry"), AudioSub->GetAmbientStartCount(), 0);

		// 3. Direct property selection + group commit emits ONCE (not per-block and not duplicated)
		UManipulationComponent* Manip = Char->GetManipulationComponent();
		APropertyBlock* BlockX = nullptr;
		for (TActorIterator<APropertyBlock> It(World); It; ++It)
		{
			if (It->GetGroup() == EPuzzleGroup::X && It->IsAlive())
			{
				BlockX = *It;
				break;
			}
		}
		Test->TestNotNull(TEXT("Found BlockX"), BlockX);
		if (BlockX)
		{
			AudioSub->ResetDiagnostics();
			Test->TestTrue(TEXT("Select Red"), Manip->SelectProperty(EPuzzleProperty::Red));
			Test->TestEqual(TEXT("SelectProperty emitted once"), JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("SelectProperty")), 1);

			Char->SetActorLocation(BlockX->GetActorLocation() + FVector(-140.0f, 0.0f, 20.0f), false, nullptr, ETeleportType::TeleportPhysics);
			Manip->UpdateTargetingFromWorldRay(BlockX->GetActorLocation() + FVector(0.0f, 400.0f, 0.0f), FVector(0.0f, -1.0f, 0.0f));
			Test->TestTrue(TEXT("Confirm Red commits cleanly"), Manip->ConfirmManipulation());
			Test->TestEqual(TEXT("ConfirmManipulation emitted ONCE even for multi-block group"), JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("ConfirmManipulation")), 1);

			// Reject same-property -> plays ActionRejected once
			Manip->ConfirmManipulation();
			Test->TestEqual(TEXT("ActionRejected emitted on no-op"), JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("ActionRejected")), 1);

			// Destroy individual Red block -> emits RedDestroy once and NOT UI_2D SFX_InteractPrompt
			const int32 UI2DBeforeInteract = JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("UI_2D"));
			Test->TestTrue(TEXT("Destroy Red via Interact"), Manip->Interact());
			Test->TestEqual(TEXT("RedDestroy emitted once"), JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("RedDestroy")), 1);
			Test->TestEqual(TEXT("No duplicate UI_2D interact sound on Red break"), JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("UI_2D")), UI2DBeforeInteract);
		}

		// Travel to Room 2 and verify ambient doesn't re-spawn/stack (same loop keeps playing)
		UGameplayStatics::OpenLevel(World, TEXT("L_PersistenceTest"));
		return true;
	}

	if (Step == 2)
	{
		if (LevelName != TEXT("L_PersistenceTest"))
		{
			if (Ticks > 240)
			{
				Test->AddError(TEXT("[UI5A] Timed out waiting for L_PersistenceTest"));
				return true;
			}
			return false;
		}

		Test->TestTrue(TEXT("Chamber ambient remains active after room transition"), AudioSub->HasActiveChamberAmbient());
		Test->TestEqual(TEXT("Chamber ambient did NOT stack/restart across OpenLevel"), AudioSub->GetAmbientStartCount(), 0);

		// Final room completion fires BOTH OnRoomCompleted and OnCampaignCompleted -> must only play 1 fanfare (CampaignClear)
		AudioSub->ResetDiagnostics();
		Test->TestTrue(TEXT("Trigger final room completion"), RunSub->TriggerRoomCompletion(nullptr, NAME_None, 0));
		Test->TestEqual(TEXT("No duplicate RoomClear stinger on final room"), JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("RoomClear")), 0);
		Test->TestEqual(TEXT("Single CampaignClear stinger on final room"), JamUI4BTestHelpers::CountRecordsByTag(AudioSub, TEXT("CampaignClear")), 1);

		RunSub->ResetRunState();
		return true;
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamUI5AAudioLifecycleAndDeduplicationTest,
	"JamStarter.UI5A.AudioLifecycleAndDeduplication",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FJamUI5AAudioLifecycleAndDeduplicationTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_ArchitecturePrototype"));
	ADD_LATENT_AUTOMATION_COMMAND(FUI5AAudioLifecycleCommand(this, 1));
	ADD_LATENT_AUTOMATION_COMMAND(FWaitForSpecifiedMapToLoadCommand(TEXT("L_PersistenceTest")));
	ADD_LATENT_AUTOMATION_COMMAND(FUI5AAudioLifecycleCommand(this, 2));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamReleaseV110PhaseBUXSettingsHintsPracticeTest,
	"JamStarter.ReleaseV110.PhaseB_UXSettingsHintsPracticeAndSaves",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamReleaseV110PhaseBUXSettingsHintsPracticeTest::RunTest(const FString& Parameters)
{
	FTestWorldWrapper WorldWrapper;
	if (!TestTrue(TEXT("CreateTestWorld"), WorldWrapper.CreateTestWorld(EWorldType::Game)))
	{
		return false;
	}
	UWorld* TestWorld = WorldWrapper.GetTestWorld();
	UGameInstance* GI = TestWorld ? TestWorld->GetGameInstance() : nullptr;
	if (!TestNotNull(TEXT("TestWorld"), TestWorld) || !TestNotNull(TEXT("GameInstance"), GI))
	{
		WorldWrapper.DestroyTestWorld(true);
		return false;
	}

	ARoomExitActor* ExitActor = TestWorld->SpawnActor<ARoomExitActor>(ARoomExitActor::StaticClass());
	WorldWrapper.BeginPlayInTestWorld();

	UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>();
	UJamPresentationSubsystem* Pres = GI->GetSubsystem<UJamPresentationSubsystem>();
	if (!TestNotNull(TEXT("RunSub"), RunSub) || !TestNotNull(TEXT("Pres"), Pres) || !TestNotNull(TEXT("ExitActor"), ExitActor))
	{
		WorldWrapper.EndPlayInTestWorld();
		WorldWrapper.DestroyTestWorld(true);
		return false;
	}

	Pres->ClearCampaignSave();

	// 1. Tutorials Off skips automatic popup without pausing/blocking, while explicit replay still works
	Pres->ApplyAndSaveSettings(0.65f, 0.85f, 0.70f, 0.45f, false, true, 1, 1920, 1080, 2, false, true);
	TestFalse(TEXT("Tutorials Off reflected in PresentationSubsystem"), Pres->AreTutorialsEnabled());
	TestTrue(TEXT("ReducedCameraEffects reflected in PresentationSubsystem"), Pres->AreReducedCameraEffectsEnabled());
	RunSub->SetTutorialPresentationReady(true);
	TestFalse(TEXT("Auto-tutorial skipped when Tutorials Off"), RunSub->TriggerTutorial(TEXT("Tut_BlueSupport"), false));
	TestFalse(TEXT("Modal NOT activated when Tutorials Off"), RunSub->IsTutorialModalActive());
	TestTrue(TEXT("Suppressed tutorial still unlocked in library"), RunSub->HasTutorialBeenIntroduced(TEXT("Tut_BlueSupport")));
	TestTrue(TEXT("Manual ReplayTutorial STILL opens tutorial even when Tutorials Off"), RunSub->ReplayTutorial(TEXT("Tut_BlueSupport")));
	TestTrue(TEXT("Tutorial modal opened via manual replay"), RunSub->IsTutorialModalActive());
	TestTrue(TEXT("Dismiss replayed tutorial"), RunSub->DismissActiveTutorial());

	// 2. MaxFPS setting persistence + friendly label helpers (no raw L04_P_TIMED)
	Pres->SetMaxFPSLimit(30, false);
	TestEqual(TEXT("MaxFPS persisted at 30"), Pres->GetMaxFPSLimit(), 30);
	TestEqual(TEXT("Friendly timed plate label strips dev ID"), JamUIPresentationHelpers::GetFriendlyPlateLabel(TEXT("L04_P_TIMED"), EPressurePlateMode::Timed), FString(TEXT("TIMED MECHANISM")));
	TestEqual(TEXT("Friendly block label X"), JamUIPresentationHelpers::GetFriendlyBlockLabel(EPuzzleGroup::X), FString(TEXT("X CUBE")));
	TestTrue(TEXT("InsufficientPoints 0 energy mentions Retry"), JamUIPresentationHelpers::GetFriendlyRejectionMessage(EManipulationRejectionReason::InsufficientPoints, 0).Contains(TEXT("Retry")));
	TestTrue(TEXT("PropertyUnavailable handled cleanly"), JamUIPresentationHelpers::GetFriendlyRejectionMessage(EManipulationRejectionReason::PropertyUnavailable).Contains(TEXT("locked")));

	// 3. Progressive 3-Tier Chamber Hints advance without costing ManipulationPoints
	RunSub->SetCurrentRoomIndex(4);
	const int32 PtsBeforeHints = RunSub->GetManipulationPoints();
	TestEqual(TEXT("Chamber 04 has 3 progressive hints"), RunSub->GetTotalHintCountForCurrentRoom(), 3);
	TestEqual(TEXT("Initially 0 hints revealed"), RunSub->GetRevealedHintCountForCurrentRoom(), 0);
	TestTrue(TEXT("Reveal hint 1"), RunSub->RevealNextHintForCurrentRoom());
	TestTrue(TEXT("Reveal hint 2"), RunSub->RevealNextHintForCurrentRoom());
	TestTrue(TEXT("Reveal hint 3"), RunSub->RevealNextHintForCurrentRoom());
	TestFalse(TEXT("4th hint request returns false"), RunSub->RevealNextHintForCurrentRoom());
	TestEqual(TEXT("Revealed count stays 3"), RunSub->GetRevealedHintCountForCurrentRoom(), 3);
	TestEqual(TEXT("Hints cost zero ManipulationPoints"), RunSub->GetManipulationPoints(), PtsBeforeHints);

	// 4. Pause Menu Settings + Hint subpanel preserve Pause state when loaded from WBP_PauseMenu
	if (UClass* PauseCls = LoadClass<UJamPauseMenuWidget>(nullptr, TEXT("/Game/UI/Widgets/Menus/WBP_PauseMenu.WBP_PauseMenu_C")))
	{
		if (UJamPauseMenuWidget* PauseW = CreateWidget<UJamPauseMenuWidget>(TestWorld, PauseCls))
		{
			PauseW->SetPauseData(5, 8, FText::FromString(TEXT("THE TEST")), 8, 2, true);
			PauseW->ShowSettingsSubScreen(true);
			TestTrue(TEXT("Pause Settings subscreen opens"), PauseW->IsSettingsSubScreenOpen());
			PauseW->ShowSettingsSubScreen(false);
			TestFalse(TEXT("Pause Settings subscreen closes cleanly"), PauseW->IsSettingsSubScreenOpen());
			PauseW->ShowHintPanel(true);
			TestTrue(TEXT("Pause Hint subpanel opens"), PauseW->IsHintPanelOpen());
			PauseW->ShowHintPanel(false);
		}
	}

	// 5. Practice/Replay completion never triggers CampaignCompleted AND BestSpendPerRoom survives StartNewJourney
	Pres->StartNewJourney(false, false);
	RunSub->SetCurrentRoomIndex(7);
	RunSub->DebugSetManipulationPoints(9);
	const TArray<FRoomCampaignEntry> Rooms = RunSub->GetCampaignRooms();
	if (Rooms.IsValidIndex(7))
	{
		RunSub->NotifyRoomEntered(nullptr, Rooms[7].MapName, Rooms[7].RoomId, Rooms[7].RoomDisplayName, Rooms[7].RoomObjective);
	}
	TestTrue(TEXT("Complete L07 in normal campaign to record BestSpend"), RunSub->TriggerRoomCompletion(ExitActor, NAME_None, 0));
	bool bU = false, bC = false, bS = false, bM = false;
	int32 BestSpendBefore = INDEX_NONE;
	Pres->GetChapterProgressInfo(7, bU, bC, bS, BestSpendBefore, bM);
	TestTrue(TEXT("BestSpend >= 0 recorded"), BestSpendBefore >= 0);

	// Starting a new journey without ClearCampaignSave must retain BestSpendPerRoom
	Pres->StartNewJourney(false, false);
	int32 BestSpendAfterNewJourney = INDEX_NONE;
	Pres->GetChapterProgressInfo(7, bU, bC, bS, BestSpendAfterNewJourney, bM);
	TestEqual(TEXT("BestSpendPerRoom survives StartNewJourney"), BestSpendAfterNewJourney, BestSpendBefore);

	// Completing Chamber 07 while ReplaySessionActive stays in Completed (not CampaignCompleted)
	if (Rooms.IsValidIndex(7))
	{
		Pres->LaunchChamberReplay(7);
		RunSub->SetCurrentRoomIndex(7);
		RunSub->NotifyRoomEntered(nullptr, Rooms[7].MapName, Rooms[7].RoomId, Rooms[7].RoomDisplayName, Rooms[7].RoomObjective);
		TestTrue(TEXT("Complete Chamber 07 in Practice Replay"), RunSub->TriggerRoomCompletion(ExitActor, NAME_None, 0));
		TestEqual(TEXT("Practice completion stays Completed, never CampaignCompleted"), RunSub->GetRoomLifecycleState(), ERoomLifecycleState::Completed);

		if (UClass* RCCls = LoadClass<UJamRoomCompleteScreenWidget>(nullptr, TEXT("/Game/UI/Widgets/Menus/WBP_RoomCompleteScreen.WBP_RoomCompleteScreen_C")))
		{
			if (UJamRoomCompleteScreenWidget* RCW = CreateWidget<UJamRoomCompleteScreenWidget>(TestWorld, RCCls))
			{
				RCW->SetRoomCompleteData(8, 8, FText::FromString(TEXT("THE IRREVERSIBLE")), 0, 10, 0, true, true);
				TestTrue(TEXT("Practice room complete shows PRACTICE CHAMBER COMPLETE"), RCW->Txt_RoomCompleteHeading && RCW->Txt_RoomCompleteHeading->GetText().ToString().Contains(TEXT("PRACTICE")));
				TestTrue(TEXT("Practice retry button visible"), RCW->Btn_RetryPractice && RCW->Btn_RetryPractice->GetVisibility() == ESlateVisibility::Visible);
			}
		}
		Pres->EndReplaySession();
	}

	Pres->ResetSettingsToDefaults(false);
	Pres->ClearCampaignSave();

	WorldWrapper.EndPlayInTestWorld();
	WorldWrapper.DestroyTestWorld(true);
	return true;
}

#endif
