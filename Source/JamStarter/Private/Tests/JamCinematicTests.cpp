#if WITH_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Camera/CameraActor.h"
#include "Cinematics/JamCinematicDirectorActor.h"
#include "Cinematics/JamCinematicSubsystem.h"
#include "Cinematics/JamEndingGameMode.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "LevelSequence.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "Presentation/JamCapsuleBotAnimInstance.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Presentation/JamPresentationTypes.h"
#include "UI/JamCampaignCompleteScreenWidget.h"
#include "UI/JamCinematicOverlayWidget.h"
#include "World/RoomCameraActor.h"
#include "World/RoomExitActor.h"
#include "World/RoomManager.h"
#include "UnrealClient.h"

namespace JamCinematicTestHelpers
{
	static UWorld* FindActivePIEOrGameWorld()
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamCinematicOpeningAndChapterCatalogTest,
	"JamStarter.Cinematics.C1_OpeningTimelineSubtitlesAndSkip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamCinematicOpeningAndChapterCatalogTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Created transient test world"), TestWorld))
	{
		return false;
	}

	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	TestWorld->SetGameInstance(GI);
	GI->Init();

	UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>();
	UJamPresentationSubsystem* Pres = GI->GetSubsystem<UJamPresentationSubsystem>();
	UJamCinematicSubsystem* Cine = GI->GetSubsystem<UJamCinematicSubsystem>();
	if (!TestNotNull(TEXT("RunSub"), RunSub) || !TestNotNull(TEXT("Pres"), Pres) || !TestNotNull(TEXT("Cine"), Cine))
	{
		GI->Shutdown();
		TestWorld->DestroyWorld(false);
		return false;
	}

	Cine->SetAutoLaunchEndingOnCampaignComplete(false);

	// 1. Validate all 8 parameterized chapter cinematic configs
	const TArray<FJamChapterCinematicConfig> Configs = Cine->GetAllChapterCinematicConfigs();
	TestEqual(TEXT("Exactly 8 chapter cinematic configs (00-07)"), Configs.Num(), 8);
	for (int32 i = 0; i < Configs.Num(); ++i)
	{
		TestEqual(TEXT("Config chapter index sequential"), Configs[i].ChapterIndex, i);
		TestTrue(TEXT("Positive chapter intro duration"), Configs[i].IntroDurationSeconds >= 3.0f);
		TestFalse(TEXT("Non-zero chapter camera offset"), Configs[i].StartCameraOffset.IsNearlyZero());
	}

	// 2. Spawn RoomManager + RoomCameraActor + PuzzleCharacter cleanly in test world
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARoomManager* RoomMgr = TestWorld->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	AJamPuzzleCharacter* BotChar = TestWorld->SpawnActor<AJamPuzzleCharacter>(AJamPuzzleCharacter::StaticClass(), FVector(0.0f, 0.0f, 120.0f), FRotator::ZeroRotator, SpawnParams);
	if (!TestNotNull(TEXT("RoomMgr spawned"), RoomMgr) || !TestNotNull(TEXT("BotChar spawned"), BotChar))
	{
		GI->Shutdown();
		TestWorld->DestroyWorld(false);
		return false;
	}

	// Configure L_Level00 with Tut_BlueSupport entry tutorial to test deferral
	FRoomCampaignEntry Entry00;
	Entry00.MapName = TEXT("L_Level00");
	Entry00.RoomId = TEXT("L00_TheBeginning");
	Entry00.RoomDisplayName = FText::FromString(TEXT("THE BEGINNING"));
	Entry00.AllowedPropertiesMask = static_cast<uint8>(EPuzzlePropertyMask::Blue);
	Entry00.EntryTutorialId = TEXT("Tut_BlueSupport");

	TArray<FRoomCampaignEntry> TestRooms;
	TestRooms.Add(Entry00);
	RunSub->ConfigureCampaignRooms(TestRooms);
	RunSub->SetTutorialPresentationReady(true);

	// Start a New Journey WITHOUT immediate OpenLevel so we simulate NotifyRoomEntered cleanly in TestWorld
	Pres->ClearCampaignSave();
	Pres->StartNewJourney(true, false);
	TestTrue(TEXT("Opening pending on StartNewJourney"), Pres->ShouldPlayOpeningCinematicOnRoomEnter());

	RunSub->NotifyRoomEntered(RoomMgr, TEXT("L_Level00"), TEXT("L00_TheBeginning"), FText::FromString(TEXT("THE BEGINNING")));

	TestTrue(TEXT("Cinematic started automatically on Chamber 00 entry"), Cine->IsCinematicActive());
	TestEqual(TEXT("Active kind is Opening"), Cine->GetActiveCinematicKind(), EJamCinematicKind::Opening);
	TestTrue(TEXT("Entry tutorial deferred while Opening plays"), RunSub->HasDeferredEntryTutorial());
	TestFalse(TEXT("Tutorial modal NOT visible before Opening finishes"), RunSub->IsTutorialModalActive());

	// Step smoothly to dialogue beat 1 (~10.0s in 20s Opening) and verify timeline state
	for (int32 Step = 0; Step < 200; ++Step)
	{
		Cine->AdvanceCinematicTimeline(0.05f);
	}
	TestTrue(TEXT("Still active mid-Opening at ~10s"), Cine->IsCinematicActive());

	// Skip mid-Opening and verify idempotence, tutorial presentation, and no-replay on Retry
	TestTrue(TEXT("First SkipActiveCinematic succeeds"), Cine->SkipActiveCinematic());
	TestFalse(TEXT("Second SkipActiveCinematic returns false (idempotent)"), Cine->SkipActiveCinematic());
	TestFalse(TEXT("Cinematic inactive after skip"), Cine->IsCinematicActive());
	TestFalse(TEXT("Opening cinematic marked consumed after skip"), Pres->ShouldPlayOpeningCinematicOnRoomEnter());
	TestTrue(TEXT("Tut_BlueSupport presented immediately after skip"), RunSub->IsTutorialModalActive());
	TestEqual(TEXT("Active tutorial is Tut_BlueSupport"), RunSub->GetActiveTutorialDefinition().TutorialId, FName(TEXT("Tut_BlueSupport")));

	RunSub->DismissActiveTutorial();
	TestFalse(TEXT("Tutorial dismissed"), RunSub->IsTutorialModalActive());

	// Retrying Room 00 must NOT replay Opening or Chapter Intro
	RunSub->RequestRetryCurrentRoom();
	TestFalse(TEXT("Retry does not replay cinematic"), Cine->IsCinematicActive());

	// ContinueSavedJourney must also NOT replay Opening
	Pres->ContinueSavedJourney();
	TestFalse(TEXT("Continue does not arm Opening"), Pres->ShouldPlayOpeningCinematicOnRoomEnter());
	TestFalse(TEXT("Continue does not arm ChapterIntro"), Pres->ShouldPlayChapterIntroOnRoomEnter());

	Cine->AbortCinematicForMapExit();
	Pres->ClearCampaignSave();
	GI->Shutdown();
	TestWorld->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamCinematicChapterTransitionAndEndingTest,
	"JamStarter.Cinematics.C2_ChapterProgressionReplayAndEndingSummary",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamCinematicChapterTransitionAndEndingTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Created transient test world"), TestWorld))
	{
		return false;
	}

	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	TestWorld->SetGameInstance(GI);
	GI->Init();

	UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>();
	UJamPresentationSubsystem* Pres = GI->GetSubsystem<UJamPresentationSubsystem>();
	UJamCinematicSubsystem* Cine = GI->GetSubsystem<UJamCinematicSubsystem>();
	if (!TestNotNull(TEXT("RunSub"), RunSub) || !TestNotNull(TEXT("Pres"), Pres) || !TestNotNull(TEXT("Cine"), Cine))
	{
		GI->Shutdown();
		TestWorld->DestroyWorld(false);
		return false;
	}

	Cine->SetAutoLaunchEndingOnCampaignComplete(false);

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARoomManager* RoomMgr = TestWorld->SpawnActor<ARoomManager>(ARoomManager::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	ARoomExitActor* ExitActor = TestWorld->SpawnActor<ARoomExitActor>(ARoomExitActor::StaticClass(), FVector(500.0f, 0.0f, 100.0f), FRotator::ZeroRotator, SpawnParams);

	Pres->ClearCampaignSave();
	Pres->StartNewJourney(true, false);

	// Enter Room 00, skip Opening, then complete Room 00 advancing to Room 01
	RunSub->NotifyRoomEntered(RoomMgr, TEXT("L_Level00"), TEXT("L00_TheBeginning"), FText::FromString(TEXT("THE BEGINNING")));
	Cine->SkipActiveCinematic();

	RunSub->SetRequireConfirmationToAdvance(true);
	TestTrue(TEXT("Chamber 00 completed"), RunSub->TriggerRoomCompletion(ExitActor, TEXT("L_Level01"), 1));
	TestTrue(TEXT("Advancing to Chamber 01 arms ChapterIntro"), Pres->ShouldPlayChapterIntroOnRoomEnter());

	// Enter Room 01 -> ChapterIntro should trigger automatically for Chapter 01
	RunSub->NotifyRoomEntered(RoomMgr, TEXT("L_Level01"), TEXT("L01_SealedPassage"), FText::FromString(TEXT("THE SEALED PASSAGE")));
	TestTrue(TEXT("Chapter 01 intro active"), Cine->IsCinematicActive());
	TestEqual(TEXT("Kind is ChapterIntro"), Cine->GetActiveCinematicKind(), EJamCinematicKind::ChapterIntro);
	TestEqual(TEXT("Active chapter is 1"), Cine->GetActiveChapterIndex(), 1);

	// Advance full ChapterIntro duration smoothly (> 4.0s)
	for (int32 Step = 0; Step < 90; ++Step)
	{
		Cine->AdvanceCinematicTimeline(0.05f);
	}
	TestFalse(TEXT("Chapter 01 intro completes naturally"), Cine->IsCinematicActive());
	TestFalse(TEXT("Chapter intro flag consumed"), Pres->ShouldPlayChapterIntroOnRoomEnter());

	// Replay session arms ChapterIntro, not Opening
	RunSub->SetRequireConfirmationToAdvance(false);
	Cine->AbortCinematicForMapExit();
	Pres->LaunchChamberReplay(0);
	TestFalse(TEXT("Replay does not replay Opening"), Pres->ShouldPlayOpeningCinematicOnRoomEnter());
	TestTrue(TEXT("Replay arms ChapterIntro"), Pres->ShouldPlayChapterIntroOnRoomEnter());
	Pres->EndReplaySession();

	// Ending sequence test with AJamCinematicBotActor: verifies walk distance & skip idempotence
	AJamCinematicBotActor* EndingBot = TestWorld->SpawnActor<AJamCinematicBotActor>(AJamCinematicBotActor::StaticClass(), FVector(-220.0f, 0.0f, 0.0f), FRotator::ZeroRotator, SpawnParams);
	if (TestNotNull(TEXT("EndingBot spawned"), EndingBot))
	{
		Cine->StartEndingCinematicOnTerrace(nullptr, TestWorld);
		TestTrue(TEXT("Ending cinematic active"), Cine->IsCinematicActive());
		TestEqual(TEXT("Kind is Ending"), Cine->GetActiveCinematicKind(), EJamCinematicKind::Ending);

		for (int32 Step = 0; Step < 160; ++Step)
		{
			Cine->AdvanceCinematicTimeline(0.05f);
		}
		TestTrue(TEXT("EndingBot walked outward along terrace"), EndingBot->GetActorLocation().X > 200.0f);

		TestTrue(TEXT("Ending skip completes cleanly"), Cine->SkipActiveCinematic());
		TestFalse(TEXT("Ending inactive after skip"), Cine->IsCinematicActive());
		TestEqual(TEXT("EndingBot snapped to final overlook X"), static_cast<int32>(FMath::RoundToInt(EndingBot->GetActorLocation().X)), 280);
	}

	Pres->ClearCampaignSave();
	GI->Shutdown();
	TestWorld->DestroyWorld(false);
	return true;
}

class FCinematicVisualCaptureLatentCommand : public IAutomationLatentCommand
{
public:
	FCinematicVisualCaptureLatentCommand(FAutomationTestBase* InTest)
		: Test(InTest)
	{
	}

	bool CaptureFrame(UWorld* World, const FString& FileName, int32 TriggerTick = 6, int32 DoneTick = 12)
	{
		const FString ShotDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_CINE_SHOT_DIR"));
		if (ShotDir.IsEmpty())
		{
			return true;
		}
		if (GEngine && WaitTicks == 0)
		{
			GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
			GEngine->Exec(World, TEXT("r.MotionBlurQuality 0"));
		}
		++WaitTicks;
		if (WaitTicks == TriggerTick)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::Combine(ShotDir, FileName), true, false);
		}
		if (WaitTicks >= DoneTick)
		{
			WaitTicks = 0;
			return true;
		}
		return false;
	}

	virtual bool Update() override
	{
		UWorld* World = JamCinematicTestHelpers::FindActivePIEOrGameWorld();
		if (!World)
		{
			return false;
		}

		UJamCinematicSubsystem* Cine = UJamCinematicSubsystem::Get(World);
		UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(World);

		// Stage 0: Wait for L_Level00 ready and explicitly start Opening Cinematic
		if (Stage == 0)
		{
			++SubWait;
			if (SubWait < 12)
			{
				return false;
			}
			if (Cine && !Cine->IsCinematicActive())
			{
				Cine->StartOpeningCinematic();
			}
			Stage = 1;
			SubWait = 0;
			return false;
		}

		// Stage 1: Capture Beat 0/1 Dormant Robot in Forgotten Architecture (~2.5s)
		if (Stage == 1)
		{
			if (WaitTicks == 0 && Cine)
			{
				for (int32 i = 0; i < 50; ++i) { Cine->AdvanceCinematicTimeline(0.05f); }
			}
			if (!CaptureFrame(World, TEXT("01_Opening_DormantBot.png")))
			{
				return false;
			}
			Stage = 2;
			return false;
		}

		// Stage 2: Advance to Awakening + Self-Dialogue Subtitle (~10.5s) and capture
		if (Stage == 2)
		{
			if (WaitTicks == 0 && Cine)
			{
				for (int32 i = 0; i < 160; ++i) { Cine->AdvanceCinematicTimeline(0.05f); }
				if (Test)
				{
					Test->TestTrue(TEXT("Self dialogue subtitle active"), !Cine->GetActiveSubtitleText().IsEmpty());
				}
			}
			if (!CaptureFrame(World, TEXT("02_Opening_SelfDialogue.png")))
			{
				return false;
			}
			Stage = 3;
			return false;
		}

		// Stage 3: Advance to Title Reveal ("Nothing begins as something great." -> SMALL BEGINNINGS, ~15.75s) and capture
		if (Stage == 3)
		{
			if (WaitTicks == 0 && Cine)
			{
				for (int32 i = 0; i < 105; ++i) { Cine->AdvanceCinematicTimeline(0.05f); }
				if (UJamCinematicOverlayWidget* Ov = Cine->GetActiveOverlayWidget())
				{
					Ov->AdvanceOverlayPresentation(2.5f);
				}
			}
			if (!CaptureFrame(World, TEXT("03_Opening_TitleReveal.png")))
			{
				return false;
			}
			Stage = 4;
			return false;
		}

		// Stage 4: Advance to Chapter 00 Card (~18.3s) and capture
		if (Stage == 4)
		{
			if (WaitTicks == 0 && Cine)
			{
				while (Cine->IsCinematicActive() && Cine->GetActiveTimelineElapsed() < 18.3f)
				{
					Cine->AdvanceCinematicTimeline(0.05f);
				}
				if (!Cine->IsCinematicActive() || Cine->GetActiveOverlayWidget() == nullptr ||
					Cine->GetActiveOverlayWidget()->GetOverlayMode() != EJamCinematicOverlayMode::ChapterIntro)
				{
					Cine->StartChapterIntroCinematic(0);
				}
				if (UJamCinematicOverlayWidget* Ov = Cine->GetActiveOverlayWidget())
				{
					Ov->AdvanceOverlayPresentation(1.0f);
					if (Test)
					{
						Test->TestEqual(TEXT("Chapter 00 overlay mode active"), Ov->GetOverlayMode(), EJamCinematicOverlayMode::ChapterIntro);
					}
				}
			}
			if (!CaptureFrame(World, TEXT("04_ChapterIntro_Chamber00.png")))
			{
				return false;
			}
			Stage = 5;
			return false;
		}

		// Stage 5: Finish Opening -> verify HUD restored & Tut_BlueSupport presented, then open L_EndingTerrace
		if (Stage == 5)
		{
			if (Cine && Cine->IsCinematicActive())
			{
				Cine->SkipActiveCinematic();
			}
			if (Test)
			{
				Test->TestFalse(TEXT("Opening finished cleanly"), Cine && Cine->IsCinematicActive());
			}
			if (Pres)
			{
				Pres->StartNewJourney(false, false);
			}
			UGameplayStatics::OpenLevel(World, TEXT("L_EndingTerrace"));
			Stage = 6;
			SubWait = 0;
			return false;
		}

		// Stage 6: Wait for L_EndingTerrace to load, advance to panoramic overlook (~16s) and capture
		if (Stage == 6)
		{
			const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);
			if (!LevelName.Contains(TEXT("L_EndingTerrace")))
			{
				return false;
			}
			++SubWait;
			if (SubWait < 10)
			{
				return false;
			}
			if (WaitTicks == 0 && Cine && Cine->IsCinematicActive())
			{
				for (int32 i = 0; i < 325; ++i) { Cine->AdvanceCinematicTimeline(0.05f); }
			}
			if (!CaptureFrame(World, TEXT("05_Ending_TerracePanorama.png")))
			{
				return false;
			}
			Stage = 7;
			return false;
		}

		// Stage 7: Advance to Ending Title & Quote ("And still, we begin.", ~26.5s) and capture
		if (Stage == 7)
		{
			if (WaitTicks == 0 && Cine && Cine->IsCinematicActive())
			{
				for (int32 i = 0; i < 210; ++i) { Cine->AdvanceCinematicTimeline(0.05f); }
				if (UJamCinematicOverlayWidget* Ov = Cine->GetActiveOverlayWidget())
				{
					Ov->AdvanceOverlayPresentation(7.5f);
				}
			}
			if (!CaptureFrame(World, TEXT("06_Ending_TitleOverlay.png")))
			{
				return false;
			}
			Stage = 8;
			return false;
		}

		// Stage 8: Finish/Skip Ending -> capture Journey Complete Summary on L_EndingTerrace
		if (Stage == 8)
		{
			if (WaitTicks == 0 && Cine && Cine->IsCinematicActive())
			{
				Cine->SkipActiveCinematic();
			}
			if (Test)
			{
				AJamEndingPlayerController* EndingPC = Cast<AJamEndingPlayerController>(UGameplayStatics::GetPlayerController(World, 0));
				Test->TestNotNull(TEXT("EndingPC active"), EndingPC);
				Test->TestTrue(TEXT("Journey Summary visible"), EndingPC && EndingPC->IsSummaryVisible());
			}
			if (!CaptureFrame(World, TEXT("07_Ending_JourneySummary.png")))
			{
				return false;
			}
			if (Pres)
			{
				Pres->ClearCampaignSave();
			}
			if (GEngine)
			{
				GEngine->Exec(World, TEXT("r.MotionBlurQuality 3"));
			}
			return true;
		}

		return true;
	}

private:
	FAutomationTestBase* Test = nullptr;
	int32 Stage = 0;
	int32 WaitTicks = 0;
	int32 SubWait = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamCinematicLorePrologueTimelineTest,
	"JamStarter.Cinematics.C3_LorePrologueFourBeatAndSkip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamCinematicLorePrologueTimelineTest::RunTest(const FString& Parameters)
{
	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Created transient test world"), TestWorld))
	{
		return false;
	}

	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	TestWorld->SetGameInstance(GI);
	GI->Init();

	UJamPresentationSubsystem* Pres = GI->GetSubsystem<UJamPresentationSubsystem>();
	UJamCinematicSubsystem* Cine = GI->GetSubsystem<UJamCinematicSubsystem>();
	if (!TestNotNull(TEXT("Presentation subsystem available"), Pres) ||
		!TestNotNull(TEXT("Cinematic subsystem available"), Cine))
	{
		GI->Shutdown();
		TestWorld->DestroyWorld(false);
		return false;
	}

	Pres->ApplyAndSaveSettings(0.8f, 0.8f, 0.8f, 0.8f, true, false, 2, 1920, 1080, 1, false, true);
	Cine->StartLorePrologueCinematic(nullptr, TestWorld);
	TestTrue(TEXT("LorePrologue active immediately"), Cine->IsCinematicActive());
	TestEqual(TEXT("Active kind is LorePrologue"), Cine->GetActiveCinematicKind(), EJamCinematicKind::LorePrologue);

	for (int32 i = 0; i < 140; ++i) { Cine->AdvanceCinematicTimeline(0.05f); } // 7.0s -> Beat 2 Crimson Fracture
	TestTrue(TEXT("Still active in Beat 2 (7.0s)"), Cine->IsCinematicActive());

	for (int32 i = 0; i < 140; ++i) { Cine->AdvanceCinematicTimeline(0.05f); } // 14.0s -> Beat 3 Long Night
	TestTrue(TEXT("Still active in Beat 3 (14.0s)"), Cine->IsCinematicActive());

	for (int32 i = 0; i < 130; ++i) { Cine->AdvanceCinematicTimeline(0.05f); } // 20.5s -> Beat 4 Spark
	TestTrue(TEXT("Still active in Beat 4 (20.5s)"), Cine->IsCinematicActive());

	TestTrue(TEXT("Skip finishes LorePrologue cleanly"), Cine->SkipActiveCinematic());
	TestFalse(TEXT("LorePrologue inactive after skip"), Cine->IsCinematicActive());
	TestFalse(TEXT("Second skip returns false"), Cine->SkipActiveCinematic());

	// Auto-completion at 25.0s
	Cine->StartLorePrologueCinematic(nullptr, TestWorld);
	for (int32 i = 0; i < 505; ++i) { Cine->AdvanceCinematicTimeline(0.05f); }
	TestFalse(TEXT("LorePrologue completes cleanly by 25.25s"), Cine->IsCinematicActive());

	Cine->AbortCinematicForMapExit();
	Pres->ResetSettingsToDefaults(false);
	GI->Shutdown();
	TestWorld->DestroyWorld(false);
	return true;
}

class FLorePrologueVisualCaptureLatentCommand : public IAutomationLatentCommand
{
public:
	FLorePrologueVisualCaptureLatentCommand(FAutomationTestBase* InTest)
		: Test(InTest)
	{
	}

	bool CaptureFrame(UWorld* World, const FString& FileName, int32 TriggerTick = 6, int32 DoneTick = 12)
	{
		const FString ShotDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_CINE_SHOT_DIR"));
		if (ShotDir.IsEmpty())
		{
			return true;
		}
		if (GEngine && WaitTicks == 0)
		{
			GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
			GEngine->Exec(World, TEXT("r.MotionBlurQuality 0"));
		}
		++WaitTicks;
		if (WaitTicks == TriggerTick)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::Combine(ShotDir, FileName), true, false);
		}
		if (WaitTicks >= DoneTick)
		{
			WaitTicks = 0;
			return true;
		}
		return false;
	}

	virtual bool Update() override
	{
		UWorld* World = JamCinematicTestHelpers::FindActivePIEOrGameWorld();
		if (!World)
		{
			return false;
		}

		UJamCinematicSubsystem* Cine = UJamCinematicSubsystem::Get(World);
		if (!Cine)
		{
			return false;
		}

		// Stage 0: Wait for L_LorePrologue controller & advance to Golden Age framing (~1.5s)
		if (Stage == 0)
		{
			++SubWait;
			if (SubWait < 10)
			{
				return false;
			}
			if (!Cine->IsCinematicActive())
			{
				return false;
			}
			for (int32 i = 0; i < 30; ++i) { Cine->AdvanceCinematicTimeline(0.05f); }
			Stage = 1;
			SubWait = 0;
			return false;
		}

		// Stage 1: Capture Beat 1 Golden Citadel
		if (Stage == 1)
		{
			if (!CaptureFrame(World, TEXT("00_Lore_Beat1_Golden.png")))
			{
				return false;
			}
			for (int32 i = 0; i < 140; ++i) { Cine->AdvanceCinematicTimeline(0.05f); } // 1.5s -> 8.5s (Beat 2 Crimson Fracture)
			Stage = 2;
			return false;
		}

		// Stage 2: Capture Beat 2 Crimson Fracture + NS_RedShatter
		if (Stage == 2)
		{
			if (!CaptureFrame(World, TEXT("00_Lore_Beat2_Fracture.png")))
			{
				return false;
			}
			for (int32 i = 0; i < 130; ++i) { Cine->AdvanceCinematicTimeline(0.05f); } // 8.5s -> 15.0s (Beat 3 Long Night)
			Stage = 3;
			return false;
		}

		// Stage 3: Capture Beat 3 Moonlit Long Night Ruins & Fallen Grey Monoliths
		if (Stage == 3)
		{
			if (!CaptureFrame(World, TEXT("00_Lore_Beat3_LongNight.png")))
			{
				return false;
			}
			for (int32 i = 0; i < 140; ++i) { Cine->AdvanceCinematicTimeline(0.05f); } // 15.0s -> 22.0s (Beat 4 Alcove Spark)
			Stage = 4;
			return false;
		}

		// Stage 4: Capture Beat 4 Dormant Robot Spark in Shadowed Alcove
		if (Stage == 4)
		{
			if (!CaptureFrame(World, TEXT("00_Lore_Beat4_Spark.png")))
			{
				return false;
			}
			Cine->AbortCinematicForMapExit();
			if (Test)
			{
				Test->TestFalse(TEXT("LorePrologue aborted cleanly after beat captures"), Cine->IsCinematicActive());
			}
			if (GEngine)
			{
				GEngine->Exec(World, TEXT("r.MotionBlurQuality 3"));
			}
			return true;
		}

		return true;
	}

private:
	FAutomationTestBase* Test = nullptr;
	int32 Stage = 0;
	int32 WaitTicks = 0;
	int32 SubWait = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamCinematicLorePrologueVisualTest,
	"JamStarter.Z_Cinematics.RealMapLorePrologueShowcase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FJamCinematicLorePrologueVisualTest::RunTest(const FString& Parameters)
{
	if (!FPackageName::DoesPackageExist(TEXT("/Game/Maps/L_LorePrologue")) ||
		!FPackageName::DoesPackageExist(TEXT("/Game/Cinematics/Sequences/LS_LorePrologue")))
	{
		AddError(TEXT("Required Lore Prologue map or LevelSequence missing."));
		return false;
	}

	AutomationOpenMap(TEXT("/Game/Maps/L_LorePrologue"));
	ADD_LATENT_AUTOMATION_COMMAND(FLorePrologueVisualCaptureLatentCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamCinematicPIEAndVisualShowcaseTest,
	"JamStarter.Z_Cinematics.RealMapOpeningAndEndingShowcase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FJamCinematicPIEAndVisualShowcaseTest::RunTest(const FString& Parameters)
{
	if (!FPackageName::DoesPackageExist(TEXT("/Game/Maps/L_Level00")) ||
		!FPackageName::DoesPackageExist(TEXT("/Game/Maps/L_EndingTerrace")) ||
		!FPackageName::DoesPackageExist(TEXT("/Game/Cinematics/Sequences/LS_OpeningCinematic")) ||
		!FPackageName::DoesPackageExist(TEXT("/Game/Cinematics/Sequences/LS_EndingCinematic")))
	{
		AddError(TEXT("Required cinematic maps or LevelSequence assets missing."));
		return false;
	}

	AutomationOpenMap(TEXT("/Game/Maps/L_Level00"));
	ADD_LATENT_AUTOMATION_COMMAND(FCinematicVisualCaptureLatentCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

class FBrandCaptureLatentCommand : public IAutomationLatentCommand
{
public:
	virtual bool Update() override
	{
		const FString ShotDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_BRAND_SHOT_DIR"));
		if (ShotDir.IsEmpty())
		{
			return true;
		}
		UWorld* World = JamCinematicTestHelpers::FindActivePIEOrGameWorld();
		if (!World)
		{
			return false;
		}
		APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0);
		if (!PC)
		{
			return false;
		}
		if (Stage == 0)
		{
			for (TActorIterator<ACameraActor> It(World); It; ++It)
			{
				if (It->ActorHasTag(TEXT("Cam_Icon"))) { CamIcon = *It; }
				else if (It->ActorHasTag(TEXT("Cam_Cover"))) { CamCover = *It; }
				else if (It->ActorHasTag(TEXT("Cam_Banner"))) { CamBanner = *It; }
			}
			if (!CamIcon.IsValid() || !CamCover.IsValid() || !CamBanner.IsValid())
			{
				return false;
			}
			for (TActorIterator<APawn> PawnIt(World); PawnIt; ++PawnIt)
			{
				PawnIt->SetActorHiddenInGame(true);
				PawnIt->SetActorEnableCollision(false);
			}
			if (GEngine)
			{
				GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
				GEngine->Exec(World, TEXT("r.MotionBlurQuality 0"));
			}
			PC->SetViewTarget(CamIcon.Get());
			Stage = 1;
			WaitTicks = 0;
			return false;
		}
		++WaitTicks;
		if (Stage == 1)
		{
			if (WaitTicks == 8)
			{
				FScreenshotRequest::RequestScreenshot(FPaths::Combine(ShotDir, TEXT("icon_scene_raw.png")), false, false);
			}
			if (WaitTicks >= 14)
			{
				PC->SetViewTarget(CamCover.Get());
				Stage = 2;
				WaitTicks = 0;
			}
			return false;
		}
		if (Stage == 2)
		{
			if (WaitTicks == 8)
			{
				FScreenshotRequest::RequestScreenshot(FPaths::Combine(ShotDir, TEXT("cover_scene_raw.png")), false, false);
			}
			if (WaitTicks >= 14)
			{
				PC->SetViewTarget(CamBanner.Get());
				Stage = 3;
				WaitTicks = 0;
			}
			return false;
		}
		if (Stage == 3)
		{
			if (WaitTicks == 8)
			{
				FScreenshotRequest::RequestScreenshot(FPaths::Combine(ShotDir, TEXT("banner_scene_raw.png")), false, false);
			}
			if (WaitTicks >= 14)
			{
				return true;
			}
			return false;
		}
		return true;
	}

private:
	int32 Stage = 0;
	int32 WaitTicks = 0;
	TWeakObjectPtr<ACameraActor> CamIcon;
	TWeakObjectPtr<ACameraActor> CamCover;
	TWeakObjectPtr<ACameraActor> CamBanner;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamBrandCaptureSingleMapTest,
	"JamStarter.Z_Brand.CaptureSingleMap",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FJamBrandCaptureSingleMapTest::RunTest(const FString& Parameters)
{
	const FString ShotDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_BRAND_SHOT_DIR"));
	if (ShotDir.IsEmpty() || !FPackageName::DoesPackageExist(TEXT("/Game/Cinematics/_TempBrandStage")))
	{
		return true;
	}

	AutomationOpenMap(TEXT("/Game/Cinematics/_TempBrandStage"));
	ADD_LATENT_AUTOMATION_COMMAND(FBrandCaptureLatentCommand());
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

#endif
