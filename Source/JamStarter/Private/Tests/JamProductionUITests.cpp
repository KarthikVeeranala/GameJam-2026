#if WITH_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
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
#include "UnrealClient.h"
#include "UI/JamFallbackHUDWidget.h"
#include "UI/JamGameHUDWidget.h"
#include "UI/JamGroupStatusWidget.h"
#include "UI/JamPropertySlotWidget.h"
#include "UI/JamTutorialHintWidget.h"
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

		// Pause / Resume modal
		UBorder* ModalBackdrop = Cast<UBorder>(HUD->GetWidgetFromName(TEXT("Border_ModalBackdrop")));
		UTextBlock* ModalTitle = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_ModalTitle")));
		Test->TestTrue(TEXT("Pause opens modal"), PC->RequestPauseGame());
		Test->TestEqual(TEXT("ModalBackdrop visible"), ModalBackdrop->GetVisibility(), ESlateVisibility::Visible);
		Test->TestEqual(TEXT("Modal title PAUSED"), ModalTitle->GetText().ToString(), FString(TEXT("PAUSED")));
		Test->TestTrue(TEXT("Resume closes modal"), PC->RequestResumeGame());
		Test->TestEqual(TEXT("ModalBackdrop collapsed"), ModalBackdrop->GetVisibility(), ESlateVisibility::Collapsed);

		// Failure & in-place Retry clears delta & restores room-entry state
		Test->TestTrue(TEXT("Trigger failure"), RunSub->TriggerRoomFailure(ERoomFailureReason::FellOutOfBounds, FText::FromString(TEXT("Fell into pit."))));
		Test->TestEqual(TEXT("Modal title CHAMBER FAILED"), ModalTitle->GetText().ToString(), FString(TEXT("CHAMBER FAILED")));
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

		// Complete campaign & verify Campaign Complete modal
		Test->TestTrue(TEXT("Trigger final room completion"), RunSub->TriggerRoomCompletion(nullptr, NAME_None, 0));
		UBorder* ModalBackdrop = Cast<UBorder>(HUD->GetWidgetFromName(TEXT("Border_ModalBackdrop")));
		UTextBlock* ModalTitle = Cast<UTextBlock>(HUD->GetWidgetFromName(TEXT("Txt_ModalTitle")));
		Test->TestEqual(TEXT("Campaign Complete modal visible"), ModalBackdrop->GetVisibility(), ESlateVisibility::Visible);
		Test->TestEqual(TEXT("Modal title CAMPAIGN COMPLETE"), ModalTitle->GetText().ToString(), FString(TEXT("CAMPAIGN COMPLETE")));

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

#endif
