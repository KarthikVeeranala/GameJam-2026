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
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "Presentation/JamCapsuleBotAnimInstance.h"
#include "Cinematics/JamCinematicSubsystem.h"
#include "Presentation/JamMusicSubsystem.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Presentation/JamPresentationTypes.h"
#include "Presentation/JamPresentationWorldSubsystem.h"
#include "World/PropertyBlock.h"
#include "World/PuzzlePressurePlate.h"
#include "World/RoomExitActor.h"
#include "World/RoomManager.h"
#include "World/WallStairwellActor.h"
#include "UI/JamCinematicOverlayWidget.h"
#include "UI/JamControlsScreenWidget.h"
#include "UI/JamCreditsWidget.h"
#include "UI/JamGameHUDWidget.h"
#include "UI/JamMainMenuMode.h"
#include "UI/JamMainMenuWidget.h"
#include "UI/JamRoomCompleteScreenWidget.h"
#include "UI/JamSelectChamberWidget.h"
#include "UI/JamSettingsWidget.h"
#include "Camera/CameraActor.h"
#include "DrawDebugHelpers.h"
#include "Framework/Application/SlateApplication.h"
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

	for (int32 ChIdx = 0; ChIdx < 8; ++ChIdx)
	{
		bool bChUnlocked = false, bChCompleted = false, bChSnap = false, bChMapAvail = false;
		int32 ChBest = INDEX_NONE;
		Pres->GetChapterProgressInfo(ChIdx, bChUnlocked, bChCompleted, bChSnap, ChBest, bChMapAvail);
		TestTrue(FString::Printf(TEXT("Chapter %d unlocked cleanly whenever map available"), ChIdx), !bChMapAvail || (bChUnlocked && bChSnap));
	}

	Pres->ApplyAndSaveSettings(0.55f, 0.75f, 0.60f, 0.40f, false, true, 2, 1600, 900, 1, false, false);
	TestFalse(TEXT("Cutscenes setting persisted false"), Pres->AreCutscenesEnabled());
	Pres->StartNewJourney(true, false);
	TestFalse(TEXT("Cutscenes disabled suppresses Opening cinematic on StartNewJourney"), Pres->ShouldPlayOpeningCinematicOnRoomEnter());

	Pres->ApplyAndSaveSettings(0.55f, 0.75f, 0.60f, 0.40f, false, true, 2, 1600, 900, 1, false, true);
	TestTrue(TEXT("Cutscenes setting persisted true"), Pres->AreCutscenesEnabled());
	Pres->StartNewJourney(true, false);
	TestTrue(TEXT("Valid campaign save created on StartNewJourney"), Pres->HasValidCampaignSave());
	TestTrue(TEXT("Opening cinematic pending on fresh journey"), Pres->ShouldPlayOpeningCinematicOnRoomEnter());
	Pres->MarkOpeningCinematicConsumed();
	TestFalse(TEXT("Opening cinematic consumed"), Pres->ShouldPlayOpeningCinematicOnRoomEnter());
	TestFalse(TEXT("Cannot return to previous room on Chamber 00"), RunSub->CanReturnToPreviousRoom());
	RunSub->SetCurrentRoomIndex(1);
	TestTrue(TEXT("Can return to previous room when in Chamber 01+"), RunSub->CanReturnToPreviousRoom());
	RunSub->SetCurrentRoomIndex(0);

	Pres->ReloadPersistenceFromDisk();
	TestTrue(TEXT("Campaign save survives reload from disk"), Pres->HasValidCampaignSave());
	if (const UJamSettingsSaveGame* LoadedSettings = Pres->GetSettingsSave())
	{
		TestTrue(TEXT("Settings MusicVolume persisted"), FMath::IsNearlyEqual(LoadedSettings->MusicVolume, 0.55f, 0.01f));
		TestFalse(TEXT("Settings bTutorialsEnabled persisted"), LoadedSettings->bTutorialsEnabled);
		TestTrue(TEXT("Settings bReducedCameraEffects persisted"), LoadedSettings->bReducedCameraEffects);
		TestTrue(TEXT("Settings bCutscenesEnabled persisted"), LoadedSettings->bCutscenesEnabled);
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

	bool CaptureFrame(UWorld* World, const FString& FileName, int32 TriggerTick = 6, int32 DoneTick = 14)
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

	bool CaptureFrameFast(UWorld* World, const FString& FileName)
	{
		return CaptureFrame(World, FileName, 3, 7);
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

		if (Phase == 4)
		{
			const FString LevelName = UGameplayStatics::GetCurrentLevelName(World, true);
			if (LevelName != TEXT("L_ArchitecturePrototype"))
			{
				if (Ticks > 240)
				{
					Test->AddError(TEXT("[StageAB] Timed out waiting for L_ArchitecturePrototype"));
					return true;
				}
				return false;
			}

			ARoomManager* RoomMgr = nullptr;
			for (TActorIterator<ARoomManager> It(World); It; ++It)
			{
				RoomMgr = *It;
				break;
			}
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UJamPresentationWorldSubsystem* WorldPres = World->GetSubsystem<UJamPresentationWorldSubsystem>();
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			UJamCapsuleBotAnimInstance* AnimInst = (Char && Char->GetMesh()) ? Cast<UJamCapsuleBotAnimInstance>(Char->GetMesh()->GetAnimInstance()) : nullptr;
			if (!RoomMgr || !Char || !WorldPres || !Manip || !AnimInst || RoomMgr->GetRegisteredBlockCount() < 6)
			{
				if (Ticks > 240)
				{
					Test->AddError(TEXT("[StageAB] Timed out waiting for StageAB actors and blocks"));
					return true;
				}
				return false;
			}

			auto FindBlockById = [&](const FName& Id) -> APropertyBlock*
			{
				for (TActorIterator<APropertyBlock> It(World); It; ++It)
				{
					if (APropertyBlock* B = *It)
					{
						if (B->GetBlockId() == Id)
						{
							return B;
						}
					}
				}
				return nullptr;
			};

			// WaitTicks == 0 runs setup logic for each SubStage, then CaptureFrame settles 14 frames before advancing.
			if (SubStage == 0)
			{
				++StageTicks;
				if (StageTicks == 1)
				{
					if (UGameInstance* GI = World->GetGameInstance())
					{
						if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
						{
							RunSub->ConfigureCampaignRooms({});
							RunSub->ResetRunState();
						}
					}
					Char->SetActorLocation(FVector(-810.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
					Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
					Manip->SelectProperty(EPuzzleProperty::Blue);
					Manip->UpdateTargetingFromWorldRay(FVector(-560.0f, 1000.0f, 40.0f), FVector(0.0f, -1.0f, 0.0f));

					Test->TestTrue(TEXT("[StageA] SK_CapsuleBot visual active"), WorldPres->IsCapsuleBotVisualActive());
					Test->TestTrue(TEXT("[StageA] LaserSocket_R exists on clean skeleton"), Char->GetMesh()->DoesSocketExist(TEXT("LaserSocket_R")));
					Test->TestTrue(TEXT("[StageA] LaserSocket_L exists on clean skeleton"), Char->GetMesh()->DoesSocketExist(TEXT("LaserSocket_L")));
					Test->TestEqual(TEXT("[StageA] Capsule radius preserved (42 cm)"), Char->GetCapsuleComponent()->GetUnscaledCapsuleRadius(), 42.0f);
					Test->TestEqual(TEXT("[StageA] Capsule half-height preserved (90 cm)"), Char->GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(), 90.0f);
					Test->TestEqual(TEXT("[StageA] Facing Yaw initialized -90 (+X right)"), static_cast<double>(Char->GetMesh()->GetRelativeRotation().Yaw), -90.0, 2.0);
					TArray<UStaticMeshComponent*> SMCs;
					Char->GetComponents<UStaticMeshComponent>(SMCs);
					for (UStaticMeshComponent* SMC : SMCs)
					{
						if (SMC && SMC->GetName().Contains(TEXT("ManipulationLaserBeam")))
						{
							Test->TestFalse(TEXT("[StageB] Debug cube laser stays hidden"), SMC->IsVisible());
						}
					}
					if (GEngine && GEngine->GameViewport)
					{
						GEngine->GameViewport->EngineShowFlags.SetCollision(true);
					}
				}
				const FVector Loc = Char->GetActorLocation();
				DrawDebugCapsule(World, Loc, 90.0f, 42.0f, FQuat::Identity, FColor::Cyan, false, 0.25f, 1, 2.0f);
				Manip->SelectProperty(EPuzzleProperty::Blue);
				Manip->UpdateTargetingFromWorldRay(FVector(-560.0f, 1000.0f, 40.0f), FVector(0.0f, -1.0f, 0.0f));
				if (StageTicks < 10)
				{
					return false;
				}
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_01_idle_right_collision.png")))
				{
					if (GEngine && GEngine->GameViewport)
					{
						GEngine->GameViewport->EngineShowFlags.SetCollision(false);
					}
					StageTicks = 0;
					SubStage = 1;
				}
				return false;
			}

			if (SubStage == 1)
			{
				++StageTicks;
				if (StageTicks == 1)
				{
					Char->SetActorLocation(FVector(-810.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
				}
				if (Char->GetActorLocation().X < -755.0f)
				{
					Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				}
				Manip->SelectProperty(EPuzzleProperty::Blue);
				Manip->UpdateTargetingFromWorldRay(FVector(-560.0f, 1000.0f, 40.0f), FVector(0.0f, -1.0f, 0.0f));
				if (StageTicks < 10 || (Char->GetActorLocation().X < -760.0f && StageTicks < 45))
				{
					return false;
				}
				if (StageTicks == 10 || (Char->GetActorLocation().X >= -760.0f && WaitTicks == 0))
				{
					if (WaitTicks == 0)
					{
						Test->TestTrue(TEXT("[StageB] Hand-origin Blue laser active on target"), WorldPres->HasActiveHandLaser());
						const FVector SocketLoc = Char->GetMesh()->GetSocketLocation(TEXT("LaserSocket_R"));
						Test->TestTrue(TEXT("[StageB] Laser starts within 2 cm of LaserSocket_R"), FVector::Dist(WorldPres->GetLastVisualLaserStart(), SocketLoc) < 2.0f);
						Test->TestTrue(TEXT("[StageA] Walking right preserves -90 deg facing even while aiming"),
							FMath::IsNearlyEqual(Char->GetMesh()->GetRelativeRotation().Yaw, -90.0f, 8.0f));
					}
				}
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_02_walk_right_laser_blue.png")))
				{
					StageTicks = 0;
					SubStage = 2;
				}
				return false;
			}

			if (SubStage == 2)
			{
				Manip->SelectProperty(EPuzzleProperty::Red);
				Manip->UpdateTargetingFromWorldRay(FVector(-560.0f, 1000.0f, 40.0f), FVector(0.0f, -1.0f, 0.0f));
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_03_laser_red.png")))
				{
					StageTicks = 0;
					SubStage = 3;
				}
				return false;
			}

			if (SubStage == 3)
			{
				Manip->SelectProperty(EPuzzleProperty::Green);
				Manip->UpdateTargetingFromWorldRay(FVector(-560.0f, 1000.0f, 40.0f), FVector(0.0f, -1.0f, 0.0f));
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_04_laser_green.png")))
				{
					StageTicks = 0;
					SubStage = 4;
				}
				return false;
			}

			if (SubStage == 4)
			{
				++StageTicks;
				// Out-of-range invalid target (Arch_O_UpperSibling far to the right)
				Manip->UpdateTargetingFromWorldRay(FVector(820.0f, 1000.0f, 170.0f), FVector(0.0f, -1.0f, 0.0f));
				if (StageTicks == 1)
				{
					Test->TestFalse(TEXT("[StageB] Out-of-range target rejected by gameplay targeting"), Manip->HasValidDirectTarget());
				}
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_05_laser_invalid_oor.png")))
				{
					StageTicks = 0;
					SubStage = 5;
				}
				return false;
			}

			if (SubStage == 5)
			{
				++StageTicks;
				APropertyBlock* OPush = FindBlockById(TEXT("Arch_O_PushCrate"));
				if (StageTicks == 1 && OPush)
				{
					Char->SetActorLocation(FVector(690.0f, 0.0f, 212.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
					Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
					Manip->SelectProperty(EPuzzleProperty::Green);
					Manip->UpdateTargetingFromWorldRay(FVector(820.0f, 1000.0f, 170.0f), FVector(0.0f, -1.0f, 0.0f));
					Test->TestTrue(TEXT("[StageAB] Confirm Circle->Green for grab shot"), Manip->ConfirmManipulation());
					Char->SetActorLocation(
						FVector(OPush->GetActorLocation().X - OPush->GetBlockDimensions().X * 0.5f - 52.0f, 0.0f, Char->GetActorLocation().Z),
						false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
					Test->TestTrue(TEXT("[StageA] Grab Green block with E"), Manip->Interact());
				}
				Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				if (StageTicks < 8)
				{
					return false;
				}
				if (StageTicks == 8)
				{
					Test->TestTrue(TEXT("[StageA] AnimInstance holding block"), AnimInst->bIsHoldingBlock);
					Test->TestFalse(TEXT("[StageB] Laser cleanly suppressed during Green grab"), WorldPres->HasActiveHandLaser());
				}
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_06_green_push.png")))
				{
					StageTicks = 0;
					SubStage = 6;
				}
				return false;
			}

			if (SubStage == 6)
			{
				++StageTicks;
				Char->AddMovementInput(FVector(-1.0f, 0.0f, 0.0f), 1.0f);
				if (StageTicks < 8)
				{
					return false;
				}
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_07_green_pull.png")))
				{
					if (Manip->IsHoldingBlock())
					{
						Manip->Interact();
					}
					StageTicks = 0;
					SubStage = 7;
				}
				return false;
			}

			if (SubStage == 7)
			{
				++StageTicks;
				APropertyBlock* OPush = FindBlockById(TEXT("Arch_O_PushCrate"));
				if (StageTicks == 1 && OPush)
				{
					Manip->SelectProperty(EPuzzleProperty::Red);
					const FVector TargetLoc = OPush->GetActorLocation();
					Manip->UpdateTargetingFromWorldRay(FVector(TargetLoc.X, 1000.0f, TargetLoc.Z), FVector(0.0f, -1.0f, 0.0f));
					Test->TestTrue(TEXT("[StageB] Confirm Circle->Red for shatter"), Manip->ConfirmManipulation());
					Test->TestTrue(TEXT("[StageB] Break Red block with E"), Manip->Interact());
					Test->TestFalse(TEXT("[StageB] Red block destroyed"), OPush->IsAlive());
				}
				if (StageTicks < 2)
				{
					return false;
				}
				// Capture immediately while crimson/limestone shards tumble cleanly in frame
				if (CaptureFrame(World, TEXT("stage_ab/ab_08_red_stone_shatter.png"), 2, 6))
				{
					StageTicks = 0;
					SubStage = 8;
				}
				return false;
			}

			if (SubStage == 8)
			{
				++StageTicks;
				if (StageTicks == 1)
				{
					// Open right terrace after OPush shatter: unobstructed left run
					Char->SetActorLocation(FVector(930.0f, 0.0f, 212.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
					Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
					// Clear targeting so laser does not show behind back during walk left
					Manip->UpdateTargetingFromWorldRay(FVector(650.0f, 1000.0f, 212.0f), FVector(0.0f, -1.0f, 0.0f));
				}
				Char->AddMovementInput(FVector(-1.0f, 0.0f, 0.0f), 1.0f);
				if (StageTicks < 22)
				{
					return false;
				}
				if (StageTicks == 22)
				{
					Test->TestTrue(TEXT("[StageA] Walking left turns robot toward +90 deg"),
						Char->GetMesh()->GetRelativeRotation().Yaw > 70.0f);
				}
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_09_walk_left.png")))
				{
					StageTicks = 0;
					SubStage = 9;
				}
				return false;
			}

			if (SubStage == 9)
			{
				Char->GetCharacterMovement()->StopMovementImmediately();
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_10_idle_left.png")))
				{
					Char->Jump();
					StageTicks = 0;
					SubStage = 10;
				}
				return false;
			}

			if (SubStage == 10)
			{
				++StageTicks;
				if (StageTicks < 8)
				{
					return false;
				}
				if (StageTicks == 8)
				{
					Test->TestTrue(TEXT("[StageA] AnimInstance enters airborne jump state"), AnimInst->bIsInAir);
				}
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_11_jump_airborne.png")))
				{
					StageTicks = 0;
					SubStage = 11;
				}
				return false;
			}

			if (SubStage == 11)
			{
				++StageTicks;
				if (Char->GetCharacterMovement()->IsFalling() && StageTicks < 90)
				{
					return false;
				}
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_12_landing.png")))
				{
					StageTicks = 0;
					SubStage = 12;
				}
				return false;
			}

			if (SubStage == 12)
			{
				++StageTicks;
				if (StageTicks == 1)
				{
					Char->SetActorLocation(FVector(-660.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
					Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
					Test->TestTrue(TEXT("[StageA] Enter ascending wall stairwell"), Char->TryEnterWallStairwell(true));
				}
				if (StageTicks == 5)
				{
					Test->TestTrue(TEXT("[StageA] AnimInstance tracks stairwell traversal"), AnimInst->bIsTraversingWallStairwell);
				}
				if (StageTicks < 10)
				{
					return false;
				}
				if (CaptureFrameFast(World, TEXT("stage_ab/ab_13_wall_stairwell.png")))
				{
					if (UGameInstance* GI = World->GetGameInstance())
					{
						if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
						{
							RunSub->ResetCampaignRoomsToDefault();
							RunSub->ResetRunState();
						}
					}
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
	int32 StageTicks = 0;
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
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamPresentationStageABTest,
	"JamStarter.Presentation.StageAB_CharacterAndLaser",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamPresentationStageABTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_ArchitecturePrototype"));
	ADD_LATENT_AUTOMATION_COMMAND(FPresentationVisualCaptureCommand(this, 4));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

// =============================================================================
// Production Campaign Thumbnail Capturer (JAM_THUMB_DIR env var)
// =============================================================================
class FCaptureProductionThumbnailsCommand : public IAutomationLatentCommand
{
public:
	explicit FCaptureProductionThumbnailsCommand(FAutomationTestBase* InTest)
		: Test(InTest)
	{
	}

	virtual bool Update() override
	{
		const FString OutDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_THUMB_DIR"));
		if (OutDir.IsEmpty())
		{
			return true;
		}

		UWorld* World = JamPresentationTestHelpers::FindGameOrPIEWorld();
		if (!World)
		{
			return false;
		}

		static const TCHAR* Maps[8] = {
			TEXT("L_Level00"), TEXT("L_Level01"), TEXT("L_Level02"), TEXT("L_Level03"),
			TEXT("L_Level04"), TEXT("L_Level05"), TEXT("L_Level06"), TEXT("L_Level07")
		};

		if (Index >= 8)
		{
			return true;
		}

		const FString CurLevel = UGameplayStatics::GetCurrentLevelName(World, true);
		if (CurLevel != Maps[Index])
		{
			if (!bMapRequested)
			{
				bMapRequested = true;
				UGameplayStatics::OpenLevel(World, FName(Maps[Index]));
			}
			return false;
		}

		AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
		ARoomManager* RM = ARoomManager::FindForWorld(World);
		if (!PC || !RM || !PC->GetGameplayHUDWidget())
		{
			return false;
		}

		++WaitFrames;
		if (WaitFrames == 2)
		{
			if (GEngine)
			{
				GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
				GEngine->Exec(World, TEXT("r.MotionBlurQuality 0"));
			}
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
			PC->GetGameplayHUDWidget()->SetVisibility(ESlateVisibility::Collapsed);
			if (!PC->IsCameraOverviewActive())
			{
				PC->ToggleCameraOverview();
			}
		}
		if (WaitFrames == 44)
		{
			const FString FilePath = FPaths::Combine(OutDir, FString::Printf(TEXT("T_Thumb_Chamber%02d.png"), Index));
			FScreenshotRequest::RequestScreenshot(FilePath, false, false);
		}
		if (WaitFrames >= 52)
		{
			++Index;
			WaitFrames = 0;
			bMapRequested = false;
		}
		return false;
	}

private:
	FAutomationTestBase* Test;
	int32 Index = 0;
	int32 WaitFrames = 0;
	bool bMapRequested = false;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamCaptureProductionThumbnailsTest,
	"JamStarter.Presentation.CaptureProductionThumbnails",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FJamCaptureProductionThumbnailsTest::RunTest(const FString& Parameters)
{
	if (FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_THUMB_DIR")).IsEmpty())
	{
		return true;
	}
	AutomationOpenMap(TEXT("/Game/Maps/L_Level00"));
	ADD_LATENT_AUTOMATION_COMMAND(FCaptureProductionThumbnailsCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

// =============================================================================
// Stage F — Integrated 8-Chamber Production Campaign Visual & Functional Suite
// =============================================================================
class FStageFProductionShowcaseCommand : public IAutomationLatentCommand
{
public:
	explicit FStageFProductionShowcaseCommand(FAutomationTestBase* InTest)
		: Test(InTest)
	{
	}

	bool CaptureUIOrWorld(UWorld* World, const FString& RelName, int32 TriggerFrame = 8, int32 EndFrame = 16)
	{
		const FString ShotDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_STAGEF_DIR"));
		if (ShotDir.IsEmpty())
		{
			return true;
		}
		if (CaptureTicks == 0)
		{
			if (GEngine)
			{
				GEngine->Exec(World, TEXT("DisableAllScreenMessages"));
				GEngine->Exec(World, TEXT("r.MotionBlurQuality 0"));
			}
			FSlateApplication::Get().SetAllUserFocusToGameViewport();
		}
		++CaptureTicks;
		if (CaptureTicks == TriggerFrame)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::Combine(ShotDir, RelName), true, false);
		}
		if (CaptureTicks >= EndFrame)
		{
			CaptureTicks = 0;
			return true;
		}
		return false;
	}

	bool WaitForLevel(UWorld* World, const FString& ExpectedName)
	{
		if (UGameplayStatics::GetCurrentLevelName(World, true) != ExpectedName)
		{
			if (StageWaitStartSec < 0.0)
			{
				StageWaitStartSec = FPlatformTime::Seconds();
			}
			++StageWaitTicks;
			if ((FPlatformTime::Seconds() - StageWaitStartSec) > 20.0)
			{
				Test->AddError(FString::Printf(TEXT("[StageF Step %d] Timed out waiting for %s (cur=%s)"),
					Step, *ExpectedName, *UGameplayStatics::GetCurrentLevelName(World, true)));
				Step = 999;
				return true;
			}
			return false;
		}
		StageWaitTicks = 0;
		StageWaitStartSec = -1.0;
		return true;
	}

	static APropertyBlock* FindBlockByGroup(UWorld* World, EPuzzleGroup Group)
	{
		for (TActorIterator<APropertyBlock> It(World); It; ++It)
		{
			if (It->GetGroup() == Group && It->IsAlive())
			{
				return *It;
			}
		}
		return nullptr;
	}

	virtual bool Update() override
	{
		const double NowSec = FPlatformTime::Seconds();
		if (GlobalWaitStartSec < 0.0)
		{
			GlobalWaitStartSec = NowSec;
		}
		UWorld* World = JamPresentationTestHelpers::FindGameOrPIEWorld();
		if (!World || Step >= 999)
		{
			if (!World && (NowSec - GlobalWaitStartSec) > 25.0)
			{
				Test->AddError(TEXT("[StageF] Timed out waiting for Game/PIE World"));
				return true;
			}
			return Step >= 999;
		}

		UGameInstance* GI = World->GetGameInstance();
		UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
		UJamPresentationSubsystem* Pres = GI ? GI->GetSubsystem<UJamPresentationSubsystem>() : nullptr;
		if (!RunSub || !Pres)
		{
			if ((NowSec - GlobalWaitStartSec) > 25.0)
			{
				Test->AddError(TEXT("[StageF] Timed out waiting for RunSub/Pres"));
				return true;
			}
			return false;
		}
		if (UJamCinematicSubsystem* Cine = GI->GetSubsystem<UJamCinematicSubsystem>())
		{
			Cine->SetAutoLaunchEndingOnCampaignComplete(false);
			if (Cine->IsCinematicActive())
			{
				Cine->SkipActiveCinematic();
			}
		}

		// Step 0: Main Menu (clear save), Controls, Settings, Credits, then launch New Journey -> L_Level00
		if (Step == 0)
		{
			if (!WaitForLevel(World, TEXT("L_MainMenu"))) return Step >= 999;
			AJamMainMenuPlayerController* PC = Cast<AJamMainMenuPlayerController>(UGameplayStatics::GetPlayerController(World, 0));
			UJamMainMenuWidget* MenuW = PC ? Cast<UJamMainMenuWidget>(PC->GetMainMenuWidget()) : nullptr;
			if (!PC || !MenuW)
			{
				if (Step0WaitStartSec < 0.0)
				{
					Step0WaitStartSec = NowSec;
				}
				if ((NowSec - Step0WaitStartSec) > 20.0)
				{
					Test->AddError(FString::Printf(TEXT("[StageF Step 0] Timed out waiting for MainMenuWidget (PC=%d MenuW=%d)"), PC ? 1 : 0, MenuW ? 1 : 0));
					return true;
				}
				return false;
			}

			if (SubStep == 0)
			{
				RunSub->ResetCampaignRoomsToDefault();
				Pres->ClearCampaignSave();
				MenuW->RefreshSaveDependentActions();
				Test->TestEqual(TEXT("[StageE] Production campaign has 8 chambers"), RunSub->GetTotalRoomCount(), 8);
				if (CaptureUIOrWorld(World, TEXT("01_main_menu.png")))
				{
					MenuW->ShowControlsScreen(true);
					SubStep = 1;
				}
				return false;
			}
			if (SubStep == 1)
			{
				if (CaptureUIOrWorld(World, TEXT("02_controls.png")))
				{
					MenuW->ShowSettingsScreen(true);
					SubStep = 2;
				}
				return false;
			}
			if (SubStep == 2)
			{
				if (CaptureUIOrWorld(World, TEXT("03_settings.png")))
				{
					MenuW->ShowCreditsScreen(true);
					SubStep = 3;
				}
				return false;
			}
			if (SubStep == 3)
			{
				if (CaptureUIOrWorld(World, TEXT("04_credits.png")))
				{
					MenuW->ShowCreditsScreen(false);
					Test->TestTrue(TEXT("[StageE] StartNewJourney launches production campaign"), Pres->StartNewJourney(false, true));
					Test->TestTrue(TEXT("[StageE] ShouldRequireConfirmationToAdvance enabled"), RunSub->ShouldRequireConfirmationToAdvance());
					SubStep = 0;
					Step = 1;
				}
				return false;
			}
		}

		// Step 1: L_Level00 — Tutorial modal + Blue-only HUD + hand Blue laser + Chamber Complete (reward once + Continue Journey -> L_Level01)
		if (Step == 1)
		{
			if (!WaitForLevel(World, TEXT("L_Level00"))) return Step >= 999;
			AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UJamGameHUDWidget* HUD = PC ? Cast<UJamGameHUDWidget>(PC->GetGameplayHUDWidget()) : nullptr;
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			UJamPresentationWorldSubsystem* WorldPres = World->GetSubsystem<UJamPresentationWorldSubsystem>();
			if (!PC || !Char || !HUD || !Manip || !WorldPres) return false;

			if (SubStep == 0)
			{
				++ActionTicks;
				if (ActionTicks < 6) return false;
				Test->TestTrue(TEXT("[StageE] L_Level00 opens with Tut_BlueSupport tutorial active"), RunSub->IsTutorialModalActive());
				if (CaptureUIOrWorld(World, TEXT("05_tutorial_L00.png")))
				{
					RunSub->DismissActiveTutorial();
					ActionTicks = 0;
					SubStep = 1;
				}
				return false;
			}
			if (SubStep == 1)
			{
				if (ActionTicks == 0)
				{
					const uint8 Mask = Manip->GetAllowedPropertiesMask();
					Test->TestFalse(TEXT("[StageE] Red locked in L_Level00"), (Mask & JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Red)) != 0);
					Test->TestTrue(TEXT("[StageE] Blue allowed in L_Level00"), (Mask & JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Blue)) != 0);
					Test->TestFalse(TEXT("[StageE] Green locked in L_Level00"), (Mask & JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Green)) != 0);
					Manip->SelectProperty(EPuzzleProperty::Blue);
					++ActionTicks;
				}
				if (CaptureUIOrWorld(World, TEXT("06_hud_L00_blue_only.png")))
				{
					ActionTicks = 0;
					SubStep = 2;
				}
				return false;
			}
			if (SubStep == 2)
			{
				APropertyBlock* XBlock = FindBlockByGroup(World, EPuzzleGroup::X);
				if (XBlock)
				{
					const FVector TargetLoc = XBlock->GetActorLocation();
					const float LeftEdgeX = TargetLoc.X - XBlock->GetBlockDimensions().X * 0.5f;
					if (CaptureTicks == 0)
					{
						Char->SetActorLocation(FVector(LeftEdgeX - 65.0f, 0.0f, Char->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
						Manip->SelectProperty(EPuzzleProperty::Blue);
					}
					Manip->UpdateTargetingFromWorldRay(FVector(LeftEdgeX + 45.0f, 800.0f, TargetLoc.Z + 10.0f), FVector(0.0f, -1.0f, 0.0f));
				}
				if (CaptureUIOrWorld(World, TEXT("07_laser_blue_L00.png"), 12, 18))
				{
					Test->TestTrue(TEXT("[StageE] Confirm X->Blue in L_Level00"), Manip->ConfirmManipulation());
					ARoomExitActor* ExitActor = nullptr;
					for (TActorIterator<ARoomExitActor> It(World); It; ++It) { ExitActor = *It; break; }
					const int32 PreCompletePts = RunSub->GetManipulationPoints();
					Test->TestTrue(TEXT("[StageE] Trigger L_Level00 completion with confirmation"), RunSub->TriggerRoomCompletion(ExitActor, NAME_None, 0));
					Test->TestFalse(TEXT("[StageE] Repeat completion rejected (reward granted once)"), RunSub->TriggerRoomCompletion(ExitActor, NAME_None, 0));
					Test->TestEqual(TEXT("[StageE] Completion reward (+1) granted exactly once"), RunSub->GetManipulationPoints(), PreCompletePts + 1);
					SubStep = 3;
				}
				return false;
			}
			if (SubStep == 3)
			{
				if (CaptureUIOrWorld(World, TEXT("08_chamber_complete_L00.png")))
				{
					Test->TestTrue(TEXT("[StageE] AdvanceFromCompletedRoom advances L_Level00 -> L_Level01"), RunSub->AdvanceFromCompletedRoom());
					SubStep = 0;
					Step = 2;
				}
				return false;
			}
		}

		// Step 2: L_Level01 — Character showcase (collision, left/right, jump/land), Red laser + Shatter + Stairwell + Pause menu -> Open L_Level02
		if (Step == 2)
		{
			if (!WaitForLevel(World, TEXT("L_Level01"))) return Step >= 999;
			AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			if (!PC || !Char || !Manip) return false;

			if (RunSub->IsTutorialModalActive())
			{
				RunSub->DismissActiveTutorial();
			}
			if (SubStep == 0)
			{
				if (ActionTicks == 0)
				{
					SafeStartLoc_L01 = Char->GetActorLocation();
					if (GEngine && GEngine->GameViewport)
					{
						GEngine->GameViewport->EngineShowFlags.SetCollision(true);
					}
				}
				++ActionTicks;
				DrawDebugCapsule(World, Char->GetActorLocation(), 90.0f, 42.0f, FQuat::Identity, FColor::Cyan, false, 0.25f, 1, 2.0f);
				if (ActionTicks < 6) return false;
				if (CaptureUIOrWorld(World, TEXT("09_char_idle_right_collision.png"), 4, 9))
				{
					if (GEngine && GEngine->GameViewport) GEngine->GameViewport->EngineShowFlags.SetCollision(false);
					ActionTicks = 0;
					SubStep = 1;
				}
				return false;
			}
			if (SubStep == 1)
			{
				++ActionTicks;
				Char->AddMovementInput(FVector(-1.0f, 0.0f, 0.0f), 1.0f);
				if (ActionTicks < 8) return false;
				if (CaptureUIOrWorld(World, TEXT("10_char_walk_left.png"), 3, 7))
				{
					ActionTicks = 0;
					SubStep = 2;
				}
				return false;
			}
			if (SubStep == 2)
			{
				++ActionTicks;
				Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
				if (ActionTicks < 8) return false;
				if (CaptureUIOrWorld(World, TEXT("11_char_idle_left.png"), 3, 7))
				{
					ActionTicks = 0;
					SubStep = 3;
				}
				return false;
			}
			if (SubStep == 3)
			{
				++ActionTicks;
				Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				if (ActionTicks < 8) return false;
				if (CaptureUIOrWorld(World, TEXT("12_char_walk_right.png"), 3, 7))
				{
					ActionTicks = 0;
					SubStep = 4;
				}
				return false;
			}
			if (SubStep == 4)
			{
				++ActionTicks;
				if (ActionTicks == 1)
				{
					Char->SetActorLocation(SafeStartLoc_L01, false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->Velocity = FVector::ZeroVector;
					Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
					Char->Jump();
				}
				if (ActionTicks < 6) return false;
				if (CaptureUIOrWorld(World, TEXT("13_char_jump_air.png"), 2, 5))
				{
					ActionTicks = 0;
					SubStep = 5;
				}
				return false;
			}
			if (SubStep == 5)
			{
				++ActionTicks;
				if ((!Char->GetCharacterMovement()->IsFalling() && ActionTicks >= 4) || ActionTicks >= 160)
				{
					if (CaptureUIOrWorld(World, TEXT("14_char_land.png"), 3, 7))
					{
						ActionTicks = 0;
						SubStep = 6;
					}
				}
				return false;
			}
			if (SubStep == 6)
			{
				APropertyBlock* TriBlock = FindBlockByGroup(World, EPuzzleGroup::Triangle);
				if (TriBlock)
				{
					const FVector TL = TriBlock->GetActorLocation();
					if (ActionTicks == 0)
					{
						Char->SetActorLocation(FVector(TL.X - 180.0f, 0.0f, SafeStartLoc_L01.Z), false, nullptr, ETeleportType::TeleportPhysics);
						++ActionTicks;
					}
					Manip->SelectProperty(EPuzzleProperty::Red);
					Manip->UpdateTargetingFromWorldRay(FVector(TL.X, 800.0f, TL.Z), FVector(0.0f, -1.0f, 0.0f));
				}
				if (CaptureUIOrWorld(World, TEXT("15_laser_red_L01.png"), 12, 18))
				{
					if (TriBlock && Manip->ConfirmManipulation())
					{
						Char->SetActorLocation(FVector(TriBlock->GetActorLocation().X - TriBlock->GetBlockDimensions().X * 0.5f - 52.0f, 0.0f, TriBlock->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
						Manip->Interact();
					}
					ActionTicks = 0;
					SubStep = 7;
				}
				return false;
			}
			if (SubStep == 7)
			{
				if (CaptureUIOrWorld(World, TEXT("16_red_shatter_L01.png"), 2, 7))
				{
					AWallStairwellActor* Stair = nullptr;
					for (TActorIterator<AWallStairwellActor> It(World); It; ++It) { Stair = *It; break; }
					if (Stair)
					{
						const FVector Bot = Stair->GetBottomThresholdWorld();
						Char->SetActorLocation(FVector(Bot.X, 0.0f, Bot.Z + 90.0f), false, nullptr, ETeleportType::TeleportPhysics);
						Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
						Char->TryEnterWallStairwell(true);
					}
					SubStep = 8;
				}
				return false;
			}
			if (SubStep == 8)
			{
				++ActionTicks;
				if (ActionTicks < 6) return false;
				if (CaptureUIOrWorld(World, TEXT("17_char_stairwell_L01.png"), 3, 7))
				{
					PC->RequestPauseGame();
					ActionTicks = 0;
					SubStep = 9;
				}
				return false;
			}
			if (SubStep == 9)
			{
				if (CaptureUIOrWorld(World, TEXT("18_pause_menu.png"), 6, 12))
				{
					PC->RequestResumeGame();
					UGameplayStatics::OpenLevel(World, TEXT("L_Level02"));
					SubStep = 0;
					Step = 3;
				}
				return false;
			}
		}

		// Step 3: L_Level02 — All 3 properties HUD + Target Preview + Green laser & push/pull + invalid OOR -> Open L_Level04
		if (Step == 3)
		{
			if (!WaitForLevel(World, TEXT("L_Level02"))) return Step >= 999;
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			if (!Char || !Manip) return false;

			if (RunSub->IsTutorialModalActive())
			{
				RunSub->DismissActiveTutorial();
			}
			APropertyBlock* CircleBlock = FindBlockByGroup(World, EPuzzleGroup::Circle);
			if (SubStep == 0)
			{
				if (CircleBlock)
				{
					const FVector CL = CircleBlock->GetActorLocation();
					if (ActionTicks == 0)
					{
						const uint8 Mask = Manip->GetAllowedPropertiesMask();
						Test->TestTrue(TEXT("[StageE] All 3 properties unlocked in L_Level02"),
							(Mask & JamPuzzleUtils::AllPropertiesMask) == JamPuzzleUtils::AllPropertiesMask);
						Char->SetActorLocation(FVector(CL.X - 180.0f, 0.0f, CL.Z - CircleBlock->GetBlockDimensions().Z * 0.5f + 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
						++ActionTicks;
					}
					Manip->SelectProperty(EPuzzleProperty::Green);
					Manip->UpdateTargetingFromWorldRay(FVector(CL.X, 800.0f, CL.Z), FVector(0.0f, -1.0f, 0.0f));
				}
				if (CaptureUIOrWorld(World, TEXT("19_hud_L02_all_props_preview.png"), 12, 18))
				{
					if (CircleBlock && Manip->ConfirmManipulation())
					{
						Char->SetActorLocation(FVector(CircleBlock->GetActorLocation().X - CircleBlock->GetBlockDimensions().X * 0.5f - 52.0f, 0.0f, CircleBlock->GetActorLocation().Z - CircleBlock->GetBlockDimensions().Z * 0.5f + 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
						Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
						Manip->Interact();
					}
					ActionTicks = 0;
					SubStep = 1;
				}
				return false;
			}
			if (SubStep == 1)
			{
				++ActionTicks;
				const FString CaptureDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_STAGEF_DIR"));
				Manip->MoveAttachedBlockAndPlayerHorizontally(1.0f, World->GetDeltaSeconds());
				if (!CaptureDir.IsEmpty() && ActionTicks <= 42)
				{
					if (ActionTicks % 3 == 0)
					{
						FScreenshotRequest::RequestScreenshot(FPaths::Combine(CaptureDir,
							FString::Printf(TEXT("stride_push_%02d.png"), ActionTicks)), false, false);
						UE_LOG(LogTemp, Display, TEXT("JamStride push x=%.2f speed=%.2f frame_ms=%.2f"),
							Char->GetActorLocation().X, Manip->GetGrabTravelSpeed(), 1000.0f * World->GetDeltaSeconds());
					}
					return false;
				}
				if (ActionTicks < 6) return false;
				if (CaptureUIOrWorld(World, TEXT("20_green_push_L02.png"), 3, 7))
				{
					ActionTicks = 0;
					SubStep = 2;
				}
				return false;
			}
			if (SubStep == 2)
			{
				// The push crosses the plate/gate tutorial trigger. Dismiss its modal
				// so this capture measures real pull travel instead of locked input.
				if (RunSub->IsTutorialModalActive())
				{
					RunSub->DismissActiveTutorial();
				}
				++ActionTicks;
				const FString CaptureDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_STAGEF_DIR"));
				Manip->MoveAttachedBlockAndPlayerHorizontally(-1.0f, World->GetDeltaSeconds());
				if (!CaptureDir.IsEmpty() && ActionTicks <= 42)
				{
					if (ActionTicks % 3 == 0)
					{
						FScreenshotRequest::RequestScreenshot(FPaths::Combine(CaptureDir,
							FString::Printf(TEXT("stride_pull_%02d.png"), ActionTicks)), false, false);
						UE_LOG(LogTemp, Display, TEXT("JamStride pull x=%.2f speed=%.2f frame_ms=%.2f"),
							Char->GetActorLocation().X, Manip->GetGrabTravelSpeed(), 1000.0f * World->GetDeltaSeconds());
					}
					return false;
				}
				if (ActionTicks < 6) return false;
				if (CaptureUIOrWorld(World, TEXT("21_green_pull_L02.png"), 3, 7))
				{
					if (Manip->IsHoldingBlock()) Manip->Interact();
					APropertyBlock* FarBlock = FindBlockByGroup(World, EPuzzleGroup::X);
					if (!FarBlock) FarBlock = CircleBlock;
					if (FarBlock)
					{
						const FVector FB = FarBlock->GetActorLocation();
						Char->SetActorLocation(FVector(FB.X - 460.0f, 0.0f, Char->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
						Manip->UpdateTargetingFromWorldRay(FVector(FB.X, 800.0f, FB.Z), FVector(0.0f, -1.0f, 0.0f));
					}
					ActionTicks = 0;
					SubStep = 3;
				}
				return false;
			}
			if (SubStep == 3)
			{
				APropertyBlock* FarBlock = FindBlockByGroup(World, EPuzzleGroup::X);
				if (!FarBlock) FarBlock = CircleBlock;
				if (FarBlock)
				{
					const FVector FB = FarBlock->GetActorLocation();
					Manip->UpdateTargetingFromWorldRay(FVector(FB.X, 800.0f, FB.Z), FVector(0.0f, -1.0f, 0.0f));
				}
				if (CaptureUIOrWorld(World, TEXT("22_laser_invalid_oor.png"), 12, 18))
				{
					UGameplayStatics::OpenLevel(World, TEXT("L_Level04"));
					SubStep = 0;
					Step = 4;
				}
				return false;
			}
		}

		// Step 4: L_Level04 — Timed Plate HUD -> Open L_Level07
		if (Step == 4)
		{
			if (!WaitForLevel(World, TEXT("L_Level04"))) return Step >= 999;
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			if (!Char || !Manip) return false;

			if (RunSub->IsTutorialModalActive())
			{
				RunSub->DismissActiveTutorial();
			}
			if (ActionTicks == 0)
			{
				APuzzlePressurePlate* TimedPlate = nullptr;
				for (TActorIterator<APuzzlePressurePlate> It(World); It; ++It)
				{
					if (It->GetPlateMode() == EPressurePlateMode::Timed) { TimedPlate = *It; break; }
				}
				if (RunSub->IsTutorialModalActive())
			{
				RunSub->DismissActiveTutorial();
			}
			APropertyBlock* CircleBlock = FindBlockByGroup(World, EPuzzleGroup::Circle);
				if (TimedPlate && CircleBlock)
				{
					if (RunSub->GetGroupProperty(EPuzzleGroup::Circle) != EPuzzleProperty::Green)
					{
						Manip->SelectProperty(EPuzzleProperty::Green);
						Manip->UpdateTargetingFromWorldRay(CircleBlock->GetActorLocation() + FVector(0, 800, 0), FVector(0, -1, 0));
						Manip->ConfirmManipulation();
					}
					CircleBlock->SetActorLocation(TimedPlate->GetActorLocation() + FVector(0.0f, 0.0f, CircleBlock->GetBlockDimensions().Z * 0.5f + 2.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->SetActorLocation(TimedPlate->GetActorLocation() + FVector(-140.0f, 0.0f, 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
				}
				++ActionTicks;
				return false;
			}
			if (CaptureUIOrWorld(World, TEXT("23_hud_L04_timed_plate.png"), 5, 10))
			{
				ActionTicks = 0;
				UGameplayStatics::OpenLevel(World, TEXT("L_Level07"));
				Step = 5;
			}
			return false;
		}

		// Step 5: L_Level07 — Permanent lock HUD + Journey Complete -> Return to Main Menu (Select Chamber & Replay isolation)
		if (Step == 5)
		{
			if (!WaitForLevel(World, TEXT("L_Level07"))) return Step >= 999;
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			if (!Char || !Manip) return false;

			if (SubStep == 0)
			{
				if (ActionTicks == 0)
				{
					APropertyBlock* XBlock = FindBlockByGroup(World, EPuzzleGroup::X);
					if (XBlock)
					{
						Manip->SelectProperty(EPuzzleProperty::Blue);
						Manip->UpdateTargetingFromWorldRay(XBlock->GetActorLocation() + FVector(0, 800, 0), FVector(0, -1, 0));
						Manip->ConfirmManipulation();
					}
					++ActionTicks;
				}
				if (CaptureUIOrWorld(World, TEXT("24_hud_L07_perm_lock.png"), 5, 10))
				{
					ARoomExitActor* ExitActor = nullptr;
					for (TActorIterator<ARoomExitActor> It(World); It; ++It) { ExitActor = *It; break; }
					Test->TestTrue(TEXT("[StageE] L_Level07 triggers Journey Complete"), RunSub->TriggerRoomCompletion(ExitActor, NAME_None, 0));
					ActionTicks = 0;
					SubStep = 1;
				}
				return false;
			}
			if (SubStep == 1)
			{
				if (CaptureUIOrWorld(World, TEXT("25_journey_complete.png"), 6, 12))
				{
					SubStep = 0;
					RunSub->ReturnToMainMenu();
					Step = 6;
				}
				return false;
			}
		}

		// Step 6: Back at L_MainMenu — Verify Continue enabled + Select Chamber shows real thumbnails & Verify Replay Isolation!
		if (Step == 6)
		{
			if (!WaitForLevel(World, TEXT("L_MainMenu"))) return Step >= 999;
			AJamMainMenuPlayerController* MenuPC = Cast<AJamMainMenuPlayerController>(UGameplayStatics::GetPlayerController(World, 0));
			UJamMainMenuWidget* MenuW = MenuPC ? Cast<UJamMainMenuWidget>(MenuPC->GetMainMenuWidget()) : nullptr;
			if (!MenuW) return false;

			if (SubStep == 0)
			{
				MenuW->RefreshSaveDependentActions();
				Test->TestTrue(TEXT("[StageE] Continue Journey enabled after saving"), Pres->HasValidCampaignSave());
				MenuW->ShowSelectChamberScreen(true);
				SubStep = 1;
				return false;
			}
			if (SubStep == 1)
			{
				if (CaptureUIOrWorld(World, TEXT("26_select_chamber_production.png"), 8, 15))
				{
					const FJamCampaignSummaryData BeforeSummary = Pres->GetCampaignSummaryData();
					Test->TestTrue(TEXT("[StageE] LaunchChamberReplay(0) succeeds from snapshot"), Pres->LaunchChamberReplay(0));
					Test->TestTrue(TEXT("[StageE] Replay session flag active"), Pres->IsReplaySessionActive());
					Step = 7;
					SubStep = BeforeSummary.RemainingEnergy;
					ActionTicks = BeforeSummary.ChambersCompleted;
				}
				return false;
			}
		}

		// Step 7: L_Level00 Replay Mode — Spend points & verify active campaign save untouched!
		if (Step == 7)
		{
			if (!WaitForLevel(World, TEXT("L_Level00"))) return Step >= 999;
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			if (!Char || !Manip) return false;

			if (RunSub->IsTutorialModalActive())
			{
				RunSub->DismissActiveTutorial();
			}
			APropertyBlock* XBlock = FindBlockByGroup(World, EPuzzleGroup::X);
			if (XBlock)
			{
				Manip->SelectProperty(EPuzzleProperty::Blue);
				Manip->UpdateTargetingFromWorldRay(XBlock->GetActorLocation() + FVector(0, 800, 0), FVector(0, -1, 0));
				Manip->ConfirmManipulation();
			}
			ARoomExitActor* ExitActor = nullptr;
			for (TActorIterator<ARoomExitActor> It(World); It; ++It) { ExitActor = *It; break; }
			RunSub->TriggerRoomCompletion(ExitActor, NAME_None, 0);

			const FJamCampaignSummaryData AfterSummary = Pres->GetCampaignSummaryData();
			Test->TestEqual(TEXT("[StageE] Replay did not mutate saved campaign energy"), AfterSummary.RemainingEnergy, SubStep);
			Test->TestEqual(TEXT("[StageE] Replay did not mutate completed count"), AfterSummary.ChambersCompleted, ActionTicks);

			if (UJamCinematicSubsystem* Cine = GI->GetSubsystem<UJamCinematicSubsystem>())
			{
				Cine->SetAutoLaunchEndingOnCampaignComplete(true);
			}
			Pres->EndReplaySession();
			Pres->ClearCampaignSave();
			RunSub->ResetCampaignRoomsToDefault();
			RunSub->ResetRunState();
			return true;
		}

		return false;
	}

private:
	FAutomationTestBase* Test;
	int32 Step = 0;
	int32 SubStep = 0;
	int32 ActionTicks = 0;
	int32 CaptureTicks = 0;
	int32 StageWaitTicks = 0;
	double GlobalWaitStartSec = -1.0;
	double StageWaitStartSec = -1.0;
	double Step0WaitStartSec = -1.0;
	FVector SafeStartLoc_L01 = FVector::ZeroVector;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamStageFProductionCampaignShowcaseTest,
	"JamStarter.Presentation.StageF_ProductionCampaignShowcase",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FJamStageFProductionCampaignShowcaseTest::RunTest(const FString& Parameters)
{
	AutomationOpenMap(TEXT("/Game/Maps/L_MainMenu"));
	ADD_LATENT_AUTOMATION_COMMAND(FStageFProductionShowcaseCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

#endif
