#if WITH_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Components/Button.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextBlock.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Presentation/JamCapsuleBotAnimInstance.h"
#include "Presentation/JamMusicSubsystem.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Presentation/JamPresentationTypes.h"
#include "Presentation/JamPresentationWorldSubsystem.h"
#include "UI/JamCinematicOverlayWidget.h"
#include "UI/JamCreditsWidget.h"
#include "UI/JamMainMenuMode.h"
#include "UI/JamMainMenuWidget.h"
#include "UI/JamRoomCompleteScreenWidget.h"
#include "UI/JamSelectChamberWidget.h"
#include "UI/JamSettingsWidget.h"
#include "UnrealClient.h"

namespace JamPresentationTestHelpers
{
	static UWorld* FindGameOrPIEWorld()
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
	FJamPresentationChapterCatalogAndSaveIsolationTest,
	"JamStarter.Presentation.P1_ChapterCatalogSaveAndReplayIsolation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamPresentationChapterCatalogAndSaveIsolationTest::RunTest(const FString& Parameters)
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
	UJamMusicSubsystem* Music = GI->GetSubsystem<UJamMusicSubsystem>();

	if (!TestNotNull(TEXT("RunSub"), RunSub) || !TestNotNull(TEXT("Pres"), Pres) || !TestNotNull(TEXT("Music"), Music))
	{
		GI->Shutdown();
		TestWorld->DestroyWorld(false);
		return false;
	}

	// 1. Canonical Chapters 00-07 check
	const TArray<FJamChapterPresentationEntry> Catalog = Pres->GetChapterCatalog();
	TestEqual(TEXT("Exactly 8 canonical baseline chapters (00-07)"), Catalog.Num(), 8);
	TestEqual(TEXT("Ch00 Index"), Catalog[0].ChapterIndexText.ToString(), FString(TEXT("CHAMBER 00")));
	TestEqual(TEXT("Ch00 Title"), Catalog[0].ChapterTitle.ToString(), FString(TEXT("THE BEGINNING")));
	TestEqual(TEXT("Ch00 Line"), Catalog[0].ChapterLine.ToString(), FString(TEXT("Everything begins somewhere.")));
	TestEqual(TEXT("Ch04 Line"), Catalog[4].ChapterLine.ToString(), FString(TEXT("Some changes cannot be undone.")));
	TestEqual(TEXT("Ch07 Title"), Catalog[7].ChapterTitle.ToString(), FString(TEXT("THE IRREVERSIBLE")));
	TestEqual(TEXT("Ch07 Line"), Catalog[7].ChapterLine.ToString(), FString(TEXT("Even a mistake can become a beginning.")));

	// 2. Music assets & continuity check
	TestNotNull(TEXT("MenuOpeningTrack M_Moonlight loaded"), Music->GetSoundForSection(EJamMusicSection::MenuOpening));
	TestNotNull(TEXT("Chambers00_02 M_RiverFlute loaded"), Music->GetSoundForSection(EJamMusicSection::Chambers00_02));
	TestNotNull(TEXT("Chambers03_07 M_Reverie loaded"), Music->GetSoundForSection(EJamMusicSection::Chambers03_07));
	TestNotNull(TEXT("EndingCredits M_Solace loaded"), Music->GetSoundForSection(EJamMusicSection::EndingCredits));

	Music->TransitionToSection(EJamMusicSection::Chambers00_02, 1.0f);
	const int32 SwitchCountAfter00 = Music->GetTrackSwitchCount();
	Music->TransitionToSection(EJamMusicSection::Chambers00_02, 1.0f);
	TestEqual(TEXT("Staying in Chambers 00-02 does not restart track"), Music->GetTrackSwitchCount(), SwitchCountAfter00);
	Music->TransitionToSection(EJamMusicSection::Chambers03_07, 1.0f);
	TestEqual(TEXT("Transitioning to Chambers 03-07 switches track"), Music->GetTrackSwitchCount(), SwitchCountAfter00 + 1);

	// 3. Campaign Save & Settings Persistence
	Pres->ClearCampaignSave();
	TestFalse(TEXT("No campaign save after clear"), Pres->HasValidCampaignSave());

	Pres->ApplyAndSaveSettings(0.55f, 0.75f, 0.60f, 0.40f, false, true, 2, 1600, 900, 1, false);
	Pres->StartNewJourney(true, false);
	TestTrue(TEXT("Valid campaign save created on StartNewJourney"), Pres->HasValidCampaignSave());
	TestTrue(TEXT("Opening cinematic pending on fresh journey"), Pres->ShouldPlayOpeningCinematicOnRoomEnter());
	Pres->MarkOpeningCinematicConsumed();
	TestFalse(TEXT("Opening cinematic consumed"), Pres->ShouldPlayOpeningCinematicOnRoomEnter());

	Pres->ReloadPersistenceFromDisk();
	TestTrue(TEXT("Campaign save survives reload from disk"), Pres->HasValidCampaignSave());
	if (const UJamSettingsSaveGame* LoadedSettings = Pres->GetSettingsSave())
	{
		TestTrue(TEXT("Settings MusicVolume persisted"), FMath::IsNearlyEqual(LoadedSettings->MusicVolume, 0.55f, 0.01f));
		TestFalse(TEXT("Settings bTutorialsEnabled persisted"), LoadedSettings->bTutorialsEnabled);
		TestTrue(TEXT("Settings bReducedCameraEffects persisted"), LoadedSettings->bReducedCameraEffects);
	}

	// 4. Overlay widget exact copy & idempotent skip
	if (UClass* OverlayCls = LoadClass<UJamCinematicOverlayWidget>(nullptr, TEXT("/Game/UI/Widgets/Menus/WBP_CinematicOverlay.WBP_CinematicOverlay_C")))
	{
		UJamCinematicOverlayWidget* Overlay = CreateWidget<UJamCinematicOverlayWidget>(TestWorld, OverlayCls);
		if (TestNotNull(TEXT("Created WBP_CinematicOverlay"), Overlay))
		{
			Overlay->ShowOpeningTitle(7.0f, true);
			TestEqual(TEXT("Opening mode active"), Overlay->GetOverlayMode(), EJamCinematicOverlayMode::OpeningTitle);
			TestEqual(TEXT("Opening line exact"), Overlay->Txt_LeadLine->GetText().ToString(), FString(TEXT("Nothing begins as something great.")));
			Overlay->SkipOverlay();
			TestEqual(TEXT("Skip hides overlay"), Overlay->GetOverlayMode(), EJamCinematicOverlayMode::Hidden);

			Overlay->ShowChapterIntro(Catalog[0], 4.0f, true);
			TestEqual(TEXT("Chapter mode active"), Overlay->GetOverlayMode(), EJamCinematicOverlayMode::ChapterIntro);
			TestEqual(TEXT("Chapter index exact"), Overlay->Txt_IndexLabel->GetText().ToString(), FString(TEXT("CHAMBER 00")));
			TestEqual(TEXT("Chapter title exact"), Overlay->Txt_ChapterTitle->GetText().ToString(), FString(TEXT("THE BEGINNING")));
			TestEqual(TEXT("Chapter quote exact"), Overlay->Txt_QuoteLine->GetText().ToString(), FString(TEXT("Everything begins somewhere.")));

			Overlay->ShowEndingTitle(11.0f, true);
			TestEqual(TEXT("Ending line 1 exact"), Overlay->Txt_LeadLine->GetText().ToString(), FString(TEXT("It was never about how far you had come.")));
			TestEqual(TEXT("Ending line 2 exact"), Overlay->Txt_SecondLine->GetText().ToString(), FString(TEXT("It was about what had begun.")));
			TestEqual(TEXT("Ending tagline exact"), Overlay->Txt_Tagline->GetText().ToString(), FString(TEXT("And still, we begin.")));
			Overlay->HideOverlayImmediate();
		}
	}

	Pres->ResetSettingsToDefaults(false);
	Pres->ClearCampaignSave();

	GI->Shutdown();
	TestWorld->DestroyWorld(false);
	return true;
}

class FPresentationVisualCaptureCommand : public IAutomationLatentCommand
{
public:
	FPresentationVisualCaptureCommand(FAutomationTestBase* InTest, int32 InPhase)
		: Test(InTest), Phase(InPhase), Ticks(0), WaitTicks(0), SubStage(0)
	{
	}

	bool CaptureFrame(UWorld* World, const FString& FileName)
	{
		const FString ShotDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_PRES_SHOT_DIR"));
		if (ShotDir.IsEmpty())
		{
			return true;
		}
		if (GEngine && WaitTicks == 0)
		{
			GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
		}
		++WaitTicks;
		if (WaitTicks == 6)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::Combine(ShotDir, FileName), true, false);
		}
		if (WaitTicks >= 14)
		{
			WaitTicks = 0;
			return true;
		}
		return false;
	}

	virtual bool Update() override
	{
		++Ticks;
		UWorld* World = JamPresentationTestHelpers::FindGameOrPIEWorld();
		if (!World)
		{
			if (Ticks > 240)
			{
				Test->AddError(FString::Printf(TEXT("[PresVisual Phase %d] Timed out waiting for PIE world"), Phase));
				return true;
			}
			return false;
		}

		if (Phase == 1)
		{
			AJamMainMenuPlayerController* MenuPC = Cast<AJamMainMenuPlayerController>(UGameplayStatics::GetPlayerController(World, 0));
			UJamMainMenuWidget* MenuW = MenuPC ? Cast<UJamMainMenuWidget>(MenuPC->GetMainMenuWidget()) : nullptr;
			if (!MenuPC || !MenuW)
			{
				if (Ticks > 240)
				{
					Test->AddError(TEXT("[PresVisual Phase 1] Timed out waiting for WBP_MainMenu"));
					return true;
				}
				return false;
			}

			if (SubStage == 0)
			{
				if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(World))
				{
					Pres->ClearCampaignSave();
					MenuW->RefreshSaveDependentActions();
				}
				Test->TestNotNull(TEXT("Btn_ContinueJourney bound"), MenuW->Btn_ContinueJourney.Get());
				Test->TestNotNull(TEXT("Btn_SelectChamber bound"), MenuW->Btn_SelectChamber.Get());
				Test->TestNotNull(TEXT("Btn_Settings bound"), MenuW->Btn_Settings.Get());
				Test->TestNotNull(TEXT("Btn_Credits bound"), MenuW->Btn_Credits.Get());
				Test->TestFalse(TEXT("Continue disabled when no save"), MenuW->Btn_ContinueJourney->GetIsEnabled());
				if (CaptureFrame(World, TEXT("01_pres_main_menu.png")))
				{
					MenuW->ShowSelectChamberScreen(true);
					SubStage = 1;
				}
				return false;
			}
			if (SubStage == 1)
			{
				if (CaptureFrame(World, TEXT("02_pres_select_chamber.png")))
				{
					MenuW->ShowSettingsScreen(true);
					SubStage = 2;
				}
				return false;
			}
			if (SubStage == 2)
			{
				if (CaptureFrame(World, TEXT("03_pres_settings.png")))
				{
					MenuW->ShowCreditsScreen(true);
					SubStage = 3;
				}
				return false;
			}
			if (SubStage == 3)
			{
				if (CaptureFrame(World, TEXT("04_pres_credits.png")))
				{
					MenuW->ShowCreditsScreen(false);
					MenuW->SetVisibility(ESlateVisibility::Collapsed);
					if (UClass* OvCls = LoadClass<UJamCinematicOverlayWidget>(nullptr, TEXT("/Game/UI/Widgets/Menus/WBP_CinematicOverlay.WBP_CinematicOverlay_C")))
					{
						SpawnedOverlay = CreateWidget<UJamCinematicOverlayWidget>(MenuPC, OvCls);
						if (SpawnedOverlay)
						{
							SpawnedOverlay->AddToViewport(80);
							SpawnedOverlay->ShowOpeningTitle(9.0f, true);
						}
					}
					SubStage = 4;
				}
				return false;
			}
			if (SubStage == 4)
			{
				const bool bTitleVisible = SpawnedOverlay && SpawnedOverlay->Txt_MainTitleBeginnings
					&& SpawnedOverlay->Txt_MainTitleBeginnings->GetRenderOpacity() >= 0.95f;
				if (!bTitleVisible && OverlayWarmupTicks < 240)
				{
					++OverlayWarmupTicks;
					return false;
				}
				if (CaptureFrame(World, TEXT("05_pres_opening_overlay.png")))
				{
					if (SpawnedOverlay)
					{
						if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(World))
						{
							FJamChapterPresentationEntry Ch0;
							Pres->GetChapterByIndex(0, Ch0);
							SpawnedOverlay->ShowChapterIntro(Ch0, 5.0f, true);
						}
					}
					OverlayWarmupTicks = 0;
					SubStage = 5;
				}
				return false;
			}
			if (SubStage == 5)
			{
				const bool bChapterVisible = SpawnedOverlay && SpawnedOverlay->GetRenderOpacity() >= 0.95f;
				if ((!bChapterVisible || OverlayWarmupTicks < 30) && OverlayWarmupTicks < 120)
				{
					++OverlayWarmupTicks;
					return false;
				}
				if (CaptureFrame(World, TEXT("06_pres_chapter_overlay.png")))
				{
					if (SpawnedOverlay)
					{
						SpawnedOverlay->RemoveFromParent();
					}
					MenuW->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
					UGameplayStatics::OpenLevel(World, TEXT("L_ArchitecturePrototype"));
					return true;
				}
				return false;
			}
		}

		if (Phase == 2)
		{
			const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);
			if (LevelName != TEXT("L_ArchitecturePrototype"))
			{
				if (Ticks > 240)
				{
					Test->AddError(FString::Printf(TEXT("[PresVisual Phase 2] Timed out waiting for L_ArchitecturePrototype (current=%s)"), *LevelName));
					return true;
				}
				return false;
			}

			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UJamPresentationWorldSubsystem* WorldPres = World->GetSubsystem<UJamPresentationWorldSubsystem>();
			if (!Char || !WorldPres)
			{
				if (Ticks > 240)
				{
					Test->AddError(TEXT("[PresVisual Phase 2] Timed out waiting for AJamPuzzleCharacter / UJamPresentationWorldSubsystem"));
					return true;
				}
				return false;
			}

			if (SubStage == 0)
			{
				Test->TestTrue(TEXT("SK_CapsuleBot bound by PresentationWorldSubsystem"), WorldPres->IsCapsuleBotVisualActive());
				Test->TestEqual(TEXT("Capsule radius preserved at 42 cm"), Char->GetCapsuleComponent()->GetUnscaledCapsuleRadius(), 42.0f);
				Test->TestEqual(TEXT("Capsule half-height preserved at 90 cm"), Char->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), 90.0f);
				Test->TestNotNull(TEXT("SkeletalMesh assigned"), Char->GetMesh()->GetSkeletalMeshAsset());
				Test->TestEqual(TEXT("SkeletalMesh stays NoCollision"), Char->GetMesh()->GetCollisionEnabled(), ECollisionEnabled::NoCollision);
				Test->TestEqual(TEXT("SkeletalMesh feet aligned at -90 Z"), static_cast<double>(Char->GetMesh()->GetRelativeLocation().Z), -90.0);
				Test->TestNotNull(TEXT("CapsuleBot AnimInstance active"), Cast<UJamCapsuleBotAnimInstance>(Char->GetMesh()->GetAnimInstance()));
				SubStage = 1;
			}
			if (SubStage == 1)
			{
				if (CaptureFrame(World, TEXT("07_pres_capsule_bot_gameplay.png")))
				{
					return true;
				}
				return false;
			}
		}

		return false;
	}

private:
	FAutomationTestBase* Test;
	int32 Phase;
	int32 Ticks;
	int32 WaitTicks;
	int32 SubStage;
	int32 OverlayWarmupTicks = 0;
	UJamCinematicOverlayWidget* SpawnedOverlay = nullptr;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamPresentationVisualShowcaseAndCapsuleBotTest,
	"JamStarter.Presentation.P2_P4_LiveMenuOverlaysAndCapsuleBot",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamPresentationVisualShowcaseAndCapsuleBotTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_MainMenu"));
	ADD_LATENT_AUTOMATION_COMMAND(FPresentationVisualCaptureCommand(this, 1));
	ADD_LATENT_AUTOMATION_COMMAND(FPresentationVisualCaptureCommand(this, 2));
	return true;
}

#endif
