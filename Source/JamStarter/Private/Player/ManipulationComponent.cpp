#include "Player/ManipulationComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/JamCharacterMovementComponent.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "World/PropertyBlock.h"
#include "World/RoomManager.h"

UManipulationComponent::UManipulationComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeFinder.Succeeded())
	{
		CachedBeamMeshAsset = CubeFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (MatFinder.Succeeded())
	{
		CachedBeamBaseMaterial = MatFinder.Object;
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultGrabSfx(TEXT("/Game/Audio/SFX/SFX_Green_Grab.SFX_Green_Grab"));
	if (DefaultGrabSfx.Succeeded())
	{
		GreenGrabSound = DefaultGrabSfx.Get();
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultReleaseSfx(TEXT("/Game/Audio/SFX/SFX_Green_Release.SFX_Green_Release"));
	if (DefaultReleaseSfx.Succeeded())
	{
		GreenReleaseSound = DefaultReleaseSfx.Get();
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultSlideSfx(TEXT("/Game/Audio/SFX/SFX_Green_Slide.SFX_Green_Slide"));
	if (DefaultSlideSfx.Succeeded())
	{
		GreenSlideSound = DefaultSlideSfx.Get();
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultLaserHumSfx(TEXT("/Game/Audio/SFX/SFX_LaserHum.SFX_LaserHum"));
	if (DefaultLaserHumSfx.Succeeded())
	{
		TargetLaserHumSound = DefaultLaserHumSfx.Get();
	}
}

void UManipulationComponent::OnRegister()
{
	Super::OnRegister();
	EnsureLaserBeamMesh();
}

void UManipulationComponent::BeginPlay()
{
	Super::BeginPlay();
	EnsureLaserBeamMesh();
	BindSubsystemDelegates();
	EnsureLegalSelectedProperty();
	ClearTargetingState(false);
}

void UManipulationComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	bIsTearingDown = true;
	ManipulationLockMask = 0;
	ReleaseHeldBlock();
	ClearAllPreviewHighlights();
	UnbindSubsystemDelegates();
	ClearTargetingState(false);
	Super::EndPlay(EndPlayReason);
}

void UManipulationComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (IsManipulationLocked())
	{
		return;
	}

	if (APropertyBlock* ActiveHeld = HeldBlock.Get())
	{
		if (!bHoldingInWallStairwell && (!ActiveHeld->IsAlive() || !ActiveHeld->CanGrab() || !ValidateHeldBlockStillReachable()))
		{
			ReleaseHeldBlock();
		}
	}

	if (LastExplicitTargetingFrame != GFrameCounter)
	{
		UpdateTargetingFromPlayerCursor();
	}
}

void UManipulationComponent::SetManipulationLockReason(EManipulationLockReason Reason, bool bLocked)
{
	if (Reason == EManipulationLockReason::None)
	{
		return;
	}

	const bool bWasLocked = IsManipulationLocked();
	const uint16 ReasonBit = static_cast<uint16>(Reason);

	if (bLocked)
	{
		ManipulationLockMask |= ReasonBit;
	}
	else
	{
		ManipulationLockMask &= ~ReasonBit;
	}

	const bool bNowLocked = IsManipulationLocked();
	if (bNowLocked)
	{
		if (!bHoldingInWallStairwell)
		{
			ReleaseHeldBlock();
		}
		ClearTargetingState(true);
		LastFeedbackMessage = GetActiveLockFeedbackMessage();
		if (!bWasLocked)
		{
			OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
		}
	}
	else if (bWasLocked)
	{
		LastFeedbackMessage.Reset();
		UpdateTargetingFromPlayerCursor();
	}

	if (bWasLocked != bNowLocked)
	{
		OnManipulationLockChanged.Broadcast(bNowLocked);
	}
}

bool UManipulationComponent::HasManipulationLockReason(EManipulationLockReason Reason) const
{
	return (ManipulationLockMask & static_cast<uint16>(Reason)) != 0;
}

void UManipulationComponent::ClearAllManipulationLocks()
{
	const bool bWasLocked = IsManipulationLocked();
	ManipulationLockMask = 0;
	if (bWasLocked)
	{
		LastFeedbackMessage.Reset();
		UpdateTargetingFromPlayerCursor();
		OnManipulationLockChanged.Broadcast(false);
	}
}

void UManipulationComponent::SetManipulationLocked(bool bLocked)
{
	SetManipulationLockReason(EManipulationLockReason::External, bLocked);
}

void UManipulationComponent::SetSuppressLegacyLaserBeamMesh(bool bInSuppress)
{
	bSuppressLegacyLaserBeamMesh = bInSuppress;
	if (bSuppressLegacyLaserBeamMesh && LaserBeamMesh)
	{
		LaserBeamMesh->SetVisibility(false, false);
		LaserBeamMesh->SetHiddenInGame(true, false);
	}
}

FString UManipulationComponent::GetActiveLockFeedbackMessage() const
{
	if (HasManipulationLockReason(EManipulationLockReason::Cinematic))
	{
		return TEXT("Cinematic Playing");
	}
	if (HasManipulationLockReason(EManipulationLockReason::Paused))
	{
		return TEXT("Game Paused");
	}
	if (HasManipulationLockReason(EManipulationLockReason::RoomFailed))
	{
		return TEXT("Room Failed — Press R to Retry");
	}
	if (HasManipulationLockReason(EManipulationLockReason::CampaignComplete))
	{
		return TEXT("Campaign Complete");
	}
	if (HasManipulationLockReason(EManipulationLockReason::RoomTransition))
	{
		return TEXT("Room Complete");
	}
	if (HasManipulationLockReason(EManipulationLockReason::WallStairwell))
	{
		return TEXT("Walking Wall Stairs...");
	}
	if (HasManipulationLockReason(EManipulationLockReason::MechanismReveal))
	{
		return TEXT("Mechanism Activated...");
	}
	if (HasManipulationLockReason(EManipulationLockReason::CameraOverview))
	{
		return TEXT("Exit Overview (Tab) First");
	}
	return TEXT("Manipulation Locked");
}

bool UManipulationComponent::IntersectRayWithPlaneY(const FVector& RayOrigin, const FVector& RayDirection, float TargetPlaneY, FVector& OutPlanePoint)
{
	if (RayDirection.IsNearlyZero(1e-4f))
	{
		return false;
	}

	const FVector Dir = RayDirection.GetSafeNormal();
	// Reject rays nearly parallel to the X/Z gameplay plane (Y normal = (0,1,0)).
	if (FMath::Abs(Dir.Y) < 1e-3f)
	{
		return false;
	}

	const float T = (TargetPlaneY - RayOrigin.Y) / Dir.Y;
	if (T <= 0.0f)
	{
		return false;
	}

	OutPlanePoint = RayOrigin + (Dir * T);
	OutPlanePoint.Y = TargetPlaneY;
	return true;
}

FVector UManipulationComponent::GetManipulationOrigin() const
{
	const AActor* Owner = GetOwner();
	if (!Owner)
	{
		return FVector(0.0f, PlaneY, ManipulationOriginZOffset);
	}

	FVector Origin = Owner->GetActorLocation();
	Origin.Y = PlaneY;
	Origin.Z += ManipulationOriginZOffset;
	return Origin;
}

void UManipulationComponent::UpdateTargetingFromPlayerCursor()
{
	if (IsManipulationLocked() || (bHasExplicitTargetingFrame && GFrameCounter <= LastExplicitTargetingFrame + 1))
	{
		return;
	}

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	if (!OwnerPawn)
	{
		return;
	}

	const APlayerController* PC = Cast<APlayerController>(OwnerPawn->GetController());
	if (!PC || !PC->IsLocalController())
	{
		return;
	}

	FVector RayOrigin = FVector::ZeroVector;
	FVector RayDir = FVector::ZeroVector;
	if (PC->DeprojectMousePositionToWorld(RayOrigin, RayDir))
	{
		EvaluateTargetingFromWorldRay(RayOrigin, RayDir);
	}
}

void UManipulationComponent::UpdateTargetingFromWorldRay(const FVector& RayOrigin, const FVector& RayDirection)
{
	bHasExplicitTargetingFrame = true;
	LastExplicitTargetingFrame = GFrameCounter;
	EvaluateTargetingFromWorldRay(RayOrigin, RayDirection);
}

void UManipulationComponent::EvaluateTargetingFromWorldRay(const FVector& RayOrigin, const FVector& RayDirection)
{
	UWorld* World = GetWorld();
	if (IsManipulationLocked() || !World || !GetOwner())
	{
		ClearTargetingState(true);
		return;
	}

	const FVector PlayerOrigin = GetManipulationOrigin();
	FVector CursorPlanePoint = FVector::ZeroVector;
	if (!IntersectRayWithPlaneY(RayOrigin, RayDirection, PlaneY, CursorPlanePoint))
	{
		ClearTargetingState(true);
		return;
	}

	LastCursorPlanePoint = CursorPlanePoint;

	// If currently holding an attached Green block, validate its reach/platform support and lock beam onto it.
	if (APropertyBlock* ActiveHeld = HeldBlock.Get())
	{
		if (bHoldingInWallStairwell)
		{
			return;
		}
		if (!ActiveHeld->IsAlive() || !ActiveHeld->CanGrab() || !ValidateHeldBlockStillReachable())
		{
			ReleaseHeldBlock();
		}
		else
		{
			FVector HeldPos = ActiveHeld->GetActorLocation();
			HeldPos.Y = PlaneY;
			CurrentTargetBlock = ActiveHeld;
			bHasValidDirectTarget = true;
			CurrentTargetRejection = EManipulationRejectionReason::None;
			LastLaserEndPoint = HeldPos;
			LastTargetDistance = FVector::Dist(PlayerOrigin, HeldPos);
			UpdateLaserBeamVisual(PlayerOrigin, HeldPos, true, true);
			RefreshPreviewState();
			return;
		}
	}

	// Stage 1: Camera-origin cursor trace selects visible candidate without snapping past occluders.
	FCollisionQueryParams CameraParams(SCENE_QUERY_STAT(ManipulationCursorTrace), false, GetOwner());
	FHitResult CameraHit;
	const FVector RayDirNorm = RayDirection.GetSafeNormal();
	const bool bCameraHit = World->LineTraceSingleByChannel(
		CameraHit,
		RayOrigin,
		RayOrigin + (RayDirNorm * MaxCursorTraceDistance),
		ECC_Visibility,
		CameraParams);

	APropertyBlock* PreviousTarget = CurrentTargetBlock.Get();
	const bool bPreviousValid = bHasValidDirectTarget;

	APropertyBlock* Candidate = bCameraHit ? Cast<APropertyBlock>(CameraHit.GetActor()) : nullptr;
	if (!IsValid(Candidate) || !Candidate->IsAlive())
	{
		CurrentTargetBlock = nullptr;
		bHasValidDirectTarget = false;
		CurrentTargetRejection = EManipulationRejectionReason::NoTarget;
		LastTargetDistance = FVector::Dist(PlayerOrigin, CursorPlanePoint);

		// Trace player-origin beam toward clamped cursor point so laser never pokes through permanent walls.
		FVector AimDelta = CursorPlanePoint - PlayerOrigin;
		AimDelta.Y = 0.0f;
		const float AimLen = AimDelta.Size();
		const FVector AimDir = AimLen > KINDA_SMALL_NUMBER ? (AimDelta / AimLen) : FVector(1.0f, 0.0f, 0.0f);
		const float ClampedLen = FMath::Min(AimLen, DirectManipulationRange);

		FHitResult BeamHit;
		FCollisionQueryParams LOSParams(SCENE_QUERY_STAT(ManipulationBeamLOS), false, GetOwner());
		const bool bBeamBlocked = (ClampedLen > KINDA_SMALL_NUMBER) &&
			World->LineTraceSingleByChannel(BeamHit, PlayerOrigin, PlayerOrigin + AimDir * ClampedLen, ECC_Visibility, LOSParams);

		LastLaserEndPoint = bBeamBlocked
			? FVector(BeamHit.ImpactPoint.X, PlaneY, BeamHit.ImpactPoint.Z)
			: (PlayerOrigin + AimDir * ClampedLen);

		UpdateLaserBeamVisual(PlayerOrigin, LastLaserEndPoint, false, false);
		RefreshPreviewState();

		if (PreviousTarget != nullptr || bPreviousValid)
		{
			OnTargetChanged.Broadcast(nullptr, false);
		}
		return;
	}

	// Stage 2: Player-origin unobstructed LOS and range validation on the X/Z gameplay plane.
	FVector AimPoint(CameraHit.ImpactPoint.X, PlaneY, CameraHit.ImpactPoint.Z);
	FVector OriginToAim = AimPoint - PlayerOrigin;
	OriginToAim.Y = 0.0f;
	const float AimDist = OriginToAim.Size();
	const FVector LOSDir = AimDist > KINDA_SMALL_NUMBER ? (OriginToAim / AimDist) : FVector(1.0f, 0.0f, 0.0f);

	FCollisionQueryParams LOSParams(SCENE_QUERY_STAT(ManipulationPlayerLOS), false, GetOwner());
	FHitResult LOSHit;
	const bool bLOSHit = World->LineTraceSingleByChannel(
		LOSHit,
		PlayerOrigin,
		AimPoint + (LOSDir * 2.0f),
		ECC_Visibility,
		LOSParams);

	if (bLOSHit && LOSHit.GetActor() != Candidate)
	{
		CurrentTargetBlock = Candidate;
		bHasValidDirectTarget = false;
		CurrentTargetRejection = EManipulationRejectionReason::BlockedLOS;
		LastLaserEndPoint = FVector(LOSHit.ImpactPoint.X, PlaneY, LOSHit.ImpactPoint.Z);
		LastTargetDistance = FVector::Dist(PlayerOrigin, LastLaserEndPoint);
	}
	else
	{
		const FVector ContactPoint = bLOSHit
			? FVector(LOSHit.ImpactPoint.X, PlaneY, LOSHit.ImpactPoint.Z)
			: AimPoint;
		const float DistToContact = FVector::Dist(PlayerOrigin, ContactPoint);
		LastTargetDistance = DistToContact;

		if (DistToContact <= DirectManipulationRange + KINDA_SMALL_NUMBER)
		{
			CurrentTargetBlock = Candidate;
			bHasValidDirectTarget = true;
			CurrentTargetRejection = EManipulationRejectionReason::None;
			LastLaserEndPoint = ContactPoint;
		}
		else
		{
			CurrentTargetBlock = Candidate;
			bHasValidDirectTarget = false;
			CurrentTargetRejection = EManipulationRejectionReason::OutOfRange;
			LastLaserEndPoint = PlayerOrigin + (LOSDir * DirectManipulationRange);
		}
	}

	UpdateLaserBeamVisual(PlayerOrigin, LastLaserEndPoint, true, bHasValidDirectTarget);
	RefreshPreviewState();

	if (PreviousTarget != CurrentTargetBlock.Get() || bPreviousValid != bHasValidDirectTarget)
	{
		if (bHasValidDirectTarget && !bPreviousValid && TargetLaserHumSound && HasBegunPlay() && !IsManipulationLocked())
		{
			const double Now = World->GetTimeSeconds();
			if (Now - LastLaserHumTime >= 1.25)
			{
				LastLaserHumTime = Now;
				if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
				{
					AudioSub->Play2DSound(this, TargetLaserHumSound, TEXT("LaserAcquire"), 0.22f, 1.0f, false);
				}
			}
		}
		OnTargetChanged.Broadcast(CurrentTargetBlock.Get(), bHasValidDirectTarget);
	}
}

bool UManipulationComponent::SelectProperty(EPuzzleProperty NewProperty)
{
	if (IsManipulationLocked())
	{
		LastFeedbackMessage = GetActiveLockFeedbackMessage();
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
		return false;
	}

	if (!JamPuzzleUtils::IsSelectableProperty(NewProperty))
	{
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::NonSelectableProperty,
			JamPuzzleUtils::GetRejectionDisplayText(EManipulationRejectionReason::NonSelectableProperty));
		return false;
	}

	if (!IsPropertySelectable(NewProperty))
	{
		LastFeedbackMessage = JamPuzzleUtils::GetRejectionDisplayText(EManipulationRejectionReason::PropertyUnavailable);
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::PropertyUnavailable, LastFeedbackMessage);
		return false;
	}

	if (SelectedProperty != NewProperty)
	{
		SelectedProperty = NewProperty;
		OnSelectedPropertyChanged.Broadcast(SelectedProperty);
	}

	RefreshPreviewState(true);
	return true;
}

bool UManipulationComponent::ConfirmManipulation()
{
	if (IsManipulationLocked())
	{
		LastFeedbackMessage = GetActiveLockFeedbackMessage();
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
		return false;
	}

	if (!bHasExplicitTargetingFrame || GFrameCounter > LastExplicitTargetingFrame + 1)
	{
		UpdateTargetingFromPlayerCursor();
	}

	APropertyBlock* Target = CurrentTargetBlock.Get();
	if (!IsValid(Target) || !Target->IsAlive())
	{
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::NoTarget,
			JamPuzzleUtils::GetRejectionDisplayText(EManipulationRejectionReason::NoTarget));
		return false;
	}

	if (!bHasValidDirectTarget)
	{
		OnManipulationFeedback.Broadcast(false, CurrentTargetRejection,
			JamPuzzleUtils::GetRejectionDisplayText(CurrentTargetRejection));
		if (CurrentTargetRejection == EManipulationRejectionReason::InsufficientPoints)
		{
			if (UJamRunSubsystem* RunSub = GetRunSubsystem())
			{
				RunSub->TriggerRoomFailure(
					ERoomFailureReason::OutOfManipulationPoints,
					FText::FromString(TEXT("Out of Resonance Energy! Retry this chamber or return to the previous chamber.")));
			}
		}
		return false;
	}

	UJamRunSubsystem* RunSub = GetRunSubsystem();
	if (!RunSub)
	{
		return false;
	}

	EManipulationRejectionReason Reason = EManipulationRejectionReason::None;
	int32 Cost = 0;
	if (!RunSub->CanChangeGroupProperty(Target->GetGroup(), SelectedProperty, Reason, Cost))
	{
		OnManipulationFeedback.Broadcast(false, Reason, JamPuzzleUtils::GetRejectionDisplayText(Reason));
		RefreshPreviewState(true);
		if (Reason == EManipulationRejectionReason::InsufficientPoints)
		{
			RunSub->TriggerRoomFailure(
				ERoomFailureReason::OutOfManipulationPoints,
				FText::FromString(TEXT("Out of Resonance Energy! Retry this chamber or return to the previous chamber.")));
		}
		return false;
	}

	const bool bApplied = RunSub->TryChangeGroupProperty(Target->GetGroup(), SelectedProperty);
	if (bApplied)
	{
		int32 UnlockedCount = 0;
		int32 LockedCount = 0;
		int32 IgnoredNewlyLocked = 0;
		if (const ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld()))
		{
			RoomMgr->EvaluateGroupImpactForProperty(Target->GetGroup(), SelectedProperty, UnlockedCount, LockedCount, IgnoredNewlyLocked);
		}
		if (LockedCount > 0)
		{
			LastFeedbackMessage = FString::Printf(TEXT("%s -> %s (-%d pt, %d unlocked, %d locked)"),
				*JamPuzzleUtils::GetGroupSymbolText(Target->GetGroup()),
				*JamPuzzleUtils::GetPropertyDisplayText(SelectedProperty),
				Cost,
				UnlockedCount,
				LockedCount);
		}
		else
		{
			LastFeedbackMessage = FString::Printf(TEXT("%s -> %s (-%d pt)"),
				*JamPuzzleUtils::GetGroupSymbolText(Target->GetGroup()),
				*JamPuzzleUtils::GetPropertyDisplayText(SelectedProperty),
				Cost);
		}
		OnManipulationFeedback.Broadcast(true, EManipulationRejectionReason::None, LastFeedbackMessage);
	}

	RefreshPreviewState(true);
	return bApplied;
}

bool UManipulationComponent::CanInteractWithTarget() const
{
	if (IsManipulationLocked())
	{
		return false;
	}

	if (HeldBlock.IsValid())
	{
		return true;
	}

	const APropertyBlock* Target = CurrentTargetBlock.Get();
	if (IsValid(Target) && Target->IsAlive() && bHasValidDirectTarget && Target->GetCurrentProperty() == EPuzzleProperty::Red)
	{
		return true;
	}

	return GetAdjacentGrabbableBlock() != nullptr;
}

bool UManipulationComponent::Interact()
{
	if (IsManipulationLocked())
	{
		LastFeedbackMessage = GetActiveLockFeedbackMessage();
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
		return false;
	}

	// E while holding always detaches cleanly regardless of cursor position.
	if (HeldBlock.IsValid())
	{
		ReleaseHeldBlock();
		return true;
	}

	if (!bHasExplicitTargetingFrame || GFrameCounter > LastExplicitTargetingFrame + 1)
	{
		UpdateTargetingFromPlayerCursor();
	}

	// Priority 1: Laser-targeted individual Red destruction (remains laser-ranged).
	APropertyBlock* Target = CurrentTargetBlock.Get();
	if (IsValid(Target) && Target->IsAlive() && bHasValidDirectTarget && Target->GetCurrentProperty() == EPuzzleProperty::Red)
	{
		const FName BrokenId = Target->GetBlockId();
		Target->DestroyInstance();
		LastFeedbackMessage = FString::Printf(TEXT("Destroyed %s (0 pt)"), *BrokenId.ToString());
		OnManipulationFeedback.Broadcast(true, EManipulationRejectionReason::None, LastFeedbackMessage);
		ClearTargetingState(true);
		UpdateTargetingFromPlayerCursor();
		return true;
	}

	// Priority 2: Physical side-contact Green grab (purely proximity-based, no laser aim required).
	if (APropertyBlock* AdjacentGreen = GetAdjacentGrabbableBlock())
	{
		return TryGrabBlock(AdjacentGreen);
	}

	// Provide clear contextual rejection feedback if player aimed laser at an out-of-contact Green block or invalid target.
	if (IsValid(Target) && Target->IsAlive())
	{
		if (Target->GetCurrentProperty() == EPuzzleProperty::Green)
		{
			const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
			const UCharacterMovementComponent* MoveComp = OwnerChar ? OwnerChar->GetCharacterMovement() : nullptr;
			if (!MoveComp || !MoveComp->IsMovingOnGround())
			{
				LastFeedbackMessage = TEXT("Stand on Solid Ground to Hold Block");
			}
			else if (Target->IsFallingUnderGravity() || !IsBlockSupportedOnPlatform(Target, Target->GetActorLocation()))
			{
				LastFeedbackMessage = TEXT("Block Must Rest on Ground or Stairs");
			}
			else if (MoveComp->CurrentFloor.HitResult.GetActor() == Target || DoesBlockOverlapPlayerCapsule(Target, Target->GetActorLocation()))
			{
				LastFeedbackMessage = TEXT("Step Beside Green Block to Grab");
			}
			else
			{
				LastFeedbackMessage = TEXT("Move Next to Green Block to Grab");
			}
			OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
			return false;
		}

		if (!bHasValidDirectTarget)
		{
			LastFeedbackMessage = JamPuzzleUtils::GetRejectionDisplayText(CurrentTargetRejection);
			OnManipulationFeedback.Broadcast(false, CurrentTargetRejection, LastFeedbackMessage);
			return false;
		}
	}

	LastFeedbackMessage = JamPuzzleUtils::GetRejectionDisplayText(
		IsValid(Target) && Target->IsAlive() ? EManipulationRejectionReason::InvalidForAction : EManipulationRejectionReason::NoTarget);
	OnManipulationFeedback.Broadcast(false,
		IsValid(Target) && Target->IsAlive() ? EManipulationRejectionReason::InvalidForAction : EManipulationRejectionReason::NoTarget,
		LastFeedbackMessage);
	return false;
}

bool UManipulationComponent::IsBlockInGrabContact(const APropertyBlock* Block, float* OutFaceGap, bool bAllowHeldSlack) const
{
	if (OutFaceGap)
	{
		*OutFaceGap = TNumericLimits<float>::Max();
	}
	const UWorld* World = GetWorld();
	if (!World || !IsValid(Block) || !Block->IsAlive() || !Block->CanGrab())
	{
		return false;
	}

	const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	const UCapsuleComponent* Capsule = OwnerChar ? OwnerChar->GetCapsuleComponent() : nullptr;
	const UCharacterMovementComponent* MoveComp = OwnerChar ? OwnerChar->GetCharacterMovement() : nullptr;
	if (!Capsule || !MoveComp || !MoveComp->IsMovingOnGround())
	{
		return false;
	}

	if (MoveComp->CurrentFloor.HitResult.GetActor() == Block)
	{
		return false;
	}

	if (Block->IsFallingUnderGravity() || !IsBlockSupportedOnPlatform(Block, Block->GetActorLocation()))
	{
		return false;
	}

	const FVector PlayerLoc = OwnerChar->GetActorLocation();
	const float CapRadius = Capsule->GetScaledCapsuleRadius();
	const float CapHalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FVector BlockLoc = Block->GetActorLocation();
	const FVector HalfExt = Block->GetBlockDimensions() * 0.5f;

	// Player must be standing beside the left or right face (never directly above/below the block center).
	const float CenterDeltaX = FMath::Abs(PlayerLoc.X - BlockLoc.X);
	const float SideThresholdX = HalfExt.X + CapRadius - 4.0f;
	if (CenterDeltaX < SideThresholdX)
	{
		return false;
	}

	const float AllowedGap = MaxGrabRadius + (bAllowHeldSlack ? 15.0f : 0.0f);
	const float FaceGapX = CenterDeltaX - (HalfExt.X + CapRadius);
	if (FaceGapX > AllowedGap)
	{
		return false;
	}

	// Vertical intervals must overlap so player is beside the block on the same working floor/stair elevation.
	const float PlayerBottomZ = PlayerLoc.Z - CapHalfHeight;
	const float PlayerTopZ = PlayerLoc.Z + CapHalfHeight;
	const float BlockBottomZ = BlockLoc.Z - HalfExt.Z;
	const float BlockTopZ = BlockLoc.Z + HalfExt.Z;
	const float OverlapMinZ = FMath::Max(PlayerBottomZ, BlockBottomZ);
	const float OverlapMaxZ = FMath::Min(PlayerTopZ, BlockTopZ);
	const float MinOverlapZ = bAllowHeldSlack ? 5.0f : 15.0f;
	if ((OverlapMaxZ - OverlapMinZ) < MinOverlapZ)
	{
		return false;
	}

	if (DoesBlockOverlapPlayerCapsule(Block, BlockLoc))
	{
		return false;
	}

	// Ensure no permanent wall separates the player capsule side from the block face.
	const float TraceZ = 0.5f * (OverlapMinZ + OverlapMaxZ);
	FCollisionQueryParams LOSParams(SCENE_QUERY_STAT(AdjacentGrabLOS), false, OwnerChar);
	LOSParams.AddIgnoredActor(Block);
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, FVector(PlayerLoc.X, PlaneY, TraceZ), FVector(BlockLoc.X, PlaneY, TraceZ), ECC_Visibility, LOSParams))
	{
		return false;
	}

	if (OutFaceGap)
	{
		*OutFaceGap = FMath::Max(0.0f, FaceGapX);
	}
	return true;
}

APropertyBlock* UManipulationComponent::GetAdjacentGrabbableBlock() const
{
	UWorld* World = GetWorld();
	if (!World || IsManipulationLocked())
	{
		return nullptr;
	}

	APropertyBlock* BestBlock = nullptr;
	float BestGap = TNumericLimits<float>::Max();
	const APropertyBlock* PreferredTarget = CurrentTargetBlock.Get();

	auto ConsiderBlock = [this, &BestBlock, &BestGap, PreferredTarget](APropertyBlock* Block)
	{
		float Gap = 0.0f;
		if (!IsBlockInGrabContact(Block, &Gap, false))
		{
			return;
		}
		if (!BestBlock || Gap < BestGap - 2.0f || (FMath::Abs(Gap - BestGap) <= 2.0f && Block == PreferredTarget))
		{
			BestBlock = Block;
			BestGap = Gap;
		}
	};

	if (ARoomManager* RoomMgr = ARoomManager::FindForWorld(World))
	{
		const EPuzzleGroup Groups[] = { EPuzzleGroup::X, EPuzzleGroup::Triangle, EPuzzleGroup::Circle };
		for (const EPuzzleGroup Group : Groups)
		{
			for (APropertyBlock* Block : RoomMgr->GetLivingBlocksForGroup(Group))
			{
				ConsiderBlock(Block);
			}
		}
	}
	else
	{
		for (TActorIterator<APropertyBlock> It(World); It; ++It)
		{
			ConsiderBlock(*It);
		}
	}

	return BestBlock;
}

bool UManipulationComponent::TryGrabBlock(APropertyBlock* Block)
{
	if (IsManipulationLocked() || !IsValid(Block) || !Block->IsAlive() || !Block->CanGrab() || HeldBlock.IsValid())
	{
		return false;
	}

	ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	const UCapsuleComponent* Capsule = OwnerChar ? OwnerChar->GetCapsuleComponent() : nullptr;
	const UCharacterMovementComponent* MoveComp = OwnerChar ? OwnerChar->GetCharacterMovement() : nullptr;
	if (!OwnerChar || !Capsule || !MoveComp || !MoveComp->IsMovingOnGround())
	{
		LastFeedbackMessage = TEXT("Stand on Solid Ground to Hold Block");
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
		return false;
	}

	if (MoveComp->CurrentFloor.HitResult.GetActor() == Block || DoesBlockOverlapPlayerCapsule(Block, Block->GetActorLocation()))
	{
		LastFeedbackMessage = TEXT("Step Clear Before Grabbing");
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
		return false;
	}

	if (Block->IsFallingUnderGravity() || !IsBlockSupportedOnPlatform(Block, Block->GetActorLocation()))
	{
		LastFeedbackMessage = TEXT("Block Must Rest on Ground or Stairs");
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
		return false;
	}

	float FaceGap = 0.0f;
	if (!IsBlockInGrabContact(Block, &FaceGap, false))
	{
		LastFeedbackMessage = TEXT("Move Next to Green Block to Grab");
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
		return false;
	}

	// Snap player flush to the block face (~GrabFlushPadding cm) and orient toward it for clean push/pull animations.
	const FVector OwnerLoc = OwnerChar->GetActorLocation();
	const FVector BlockLoc = Block->GetActorLocation();
	const float CapRadius = Capsule->GetScaledCapsuleRadius();
	const float HalfX = Block->GetBlockDimensions().X * 0.5f;
	const float SideSign = (OwnerLoc.X < BlockLoc.X) ? -1.0f : 1.0f;
	const float DesiredFlushX = BlockLoc.X + SideSign * (HalfX + CapRadius + GrabFlushPadding);
	const float SnapDeltaX = DesiredFlushX - OwnerLoc.X;

	if (FMath::Abs(SnapDeltaX) > 0.25f)
	{
		FVector SnappedLoc = OwnerLoc;
		if (StepPlayerHorizontallyWithStairs(OwnerLoc, SnapDeltaX, Block, SnappedLoc) &&
			IsPlayerSupportedAtLocation(SnappedLoc, Block, 45.0f))
		{
			const FVector OldLoc = OwnerChar->GetActorLocation();
			OwnerChar->SetActorLocation(SnappedLoc, false, nullptr, ETeleportType::TeleportPhysics);
			if (DoesBlockOverlapPlayerCapsule(Block, BlockLoc))
			{
				OwnerChar->SetActorLocation(OldLoc, false, nullptr, ETeleportType::TeleportPhysics);
			}
		}
	}

	const FRotator FacingRot = (SideSign < 0.0f) ? FRotator(0.0f, 0.0f, 0.0f) : FRotator(0.0f, 180.0f, 0.0f);
	OwnerChar->SetActorRotation(FacingRot, ETeleportType::TeleportPhysics);

	HeldBlock = Block;
	GrabTravelSpeed = 0.0f;
	bHoldingInWallStairwell = false;
	SlideSoundDistanceAccum = 0.0f;
	Block->SetHeldByPlayer(true);
	Block->OnBlockDestroyed.AddUniqueDynamic(this, &UManipulationComponent::HandleHeldBlockDestroyed);

	if (GreenGrabSound && HasBegunPlay())
	{
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
		{
			AudioSub->PlayWorldSound(this, GreenGrabSound, Block->GetActorLocation(), TEXT("GreenGrab"));
		}
	}

	LastFeedbackMessage = FString::Printf(TEXT("Holding %s — [A/D] Push/Pull (Stairs & Ledges) | [W/S] Wall Stairs | [E] Drop"), *Block->GetBlockId().ToString());
	OnHeldBlockChanged.Broadcast(Block);
	OnManipulationFeedback.Broadcast(true, EManipulationRejectionReason::None, LastFeedbackMessage);
	RefreshPreviewState(true);
	return true;
}

void UManipulationComponent::SetHoldingInWallStairwell(bool bInStairwell)
{
	bHoldingInWallStairwell = bInStairwell;
}

void UManipulationComponent::ReleaseHeldBlock()
{
	APropertyBlock* PrevHeld = HeldBlock.Get();
	if (!PrevHeld && !HeldBlock.IsStale())
	{
		bHoldingInWallStairwell = false;
		return;
	}

	bHoldingInWallStairwell = false;
	SlideSoundDistanceAccum = 0.0f;
	FVector ReleaseLoc = FVector::ZeroVector;
	const bool bPlayReleaseAudio = (PrevHeld != nullptr) && PrevHeld->IsAlive() && HasBegunPlay() && !bIsTearingDown;
	if (PrevHeld)
	{
		ReleaseLoc = PrevHeld->GetActorLocation();
		PrevHeld->OnBlockDestroyed.RemoveDynamic(this, &UManipulationComponent::HandleHeldBlockDestroyed);
		PrevHeld->SetCarriedInWallStairwell(false);
		PrevHeld->SetHeldByPlayer(false);
		LastFeedbackMessage = FString::Printf(TEXT("Released %s"), *PrevHeld->GetBlockId().ToString());
	}
	else
	{
		LastFeedbackMessage = TEXT("Released Block");
	}

	HeldBlock = nullptr;
	if (bPlayReleaseAudio && GreenReleaseSound)
	{
		const UJamRunSubsystem* RunSub = GetRunSubsystem();
		const bool bSuppressForLifecycle = RunSub && (RunSub->IsRoomCompleted() || RunSub->IsRoomFailed());
		if (!bSuppressForLifecycle)
		{
			if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
			{
				AudioSub->PlayWorldSound(this, GreenReleaseSound, ReleaseLoc, TEXT("GreenRelease"));
			}
		}
	}
	OnHeldBlockChanged.Broadcast(nullptr);
	OnManipulationFeedback.Broadcast(true, EManipulationRejectionReason::None, LastFeedbackMessage);
	RefreshPreviewState(true);
}

void UManipulationComponent::HandleHeldBlockDestroyed(APropertyBlock* DestroyedBlock)
{
	if (HeldBlock.Get() == DestroyedBlock)
	{
		ReleaseHeldBlock();
	}
}

bool UManipulationComponent::IsBlockSupportedOnPlatform(const APropertyBlock* Block, const FVector& CandidateLocation) const
{
	float ResolvedZ = CandidateLocation.Z;
	bool bTipOver = false;
	return ResolveBlockSurfaceZ(Block, CandidateLocation, 8.0f, 16.0f, ResolvedZ, bTipOver) && !bTipOver;
}

bool UManipulationComponent::ValidateHeldBlockStillReachable() const
{
	const APropertyBlock* Block = HeldBlock.Get();
	if (!IsValid(Block) || !Block->IsAlive() || !Block->CanGrab())
	{
		return false;
	}

	if (bHoldingInWallStairwell)
	{
		return true;
	}

	return IsBlockInGrabContact(Block, nullptr, true);
}

bool UManipulationComponent::DoesBlockOverlapPlayerCapsule(const APropertyBlock* Block, const FVector& CandidateLocation) const
{
	const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	UCapsuleComponent* Capsule = OwnerChar ? OwnerChar->GetCapsuleComponent() : nullptr;
	UBoxComponent* BodyBox = Block ? Block->GetBodyCollider() : nullptr;
	if (!Capsule || !BodyBox)
	{
		return false;
	}

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GrabOverlapPlayer), false);
	return Capsule->ComponentOverlapComponent(BodyBox, CandidateLocation, Block->GetActorQuat(), Params);
}

bool UManipulationComponent::IsPlayerSupportedAtLocation(const FVector& CandidatePlayerLoc, const APropertyBlock* IgnoredBlock, float MaxDropDistance) const
{
	const UWorld* World = GetWorld();
	const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	const UCapsuleComponent* Capsule = OwnerChar ? OwnerChar->GetCapsuleComponent() : nullptr;
	if (!World || !Capsule)
	{
		return false;
	}

	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const float BottomZ = CandidatePlayerLoc.Z - HalfHeight;
	const FVector Start(CandidatePlayerLoc.X, PlaneY, BottomZ + 8.0f);
	const FVector End(CandidatePlayerLoc.X, PlaneY, BottomZ - FMath::Max(16.0f, MaxDropDistance));

	FCollisionQueryParams Params(SCENE_QUERY_STAT(PushPullPlayerFloorCheck), false, OwnerChar);
	if (IgnoredBlock)
	{
		Params.AddIgnoredActor(IgnoredBlock);
	}

	TArray<FHitResult> Hits;
	World->LineTraceMultiByChannel(Hits, Start, End, ECC_Pawn, Params);
	for (const FHitResult& H : Hits)
	{
		if (!H.bBlockingHit || H.ImpactNormal.Z <= 0.5f)
		{
			continue;
		}
		const UPrimitiveComponent* Comp = H.GetComponent();
		if (Comp && !Comp->ComponentHasTag(UJamCharacterMovementComponent::NonBlueBodyTag))
		{
			return true;
		}
	}
	return false;
}

bool UManipulationComponent::ResolveBlockSurfaceZ(const APropertyBlock* Block, const FVector& CandidateLocation, float MaxStepUp, float MaxStepDown, float& OutResolvedCenterZ, bool& OutShouldTipOverEdge) const
{
	OutResolvedCenterZ = CandidateLocation.Z;
	OutShouldTipOverEdge = false;

	const UWorld* World = GetWorld();
	if (!World || !IsValid(Block))
	{
		return false;
	}

	const FVector Dims = Block->GetBlockDimensions();
	const float HalfX = Dims.X * 0.5f;
	const float HalfY = Dims.Y * 0.5f;
	const float HalfZ = Dims.Z * 0.5f;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(ResolveBlockSurfaceZ), false, Block);
	if (const AActor* Owner = GetOwner())
	{
		Params.AddIgnoredActor(Owner);
	}

	const FVector SweepExt(FMath::Max(4.0f, HalfX - 1.5f), FMath::Max(4.0f, HalfY - 2.0f), FMath::Max(4.0f, HalfZ - 0.5f));
	const FVector Start(CandidateLocation.X, PlaneY, CandidateLocation.Z + MaxStepUp);
	const FVector End(CandidateLocation.X, PlaneY, CandidateLocation.Z - MaxStepDown);

	TArray<FHitResult> Hits;
	World->SweepMultiByChannel(Hits, Start, End, Block->GetActorQuat(), ECC_WorldStatic, FCollisionShape::MakeBox(SweepExt), Params);

	float BestTime = 2.0f;
	FHitResult BestHit;
	for (const FHitResult& Hit : Hits)
	{
		if (!Hit.bBlockingHit || Hit.bStartPenetrating || Hit.ImpactNormal.Z <= 0.5f)
		{
			continue;
		}
		const UPrimitiveComponent* HitComp = Hit.GetComponent();
		if (HitComp && HitComp->ComponentHasTag(UJamCharacterMovementComponent::NonBlueBodyTag))
		{
			continue;
		}
		if (Hit.Time < BestTime)
		{
			BestTime = Hit.Time;
			BestHit = Hit;
		}
	}

	if (BestTime > 1.0f)
	{
		OutShouldTipOverEdge = true;
		return false;
	}

	OutResolvedCenterZ = BestHit.Location.Z + 0.5f;
	const float ResolvedBottomZ = OutResolvedCenterZ - HalfZ;

	// Determine whether the cube's center core still rests over ground/stairs or both feet bridge a gap.
	auto HasSurfaceAtX = [&](float TestX, float MaxDownDist) -> bool
	{
		const FVector LineStart(TestX, PlaneY, ResolvedBottomZ + 8.0f);
		const FVector LineEnd(TestX, PlaneY, ResolvedBottomZ - MaxDownDist);
		TArray<FHitResult> LineHits;
		World->LineTraceMultiByChannel(LineHits, LineStart, LineEnd, ECC_WorldStatic, Params);
		for (const FHitResult& H : LineHits)
		{
			if (!H.bBlockingHit || H.ImpactNormal.Z <= 0.5f)
			{
				continue;
			}
			const UPrimitiveComponent* HitComp = H.GetComponent();
			if (!HitComp || !HitComp->ComponentHasTag(UJamCharacterMovementComponent::NonBlueBodyTag))
			{
				return true;
			}
		}
		return false;
	};

	const float CoreHalf = FMath::Min(10.0f, HalfX * 0.25f);
	const bool bCenterSupported =
		HasSurfaceAtX(CandidateLocation.X, 32.0f) ||
		HasSurfaceAtX(CandidateLocation.X - CoreHalf, 32.0f) ||
		HasSurfaceAtX(CandidateLocation.X + CoreHalf, 32.0f);

	const float FootInset = FMath::Min(6.0f, FMath::Max(1.0f, HalfX - 2.0f));
	const bool bBothFeet =
		HasSurfaceAtX(CandidateLocation.X - (HalfX - FootInset), 12.0f) &&
		HasSurfaceAtX(CandidateLocation.X + (HalfX - FootInset), 12.0f);

	OutShouldTipOverEdge = (!bCenterSupported && !bBothFeet);
	return true;
}

bool UManipulationComponent::StepPlayerHorizontallyWithStairs(const FVector& StartPos, float StepX, const APropertyBlock* IgnoredBlock, FVector& OutNextPos) const
{
	OutNextPos = StartPos;
	UWorld* World = GetWorld();
	const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	const UCapsuleComponent* Capsule = OwnerChar ? OwnerChar->GetCapsuleComponent() : nullptr;
	if (!World || !Capsule || FMath::IsNearlyZero(StepX))
	{
		return false;
	}

	const float FlatFrac = ComputeMaxHorizontalStepFractionForPlayer(StartPos, StepX, IgnoredBlock);
	const float StepUpHeight = 36.0f;

	float Radius = 0.0f;
	float HalfHeight = 0.0f;
	Capsule->GetScaledCapsuleSize(Radius, HalfHeight);
	const FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(Radius, FMath::Max(Radius + 1.0f, HalfHeight - 1.5f));
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PushPullPlayerStairSweep), false, OwnerChar);
	if (IgnoredBlock)
	{
		Params.AddIgnoredActor(IgnoredBlock);
	}

	FVector CandidatePos = StartPos + FVector(StepX * FlatFrac, 0.0f, 0.0f);
	bool bTriedStepUp = false;

	if (FlatFrac < 0.99f)
	{
		// Check if an upward staircase ramp or low step <= StepUpHeight clears the obstruction.
		const FVector RaisedPos = StartPos + FVector(0.0f, 0.0f, StepUpHeight);
		TArray<FHitResult> UpHits;
		World->SweepMultiByChannel(UpHits, StartPos, RaisedPos, FQuat::Identity, ECC_Pawn, CapsuleShape, Params);
		bool bHeadClear = true;
		for (const FHitResult& H : UpHits)
		{
			if (H.bBlockingHit && H.ImpactNormal.Z < -0.25f)
			{
				bHeadClear = false;
				break;
			}
		}

		if (bHeadClear)
		{
			const float RaisedFrac = ComputeMaxHorizontalStepFractionForPlayer(RaisedPos, StepX, IgnoredBlock);
			if (RaisedFrac > FlatFrac + 0.05f)
			{
				CandidatePos = RaisedPos + FVector(StepX * RaisedFrac, 0.0f, 0.0f);
				bTriedStepUp = true;
			}
		}
	}

	if (!bTriedStepUp && FlatFrac <= 0.005f)
	{
		return false;
	}

	// Settle vertically onto floor or staircase ramp below CandidatePos.
	const FVector DownStart = CandidatePos + FVector(0.0f, 0.0f, bTriedStepUp ? 0.0f : 6.0f);
	const FVector DownEnd = CandidatePos - FVector(0.0f, 0.0f, bTriedStepUp ? (StepUpHeight + 6.0f) : 42.0f);
	TArray<FHitResult> DownHits;
	World->SweepMultiByChannel(DownHits, DownStart, DownEnd, FQuat::Identity, ECC_Pawn, CapsuleShape, Params);

	float BestTime = 2.0f;
	FHitResult BestHit;
	for (const FHitResult& H : DownHits)
	{
		if (!H.bBlockingHit || H.bStartPenetrating || H.ImpactNormal.Z <= 0.65f)
		{
			continue;
		}
		const UPrimitiveComponent* Comp = H.GetComponent();
		if (Comp && Comp->ComponentHasTag(UJamCharacterMovementComponent::NonBlueBodyTag))
		{
			continue;
		}
		if (H.Time < BestTime)
		{
			BestTime = H.Time;
			BestHit = H;
		}
	}

	if (BestTime <= 1.0f)
	{
		const float DeltaZ = BestHit.Location.Z - StartPos.Z;
		if (bTriedStepUp && (DeltaZ < -2.0f || DeltaZ > StepUpHeight + 1.0f))
		{
			return false;
		}
		OutNextPos = FVector(CandidatePos.X, PlaneY, BestHit.Location.Z + 1.5f);
		return true;
	}

	if (!bTriedStepUp)
	{
		OutNextPos = CandidatePos;
		return true;
	}
	return false;
}

bool UManipulationComponent::StepBlockHorizontallyWithStairs(const APropertyBlock* Block, const FVector& StartPos, float StepX, FVector& OutNextPos, const TArray<const AActor*>* AdditionalIgnored) const
{
	OutNextPos = StartPos;
	UWorld* World = GetWorld();
	if (!World || !IsValid(Block) || FMath::IsNearlyZero(StepX))
	{
		return false;
	}

	const float FlatFrac = ComputeMaxHorizontalStepFractionForBlock(StartPos, StepX, Block, AdditionalIgnored);
	const float StepUpHeight = 36.0f;

	const FVector HalfExt = Block->GetBlockDimensions() * 0.5f;
	const FVector BoxShapeExt(HalfExt.X, FMath::Max(2.0f, HalfExt.Y - 1.5f), FMath::Max(2.0f, HalfExt.Z - 2.0f));
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PushPullBlockStairSweep), false, Block);
	if (const AActor* Owner = GetOwner())
	{
		Params.AddIgnoredActor(Owner);
	}
	if (AdditionalIgnored)
	{
		for (const AActor* Ign : *AdditionalIgnored)
		{
			if (IsValid(Ign))
			{
				Params.AddIgnoredActor(Ign);
			}
		}
	}

	FVector CandidatePos = StartPos + FVector(StepX * FlatFrac, 0.0f, 0.0f);
	bool bTriedStepUp = false;

	if (FlatFrac < 0.99f)
	{
		const FVector RaisedPos = StartPos + FVector(0.0f, 0.0f, StepUpHeight);
		TArray<FHitResult> UpHits;
		World->SweepMultiByChannel(UpHits, StartPos, RaisedPos, Block->GetActorQuat(), ECC_WorldDynamic, FCollisionShape::MakeBox(BoxShapeExt), Params);
		bool bTopClear = true;
		for (const FHitResult& H : UpHits)
		{
			if (H.bBlockingHit && H.ImpactNormal.Z < -0.25f)
			{
				bTopClear = false;
				break;
			}
		}

		if (bTopClear)
		{
			const float RaisedFrac = ComputeMaxHorizontalStepFractionForBlock(RaisedPos, StepX, Block, AdditionalIgnored);
			if (RaisedFrac > FlatFrac + 0.05f)
			{
				CandidatePos = RaisedPos + FVector(StepX * RaisedFrac, 0.0f, 0.0f);
				bTriedStepUp = true;
			}
		}
	}

	if (!bTriedStepUp && FlatFrac <= 0.005f)
	{
		return false;
	}

	float ResolvedZ = CandidatePos.Z;
	bool bTipOver = false;
	const bool bHasSurface = ResolveBlockSurfaceZ(Block, CandidatePos, bTriedStepUp ? 2.0f : 6.0f, bTriedStepUp ? (StepUpHeight + 6.0f) : 34.0f, ResolvedZ, bTipOver);
	if (bHasSurface)
	{
		if (bTriedStepUp && (ResolvedZ - StartPos.Z > StepUpHeight + 1.0f || bTipOver))
		{
			return false;
		}
		OutNextPos = FVector(CandidatePos.X, PlaneY, ResolvedZ);
		return true;
	}

	if (!bTriedStepUp)
	{
		OutNextPos = FVector(CandidatePos.X, PlaneY, StartPos.Z);
		return true;
	}
	return false;
}

float UManipulationComponent::ComputeMaxHorizontalStepFractionForPlayer(const FVector& PlayerPos, float StepX, const APropertyBlock* IgnoredBlock) const
{
	UWorld* World = GetWorld();
	const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	const UCapsuleComponent* Capsule = OwnerChar ? OwnerChar->GetCapsuleComponent() : nullptr;
	if (!World || !Capsule || FMath::IsNearlyZero(StepX))
	{
		return 1.0f;
	}

	const float Radius = Capsule->GetScaledCapsuleRadius();
	const float HalfHeight = Capsule->GetScaledCapsuleHalfHeight();
	const FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(Radius, FMath::Max(Radius + 1.0f, HalfHeight - 1.5f));
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PushPullPlayerSweep), false, OwnerChar);
	if (IgnoredBlock)
	{
		Params.AddIgnoredActor(IgnoredBlock);
	}

	const FVector Delta(StepX, 0.0f, 0.0f);
	const FVector DeltaNorm = Delta.GetSafeNormal();
	TArray<FHitResult> Hits;
	World->SweepMultiByChannel(Hits, PlayerPos, PlayerPos + Delta, FQuat::Identity, ECC_Pawn, CapsuleShape, Params);

	float MinTime = 1.0f;
	for (const FHitResult& H : Hits)
	{
		if (!H.bBlockingHit)
		{
			continue;
		}
		if (H.bStartPenetrating && FVector::DotProduct(DeltaNorm, H.ImpactNormal) >= -0.02f)
		{
			continue;
		}
		if (H.bStartPenetrating)
		{
			return 0.0f;
		}
		MinTime = FMath::Min(MinTime, FMath::Max(0.0f, H.Time - (0.1f / FMath::Max(FMath::Abs(StepX), 1.0f))));
	}
	return MinTime;
}

float UManipulationComponent::ComputeMaxHorizontalStepFractionForBlock(const FVector& BlockPos, float StepX, const APropertyBlock* Block, const TArray<const AActor*>* AdditionalIgnored) const
{
	UWorld* World = GetWorld();
	if (!World || !Block || FMath::IsNearlyZero(StepX))
	{
		return 1.0f;
	}

	const FVector FullHalfExtents = Block->GetBlockDimensions() * 0.5f;
	FVector SweepExtent = FullHalfExtents;
	SweepExtent.Y = FMath::Max(2.0f, FullHalfExtents.Y - 1.0f);
	SweepExtent.Z = FMath::Max(2.0f, FullHalfExtents.Z - 2.0f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(PushPullBlockSweep), false, Block);
	if (const AActor* Owner = GetOwner())
	{
		Params.AddIgnoredActor(Owner);
	}
	if (AdditionalIgnored)
	{
		for (const AActor* Ign : *AdditionalIgnored)
		{
			if (IsValid(Ign))
			{
				Params.AddIgnoredActor(Ign);
			}
		}
	}

	const FVector Delta(StepX, 0.0f, 0.0f);
	const FVector DeltaNorm = Delta.GetSafeNormal();
	TArray<FHitResult> Hits;
	World->SweepMultiByChannel(Hits, BlockPos, BlockPos + Delta, Block->GetActorQuat(), ECC_WorldDynamic, FCollisionShape::MakeBox(SweepExtent), Params);

	float MinTime = 1.0f;
	for (const FHitResult& H : Hits)
	{
		if (!H.bBlockingHit)
		{
			continue;
		}
		if (H.bStartPenetrating && FVector::DotProduct(DeltaNorm, H.ImpactNormal) >= -0.02f)
		{
			continue;
		}
		if (H.bStartPenetrating)
		{
			return 0.0f;
		}
		MinTime = FMath::Min(MinTime, FMath::Max(0.0f, H.Time - (0.1f / FMath::Max(FMath::Abs(StepX), 1.0f))));
	}
	return MinTime;
}

bool UManipulationComponent::MoveAttachedBlockAndPlayerHorizontally(float AxisInput, float DeltaSeconds)
{
	if (IsManipulationLocked() || FMath::IsNearlyZero(AxisInput) || DeltaSeconds <= 0.0f)
	{
		return false;
	}

	const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* MoveComp = OwnerChar ? OwnerChar->GetCharacterMovement() : nullptr;
	if (!MoveComp)
	{
		return false;
	}

	const float Speed = MoveComp->MaxWalkSpeed * PushPullSpeedScale;
	const float DesiredDeltaX = FMath::Clamp(AxisInput, -1.0f, 1.0f) * Speed * DeltaSeconds;
	// Sample only the collision-approved displacement. Snaps, retries and other
	// teleports outside this move never enter the animation or step cadence.
	const double BeforeX = OwnerChar->GetActorLocation().X;
	const bool bMoved = MovePlayerAndHeldBlockByDeltaX(DesiredDeltaX);
	const double Travel = OwnerChar->GetActorLocation().X - BeforeX;
	GrabTravelFrame = GFrameCounter;
	GrabTravelSpeed = bMoved && DeltaSeconds > SMALL_NUMBER && FMath::Abs(Travel) <= FMath::Abs(DesiredDeltaX) + 0.1f
		? static_cast<float>(Travel / DeltaSeconds) : 0.0f;
	return bMoved;
}

void UManipulationComponent::GetAllGreenBlockCandidates(TArray<APropertyBlock*>& OutBlocks) const
{
	OutBlocks.Reset();
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (ARoomManager* RoomMgr = ARoomManager::FindForWorld(World))
	{
		const EPuzzleGroup Groups[] = { EPuzzleGroup::X, EPuzzleGroup::Triangle, EPuzzleGroup::Circle };
		for (const EPuzzleGroup Group : Groups)
		{
			for (APropertyBlock* Cand : RoomMgr->GetLivingBlocksForGroup(Group))
			{
				if (IsValid(Cand) && Cand->IsAlive() && Cand->CanGrab() && !Cand->IsFallingUnderGravity())
				{
					OutBlocks.AddUnique(Cand);
				}
			}
		}
	}
	else
	{
		for (TActorIterator<APropertyBlock> It(World); It; ++It)
		{
			APropertyBlock* Cand = *It;
			if (IsValid(Cand) && Cand->IsAlive() && Cand->CanGrab() && !Cand->IsFallingUnderGravity())
			{
				OutBlocks.AddUnique(Cand);
			}
		}
	}
}

void UManipulationComponent::CollectPushedGreenChain(
	APropertyBlock* RootBlock,
	float StepX,
	const TMap<APropertyBlock*, FVector>& WorkingPositions,
	const TSet<APropertyBlock*>& ExcludedBlocks,
	TArray<APropertyBlock*>& OutChain) const
{
	OutChain.Reset();
	UWorld* World = GetWorld();
	if (!World || !IsValid(RootBlock) || FMath::IsNearlyZero(StepX))
	{
		return;
	}

	OutChain.Add(RootBlock);

	TArray<APropertyBlock*> GreenCandidates;
	GetAllGreenBlockCandidates(GreenCandidates);

	const float DirSign = (StepX >= 0.0f) ? 1.0f : -1.0f;
	const float SweepDist = FMath::Max(FMath::Abs(StepX) + 2.0f, 6.0f);

	for (int32 Iter = 0; Iter < 16; ++Iter)
	{
		APropertyBlock* FrontBlock = OutChain.Last();
		const FVector FrontPos = WorkingPositions.Contains(FrontBlock) ? WorkingPositions[FrontBlock] : FrontBlock->GetActorLocation();
		const FVector FrontHalf = FrontBlock->GetBlockDimensions() * 0.5f;

		FVector SweepExt = FrontHalf;
		SweepExt.Y = FMath::Max(2.0f, FrontHalf.Y - 1.5f);
		SweepExt.Z = FMath::Max(2.0f, FrontHalf.Z - 3.0f);

		FCollisionQueryParams Params(SCENE_QUERY_STAT(GreenPushChainSweep), false);
		if (const AActor* Owner = GetOwner())
		{
			Params.AddIgnoredActor(Owner);
		}
		for (APropertyBlock* ChainMem : OutChain)
		{
			Params.AddIgnoredActor(ChainMem);
		}

		const FVector Delta(DirSign * SweepDist, 0.0f, 0.0f);
		const FVector DeltaNorm(DirSign, 0.0f, 0.0f);
		TArray<FHitResult> Hits;
		World->SweepMultiByChannel(Hits, FrontPos, FrontPos + Delta, FrontBlock->GetActorQuat(), ECC_WorldDynamic, FCollisionShape::MakeBox(SweepExt), Params);

		float BestTime = 2.0f;
		AActor* ClosestBlocker = nullptr;
		for (const FHitResult& H : Hits)
		{
			if (!H.bBlockingHit)
			{
				continue;
			}
			if (H.bStartPenetrating && FVector::DotProduct(DeltaNorm, H.ImpactNormal) >= -0.02f)
			{
				continue;
			}
			if (H.Time < BestTime)
			{
				BestTime = H.Time;
				ClosestBlocker = H.GetActor();
			}
		}

		// Also check un-teleported WorkingPositions of other Green blocks that moved in an earlier substep.
		APropertyBlock* DirectNextGreen = Cast<APropertyBlock>(ClosestBlocker);
		if (DirectNextGreen &&
			!ExcludedBlocks.Contains(DirectNextGreen) &&
			!OutChain.Contains(DirectNextGreen) &&
			DirectNextGreen->IsAlive() &&
			DirectNextGreen->CanGrab() &&
			!DirectNextGreen->IsFallingUnderGravity())
		{
			const FVector NextPos = WorkingPositions.Contains(DirectNextGreen) ? WorkingPositions[DirectNextGreen] : DirectNextGreen->GetActorLocation();
			const FVector NextHalf = DirectNextGreen->GetBlockDimensions() * 0.5f;
			const float OverlapZ = FMath::Min(FrontPos.Z + FrontHalf.Z, NextPos.Z + NextHalf.Z) - FMath::Max(FrontPos.Z - FrontHalf.Z, NextPos.Z - NextHalf.Z);
			if (OverlapZ >= 8.0f && (NextPos.X - FrontPos.X) * DirSign > 4.0f)
			{
				OutChain.Add(DirectNextGreen);
				continue;
			}
		}

		// Fallback proximity check against working positions of moved Green blocks (in case world transform lags substep).
		if (!ClosestBlocker)
		{
			APropertyBlock* ClosestMovedGreen = nullptr;
			float ClosestGap = SweepDist;
			for (APropertyBlock* Cand : GreenCandidates)
			{
				if (OutChain.Contains(Cand) || ExcludedBlocks.Contains(Cand))
				{
					continue;
				}
				const FVector CandPos = WorkingPositions.Contains(Cand) ? WorkingPositions[Cand] : Cand->GetActorLocation();
				const FVector CandHalf = Cand->GetBlockDimensions() * 0.5f;
				const float OverlapZ = FMath::Min(FrontPos.Z + FrontHalf.Z, CandPos.Z + CandHalf.Z) - FMath::Max(FrontPos.Z - FrontHalf.Z, CandPos.Z - CandHalf.Z);
				if (OverlapZ < 8.0f)
				{
					continue;
				}
				const float FaceGap = (DirSign > 0.0f)
					? ((CandPos.X - CandHalf.X) - (FrontPos.X + FrontHalf.X))
					: ((FrontPos.X - FrontHalf.X) - (CandPos.X + CandHalf.X));
				if (FaceGap >= -2.5f && FaceGap <= ClosestGap)
				{
					ClosestGap = FaceGap;
					ClosestMovedGreen = Cand;
				}
			}
			if (ClosestMovedGreen)
			{
				OutChain.Add(ClosestMovedGreen);
				continue;
			}
		}

		break;
	}
}

void UManipulationComponent::CollectStackedGreenRiders(
	const TArray<APropertyBlock*>& BaseBlocks,
	const TMap<APropertyBlock*, FVector>& WorkingPositions,
	TArray<APropertyBlock*>& OutRiders) const
{
	OutRiders.Reset();
	if (BaseBlocks.Num() == 0)
	{
		return;
	}

	TArray<APropertyBlock*> GreenCandidates;
	GetAllGreenBlockCandidates(GreenCandidates);

	TArray<APropertyBlock*> SupportPool = BaseBlocks;
	for (int32 Layer = 0; Layer < 8; ++Layer)
	{
		bool bAddedInLayer = false;
		for (APropertyBlock* Cand : GreenCandidates)
		{
			if (SupportPool.Contains(Cand) || OutRiders.Contains(Cand))
			{
				continue;
			}
			const FVector CandPos = WorkingPositions.Contains(Cand) ? WorkingPositions[Cand] : Cand->GetActorLocation();
			const FVector CandHalf = Cand->GetBlockDimensions() * 0.5f;
			const float CandBotZ = CandPos.Z - CandHalf.Z;

			for (APropertyBlock* Base : SupportPool)
			{
				const FVector BasePos = WorkingPositions.Contains(Base) ? WorkingPositions[Base] : Base->GetActorLocation();
				const FVector BaseHalf = Base->GetBlockDimensions() * 0.5f;
				const float BaseTopZ = BasePos.Z + BaseHalf.Z;
				const float OverlapX = FMath::Min(CandPos.X + CandHalf.X, BasePos.X + BaseHalf.X) - FMath::Max(CandPos.X - CandHalf.X, BasePos.X - BaseHalf.X);
				if (OverlapX >= 10.0f && FMath::Abs(CandBotZ - BaseTopZ) <= 8.0f)
				{
					OutRiders.Add(Cand);
					bAddedInLayer = true;
					break;
				}
			}
		}
		if (!bAddedInLayer)
		{
			break;
		}
		SupportPool.Append(OutRiders);
	}
}

bool UManipulationComponent::MovePlayerAndHeldBlockByDeltaX(float DesiredDeltaX)
{
	if (IsManipulationLocked())
	{
		return false;
	}

	APropertyBlock* Block = HeldBlock.Get();
	AActor* Owner = GetOwner();
	if (!IsValid(Block) || !Block->IsAlive() || !Block->CanGrab() || !Owner)
	{
		ReleaseHeldBlock();
		return false;
	}

	if (!ValidateHeldBlockStillReachable())
	{
		ReleaseHeldBlock();
		return false;
	}

	if (FMath::IsNearlyZero(DesiredDeltaX, 0.005f))
	{
		return false;
	}

	if (DoesBlockOverlapPlayerCapsule(Block, Block->GetActorLocation()))
	{
		ReleaseHeldBlock();
		return false;
	}

	TSet<APropertyBlock*> LedgeDroppedChainBlocks;
	TSet<APropertyBlock*> MovedBlocksThisCall;
	MovedBlocksThisCall.Add(Block);

	const float AbsDelta = FMath::Abs(DesiredDeltaX);
	const int32 NumSteps = FMath::Clamp(FMath::CeilToInt(AbsDelta / 15.0f), 1, 32);
	const float StepX = DesiredDeltaX / static_cast<float>(NumSteps);

	const float InitialHeldBlockX = Block->GetActorLocation().X;
	bool bMovedAny = false;
	bool bDroppedOverLedge = false;

	for (int32 Step = 0; Step < NumSteps; ++Step)
	{
		FVector WorkingPlayerPos = Owner->GetActorLocation();
		WorkingPlayerPos.Y = PlaneY;

		TMap<APropertyBlock*, FVector> LivePositions;
		{
			FVector InitPos = Block->GetActorLocation();
			InitPos.Y = PlaneY;
			LivePositions.Add(Block, InitPos);
		}

		TArray<APropertyBlock*> PushChain;
		CollectPushedGreenChain(Block, StepX, LivePositions, LedgeDroppedChainBlocks, PushChain);
		if (PushChain.Num() == 0)
		{
			break;
		}

		TArray<APropertyBlock*> StackedRiders;
		CollectStackedGreenRiders(PushChain, LivePositions, StackedRiders);

		TArray<const AActor*> IgnoredForChain;
		IgnoredForChain.Reserve(PushChain.Num() + StackedRiders.Num());
		for (APropertyBlock* ChainBlock : PushChain)
		{
			IgnoredForChain.Add(ChainBlock);
			MovedBlocksThisCall.Add(ChainBlock);
		}
		for (APropertyBlock* Rider : StackedRiders)
		{
			IgnoredForChain.Add(Rider);
			MovedBlocksThisCall.Add(Rider);
		}

		FVector CandidatePlayer = WorkingPlayerPos;
		const bool bPlayerOk = StepPlayerHorizontallyWithStairs(WorkingPlayerPos, StepX, Block, CandidatePlayer);

		TArray<FVector> CandidateChainPos;
		CandidateChainPos.SetNum(PushChain.Num());
		float MinAbsX = bPlayerOk ? FMath::Abs(CandidatePlayer.X - WorkingPlayerPos.X) : 0.0f;
		bool bAllBlocksOk = bPlayerOk;

		for (int32 idx = 0; idx < PushChain.Num(); ++idx)
		{
			APropertyBlock* ChainBlock = PushChain[idx];
			FVector StartBlockPos = ChainBlock->GetActorLocation();
			StartBlockPos.Y = PlaneY;
			const bool bBlockOk = StepBlockHorizontallyWithStairs(ChainBlock, StartBlockPos, StepX, CandidateChainPos[idx], &IgnoredForChain);
			if (!bBlockOk)
			{
				bAllBlocksOk = false;
				MinAbsX = 0.0f;
				break;
			}
			MinAbsX = FMath::Min(MinAbsX, FMath::Abs(CandidateChainPos[idx].X - StartBlockPos.X));
		}

		if (!bAllBlocksOk || MinAbsX <= 0.005f)
		{
			break;
		}

		const float SignedDeltaX = (StepX >= 0.0f ? 1.0f : -1.0f) * MinAbsX;

		if (FMath::Abs(CandidatePlayer.X - WorkingPlayerPos.X) > MinAbsX + 0.01f)
		{
			StepPlayerHorizontallyWithStairs(WorkingPlayerPos, SignedDeltaX, Block, CandidatePlayer);
		}
		for (int32 idx = 0; idx < PushChain.Num(); ++idx)
		{
			FVector StartBlockPos = PushChain[idx]->GetActorLocation();
			StartBlockPos.Y = PlaneY;
			if (FMath::Abs(CandidateChainPos[idx].X - StartBlockPos.X) > MinAbsX + 0.01f)
			{
				StepBlockHorizontallyWithStairs(PushChain[idx], StartBlockPos, SignedDeltaX, CandidateChainPos[idx], &IgnoredForChain);
			}
		}

		// Prevent pulling player backward off a cliff edge while attached.
		const bool bPlayerSupported = IsPlayerSupportedAtLocation(CandidatePlayer, Block, 45.0f);
		float DummyResolvedZ = CandidateChainPos[0].Z;
		bool bHeldShouldTipOff = false;
		const bool bHeldHasSurface = ResolveBlockSurfaceZ(Block, CandidateChainPos[0], 8.0f, 34.0f, DummyResolvedZ, bHeldShouldTipOff);

		if (!bHeldHasSurface || bHeldShouldTipOff)
		{
			// Held block pushed over an upper platform ledge: let held block tip forward & drop under gravity while player stays safe!
			if (bPlayerSupported && FMath::Abs(CandidateChainPos[0].X - Block->GetActorLocation().X) > 0.01f)
			{
				Block->SetActorLocation(CandidateChainPos[0], false, nullptr, ETeleportType::TeleportPhysics);
				bMovedAny = true;
			}
			bDroppedOverLedge = true;
			break;
		}

		if (!bPlayerSupported)
		{
			float Low = 0.0f;
			float High = 1.0f;
			for (int32 Iter = 0; Iter < 7; ++Iter)
			{
				const float Mid = 0.5f * (Low + High);
				FVector TestPlayer = WorkingPlayerPos;
				if (StepPlayerHorizontallyWithStairs(WorkingPlayerPos, SignedDeltaX * Mid, Block, TestPlayer) &&
					IsPlayerSupportedAtLocation(TestPlayer, Block, 45.0f))
				{
					Low = Mid;
				}
				else
				{
					High = Mid;
				}
			}
			if (Low <= 0.01f)
			{
				break;
			}
			const float ClampedDeltaX = SignedDeltaX * Low;
			StepPlayerHorizontallyWithStairs(WorkingPlayerPos, ClampedDeltaX, Block, CandidatePlayer);
			for (int32 idx = 0; idx < PushChain.Num(); ++idx)
			{
				FVector StartBlockPos = PushChain[idx]->GetActorLocation();
				StartBlockPos.Y = PlaneY;
				StepBlockHorizontallyWithStairs(PushChain[idx], StartBlockPos, ClampedDeltaX, CandidateChainPos[idx], &IgnoredForChain);
			}
		}

		// Maintain safe separation so held cube does not overlap capsule on steep transitions.
		const FVector RelativeBlockAtOwnerOrigin = Owner->GetActorLocation() + (CandidateChainPos[0] - CandidatePlayer);
		if (DoesBlockOverlapPlayerCapsule(Block, RelativeBlockAtOwnerOrigin))
		{
			break;
		}

		// Check if any pushed front block reached a cliff ledge -> advance it onto the overhang so gravity drops it cleanly.
		bool bAnyFrontChainDropped = false;
		for (int32 idx = 1; idx < PushChain.Num(); ++idx)
		{
			APropertyBlock* FrontGreen = PushChain[idx];
			float FrontResolvedZ = CandidateChainPos[idx].Z;
			bool bFrontTipOff = false;
			if (!ResolveBlockSurfaceZ(FrontGreen, CandidateChainPos[idx], 8.0f, 34.0f, FrontResolvedZ, bFrontTipOff) || bFrontTipOff)
			{
				LedgeDroppedChainBlocks.Add(FrontGreen);
				bAnyFrontChainDropped = true;
			}
		}

		const float ChainDeltaZ = CandidateChainPos[0].Z - Block->GetActorLocation().Z;
		const float ActualStepX = CandidatePlayer.X - WorkingPlayerPos.X;

		// Carry any stacked Green riders resting atop the chain if unobstructed horizontally (stay clear of player & walls).
		TArray<TPair<APropertyBlock*, FVector>> RiderMoves;
		for (APropertyBlock* Rider : StackedRiders)
		{
			FVector RiderStart = Rider->GetActorLocation();
			RiderStart.Y = PlaneY;

			// Compute Rider sweep ignoring chain, other riders, and Owner (because Owner moves synchronously with the chain).
			const FVector HalfExt = Rider->GetBlockDimensions() * 0.5f;
			FVector SweepExt = HalfExt;
			SweepExt.Y = FMath::Max(2.0f, HalfExt.Y - 1.0f);
			SweepExt.Z = FMath::Max(2.0f, HalfExt.Z - 2.0f);
			FCollisionQueryParams RiderParams(SCENE_QUERY_STAT(RiderCarrySweep), false, Rider);
			RiderParams.AddIgnoredActor(Owner);
			for (APropertyBlock* ChainBlock : PushChain)
			{
				RiderParams.AddIgnoredActor(ChainBlock);
			}
			for (APropertyBlock* OtherRider : StackedRiders)
			{
				if (OtherRider != Rider)
				{
					RiderParams.AddIgnoredActor(OtherRider);
				}
			}

			const FVector RiderDelta(ActualStepX, 0.0f, ChainDeltaZ);
			TArray<FHitResult> RiderHits;
			GetWorld()->SweepMultiByChannel(RiderHits, RiderStart, RiderStart + RiderDelta, Rider->GetActorQuat(), ECC_WorldDynamic, FCollisionShape::MakeBox(SweepExt), RiderParams);
			float RiderFrac = 1.0f;
			const FVector RiderDeltaNorm = RiderDelta.GetSafeNormal();
			for (const FHitResult& H : RiderHits)
			{
				if (!H.bBlockingHit)
				{
					continue;
				}
				if (H.bStartPenetrating && FVector::DotProduct(RiderDeltaNorm, H.ImpactNormal) >= -0.02f)
				{
					continue;
				}
				if (H.bStartPenetrating)
				{
					RiderFrac = 0.0f;
					break;
				}
				RiderFrac = FMath::Min(RiderFrac, FMath::Max(0.0f, H.Time - 0.01f));
			}

			if (RiderFrac > 0.01f)
			{
				const FVector RiderCand = RiderStart + RiderDelta * RiderFrac;
				if (!DoesBlockOverlapPlayerCapsule(Rider, RiderCand + (Owner->GetActorLocation() - CandidatePlayer)))
				{
					RiderMoves.Emplace(Rider, RiderCand);
				}
			}
		}

		// Commit substep live to world so subsequent substeps sweep against true positions with zero stale ghost colliders!
		Owner->SetActorLocation(CandidatePlayer, false, nullptr, ETeleportType::TeleportPhysics);
		for (int32 idx = 0; idx < PushChain.Num(); ++idx)
		{
			PushChain[idx]->SetActorLocation(CandidateChainPos[idx], false, nullptr, ETeleportType::TeleportPhysics);
		}
		for (const TPair<APropertyBlock*, FVector>& RM : RiderMoves)
		{
			if (IsValid(RM.Key))
			{
				RM.Key->SetActorLocation(RM.Value, false, nullptr, ETeleportType::TeleportPhysics);
			}
		}

		bMovedAny = true;
		if (bAnyFrontChainDropped)
		{
			break;
		}
	}

	if (bMovedAny)
	{
		if (ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld()))
		{
			RoomMgr->WakeAllGreenBlocksGravity();
		}
		else
		{
			for (APropertyBlock* MovedBlock : MovedBlocksThisCall)
			{
				if (IsValid(MovedBlock) && MovedBlock != Block)
				{
					MovedBlock->WakeGravityUpdate();
				}
			}
		}

		if (GreenSlideSound && HasBegunPlay() && GetWorld())
		{
			SlideSoundDistanceAccum += FMath::Abs(Block->GetActorLocation().X - InitialHeldBlockX);
			const double Now = GetWorld()->GetTimeSeconds();
			if (SlideSoundDistanceAccum >= FMath::Max(10.0f, SlideSoundDistanceStep) && (Now - LastSlideSoundTime >= FMath::Max(0.05f, SlideSoundCooldown)))
			{
				SlideSoundDistanceAccum = 0.0f;
				LastSlideSoundTime = Now;
				if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
				{
					AudioSub->PlayWorldSound(this, GreenSlideSound, Block->GetActorLocation(), TEXT("GreenSlide"), 0.65f);
				}
			}
		}

		UpdateTargetingFromPlayerCursor();
	}

	if (bDroppedOverLedge)
	{
		ReleaseHeldBlock();
	}

	return bMovedAny;
}

UJamRunSubsystem* UManipulationComponent::GetRunSubsystem() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
}

uint8 UManipulationComponent::GetAllowedPropertiesMask() const
{
	if (const UJamRunSubsystem* RunSub = GetRunSubsystem())
	{
		return RunSub->GetCurrentAllowedPropertiesMask();
	}
	return JamPuzzleUtils::AllPropertiesMask;
}

bool UManipulationComponent::IsPropertySelectable(EPuzzleProperty Property) const
{
	if (!JamPuzzleUtils::IsSelectableProperty(Property))
	{
		return false;
	}
	if (const UJamRunSubsystem* RunSub = GetRunSubsystem())
	{
		return RunSub->IsPropertyUnlocked(Property);
	}
	return true;
}

void UManipulationComponent::EnsureLegalSelectedProperty()
{
	if (IsPropertySelectable(SelectedProperty))
	{
		return;
	}

	EPuzzleProperty Fallback = JamPuzzleUtils::GetFirstAllowedProperty(GetAllowedPropertiesMask());
	if (Fallback != SelectedProperty)
	{
		SelectedProperty = Fallback;
		OnSelectedPropertyChanged.Broadcast(SelectedProperty);
	}
	RefreshPreviewState(true);
}

void UManipulationComponent::BindSubsystemDelegates()
{
	UJamRunSubsystem* RunSub = GetRunSubsystem();
	if (!RunSub || BoundRunSubsystem.Get() == RunSub)
	{
		return;
	}

	UnbindSubsystemDelegates();
	RunSub->OnGroupPropertyChanged.AddUniqueDynamic(this, &UManipulationComponent::HandleSubsystemGroupPropertyChanged);
	RunSub->OnManipulationPointsChanged.AddUniqueDynamic(this, &UManipulationComponent::HandleSubsystemManipulationPointsChanged);
	RunSub->OnAllowedPropertiesChanged.AddUniqueDynamic(this, &UManipulationComponent::HandleSubsystemAllowedPropertiesChanged);
	BoundRunSubsystem = RunSub;
}

void UManipulationComponent::UnbindSubsystemDelegates()
{
	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		RunSub->OnGroupPropertyChanged.RemoveDynamic(this, &UManipulationComponent::HandleSubsystemGroupPropertyChanged);
		RunSub->OnManipulationPointsChanged.RemoveDynamic(this, &UManipulationComponent::HandleSubsystemManipulationPointsChanged);
		RunSub->OnAllowedPropertiesChanged.RemoveDynamic(this, &UManipulationComponent::HandleSubsystemAllowedPropertiesChanged);
	}
	BoundRunSubsystem = nullptr;
}

void UManipulationComponent::HandleSubsystemAllowedPropertiesChanged(uint8 NewAllowedPropertiesMask)
{
	EnsureLegalSelectedProperty();
}

void UManipulationComponent::HandleSubsystemGroupPropertyChanged(EPuzzleGroup Group, EPuzzleProperty OldProperty, EPuzzleProperty NewProperty)
{
	if (APropertyBlock* ActiveHeld = HeldBlock.Get())
	{
		// Bind-order safe: locked Green blocks retain Green and stay attached; unlocked blocks changing away release cleanly.
		if (!ActiveHeld->IsAlive() || !ActiveHeld->CanGrab() || (!ActiveHeld->IsPropertyLocked() && ActiveHeld->GetGroup() == Group && NewProperty != EPuzzleProperty::Green))
		{
			ReleaseHeldBlock();
		}
	}
	RefreshPreviewState(true);
}

void UManipulationComponent::HandleSubsystemManipulationPointsChanged(int32 OldBalance, int32 NewBalance)
{
	RefreshPreviewState(true);
}

void UManipulationComponent::ClearAllPreviewHighlights()
{
	for (const TWeakObjectPtr<APropertyBlock>& WeakBlock : PreviewedBlocks)
	{
		if (APropertyBlock* Block = WeakBlock.Get())
		{
			Block->SetPreviewHighlight(false, EPuzzleProperty::Neutral);
		}
	}
	PreviewedBlocks.Reset();
}

void UManipulationComponent::RefreshPreviewState(bool bForceBroadcast)
{
	FManipulationPreviewState NewState;
	NewState.PreviewProperty = SelectedProperty;

	APropertyBlock* Target = IsManipulationLocked() ? nullptr : CurrentTargetBlock.Get();
	UJamRunSubsystem* RunSub = GetRunSubsystem();
	TArray<APropertyBlock*> DesiredHighlightBlocks;

	if (IsValid(Target) && Target->IsAlive())
	{
		NewState.bHasDirectTarget = true;
		NewState.TargetBlock = Target;
		NewState.TargetGroup = Target->GetGroup();
		NewState.GroupProperty = RunSub ? RunSub->GetGroupProperty(NewState.TargetGroup) : Target->GetCurrentProperty();
		NewState.CurrentProperty = NewState.GroupProperty;
		NewState.TargetEffectiveProperty = Target->GetCurrentProperty();
		NewState.bIsTargetLocked = Target->IsPropertyLocked();
		NewState.TargetLockedProperty = Target->GetLockedProperty();
		NewState.bTargetValid = bHasValidDirectTarget;

		if (!bHasValidDirectTarget)
		{
			NewState.RejectionReason = CurrentTargetRejection;
			NewState.PointCost = 0;
			NewState.bIsValidChange = false;
		}
		else if (RunSub)
		{
			EManipulationRejectionReason Reason = EManipulationRejectionReason::None;
			int32 Cost = 0;
			const bool bCanChange = RunSub->CanChangeGroupProperty(NewState.TargetGroup, SelectedProperty, Reason, Cost);
			NewState.bIsValidChange = bCanChange;
			NewState.RejectionReason = Reason;
			NewState.PointCost = Cost;

			if (ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld()))
			{
				int32 UnlockedCount = 0;
				int32 LockedCount = 0;
				int32 NewlyLockingCount = 0;
				RoomMgr->EvaluateGroupImpactForProperty(NewState.TargetGroup, SelectedProperty, UnlockedCount, LockedCount, NewlyLockingCount);
				NewState.UnlockedAffectedBlockCount = UnlockedCount;
				NewState.AffectedLivingBlockCount = UnlockedCount;
				NewState.LockedUnaffectedBlockCount = LockedCount;
				NewState.NewlyLockingBlockCount = NewlyLockingCount;
				if (bCanChange)
				{
					DesiredHighlightBlocks = RoomMgr->GetUnlockedLivingBlocksForGroup(NewState.TargetGroup);
				}
			}
		}
	}
	else
	{
		NewState.RejectionReason = IsManipulationLocked() ? EManipulationRejectionReason::InvalidForAction : EManipulationRejectionReason::NoTarget;
	}

	for (const TWeakObjectPtr<APropertyBlock>& PrevWeak : PreviewedBlocks)
	{
		if (APropertyBlock* PrevBlock = PrevWeak.Get())
		{
			if (!DesiredHighlightBlocks.Contains(PrevBlock))
			{
				PrevBlock->SetPreviewHighlight(false, EPuzzleProperty::Neutral);
			}
		}
	}
	PreviewedBlocks.Reset();
	for (APropertyBlock* LivingBlock : DesiredHighlightBlocks)
	{
		if (IsValid(LivingBlock))
		{
			LivingBlock->SetPreviewHighlight(true, SelectedProperty);
			PreviewedBlocks.Add(LivingBlock);
		}
	}

	const bool bChanged =
		(CurrentPreviewState.TargetBlock != NewState.TargetBlock) ||
		(CurrentPreviewState.TargetGroup != NewState.TargetGroup) ||
		(CurrentPreviewState.CurrentProperty != NewState.CurrentProperty) ||
		(CurrentPreviewState.GroupProperty != NewState.GroupProperty) ||
		(CurrentPreviewState.TargetEffectiveProperty != NewState.TargetEffectiveProperty) ||
		(CurrentPreviewState.bIsTargetLocked != NewState.bIsTargetLocked) ||
		(CurrentPreviewState.TargetLockedProperty != NewState.TargetLockedProperty) ||
		(CurrentPreviewState.PreviewProperty != NewState.PreviewProperty) ||
		(CurrentPreviewState.PointCost != NewState.PointCost) ||
		(CurrentPreviewState.AffectedLivingBlockCount != NewState.AffectedLivingBlockCount) ||
		(CurrentPreviewState.UnlockedAffectedBlockCount != NewState.UnlockedAffectedBlockCount) ||
		(CurrentPreviewState.LockedUnaffectedBlockCount != NewState.LockedUnaffectedBlockCount) ||
		(CurrentPreviewState.NewlyLockingBlockCount != NewState.NewlyLockingBlockCount) ||
		(CurrentPreviewState.bHasDirectTarget != NewState.bHasDirectTarget) ||
		(CurrentPreviewState.bTargetValid != NewState.bTargetValid) ||
		(CurrentPreviewState.bIsValidChange != NewState.bIsValidChange) ||
		(CurrentPreviewState.RejectionReason != NewState.RejectionReason);

	CurrentPreviewState = NewState;
	if (bChanged || bForceBroadcast)
	{
		OnPreviewChanged.Broadcast(CurrentPreviewState);
	}
}

void UManipulationComponent::EnsureLaserBeamMesh()
{
	if (LaserBeamMesh)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner || !Owner->GetRootComponent())
	{
		return;
	}

	UStaticMesh* CubeMesh = CachedBeamMeshAsset.Get();
	if (!CubeMesh)
	{
		CubeMesh = Cast<UStaticMesh>(StaticLoadObject(UStaticMesh::StaticClass(), nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
	}
	UMaterialInterface* BaseMat = CachedBeamBaseMaterial.Get();
	if (!BaseMat)
	{
		BaseMat = Cast<UMaterialInterface>(StaticLoadObject(UMaterialInterface::StaticClass(), nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")));
	}
	if (!CubeMesh)
	{
		return;
	}

	LaserBeamMesh = NewObject<UStaticMeshComponent>(Owner, TEXT("ManipulationLaserBeam"));
	if (!LaserBeamMesh)
	{
		return;
	}

	LaserBeamMesh->SetupAttachment(Owner->GetRootComponent());
	LaserBeamMesh->SetUsingAbsoluteLocation(true);
	LaserBeamMesh->SetUsingAbsoluteRotation(true);
	LaserBeamMesh->SetUsingAbsoluteScale(true);
	LaserBeamMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LaserBeamMesh->SetGenerateOverlapEvents(false);
	LaserBeamMesh->SetCastShadow(false);
	LaserBeamMesh->SetStaticMesh(CubeMesh);
	LaserBeamMesh->SetHiddenInGame(true);

	if (BaseMat)
	{
		LaserBeamMaterial = UMaterialInstanceDynamic::Create(BaseMat, this);
		if (LaserBeamMaterial)
		{
			LaserBeamMesh->SetMaterial(0, LaserBeamMaterial);
		}
	}

	if (GetWorld() && GetWorld()->IsGameWorld())
	{
		LaserBeamMesh->RegisterComponent();
	}
}

void UManipulationComponent::UpdateLaserBeamVisual(const FVector& StartPoint, const FVector& EndPoint, bool bHasTarget, bool bValidTarget)
{
	const FVector Delta = EndPoint - StartPoint;
	const float Length = Delta.Size();
	bHasActiveBeam = !IsManipulationLocked() && !IsHoldingBlock() && (Length > 5.0f);

	if (LaserBeamMesh)
	{
		if (!bHasActiveBeam || bSuppressLegacyLaserBeamMesh)
		{
			LaserBeamMesh->SetHiddenInGame(true);
		}
		else
		{
			const FVector VisualStart(StartPoint.X, PlaneY + CosmeticBeamYOffset, StartPoint.Z);
			const FVector VisualEnd(EndPoint.X, PlaneY + CosmeticBeamYOffset, EndPoint.Z);
			const FVector MidPoint = (VisualStart + VisualEnd) * 0.5f;
			const FRotator Rot = (VisualEnd - VisualStart).Rotation();
			const float ThicknessScale = LaserBeamThickness / 100.0f;

			LaserBeamMesh->SetWorldLocationAndRotation(MidPoint, Rot);
			LaserBeamMesh->SetWorldScale3D(FVector(Length / 100.0f, ThicknessScale, ThicknessScale));
			LaserBeamMesh->SetHiddenInGame(false);

			if (LaserBeamMaterial)
			{
				const FLinearColor BeamColor = bValidTarget
					? FLinearColor(0.20f, 0.90f, 1.0f, 1.0f)
					: (bHasTarget ? FLinearColor(0.95f, 0.25f, 0.20f, 1.0f) : FLinearColor(0.55f, 0.60f, 0.65f, 1.0f));
				LaserBeamMaterial->SetVectorParameterValue(TEXT("Color"), BeamColor);
			}
		}
	}

	OnLaserBeamUpdated.Broadcast(StartPoint, EndPoint, bHasTarget, bValidTarget, SelectedProperty);
}

void UManipulationComponent::ClearTargetingState(bool bBroadcastIfChanged)
{
	ClearAllPreviewHighlights();
	const bool bWasTarget = CurrentTargetBlock.IsValid() || bHasValidDirectTarget;
	CurrentTargetBlock = nullptr;
	bHasValidDirectTarget = false;
	CurrentTargetRejection = IsManipulationLocked() ? EManipulationRejectionReason::InvalidForAction : EManipulationRejectionReason::NoTarget;
	LastTargetDistance = 0.0f;
	LastLaserEndPoint = GetManipulationOrigin();
	CurrentPreviewState = FManipulationPreviewState();
	CurrentPreviewState.PreviewProperty = SelectedProperty;
	CurrentPreviewState.RejectionReason = CurrentTargetRejection;

	if (LaserBeamMesh)
	{
		LaserBeamMesh->SetHiddenInGame(true);
	}

	if (bBroadcastIfChanged && bWasTarget)
	{
		OnTargetChanged.Broadcast(nullptr, false);
		OnPreviewChanged.Broadcast(CurrentPreviewState);
	}
}
