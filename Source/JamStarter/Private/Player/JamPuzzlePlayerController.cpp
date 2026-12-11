#include "Player/JamPuzzlePlayerController.h"
#include "Components/InputComponent.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "EngineUtils.h"
#include "EnhancedInputSubsystems.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/ManipulationComponent.h"
#include "World/PropertyBlock.h"
#include "World/RoomCameraActor.h"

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
}

void AJamPuzzlePlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	BindRoomCamera();
}

void AJamPuzzlePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

#if !UE_BUILD_SHIPPING
	if (InputComponent)
	{
		InputComponent->BindKey(EKeys::M, IE_Pressed, this, &AJamPuzzlePlayerController::DebugSwitchMap);
	}
#endif
}

#if !UE_BUILD_SHIPPING
void AJamPuzzlePlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	DrawDebugManipulationHUD();
}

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
				PreviewLine += FString::Printf(TEXT("  |  HOLDING: %s ([A/D] Slide, [E] Release)"), *Manip->GetHeldBlock()->GetBlockId().ToString());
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
		TEXT("[A/D] Move/Slide  [W/S] Wall Stairs  [Space] Jump  [Mouse] Aim  [1] Red [2] Blue [3] Green  [LMB] Apply  [E] Grab/Break  [Tab] Overview+Scroll  [M] Switch Map"),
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
		SetViewTarget(FoundCamera);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[JamPuzzlePlayerController] No ARoomCameraActor found in level %s."), *World->GetName());
	}
}

void AJamPuzzlePlayerController::ToggleCameraOverview()
{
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
			Manip->SetManipulationLocked(bInOverview);
		}
	}

	OnCameraOverviewChanged.Broadcast(bInOverview);
}

void AJamPuzzlePlayerController::PanOverviewCamera(float WheelDelta)
{
	if (ARoomCameraActor* RoomCam = CachedRoomCamera.Get())
	{
		if (RoomCam->IsInOverviewMode())
		{
			RoomCam->PanOverviewByWheel(WheelDelta);
		}
	}
}

bool AJamPuzzlePlayerController::IsCameraOverviewActive() const
{
	const ARoomCameraActor* RoomCam = CachedRoomCamera.Get();
	return RoomCam && RoomCam->IsInOverviewMode();
}

#if !UE_BUILD_SHIPPING
void AJamPuzzlePlayerController::DebugSwitchMap()
{
	const FString CurrentMap = UGameplayStatics::GetCurrentLevelName(this, true);
	const FName TargetMap = CurrentMap.Contains(TEXT("L_PersistenceTest"))
		? FName(TEXT("L_GameplayTest"))
		: DebugTransitionMapName;

	if (!TargetMap.IsNone())
	{
		UE_LOG(LogTemp, Log, TEXT("[DebugInput] Opening transition map: %s (from %s)"), *TargetMap.ToString(), *CurrentMap);
		UGameplayStatics::OpenLevel(this, TargetMap);
	}
}
#endif
