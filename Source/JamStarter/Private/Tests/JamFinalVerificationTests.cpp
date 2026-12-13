#if WITH_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Tests/AutomationCommon.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "MediaSource.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "Cinematics/JamCinematicSubsystem.h"
#include "Presentation/JamMusicSubsystem.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "UI/JamGameHUDWidget.h"
#include "World/MechanicalGateActor.h"
#include "World/PropertyBlock.h"
#include "World/PuzzlePressurePlate.h"
#include "World/RoomCameraActor.h"
#include "World/RoomManager.h"
#include "UnrealClient.h"

namespace JamFinalTestHelpers
{
	static UWorld* FindGameWorld()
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

	static APropertyBlock* FindBlock(UWorld* World, EPuzzleGroup Group, bool bNeedLockable = false)
	{
		for (TActorIterator<APropertyBlock> It(World); It; ++It)
		{
			if (IsValid(*It) && It->IsAlive() && It->GetGroup() == Group)
			{
				if (!bNeedLockable || It->CanPermanentlyLockProperty())
				{
					return *It;
				}
			}
		}
		return nullptr;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamVerifyAudioCameraAndMediaContractsTest,
	"JamStarter.Presentation.VerifyAudioCameraAndMediaContracts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FJamVerifyAudioCameraAndMediaContractsTest::RunTest(const FString& Parameters)
{
	// 1. Verify MediaSource assets + M_TutorialVideo + TutorialCatalog wiring
	UMaterialInterface* VideoMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/UI/Assets/M_TutorialVideo.M_TutorialVideo"));
	TestNotNull(TEXT("M_TutorialVideo loaded"), VideoMat);

	UWorld* TestWorld = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("Created test world"), TestWorld))
	{
		return false;
	}
	UGameInstance* GI = NewObject<UGameInstance>(GEngine);
	TestWorld->SetGameInstance(GI);
	GI->Init();

	UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>();
	UJamAudioSubsystem* AudioSub = GI->GetSubsystem<UJamAudioSubsystem>();
	TestNotNull(TEXT("RunSubsystem"), RunSub);
	TestNotNull(TEXT("AudioSubsystem"), AudioSub);

	if (RunSub)
	{
		const TArray<FName> RequiredTutorials = {
			TEXT("Tut_BlueSupport"),
			TEXT("Tut_RedDestruct"),
			TEXT("Tut_GreenPushPull"),
			TEXT("Tut_PropertyLocking"),
			TEXT("Tut_PressurePlatesAndGates"),
			TEXT("Tut_OverviewMode")
		};
		RunSub->SetTutorialPresentationReady(true);
		for (const FName TutId : RequiredTutorials)
		{
			TestTrue(FString::Printf(TEXT("Trigger %s"), *TutId.ToString()), RunSub->TriggerTutorial(TutId, true));
			const FTutorialDefinition Def = RunSub->GetActiveTutorialDefinition();
			TestTrue(FString::Printf(TEXT("%s has media path"), *TutId.ToString()), !Def.OptionalMediaAsset.IsNull());
			UObject* Obj = Def.OptionalMediaAsset.LoadSynchronous();
			TestTrue(FString::Printf(TEXT("%s resolves to UMediaSource"), *TutId.ToString()), Cast<UMediaSource>(Obj) != nullptr);
			RunSub->DismissActiveTutorial();
		}
	}

	// 2. Verify wide Overview pan bounds on ARoomCameraActor cover full RoomMinX..RoomMaxX at default and zoomed distances
	ARoomCameraActor* Cam = TestWorld->SpawnActor<ARoomCameraActor>(FVector(500.0f, 1300.0f, 260.0f), FRotator(0.0f, -90.0f, 0.0f));
	TestNotNull(TEXT("Spawned ARoomCameraActor"), Cam);
	if (Cam)
	{
		Cam->RoomMinX = -1550.0f;
		Cam->RoomMaxX = 2550.0f;
		Cam->OverviewMinX = -1550.0f;
		Cam->OverviewMaxX = 2550.0f;
		Cam->OverviewDistanceY = 4400.0f;
		Cam->SetOverviewMode(true);

		float EffMin = 0.0f, EffMax = 0.0f;
		Cam->GetEffectiveOverviewPanBounds(EffMin, EffMax);
		TestTrue(TEXT("Long-chamber Overview can pan to far left (-1550)"), EffMin <= -1550.0f);
		TestTrue(TEXT("Long-chamber Overview can pan to far right (+2550)"), EffMax >= 2550.0f);

		// Even if OverviewMinX/MaxX on an instance were narrower than RoomMinX/MaxX, C++ bounds still allow full room traversal
		Cam->OverviewMinX = 200.0f;
		Cam->OverviewMaxX = 800.0f;
		Cam->GetEffectiveOverviewPanBounds(EffMin, EffMax);
		TestTrue(TEXT("Fallback Overview bounds expand to RoomMinX (-1550)"), EffMin <= -1550.0f);
		TestTrue(TEXT("Fallback Overview bounds expand to RoomMaxX (+2550)"), EffMax >= 2550.0f);

		Cam->ZoomOverviewByWheel(3.0f); // Zoom in
		float ZoomMin = 0.0f, ZoomMax = 0.0f;
		Cam->GetEffectiveOverviewPanBounds(ZoomMin, ZoomMax);
		TestTrue(TEXT("Zoomed-in Overview widens pan reach further left"), ZoomMin < EffMin);
		TestTrue(TEXT("Zoomed-in Overview widens pan reach further right"), ZoomMax > EffMax);
	}

	// 3. Verify AudioSubsystem tracks chamber cues cleanly
	if (AudioSub)
	{
		AudioSub->ResetDiagnostics();
		USoundBase* StepSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_Footstep_Stone_01.SFX_Footstep_Stone_01"));
		USoundBase* GateSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_WallStairwell.SFX_WallStairwell"));
		TestNotNull(TEXT("Step SFX loaded"), StepSfx);
		TestNotNull(TEXT("WallStairwell SFX loaded"), GateSfx);
		AudioSub->PlayWorldSound(TestWorld, GateSfx, FVector(2000.0f, 0.0f, 100.0f), TEXT("GateOpen"), 1.0f, 0.7f);
		TestTrue(TEXT("AudioSubsystem recorded GateOpen event"), AudioSub->GetRecentPlaybackRecords().Num() >= 1);
	}

	GI->Shutdown();
	TestWorld->DestroyWorld(false);
	return true;
}

class FCaptureTutorialVideosAndChambersCommand : public IAutomationLatentCommand
{
public:
	explicit FCaptureTutorialVideosAndChambersCommand(FAutomationTestBase* InTest)
		: Test(InTest)
	{
	}

	void RequestShot(const FString& SubFolder, const FString& FileName, bool bShowUI = false)
	{
		const FString RootDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_TUT_VID_DIR"));
		if (RootDir.IsEmpty())
		{
			return;
		}
		if (GEngine)
		{
			GEngine->Exec(JamFinalTestHelpers::FindGameWorld(), TEXT("DisableAllScreenMessages"));
		}
		const FString FullPath = FPaths::Combine(RootDir, SubFolder, FileName);
		FScreenshotRequest::RequestScreenshot(FullPath, bShowUI, false);
	}

	void ResetWorldForCleanCapture(UWorld* World)
	{
		UJamRunSubsystem* RunSub = UGameInstance::GetSubsystem<UJamRunSubsystem>(World->GetGameInstance());
		if (RunSub)
		{
			if (RunSub->IsTutorialModalActive())
			{
				RunSub->DismissActiveTutorial();
			}
			RunSub->SetDeferEntryTutorial(false);
		}
		if (UJamCinematicSubsystem* Cine = UGameInstance::GetSubsystem<UJamCinematicSubsystem>(World->GetGameInstance()))
		{
			Cine->AbortCinematicForMapExit();
		}
	}

	virtual bool Update() override
	{
		const FString RootDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_TUT_VID_DIR"));
		if (RootDir.IsEmpty())
		{
			return true;
		}

		UWorld* World = JamFinalTestHelpers::FindGameWorld();
		if (!World)
		{
			return false;
		}

		UJamRunSubsystem* RunSub = UGameInstance::GetSubsystem<UJamRunSubsystem>(World->GetGameInstance());
		UJamPresentationSubsystem* Pres = UGameInstance::GetSubsystem<UJamPresentationSubsystem>(World->GetGameInstance());
		if (!RunSub || !Pres)
		{
			return true;
		}

		if (Stage == 0)
		{
			if (SubTick == 0)
			{
				if (UJamCinematicSubsystem* Cine = UGameInstance::GetSubsystem<UJamCinematicSubsystem>(World->GetGameInstance()))
				{
					Cine->SetAutoLaunchEndingOnCampaignComplete(false);
				}
				Pres->StartNewJourney(false, false);
				RunSub->StartNewRun();
				UGameplayStatics::OpenLevel(World, TEXT("L_Level00"));
				SubTick = 1;
				return false;
			}
			if (!UGameplayStatics::GetCurrentLevelName(World, true).Equals(TEXT("L_Level00")))
			{
				return false;
			}
			ResetWorldForCleanCapture(World);
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			if (!Char || !Manip) return false;
			if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
			{
				PC->BindRoomCamera();
			}

			// Tick -1 reserved for Gallery shot so it never collides on same tick as frame_0000
			if (FrameIdx == -1)
			{
				RequestShot(TEXT("Gallery"), TEXT("00_Chamber_L00.png"));
				FrameIdx = 0;
				return false;
			}
			APropertyBlock* XBlock = JamFinalTestHelpers::FindBlock(World, EPuzzleGroup::X);
			if (XBlock)
			{
				const FVector XB = XBlock->GetActorLocation();
				if (FrameIdx == 0)
				{
					Char->SetActorLocation(FVector(XB.X - XBlock->GetBlockDimensions().X * 0.5f - 145.0f, 0.0f, XB.Z - XBlock->GetBlockDimensions().Z * 0.5f + 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
				}
				if (FrameIdx < 16)
				{
					Manip->SelectProperty(EPuzzleProperty::Blue);
					Manip->UpdateTargetingFromWorldRay(FVector(XB.X - XBlock->GetBlockDimensions().X * 0.3f, 800.0f, XB.Z), FVector(0.0f, -1.0f, 0.0f));
				}
				else if (FrameIdx == 16)
				{
					Manip->UpdateTargetingFromWorldRay(FVector(XB.X - XBlock->GetBlockDimensions().X * 0.3f, 800.0f, XB.Z), FVector(0.0f, -1.0f, 0.0f));
					Manip->ConfirmManipulation();
				}
				else
				{
					Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
					if (FrameIdx == 24)
					{
						Char->Jump();
					}
				}
			}
			RequestShot(TEXT("Tut_BlueSupport"), FString::Printf(TEXT("frame_%04d.png"), FrameIdx));
			++FrameIdx;
			if (FrameIdx >= 48)
			{
				FrameIdx = -1;
				SubTick = 0;
				UGameplayStatics::OpenLevel(World, TEXT("L_Level01"));
				Stage = 1;
			}
			return false;
		}

		if (Stage == 1)
		{
			if (!UGameplayStatics::GetCurrentLevelName(World, true).Equals(TEXT("L_Level01"))) return false;
			ResetWorldForCleanCapture(World);
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			if (!Char || !Manip) return false;

			// Clip 2: Tut_RedDestruct
			APropertyBlock* Tri = JamFinalTestHelpers::FindBlock(World, EPuzzleGroup::Triangle);
			if (Tri && FrameIdx <= 0)
			{
				const FVector TL = Tri->GetActorLocation();
				Char->SetActorLocation(FVector(TL.X - Tri->GetBlockDimensions().X * 0.5f - 110.0f, 0.0f, TL.Z), false, nullptr, ETeleportType::TeleportPhysics);
			}
			if (FrameIdx == -1)
			{
				RequestShot(TEXT("Gallery"), TEXT("01_Chamber_L01.png"));
				FrameIdx = 0;
				return false;
			}
			if (Tri)
			{
				const FVector TL = Tri->GetActorLocation();
				if (FrameIdx < 16)
				{
					Manip->SelectProperty(EPuzzleProperty::Red);
					Manip->UpdateTargetingFromWorldRay(FVector(TL.X, 800.0f, TL.Z), FVector(0.0f, -1.0f, 0.0f));
				}
				else if (FrameIdx == 16)
				{
					Manip->ConfirmManipulation();
				}
				else if (FrameIdx < 28)
				{
					Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
					Manip->UpdateTargetingFromWorldRay(FVector(TL.X, 800.0f, TL.Z), FVector(0.0f, -1.0f, 0.0f));
				}
				else if (FrameIdx == 28)
				{
					Manip->Interact();
				}
				else
				{
					Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				}
			}
			RequestShot(TEXT("Tut_RedDestruct"), FString::Printf(TEXT("frame_%04d.png"), FrameIdx));
			++FrameIdx;
			if (FrameIdx >= 48)
			{
				FrameIdx = -1;
				UGameplayStatics::OpenLevel(World, TEXT("L_Level02"));
				Stage = 2;
			}
			return false;
		}

		if (Stage == 2)
		{
			if (!UGameplayStatics::GetCurrentLevelName(World, true).Equals(TEXT("L_Level02"))) return false;
			ResetWorldForCleanCapture(World);
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			if (!Char || !Manip) return false;

			// Clip 3: Tut_GreenPushPull
			APropertyBlock* CircleBlock = JamFinalTestHelpers::FindBlock(World, EPuzzleGroup::Circle);
			if (FrameIdx == -1)
			{
				RequestShot(TEXT("Gallery"), TEXT("02_Chamber_L02.png"));
				FrameIdx = 0;
				return false;
			}
			if (CircleBlock)
			{
				const FVector CL = CircleBlock->GetActorLocation();
				const float HalfX = CircleBlock->GetBlockDimensions().X * 0.5f;
				if (FrameIdx == 0)
				{
					Char->SetActorLocation(FVector(CL.X - HalfX - 135.0f, 0.0f, CL.Z - CircleBlock->GetBlockDimensions().Z * 0.5f + 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
				}
				if (FrameIdx < 10)
				{
					Manip->SelectProperty(EPuzzleProperty::Green);
					Manip->UpdateTargetingFromWorldRay(FVector(CL.X, 800.0f, CL.Z), FVector(0.0f, -1.0f, 0.0f));
				}
				else if (FrameIdx == 10)
				{
					Manip->UpdateTargetingFromWorldRay(FVector(CL.X, 800.0f, CL.Z), FVector(0.0f, -1.0f, 0.0f));
					Manip->ConfirmManipulation();
				}
				else if (FrameIdx == 14)
				{
					Char->SetActorLocation(FVector(CL.X - HalfX - 52.0f, 0.0f, CL.Z - CircleBlock->GetBlockDimensions().Z * 0.5f + 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
					Manip->Interact();
				}
				else if (FrameIdx > 14 && FrameIdx < 26)
				{
					Manip->MoveAttachedBlockAndPlayerHorizontally(1.0f, World->GetDeltaSeconds());
				}
				else if (FrameIdx >= 26 && FrameIdx < 36)
				{
					Manip->MoveAttachedBlockAndPlayerHorizontally(-1.0f, World->GetDeltaSeconds());
				}
				else if (FrameIdx == 36)
				{
					Manip->Interact(); // Release
				}
				else if (FrameIdx > 36)
				{
					Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
					if (FrameIdx == 38)
					{
						Char->Jump();
					}
				}
			}
			RequestShot(TEXT("Tut_GreenPushPull"), FString::Printf(TEXT("frame_%04d.png"), FrameIdx));
			++FrameIdx;
			if (FrameIdx >= 48)
			{
				FrameIdx = -1;
				UGameplayStatics::OpenLevel(World, TEXT("L_Level03"));
				Stage = 3;
			}
			return false;
		}

		if (Stage == 3)
		{
			if (!UGameplayStatics::GetCurrentLevelName(World, true).Equals(TEXT("L_Level03"))) return false;
			ResetWorldForCleanCapture(World);
			AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
			ARoomCameraActor* Cam = PC ? PC->GetRoomCameraActor() : nullptr;
			if (!PC || !Cam) return false;

			// Clip 4: Tut_OverviewMode + L03 Left/Center/Right Overview Check
			if (FrameIdx == -1)
			{
				RequestShot(TEXT("Gallery"), TEXT("03_Chamber_L03_Play.png"));
				FrameIdx = 0;
				return false;
			}
			if (FrameIdx == 0)
			{
				PC->ToggleCameraOverview();
			}
			else if (FrameIdx < 16)
			{
				PC->PanOverviewCamera(-2.5f);
			}
			else if (FrameIdx == 21)
			{
				RequestShot(TEXT("Gallery"), TEXT("03_Chamber_L03_Overview_FarLeft.png"));
				++FrameIdx;
				return false;
			}
			else if (FrameIdx >= 22 && FrameIdx < 39)
			{
				PC->PanOverviewCamera(2.5f);
			}
			else if (FrameIdx == 44)
			{
				RequestShot(TEXT("Gallery"), TEXT("03_Chamber_L03_Overview_FarRight.png"));
				++FrameIdx;
				return false;
			}
			else
			{
				PC->ZoomOverviewCamera(0.8f);
			}
			RequestShot(TEXT("Tut_OverviewMode"), FString::Printf(TEXT("frame_%04d.png"), FrameIdx));
			++FrameIdx;
			if (FrameIdx >= 48)
			{
				FrameIdx = -1;
				if (PC->IsCameraOverviewActive())
				{
					PC->ToggleCameraOverview();
				}
				UGameplayStatics::OpenLevel(World, TEXT("L_Level04"));
				Stage = 4;
			}
			return false;
		}

		if (Stage == 4)
		{
			if (!UGameplayStatics::GetCurrentLevelName(World, true).Equals(TEXT("L_Level04"))) return false;
			ResetWorldForCleanCapture(World);
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			if (!Char || !Manip) return false;

			// Clip 5: Tut_PlatesAndGates (L_Level04 Timed plate + Gate rising!)
			if (FrameIdx == -1)
			{
				RequestShot(TEXT("Gallery"), TEXT("04_Chamber_L04.png"));
				FrameIdx = 0;
				return false;
			}
			APuzzlePressurePlate* Plate = nullptr;
			for (TActorIterator<APuzzlePressurePlate> It(World); It; ++It)
			{
				Plate = *It;
				break;
			}
			APropertyBlock* CircleBlock = JamFinalTestHelpers::FindBlock(World, EPuzzleGroup::Circle);
			if (Plate && CircleBlock)
			{
				const FVector PL = Plate->GetActorLocation();
				if (FrameIdx == 0)
				{
					CircleBlock->SetActorLocation(FVector(PL.X - CircleBlock->GetBlockDimensions().X * 0.5f - 80.0f, 0.0f, PL.Z + CircleBlock->GetBlockDimensions().Z * 0.5f + 4.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->SetActorLocation(FVector(CircleBlock->GetActorLocation().X - CircleBlock->GetBlockDimensions().X * 0.5f - 110.0f, 0.0f, PL.Z + 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
				}
				if (FrameIdx < 8)
				{
					Manip->SelectProperty(EPuzzleProperty::Green);
					Manip->UpdateTargetingFromWorldRay(CircleBlock->GetActorLocation() + FVector(0, 800, 0), FVector(0, -1, 0));
				}
				else if (FrameIdx == 8)
				{
					Manip->UpdateTargetingFromWorldRay(CircleBlock->GetActorLocation() + FVector(0, 800, 0), FVector(0, -1, 0));
					Manip->ConfirmManipulation();
				}
				else if (FrameIdx == 12)
				{
					Char->SetActorLocation(FVector(CircleBlock->GetActorLocation().X - CircleBlock->GetBlockDimensions().X * 0.5f - 52.0f, 0.0f, PL.Z + 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
					Char->GetCharacterMovement()->FindFloor(Char->GetActorLocation(), Char->GetCharacterMovement()->CurrentFloor, false);
					Manip->Interact();
				}
				else if (FrameIdx > 12 && FrameIdx < 30)
				{
					Manip->MoveAttachedBlockAndPlayerHorizontally(1.0f, World->GetDeltaSeconds());
				}
				else if (FrameIdx == 30)
				{
					Manip->Interact(); // Drop on plate -> Gate lifts!
				}
				else if (FrameIdx > 30)
				{
					Char->AddMovementInput(FVector(1.0f, 0.0f, 0.0f), 1.0f);
				}
			}
			RequestShot(TEXT("Tut_PlatesAndGates"), FString::Printf(TEXT("frame_%04d.png"), FrameIdx));
			++FrameIdx;
			if (FrameIdx >= 48)
			{
				FrameIdx = 0;
				UGameplayStatics::OpenLevel(World, TEXT("L_Level05"));
				Stage = 5;
			}
			return false;
		}

		if (Stage == 5)
		{
			if (!UGameplayStatics::GetCurrentLevelName(World, true).Equals(TEXT("L_Level05"))) return false;
			ResetWorldForCleanCapture(World);
			if (++FrameIdx >= 8)
			{
				RequestShot(TEXT("Gallery"), TEXT("05_Chamber_L05.png"));
				FrameIdx = 0;
				UGameplayStatics::OpenLevel(World, TEXT("L_Level06"));
				Stage = 6;
			}
			return false;
		}

		if (Stage == 6)
		{
			if (!UGameplayStatics::GetCurrentLevelName(World, true).Equals(TEXT("L_Level06"))) return false;
			ResetWorldForCleanCapture(World);
			if (++FrameIdx >= 8)
			{
				RequestShot(TEXT("Gallery"), TEXT("06_Chamber_L06.png"));
				FrameIdx = -1;
				UGameplayStatics::OpenLevel(World, TEXT("L_Level07"));
				Stage = 7;
			}
			return false;
		}

		if (Stage == 7)
		{
			if (!UGameplayStatics::GetCurrentLevelName(World, true).Equals(TEXT("L_Level07"))) return false;
			ResetWorldForCleanCapture(World);
			AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
			UManipulationComponent* Manip = Char ? Char->GetManipulationComponent() : nullptr;
			if (!Char || !Manip) return false;

			// Clip 6: Tut_PropertyLocking + L_Level07 Gallery
			if (FrameIdx == -1)
			{
				RequestShot(TEXT("Gallery"), TEXT("07_Chamber_L07.png"));
				FrameIdx = 0;
				return false;
			}
			APropertyBlock* LockBlock = JamFinalTestHelpers::FindBlock(World, EPuzzleGroup::X, true);
			if (!LockBlock) LockBlock = JamFinalTestHelpers::FindBlock(World, EPuzzleGroup::Triangle, true);
			if (!LockBlock) LockBlock = JamFinalTestHelpers::FindBlock(World, EPuzzleGroup::Circle, true);
			if (LockBlock)
			{
				const FVector LL = LockBlock->GetActorLocation();
				if (FrameIdx == 0)
				{
					Char->SetActorLocation(FVector(LL.X - 180.0f, 0.0f, LL.Z - LockBlock->GetBlockDimensions().Z * 0.5f + 92.0f), false, nullptr, ETeleportType::TeleportPhysics);
				}
				if (FrameIdx < 16)
				{
					Manip->SelectProperty(EPuzzleProperty::Blue);
					Manip->UpdateTargetingFromWorldRay(FVector(LL.X, 800.0f, LL.Z), FVector(0.0f, -1.0f, 0.0f));
				}
				else if (FrameIdx == 16)
				{
					Manip->ConfirmManipulation(); // Seals gold frame!
				}
				else if (FrameIdx == 30)
				{
					Manip->SelectProperty(EPuzzleProperty::Red);
					Manip->UpdateTargetingFromWorldRay(FVector(LL.X, 800.0f, LL.Z), FVector(0.0f, -1.0f, 0.0f));
					Manip->ConfirmManipulation(); // Unlocked siblings flip while gold locked block stays Blue!
				}
			}
			RequestShot(TEXT("Tut_PropertyLocking"), FString::Printf(TEXT("frame_%04d.png"), FrameIdx));
			++FrameIdx;
			if (FrameIdx >= 48)
			{
				FrameIdx = 0;
				RunSub->SetTutorialPresentationReady(true);
				RunSub->TriggerTutorial(TEXT("Tut_BlueSupport"), true);
				Stage = 8;
			}
			return false;
		}

		if (Stage == 8)
		{
			++FrameIdx;
			if (FrameIdx == 24)
			{
				RequestShot(TEXT("Gallery"), TEXT("08_TutorialModal_Video.png"), true);
				return false;
			}
			if (FrameIdx >= 30)
			{
				RunSub->DismissActiveTutorial();
				Pres->ClearCampaignSave();
				RunSub->ResetCampaignRoomsToDefault();
				RunSub->ResetRunState();
				return true;
			}
			return false;
		}

		return false;
	}

private:
	FAutomationTestBase* Test;
	int32 Stage = 0;
	int32 SubTick = 0;
	int32 FrameIdx = -1;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamCaptureTutorialVideoFramesTest,
	"JamStarter.Presentation.CaptureTutorialVideoFrames",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FJamCaptureTutorialVideoFramesTest::RunTest(const FString& Parameters)
{
	const FString RootDir = FPlatformMisc::GetEnvironmentVariable(TEXT("JAM_TUT_VID_DIR"));
	if (RootDir.IsEmpty())
	{
		return true;
	}
	AutomationOpenMap(TEXT("/Game/Maps/L_Level00"));
	ADD_LATENT_AUTOMATION_COMMAND(FCaptureTutorialVideosAndChambersCommand(this));
	ADD_LATENT_AUTOMATION_COMMAND(FExitGameCommand());
	return true;
}

class FVerifyLiveMusicAcrossL00ToL02Command : public IAutomationLatentCommand
{
public:
	explicit FVerifyLiveMusicAcrossL00ToL02Command(FAutomationTestBase* InTest) : Test(InTest) {}

	virtual bool Update() override
	{
		UWorld* World = JamFinalTestHelpers::FindGameWorld();
		if (!World)
		{
			return false;
		}
		UGameInstance* GI = World->GetGameInstance();
		UJamPresentationSubsystem* Pres = GI ? GI->GetSubsystem<UJamPresentationSubsystem>() : nullptr;
		UJamMusicSubsystem* Music = GI ? GI->GetSubsystem<UJamMusicSubsystem>() : nullptr;
		UJamAudioSubsystem* AudioSub = GI ? GI->GetSubsystem<UJamAudioSubsystem>() : nullptr;
		if (!Pres || !Music || !AudioSub)
		{
			return false;
		}

		const FString MapName = UGameplayStatics::GetCurrentLevelName(World, true);
		if (Stage == 0)
		{
			if (!MapName.Equals(TEXT("L_Level00"))) return false;
			if (++Ticks < 5) return false;
			Pres->MarkOpeningCinematicConsumed();
			Pres->MarkChapterIntroConsumed();
			Pres->OnMusicSectionRequested.Broadcast(EJamMusicSection::Chambers00_02, 0.25f);
			if (AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
			{
				Char->TriggerRobotChatter(0, true);
			}
			Ticks = 0;
			Stage = 1;
			return false;
		}
		if (Stage == 1)
		{
			if (++Ticks < 6) return false;
			Test->TestEqual(TEXT("L00 Music section Chambers00_02"), Music->GetCurrentSection(), EJamMusicSection::Chambers00_02);
			if (GEngine && GEngine->UseSound())
			{
				Test->TestTrue(TEXT("L00 Music actively playing"), Music->IsMusicActivelyPlaying());
				Test->TestTrue(TEXT("L00 Ambient actively playing"), AudioSub->IsAmbientActivelyPlaying());
			}
			Ticks = 0;
			UGameplayStatics::OpenLevel(World, TEXT("L_Level01"));
			Stage = 2;
			return false;
		}
		if (Stage == 2)
		{
			if (!MapName.Equals(TEXT("L_Level01"))) return false;
			if (++Ticks < 8) return false;
			if (GEngine && GEngine->UseSound())
			{
				Test->TestTrue(TEXT("L01 Music survived OpenLevel"), Music->IsMusicActivelyPlaying());
			}
			Ticks = 0;
			UGameplayStatics::OpenLevel(World, TEXT("L_Level02"));
			Stage = 3;
			return false;
		}
		if (Stage == 3)
		{
			if (!MapName.Equals(TEXT("L_Level02"))) return false;
			if (++Ticks < 10) return false;
			Test->TestEqual(TEXT("L02 Music section Chambers00_02"), Music->GetCurrentSection(), EJamMusicSection::Chambers00_02);
			Test->TestTrue(TEXT("L02 Ambient requested"), AudioSub->HasActiveChamberAmbient());
			if (GEngine && GEngine->UseSound())
			{
				Test->TestTrue(TEXT("L02 Music actively playing!"), Music->IsMusicActivelyPlaying());
				Test->TestTrue(TEXT("L02 Ambient actively playing!"), AudioSub->IsAmbientActivelyPlaying());
			}
			Music->StopMusic(0.05f);
			AudioSub->StopChamberAmbient();
			return true;
		}
		return false;
	}

private:
	FAutomationTestBase* Test = nullptr;
	int32 Stage = 0;
	int32 Ticks = 0;
};

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FJamVerifyWorldMaterialsAndMusicContinuityTest,
	"JamStarter.Presentation.VerifyWorldMaterialsAndMusicContinuity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FJamVerifyWorldMaterialsAndMusicContinuityTest::RunTest(const FString& Parameters)
{
	TestNotNull(TEXT("M_Stone_WorldPBR loaded"), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_Stone_WorldPBR.M_Stone_WorldPBR")));
	TestNotNull(TEXT("MI_World_Bricks loaded"), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_World_Bricks.MI_World_Bricks")));
	TestNotNull(TEXT("MI_World_Tiles loaded"), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_World_Tiles.MI_World_Tiles")));
	TestNotNull(TEXT("MI_World_Travertine loaded"), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_World_Travertine.MI_World_Travertine")));
	TestNotNull(TEXT("MI_Ruin_Terracotta loaded"), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/MI_Ruin_Terracotta.MI_Ruin_Terracotta")));
	TestNotNull(TEXT("M_Bg_SanctuaryVista loaded"), LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Materials/M_Bg_SanctuaryVista.M_Bg_SanctuaryVista")));
	TestNotNull(TEXT("T_Bg_SanctuaryVista loaded"), LoadObject<UTexture2D>(nullptr, TEXT("/Game/Art/Environment/Textures/T_Bg_SanctuaryVista.T_Bg_SanctuaryVista")));

	AutomationOpenMap(TEXT("/Game/Maps/L_Level00"));
	ADD_LATENT_AUTOMATION_COMMAND(FVerifyLiveMusicAcrossL00ToL02Command(this));
	return true;
}

#endif
