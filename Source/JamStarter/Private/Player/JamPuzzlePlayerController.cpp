#include "Player/JamPuzzlePlayerController.h"
#include "Blueprint/UserWidget.h"
#include "Cinematics/JamCinematicSubsystem.h"
#include "Components/InputComponent.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Framework/Application/SlateApplication.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/ManipulationComponent.h"
#include "UI/JamFallbackHUDWidget.h"
#include "UI/JamGameHUDWidget.h"
#include "World/PropertyBlock.h"
#include "World/RoomCameraActor.h"
#include "World/RoomManager.h"

AJamPuzzlePlayerController::AJamPuzzlePlayerController()
{
	bAutoManageActiveCameraTarget = false;
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void AJamPuzzlePlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (ULocalPlayer* LocalPlayer = GetLocalPlayer())
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = LocalPlayer->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>())
		{
			if (DefaultMappingContext)
			{
				InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("[JamPuzzlePlayerController] DefaultMappingContext is not assigned."));
			}
		}
	}

	BindRoomCamera();
	EnsureGameplayHUD();
	RefreshGameplayInputMode();
}

void AJamPuzzlePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DestroyGameplayHUD();
	Super::EndPlay(EndPlayReason);
}

void AJamPuzzlePlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	BindRoomCamera();

	if (IsValid(InPawn))
	{
		if (ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld()))
		{
			RoomMgr->RecordInitialPlayerTransform(InPawn->GetActorTransform());
		}
	}

	EnsureGameplayHUD();
	RefreshGameplayInputMode();

	if (AJamPuzzleCharacter* PuzzleChar = Cast<AJamPuzzleCharacter>(InPawn))
	{
		PuzzleChar->RefreshWallStairwellHint();
		OnControlledPawnReady.Broadcast(PuzzleChar);
	}

	if (UJamCinematicSubsystem* Cine = UJamCinematicSubsystem::Get(this))
	{
		Cine->NotifyGameplayControllerReady(this);
	}
}

void AJamPuzzlePlayerController::OnUnPossess()
{
	Super::OnUnPossess();
}

void AJamPuzzlePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
	{
		if (PauseAction)
		{
			EnhancedInput->BindAction(PauseAction, ETriggerEvent::Started, this, &AJamPuzzlePlayerController::HandlePauseTriggered);
		}
		if (RetryRoomAction)
		{
			EnhancedInput->BindAction(RetryRoomAction, ETriggerEvent::Started, this, &AJamPuzzlePlayerController::HandleRetryTriggered);
		}
	}

	if (InputComponent)
	{
		FInputKeyBinding& SpaceSkip = InputComponent->BindKey(EKeys::SpaceBar, IE_Pressed, this, &AJamPuzzlePlayerController::HandleCinematicSkipTriggered);
		SpaceSkip.bConsumeInput = false;
		FInputKeyBinding& EscSkip = InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AJamPuzzlePlayerController::HandleCinematicSkipTriggered);
		EscSkip.bConsumeInput = false;
	}

#if !UE_BUILD_SHIPPING
	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::M, IE_Pressed, this, &AJamPuzzlePlayerController::DebugSwitchMap);
	}
#endif
}

void AJamPuzzlePlayerController::EnsureGameplayHUD()
{
	const UWorld* World = GetWorld();
	if (!World || !IsLocalController() || World->IsNetMode(NM_DedicatedServer) || !GetLocalPlayer() || !FSlateApplication::IsInitialized())
	{
		return;
	}

	if (IsValid(ActiveGameplayHUD))
	{
		if (!ActiveGameplayHUD->IsInViewport())
		{
			ActiveGameplayHUD->AddToViewport(0);
		}
		return;
	}

	TSubclassOf<UUserWidget> ClassToSpawn = GameplayHUDWidgetClass
		? GameplayHUDWidgetClass
		: TSubclassOf<UUserWidget>(UJamFallbackHUDWidget::StaticClass());

	ActiveGameplayHUD = CreateWidget<UUserWidget>(this, ClassToSpawn);
	if (ActiveGameplayHUD)
	{
		ActiveGameplayHUD->AddToViewport(0);
		if (UGameInstance* GI = GetGameInstance())
		{
			if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
			{
				const UJamGameHUDWidget* ProdHUD = Cast<UJamGameHUDWidget>(ActiveGameplayHUD);
				const bool bHasModalSupport = ActiveGameplayHUD->IsA<UJamFallbackHUDWidget>()
					|| (ProdHUD && ProdHUD->HasTutorialModalWidget());
				RunSub->SetTutorialPresentationReady(bHasModalSupport);
			}
		}
	}
}

void AJamPuzzlePlayerController::DestroyGameplayHUD()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
		{
			RunSub->SetTutorialPresentationReady(false);
		}
	}
	if (IsValid(ActiveGameplayHUD))
	{
		ActiveGameplayHUD->RemoveFromParent();
		ActiveGameplayHUD = nullptr;
	}
}

void AJamPuzzlePlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	const bool bCinematicActive = UJamCinematicSubsystem::IsCinematicActiveForWorld(this);
	if (ARoomCameraActor* RoomCam = CachedRoomCamera.Get())
	{
		if (!bCinematicActive && GetViewTarget() != RoomCam)
		{
			SetViewTarget(RoomCam);
		}
		if (!bCinematicActive && !RoomCam->IsInOverviewMode() && IsValid(GetPawn()))
		{
			SetAudioListenerOverride(GetPawn()->GetRootComponent(), FVector(0.0f, 260.0f, 45.0f), FRotator(0.0f, -90.0f, 0.0f));
		}
		else
		{
			ClearAudioListenerOverride();
		}

		if (RoomCam->IsInOverviewMode() && !IsGameplayInputBlocked())
		{
			const float SafeDt = FMath::Clamp(DeltaTime, 0.0f, 0.05f);
			const float ZoomAxis =
				((IsInputKeyDown(EKeys::Up) || IsInputKeyDown(EKeys::Equals) || IsInputKeyDown(EKeys::Add)) ? 1.0f : 0.0f) -
				((IsInputKeyDown(EKeys::Down) || IsInputKeyDown(EKeys::Hyphen) || IsInputKeyDown(EKeys::Subtract)) ? 1.0f : 0.0f);
			if (!FMath::IsNearlyZero(ZoomAxis))
			{
				RoomCam->ZoomOverviewByWheel(ZoomAxis * SafeDt * 3.8f);
			}

			const float PanAxis =
				((IsInputKeyDown(EKeys::D) || IsInputKeyDown(EKeys::Right)) ? 1.0f : 0.0f) -
				((IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::Left)) ? 1.0f : 0.0f);
			if (!FMath::IsNearlyZero(PanAxis))
			{
				RoomCam->PanOverviewByWheel(PanAxis * SafeDt * 4.5f);
			}
		}
	}
	else
	{
		ClearAudioListenerOverride();
	}

#if !UE_BUILD_SHIPPING
	if (!IsValid(ActiveGameplayHUD))
	{
		DrawDebugManipulationHUD();
	}
#endif
}

#if !UE_BUILD_SHIPPING

void AJamPuzzlePlayerController::DrawDebugManipulationHUD() const
{
	if (!GEngine || !IsLocalController())
	{
		return;
	}

	const UGameInstance* GI = GetGameInstance();
	const UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!RunSub)
	{
		return;
	}

	const FString CurrentMap = UGameplayStatics::GetCurrentLevelName(this, true);
	const AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(GetPawn());
	const UManipulationComponent* Manip = JamChar ? JamChar->GetManipulationComponent() : nullptr;

	const FString SelectedText = Manip ? JamPuzzleUtils::GetPropertyDisplayText(Manip->GetSelectedProperty()) : TEXT("N/A");
	const FString TopLine = FString::Printf(
		TEXT("Map: %s  |  Points: %d  |  Selected: %s  |  Groups -> X:%s  T:%s  O:%s"),
		*CurrentMap,
		RunSub->GetManipulationPoints(),
		*SelectedText,
		*JamPuzzleUtils::GetPropertyDisplayText(RunSub->GetGroupProperty(EPuzzleGroup::X)),
		*JamPuzzleUtils::GetPropertyDisplayText(RunSub->GetGroupProperty(EPuzzleGroup::Triangle)),
		*JamPuzzleUtils::GetPropertyDisplayText(RunSub->GetGroupProperty(EPuzzleGroup::Circle)));

	FString PreviewLine = TEXT("Target: None");
	if (Manip)
	{
		if (IsCameraOverviewActive())
		{
			PreviewLine = TEXT("[MAP OVERVIEW] Mouse Scroll: Pan Camera  |  [Tab]: Return to Play Camera (Actions Frozen)");
		}
		else
		{
			const FManipulationPreviewState Preview = Manip->GetCurrentPreviewState();
			if (Preview.bHasDirectTarget)
			{
				PreviewLine = FString::Printf(
					TEXT("Target: %s (%s) -> %s  |  Cost: %d  |  Living Group: %d  |  %s"),
					*JamPuzzleUtils::GetGroupSymbolText(Preview.TargetGroup),
					*JamPuzzleUtils::GetPropertyDisplayText(Preview.CurrentProperty),
					*JamPuzzleUtils::GetPropertyDisplayText(Preview.PreviewProperty),
					Preview.PointCost,
					Preview.AffectedLivingBlockCount,
					*JamPuzzleUtils::GetRejectionDisplayText(Preview.RejectionReason));
			}
			else
			{
				PreviewLine = FString::Printf(TEXT("Target: %s"), *JamPuzzleUtils::GetRejectionDisplayText(Preview.RejectionReason));
			}

			if (JamChar)
			{
				const FString StairwellHint = JamChar->GetWallStairwellHintText();
				if (!StairwellHint.IsEmpty())
				{
					PreviewLine += FString::Printf(TEXT("  |  %s"), *StairwellHint);
				}
			}
			if (Manip->IsHoldingBlock())
			{
				const APropertyBlock* Held = Manip->GetHeldBlock();
				PreviewLine += FString::Printf(TEXT("  |  HOLDING: %s CUBE ([A/D] Slide, [E] Release)"), Held ? *JamPuzzleUtils::GetGroupSymbolText(Held->GetGroup()) : TEXT("GREEN"));
			}
			else if (!Manip->GetLastFeedbackMessage().IsEmpty())
			{
				PreviewLine += FString::Printf(TEXT("  |  [%s]"), *Manip->GetLastFeedbackMessage());
			}
		}
	}

	GEngine->AddOnScreenDebugMessage(101, 0.15f, FColor::Cyan, TopLine, false, FVector2D(1.1f, 1.1f));
	GEngine->AddOnScreenDebugMessage(102, 0.15f, IsCameraOverviewActive() ? FColor::Orange : FColor::White, PreviewLine, false, FVector2D(1.05f, 1.05f));
	GEngine->AddOnScreenDebugMessage(103, 0.15f, FColor::Yellow,
		TEXT("[A/D] Move/Slide  [W/S] Wall Stairs  [Space] Jump  [Mouse] Aim  [1] Red [2] Blue [3] Green  [LMB] Apply  [E] Grab/Break  [Tab] Overview+Scroll  [R] Retry  [Esc] Pause  [M] Switch Map"),
		false, FVector2D(1.0f, 1.0f));
}
#endif

void AJamPuzzlePlayerController::BindRoomCamera()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	ARoomCameraActor* FoundCamera = nullptr;
	for (TActorIterator<ARoomCameraActor> It(World); It; ++It)
	{
		FoundCamera = *It;
		break;
	}

	if (FoundCamera)
	{
		CachedRoomCamera = FoundCamera;
		FoundCamera->SetOverviewMode(false);
		FoundCamera->SetFollowTargetActor(GetPawn(), true);
		if (!UJamCinematicSubsystem::IsCinematicActiveForWorld(this))
		{
			SetViewTarget(FoundCamera);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[JamPuzzlePlayerController] No ARoomCameraActor found in level %s."), *World->GetName());
	}
}

void AJamPuzzlePlayerController::ToggleCameraOverview()
{
	if (IsGameplayInputBlocked())
	{
		return;
	}

	ARoomCameraActor* RoomCam = CachedRoomCamera.Get();
	if (!RoomCam)
	{
		return;
	}

	RoomCam->ToggleOverviewMode();
	const bool bInOverview = RoomCam->IsInOverviewMode();

	if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(GetPawn()))
	{
		if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
		{
			Manip->SetManipulationLockReason(EManipulationLockReason::CameraOverview, bInOverview);
		}
		JamChar->RefreshWallStairwellHint();
	}

	OnCameraOverviewChanged.Broadcast(bInOverview);
}

void AJamPuzzlePlayerController::PanOverviewCamera(float WheelDelta)
{
	if (IsGameplayInputBlocked())
	{
		return;
	}

	if (ARoomCameraActor* RoomCam = CachedRoomCamera.Get())
	{
		if (RoomCam->IsInOverviewMode())
		{
			if (IsInputKeyDown(EKeys::LeftControl) || IsInputKeyDown(EKeys::RightControl))
			{
				RoomCam->ZoomOverviewByWheel(WheelDelta);
			}
			else
			{
				RoomCam->PanOverviewByWheel(WheelDelta);
			}
		}
	}
}

void AJamPuzzlePlayerController::ZoomOverviewCamera(float WheelDelta)
{
	if (IsGameplayInputBlocked())
	{
		return;
	}

	if (ARoomCameraActor* RoomCam = CachedRoomCamera.Get())
	{
		if (RoomCam->IsInOverviewMode())
		{
			RoomCam->ZoomOverviewByWheel(WheelDelta);
		}
	}
}

bool AJamPuzzlePlayerController::IsCameraOverviewActive() const
{
	const ARoomCameraActor* RoomCam = CachedRoomCamera.Get();
	return RoomCam && RoomCam->IsInOverviewMode();
}

bool AJamPuzzlePlayerController::IsGamePausedState() const
{
	if (IsPaused())
	{
		return true;
	}
	const UGameInstance* GI = GetGameInstance();
	const UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	return RunSub && RunSub->IsPaused();
}

bool AJamPuzzlePlayerController::IsGameplayInputBlocked() const
{
	if (UJamCinematicSubsystem::IsCinematicActiveForWorld(this))
	{
		return true;
	}

	if (IsGamePausedState())
	{
		return true;
	}

	if (ARoomCameraActor::IsMechanismRevealActiveForWorld(GetWorld()))
	{
		return true;
	}

	const UGameInstance* GI = GetGameInstance();
	const UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!RunSub)
	{
		return false;
	}

	return RunSub->GetRoomLifecycleState() != ERoomLifecycleState::Playing;
}

bool AJamPuzzlePlayerController::RequestPauseGame()
{
	return SetGamePausedInternal(true);
}

bool AJamPuzzlePlayerController::RequestResumeGame()
{
	return SetGamePausedInternal(false);
}

bool AJamPuzzlePlayerController::TogglePauseGame()
{
	return SetGamePausedInternal(!IsGamePausedState());
}

bool AJamPuzzlePlayerController::RequestRetryRoom()
{
	UGameInstance* GI = GetGameInstance();
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!RunSub)
	{
		return false;
	}
	return RunSub->RequestRetryCurrentRoom();
}

bool AJamPuzzlePlayerController::SetGamePausedInternal(bool bShouldPause)
{
	const bool bAlreadyPaused = IsGamePausedState();
	if (bAlreadyPaused == bShouldPause)
	{
		return true;
	}

	if (!SetPause(bShouldPause))
	{
		if (UWorld* World = GetWorld())
		{
			UGameplayStatics::SetGamePaused(World, bShouldPause);
		}
	}

	const bool bNowPaused = IsPaused() || (GetWorld() && UGameplayStatics::IsGamePaused(GetWorld()));
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
		{
			RunSub->SyncPauseStateFromController(bNowPaused);
		}
	}

	if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(GetPawn()))
	{
		if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
		{
			Manip->SetManipulationLockReason(EManipulationLockReason::Paused, bNowPaused);
		}
		JamChar->RefreshWallStairwellHint();
	}

	RefreshGameplayInputMode();
	OnPauseStateChanged.Broadcast(bNowPaused);
	return bNowPaused == bShouldPause;
}

void AJamPuzzlePlayerController::RefreshGameplayInputMode()
{
	if (!IsLocalController())
	{
		return;
	}

	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;

	FInputModeGameAndUI InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	InputMode.SetHideCursorDuringCapture(false);
	if (IsGameplayInputBlocked() && IsValid(ActiveGameplayHUD))
	{
		InputMode.SetWidgetToFocus(ActiveGameplayHUD->TakeWidget());
	}
	SetInputMode(InputMode);

	if (!IsGameplayInputBlocked() && FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}

void AJamPuzzlePlayerController::HandlePauseTriggered()
{
	if (UJamCinematicSubsystem* Cine = UJamCinematicSubsystem::Get(this))
	{
		if (Cine->IsCinematicActive())
		{
			Cine->SkipActiveCinematic();
			return;
		}
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
		{
			if (RunSub->IsTutorialModalActive())
			{
				RunSub->DismissActiveTutorial();
				return;
			}
		}
	}
	TogglePauseGame();
}

void AJamPuzzlePlayerController::HandleRetryTriggered()
{
	// Ignore accidental R presses while paused or while a cinematic is active.
	if (IsGamePausedState() || UJamCinematicSubsystem::IsCinematicActiveForWorld(this))
	{
		return;
	}
	RequestRetryRoom();
}

void AJamPuzzlePlayerController::HandleCinematicSkipTriggered()
{
	if (UJamCinematicSubsystem* Cine = UJamCinematicSubsystem::Get(this))
	{
		if (Cine->IsCinematicActive())
		{
			Cine->SkipActiveCinematic();
		}
	}
}

#if !UE_BUILD_SHIPPING
void AJamPuzzlePlayerController::DebugSwitchMap()
{
	const FString CurrentMap = UGameplayStatics::GetCurrentLevelName(this, true);
	const FName TargetMap = CurrentMap.Contains(TEXT("L_PersistenceTest"))
		? FName(TEXT("L_ArchitecturePrototype"))
		: DebugTransitionMapName;

	if (!TargetMap.IsNone())
	{
		UE_LOG(LogTemp, Log, TEXT("[DebugInput] Opening transition map: %s (from %s)"), *TargetMap.ToString(), *CurrentMap);
		UGameplayStatics::OpenLevel(this, TargetMap);
	}
}
#endif
