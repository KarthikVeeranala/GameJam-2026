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
#include "Player/ManipulationComponent.h"
#include "Presentation/JamCapsuleBotAnimInstance.h"
#include "Presentation/JamMusicSubsystem.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Presentation/JamPresentationTypes.h"
#include "Presentation/JamPresentationWorldSubsystem.h"
#include "World/PropertyBlock.h"
#include "World/RoomManager.h"
#include "UI/JamCinematicOverlayWidget.h"
#include "UI/JamCreditsWidget.h"
#include "UI/JamMainMenuMode.h"
#include "UI/JamMainMenuWidget.h"
#include "UI/JamRoomCompleteScreenWidget.h"
#include "UI/JamSelectChamberWidget.h"
#include "UI/JamSettingsWidget.h"
#include "Camera/CameraActor.h"
#include "DrawDebugHelpers.h"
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
				if (StageTicks < 10)
				{
					return false;
				}
				if (StageTicks == 10)
				{
					Test->TestTrue(TEXT("[StageB] Hand-origin Blue laser active on target"), WorldPres->HasActiveHandLaser());
					const FVector SocketLoc = Char->GetMesh()->GetSocketLocation(TEXT("LaserSocket_R"));
					Test->TestTrue(TEXT("[StageB] Laser starts within 2 cm of LaserSocket_R"), FVector::Dist(WorldPres->GetLastVisualLaserStart(), SocketLoc) < 2.0f);
					Test->TestTrue(TEXT("[StageA] Walking right preserves -90 deg facing even while aiming"),
						FMath::IsNearlyEqual(Char->GetMesh()->GetRelativeRotation().Yaw, -90.0f, 8.0f));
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

#endif
