#include "World/RoomCameraActor.h"
#include "Camera/CameraComponent.h"
#include "Core/JamPuzzleTypes.h"
#include "Core/JamRunSubsystem.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "Cinematics/JamCinematicSubsystem.h"
#include "World/RoomManager.h"

#if WITH_AUTOMATION_TESTS
static bool GAllowMechanismRevealInTests = false;
#endif

ARoomCameraActor::ARoomCameraActor()
{
	PrimaryActorTick.bCanEverTick = true;
	SetActorRotation(FRotator(0.0f, -90.0f, 0.0f));
	ApplyCameraSettings();
}

void ARoomCameraActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyCameraSettings();
}

void ARoomCameraActor::BeginPlay()
{
	Super::BeginPlay();
	ApplyCameraSettings();
	OverviewPanX = GetActorLocation().X;
	CurrentOverviewDistanceY = OverviewDistanceY;
	if (bClampToRoomBounds && OverviewMinX <= OverviewMaxX)
	{
		OverviewPanX = FMath::Clamp(OverviewPanX, OverviewMinX, OverviewMaxX);
	}
}

void ARoomCameraActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelMechanismReveal();
	Super::EndPlay(EndPlayReason);
}

void ARoomCameraActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (CameraMode == ERoomCameraMode::MechanismReveal && RevealPhase != EMechanismRevealPhase::None)
	{
		const UWorld* World = GetWorld();
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		const UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
		const bool bGameplayStopped = (RunSub && RunSub->GetRoomLifecycleState() != ERoomLifecycleState::Playing)
			|| UJamCinematicSubsystem::IsCinematicActiveForWorld(World);
		if (bGameplayStopped)
		{
			CancelMechanismReveal();
		}
		else
		{
			const bool bPaused = UGameplayStatics::IsGamePaused(World) || (RunSub && RunSub->IsPaused());
			if (!bPaused)
			{
				const FVector DesiredLoc = ComputeDesiredCameraLocation();
				const float Speed = (RevealPhase == EMechanismRevealPhase::ReturnToPlayer) ? RevealReturnInterpSpeed : RevealInterpSpeed;
				const FVector NextLoc = FMath::VInterpTo(GetActorLocation(), DesiredLoc, DeltaSeconds, Speed);
				SetActorLocation(NextLoc);

				RevealPhaseElapsed += DeltaSeconds;
				const float RemainingDist = FVector::Dist(NextLoc, DesiredLoc);

				if (RevealPhase == EMechanismRevealPhase::PanToTarget)
				{
					if (RemainingDist <= RevealArrivalThreshold || RevealPhaseElapsed >= MaxRevealPanSeconds)
					{
						SetActorLocation(DesiredLoc);
						RevealPhase = EMechanismRevealPhase::HoldAtTarget;
						RevealPhaseElapsed = 0.0f;
					}
				}
				else if (RevealPhase == EMechanismRevealPhase::HoldAtTarget)
				{
					if (RevealPhaseElapsed >= RevealHoldDuration)
					{
						if (PendingRevealTargets.Num() > 0)
						{
							CurrentRevealTarget = PendingRevealTargets[0];
							PendingRevealTargets.RemoveAt(0);
							RevealPhase = EMechanismRevealPhase::PanToTarget;
							RevealPhaseElapsed = 0.0f;
						}
						else
						{
							RevealPhase = EMechanismRevealPhase::ReturnToPlayer;
							RevealPhaseElapsed = 0.0f;
						}
					}
				}
				else if (RevealPhase == EMechanismRevealPhase::ReturnToPlayer)
				{
					if (RemainingDist <= RevealArrivalThreshold || RevealPhaseElapsed >= MaxRevealPanSeconds)
					{
						SetActorLocation(DesiredLoc);
						CancelMechanismReveal();
					}
				}
			}

			if (bEnforceSideOnOrientation)
			{
				SetActorRotation(FRotator(0.0f, -90.0f, 0.0f));
			}
			return;
		}
	}

	const FVector DesiredLoc = ComputeDesiredCameraLocation();
	bool bReducedEffects = false;
	if (const UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		bReducedEffects = Pres->AreReducedCameraEffectsEnabled();
	}
	const float BaseInterpSpeed = (CameraMode == ERoomCameraMode::RoomOverview) ? OverviewInterpSpeed : CameraFollowInterpSpeed;
	const float InterpSpeed = bReducedEffects ? FMath::Max(BaseInterpSpeed * 3.0f, 18.0f) : BaseInterpSpeed;
	const FVector NextLoc = FMath::VInterpTo(GetActorLocation(), DesiredLoc, DeltaSeconds, InterpSpeed);
	SetActorLocation(NextLoc);

	if (bEnforceSideOnOrientation)
	{
		SetActorRotation(FRotator(0.0f, -90.0f, 0.0f));
	}
}

void ARoomCameraActor::ApplyCameraSettings()
{
	if (bEnforceSideOnOrientation)
	{
		SetActorRotation(FRotator(0.0f, -90.0f, 0.0f));
	}

	if (UCameraComponent* Cam = GetCameraComponent())
	{
		Cam->SetProjectionMode(bUseOrthographic ? ECameraProjectionMode::Orthographic : ECameraProjectionMode::Perspective);
		Cam->SetFieldOfView(PerspectiveFOV);
		Cam->SetOrthoWidth(RoomOrthoWidth);
		Cam->SetConstraintAspectRatio(bLockAspectRatio);
		Cam->SetAspectRatio(TargetAspectRatio);
	}
}

void ARoomCameraActor::SetFollowTargetActor(AActor* NewTarget, bool bSnapImmediately)
{
	FollowTarget = NewTarget;
	if (bSnapImmediately && CameraMode == ERoomCameraMode::FollowPlayer)
	{
		SetActorLocation(ComputeDesiredCameraLocation());
	}
}

void ARoomCameraActor::ToggleOverviewMode()
{
	SetOverviewMode(CameraMode != ERoomCameraMode::RoomOverview);
}

void ARoomCameraActor::SetOverviewMode(bool bEnableOverview)
{
	const ERoomCameraMode NewMode = bEnableOverview ? ERoomCameraMode::RoomOverview : ERoomCameraMode::FollowPlayer;
	if (CameraMode == NewMode)
	{
		return;
	}

	CameraMode = NewMode;
	if (CameraMode == ERoomCameraMode::RoomOverview)
	{
		CurrentOverviewDistanceY = FMath::Clamp(OverviewDistanceY, OverviewMinDistanceY, GetEffectiveOverviewMaxDistanceY());
		const float AnchorX = FollowTarget.IsValid() ? FollowTarget->GetActorLocation().X : GetActorLocation().X;
		float EffectiveMinX = OverviewMinX;
		float EffectiveMaxX = OverviewMaxX;
		GetEffectiveOverviewPanBounds(EffectiveMinX, EffectiveMaxX);
		OverviewPanX = (EffectiveMinX <= EffectiveMaxX) ? FMath::Clamp(AnchorX, EffectiveMinX, EffectiveMaxX) : AnchorX;
	}
}

float ARoomCameraActor::GetEffectiveOverviewMaxDistanceY() const
{
	return FMath::Max(OverviewMaxDistanceY, OverviewDistanceY * 1.25f);
}

void ARoomCameraActor::GetEffectiveOverviewPanBounds(float& OutMinX, float& OutMaxX) const
{
	const float BaseMinX = FMath::Min(OverviewMinX, RoomMinX);
	const float BaseMaxX = FMath::Max(OverviewMaxX, RoomMaxX);
	const float BaseDist = FMath::Max(800.0f, OverviewDistanceY);
	const float ActiveDist = (CurrentOverviewDistanceY > 10.0f) ? CurrentOverviewDistanceY : BaseDist;
	const float ZoomInAmount = FMath::Max(0.0f, BaseDist - ActiveDist);
	const float HalfTan = FMath::Tan(FMath::DegreesToRadians(FMath::Clamp(PerspectiveFOV, 10.0f, 120.0f) * 0.5f));
	const float ExtraPan = ZoomInAmount * HalfTan;
	OutMinX = BaseMinX - ExtraPan;
	OutMaxX = BaseMaxX + ExtraPan;
}

void ARoomCameraActor::PanOverviewByWheel(float WheelAxisDelta)
{
	if (CameraMode != ERoomCameraMode::RoomOverview || FMath::IsNearlyZero(WheelAxisDelta))
	{
		return;
	}

	// Scroll wheel up (+1) scans right (+X); scroll down (-1) scans left (-X), clamped to room overview limits.
	OverviewPanX += WheelAxisDelta * OverviewPanStep;
	float EffectiveMinX = OverviewMinX;
	float EffectiveMaxX = OverviewMaxX;
	GetEffectiveOverviewPanBounds(EffectiveMinX, EffectiveMaxX);
	if (EffectiveMinX <= EffectiveMaxX)
	{
		OverviewPanX = FMath::Clamp(OverviewPanX, EffectiveMinX, EffectiveMaxX);
	}
}

void ARoomCameraActor::ZoomOverviewByWheel(float WheelAxisDelta)
{
	if (CameraMode != ERoomCameraMode::RoomOverview || FMath::IsNearlyZero(WheelAxisDelta))
	{
		return;
	}

	if (CurrentOverviewDistanceY <= 10.0f)
	{
		CurrentOverviewDistanceY = OverviewDistanceY;
	}

	// Positive delta (wheel up / Up arrow) zooms IN (smaller +Y distance); negative zooms OUT.
	CurrentOverviewDistanceY = FMath::Clamp(
		CurrentOverviewDistanceY - WheelAxisDelta * OverviewZoomStep,
		OverviewMinDistanceY,
		GetEffectiveOverviewMaxDistanceY());

	float EffectiveMinX = OverviewMinX;
	float EffectiveMaxX = OverviewMaxX;
	GetEffectiveOverviewPanBounds(EffectiveMinX, EffectiveMaxX);
	if (EffectiveMinX <= EffectiveMaxX)
	{
		OverviewPanX = FMath::Clamp(OverviewPanX, EffectiveMinX, EffectiveMaxX);
	}
}

FVector ARoomCameraActor::ComputeDesiredCameraLocation() const
{
	if (CameraMode == ERoomCameraMode::RoomOverview)
	{
		float EffectiveMinX = OverviewMinX;
		float EffectiveMaxX = OverviewMaxX;
		GetEffectiveOverviewPanBounds(EffectiveMinX, EffectiveMaxX);
		const float ClampedX = (EffectiveMinX <= EffectiveMaxX) ? FMath::Clamp(OverviewPanX, EffectiveMinX, EffectiveMaxX) : OverviewPanX;
		const float TargetDistY = (CurrentOverviewDistanceY > 10.0f) ? CurrentOverviewDistanceY : OverviewDistanceY;
		return FVector(ClampedX, TargetDistY, OverviewOffsetZ);
	}

	if (CameraMode == ERoomCameraMode::MechanismReveal && RevealPhase != EMechanismRevealPhase::ReturnToPlayer)
	{
		FVector FocusLoc(
			CurrentRevealTarget.X,
			FMath::Max(FollowDistanceY, RevealDistanceY),
			CurrentRevealTarget.Z + FollowOffsetZ * 0.55f);

		if (bClampToRoomBounds)
		{
			if (RoomMinX <= RoomMaxX)
			{
				FocusLoc.X = FMath::Clamp(FocusLoc.X, RoomMinX - 180.0f, RoomMaxX + 180.0f);
			}
			if (RoomMinZ <= RoomMaxZ)
			{
				FocusLoc.Z = FMath::Clamp(FocusLoc.Z, RoomMinZ - 80.0f, RoomMaxZ + 180.0f);
			}
		}

		return FocusLoc;
	}

	return ComputeFollowDesiredLocation();
}

FVector ARoomCameraActor::ComputeFollowDesiredLocation() const
{
	FVector BaseLoc = GetActorLocation();
	if (bFollowTarget && FollowTarget.IsValid())
	{
		const FVector TargetPos = FollowTarget->GetActorLocation();
		BaseLoc.X = TargetPos.X;
		BaseLoc.Z = TargetPos.Z + FollowOffsetZ;
	}

	if (bClampToRoomBounds)
	{
		if (RoomMinX <= RoomMaxX)
		{
			BaseLoc.X = FMath::Clamp(BaseLoc.X, RoomMinX, RoomMaxX);
		}
		if (RoomMinZ <= RoomMaxZ)
		{
			BaseLoc.Z = FMath::Clamp(BaseLoc.Z, RoomMinZ, RoomMaxZ);
		}
	}

	BaseLoc.Y = FollowDistanceY;
	return BaseLoc;
}

void ARoomCameraActor::BeginMechanismFocusReveal(const FVector& FocusWorldLocation, float HoldSeconds)
{
	float DesiredHold = (HoldSeconds > 0.0f) ? HoldSeconds : RevealHoldSeconds;
	if (const UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		if (Pres->AreReducedCameraEffectsEnabled())
		{
			DesiredHold = FMath::Min(DesiredHold, 0.35f);
		}
	}

	if (IsMechanismRevealActive())
	{
		const auto IsClose2D = [&FocusWorldLocation](const FVector& Existing)
		{
			return FMath::Abs(Existing.X - FocusWorldLocation.X) < 160.0f
				&& FMath::Abs(Existing.Z - FocusWorldLocation.Z) < 160.0f;
		};

		if (IsClose2D(CurrentRevealTarget) || PendingRevealTargets.ContainsByPredicate(IsClose2D))
		{
			if (RevealPhase == EMechanismRevealPhase::ReturnToPlayer)
			{
				RevealPhase = EMechanismRevealPhase::PanToTarget;
				RevealPhaseElapsed = 0.0f;
			}
			return;
		}

		if (RevealPhase == EMechanismRevealPhase::ReturnToPlayer)
		{
			CurrentRevealTarget = FocusWorldLocation;
			RevealHoldDuration = FMath::Max(0.25f, DesiredHold);
			RevealPhase = EMechanismRevealPhase::PanToTarget;
			RevealPhaseElapsed = 0.0f;
		}
		else
		{
			PendingRevealTargets.Add(FocusWorldLocation);
		}
		return;
	}

	CameraMode = ERoomCameraMode::MechanismReveal;
	RevealPhase = EMechanismRevealPhase::PanToTarget;
	CurrentRevealTarget = FocusWorldLocation;
	PendingRevealTargets.Reset();
	RevealHoldDuration = FMath::Max(0.25f, DesiredHold);
	RevealPhaseElapsed = 0.0f;
	SetMechanismRevealLockOnPlayer(true);
}

void ARoomCameraActor::CancelMechanismReveal()
{
	const bool bWasRevealing = (CameraMode == ERoomCameraMode::MechanismReveal) || (RevealPhase != EMechanismRevealPhase::None);
	RevealPhase = EMechanismRevealPhase::None;
	RevealPhaseElapsed = 0.0f;
	PendingRevealTargets.Reset();
	if (CameraMode == ERoomCameraMode::MechanismReveal)
	{
		CameraMode = ERoomCameraMode::FollowPlayer;
	}

	if (bWasRevealing)
	{
		SetMechanismRevealLockOnPlayer(false);
	}
}

void ARoomCameraActor::SetMechanismRevealLockOnPlayer(bool bLocked)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
	{
		if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
		{
			if (bLocked)
			{
				const bool hadOverview = Manip->HasManipulationLockReason(EManipulationLockReason::CameraOverview);
				Manip->SetManipulationLockReason(EManipulationLockReason::CameraOverview, false);
				if (hadOverview)
				{
					if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(JamChar->GetController()))
					{
						PC->OnCameraOverviewChanged.Broadcast(false);
					}
				}
			}
			Manip->SetManipulationLockReason(EManipulationLockReason::MechanismReveal, bLocked);
		}
		JamChar->RefreshWallStairwellHint();
	}
}

ARoomCameraActor* ARoomCameraActor::FindForWorld(const UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<ARoomCameraActor> It(const_cast<UWorld*>(World)); It; ++It)
	{
		if (IsValid(*It))
		{
			return *It;
		}
	}
	return nullptr;
}

bool ARoomCameraActor::TriggerMechanismFocusRevealForWorld(const UWorld* World, const FVector& FocusWorldLocation, float HoldSeconds)
{
	if (!World)
	{
		return false;
	}

#if WITH_AUTOMATION_TESTS
	if (GIsAutomationTesting && !GAllowMechanismRevealInTests)
	{
		return false;
	}
#else
	if (GIsAutomationTesting)
	{
		return false;
	}
#endif

	if (UJamCinematicSubsystem::IsCinematicActiveForWorld(World))
	{
		return false;
	}

	if (const ARoomManager* RoomMgr = ARoomManager::FindForWorld(const_cast<UWorld*>(World)))
	{
		if (RoomMgr->IsRestoringSnapshot())
		{
			return false;
		}
	}

	if (const UGameInstance* GI = World->GetGameInstance())
	{
		if (const UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
		{
			if (RunSub->GetRoomLifecycleState() != ERoomLifecycleState::Playing || RunSub->IsPaused())
			{
				return false;
			}
		}
	}

	if (ARoomCameraActor* Cam = FindForWorld(World))
	{
		Cam->BeginMechanismFocusReveal(FocusWorldLocation, HoldSeconds);
		return true;
	}
	return false;
}

bool ARoomCameraActor::IsMechanismRevealActiveForWorld(const UWorld* World)
{
	const ARoomCameraActor* Cam = FindForWorld(World);
	return Cam && Cam->IsMechanismRevealActive();
}

void ARoomCameraActor::CancelMechanismRevealForWorld(const UWorld* World)
{
	if (ARoomCameraActor* Cam = FindForWorld(World))
	{
		Cam->CancelMechanismReveal();
	}
}

#if WITH_AUTOMATION_TESTS
void ARoomCameraActor::SetAllowMechanismRevealInTests(bool bAllow)
{
	GAllowMechanismRevealInTests = bAllow;
}
#endif
