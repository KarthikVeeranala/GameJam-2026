#include "Player/ManipulationComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/JamCharacterMovementComponent.h"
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

	UpdateTargetingFromPlayerCursor();
}

void UManipulationComponent::SetManipulationLockReason(EManipulationLockReason Reason, bool bLocked)
{
	if (Reason == EManipulationLockReason::None)
	{
		return;
	}

	const bool bWasLocked = IsManipulationLocked();
	const uint8 ReasonBit = static_cast<uint8>(Reason);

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
		ReleaseHeldBlock();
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
	return (ManipulationLockMask & static_cast<uint8>(Reason)) != 0;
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

FString UManipulationComponent::GetActiveLockFeedbackMessage() const
{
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
	if (IsManipulationLocked())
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

	if (LastExplicitTargetingFrame != GFrameCounter)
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
	if (!IsValid(Target) || !Target->IsAlive() || !bHasValidDirectTarget)
	{
		return false;
	}

	const EPuzzleProperty Prop = Target->GetCurrentProperty();
	return Prop == EPuzzleProperty::Red || (Prop == EPuzzleProperty::Green && IsBlockSupportedOnPlatform(Target, Target->GetActorLocation()));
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

	if (LastExplicitTargetingFrame != GFrameCounter)
	{
		UpdateTargetingFromPlayerCursor();
	}

	APropertyBlock* Target = CurrentTargetBlock.Get();
	if (!IsValid(Target) || !Target->IsAlive())
	{
		LastFeedbackMessage = JamPuzzleUtils::GetRejectionDisplayText(EManipulationRejectionReason::NoTarget);
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::NoTarget, LastFeedbackMessage);
		return false;
	}

	if (!bHasValidDirectTarget)
	{
		LastFeedbackMessage = JamPuzzleUtils::GetRejectionDisplayText(CurrentTargetRejection);
		OnManipulationFeedback.Broadcast(false, CurrentTargetRejection, LastFeedbackMessage);
		return false;
	}

	if (Target->CanGrab())
	{
		return TryGrabBlock(Target);
	}

	if (Target->GetCurrentProperty() == EPuzzleProperty::Red)
	{
		const FName BrokenId = Target->GetBlockId();
		Target->DestroyInstance();
		LastFeedbackMessage = FString::Printf(TEXT("Destroyed %s (0 pt)"), *BrokenId.ToString());
		OnManipulationFeedback.Broadcast(true, EManipulationRejectionReason::None, LastFeedbackMessage);
		ClearTargetingState(true);
		UpdateTargetingFromPlayerCursor();
		return true;
	}

	LastFeedbackMessage = JamPuzzleUtils::GetRejectionDisplayText(EManipulationRejectionReason::InvalidForAction);
	OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
	return false;
}

bool UManipulationComponent::TryGrabBlock(APropertyBlock* Block)
{
	if (IsManipulationLocked() || !IsValid(Block) || !Block->IsAlive() || !Block->CanGrab() || HeldBlock.IsValid())
	{
		return false;
	}

	const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* MoveComp = OwnerChar ? OwnerChar->GetCharacterMovement() : nullptr;
	if (!MoveComp || !MoveComp->IsMovingOnGround())
	{
		LastFeedbackMessage = TEXT("Stand on Solid Ground to Hold Block");
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
		return false;
	}

	if (DoesBlockOverlapPlayerCapsule(Block, Block->GetActorLocation()))
	{
		LastFeedbackMessage = TEXT("Step Clear Before Grabbing");
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
		return false;
	}

	if (!IsBlockSupportedOnPlatform(Block, Block->GetActorLocation()))
	{
		LastFeedbackMessage = TEXT("Block Must Rest on a Platform");
		OnManipulationFeedback.Broadcast(false, EManipulationRejectionReason::InvalidForAction, LastFeedbackMessage);
		return false;
	}

	HeldBlock = Block;
	HeldLockedZ = Block->GetActorLocation().Z;
	Block->OnBlockDestroyed.AddUniqueDynamic(this, &UManipulationComponent::HandleHeldBlockDestroyed);

	LastFeedbackMessage = FString::Printf(TEXT("Attached %s ([A/D] Push/Pull, [E] Release)"), *Block->GetBlockId().ToString());
	OnHeldBlockChanged.Broadcast(Block);
	OnManipulationFeedback.Broadcast(true, EManipulationRejectionReason::None, LastFeedbackMessage);
	RefreshPreviewState(true);
	return true;
}

void UManipulationComponent::ReleaseHeldBlock()
{
	APropertyBlock* PrevHeld = HeldBlock.Get();
	if (!PrevHeld && !HeldBlock.IsStale())
	{
		return;
	}

	if (PrevHeld)
	{
		PrevHeld->OnBlockDestroyed.RemoveDynamic(this, &UManipulationComponent::HandleHeldBlockDestroyed);
		LastFeedbackMessage = FString::Printf(TEXT("Released %s"), *PrevHeld->GetBlockId().ToString());
	}
	else
	{
		LastFeedbackMessage = TEXT("Released Block");
	}

	HeldBlock = nullptr;
	HeldLockedZ = 0.0f;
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
	const UWorld* World = GetWorld();
	if (!IsValid(Block) || !World)
	{
		return false;
	}

	const FVector Dims = Block->GetBlockDimensions();
	const float HalfX = Dims.X * 0.5f;
	const float HalfZ = Dims.Z * 0.5f;
	const float BottomZ = CandidateLocation.Z - HalfZ;
	const float FootInset = FMath::Min(6.0f, FMath::Max(1.0f, HalfX - 2.0f));
	const float ProbeXOffsets[2] = { -(HalfX - FootInset), +(HalfX - FootInset) };

	FCollisionQueryParams Params(SCENE_QUERY_STAT(GreenPlatformSupportCheck), false, Block);
	if (const AActor* Owner = GetOwner())
	{
		Params.AddIgnoredActor(Owner);
	}

	for (int32 i = 0; i < 2; ++i)
	{
		const FVector Start(CandidateLocation.X + ProbeXOffsets[i], PlaneY, BottomZ + 2.0f);
		const FVector End(CandidateLocation.X + ProbeXOffsets[i], PlaneY, BottomZ - 8.0f);

		TArray<FHitResult> Hits;
		World->LineTraceMultiByChannel(Hits, Start, End, ECC_WorldStatic, Params);
		bool bFootSupported = false;
		for (const FHitResult& H : Hits)
		{
			if (!H.bBlockingHit)
			{
				continue;
			}
			const UPrimitiveComponent* HitComp = H.GetComponent();
			if (!HitComp || HitComp->ComponentHasTag(UJamCharacterMovementComponent::NonBlueBodyTag))
			{
				continue;
			}
			// Permanent geometry or living Blue TopSupportCollider provides valid support beneath the block corner.
			bFootSupported = true;
			break;
		}

		if (!bFootSupported)
		{
			return false;
		}
	}

	return true;
}

bool UManipulationComponent::ValidateHeldBlockStillReachable() const
{
	const APropertyBlock* Block = HeldBlock.Get();
	const UWorld* World = GetWorld();
	const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner());
	const UCharacterMovementComponent* MoveComp = OwnerChar ? OwnerChar->GetCharacterMovement() : nullptr;
	if (!IsValid(Block) || !Block->IsAlive() || !Block->CanGrab() || !World || !MoveComp || !MoveComp->IsMovingOnGround())
	{
		return false;
	}

	if (!IsBlockSupportedOnPlatform(Block, Block->GetActorLocation()))
	{
		return false;
	}

	const FVector PlayerOrigin = GetManipulationOrigin();
	const FVector HalfExt = Block->GetBlockDimensions() * 0.5f;
	const FVector BlockCenter = Block->GetActorLocation();
	const FVector ClampedClosest(
		FMath::Clamp(PlayerOrigin.X, BlockCenter.X - HalfExt.X, BlockCenter.X + HalfExt.X),
		PlaneY,
		FMath::Clamp(PlayerOrigin.Z, BlockCenter.Z - HalfExt.Z, BlockCenter.Z + HalfExt.Z));

	if (FVector::Dist(PlayerOrigin, ClampedClosest) > MaxGrabRadius + 15.0f)
	{
		return false;
	}

	FCollisionQueryParams LOSParams(SCENE_QUERY_STAT(HeldBlockLOS), false, GetOwner());
	LOSParams.AddIgnoredActor(Block);
	FHitResult Hit;
	const bool bBlocked = World->LineTraceSingleByChannel(Hit, PlayerOrigin, FVector(BlockCenter.X, PlaneY, BlockCenter.Z), ECC_Visibility, LOSParams);
	return !bBlocked;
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

bool UManipulationComponent::IsPlayerSupportedAtLocation(const FVector& CandidatePlayerLoc, const APropertyBlock* IgnoredBlock) const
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
	const FVector Start(CandidatePlayerLoc.X, PlaneY, BottomZ + 4.0f);
	const FVector End(CandidatePlayerLoc.X, PlaneY, BottomZ - 20.0f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(PushPullPlayerFloorCheck), false, OwnerChar);
	if (IgnoredBlock)
	{
		Params.AddIgnoredActor(IgnoredBlock);
	}

	TArray<FHitResult> Hits;
	World->LineTraceMultiByChannel(Hits, Start, End, ECC_Pawn, Params);
	for (const FHitResult& H : Hits)
	{
		if (!H.bBlockingHit)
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

float UManipulationComponent::ComputeMaxHorizontalStepFractionForBlock(const FVector& BlockPos, float StepX, const APropertyBlock* Block) const
{
	UWorld* World = GetWorld();
	if (!World || !Block || FMath::IsNearlyZero(StepX))
	{
		return 1.0f;
	}

	const FVector FullHalfExtents = Block->GetBlockDimensions() * 0.5f;
	FVector SweepExtent = FullHalfExtents;
	SweepExtent.Y = FMath::Max(2.0f, FullHalfExtents.Y - 0.25f);
	SweepExtent.Z = FMath::Max(2.0f, FullHalfExtents.Z - 0.25f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(PushPullBlockSweep), false, Block);
	if (const AActor* Owner = GetOwner())
	{
		Params.AddIgnoredActor(Owner);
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
	return MovePlayerAndHeldBlockByDeltaX(DesiredDeltaX);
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

	FVector WorkingPlayerPos = Owner->GetActorLocation();
	WorkingPlayerPos.Y = PlaneY;
	FVector WorkingBlockPos = Block->GetActorLocation();
	WorkingBlockPos.Y = PlaneY;
	WorkingBlockPos.Z = HeldLockedZ;

	const float AbsDelta = FMath::Abs(DesiredDeltaX);
	const int32 NumSteps = FMath::Clamp(FMath::CeilToInt(AbsDelta / 15.0f), 1, 32);
	const float StepX = DesiredDeltaX / static_cast<float>(NumSteps);

	bool bMovedAny = false;
	for (int32 Step = 0; Step < NumSteps; ++Step)
	{
		const float PlayerFrac = ComputeMaxHorizontalStepFractionForPlayer(WorkingPlayerPos, StepX, Block);
		const float BlockFrac = ComputeMaxHorizontalStepFractionForBlock(WorkingBlockPos, StepX, Block);
		float SafeStepX = StepX * FMath::Min(PlayerFrac, BlockFrac);

		if (FMath::IsNearlyZero(SafeStepX, 0.005f))
		{
			break;
		}

		// Ensure the block stays strictly supported on the platform it rests on (clamped right up to any ledge/pit edge).
		if (!IsBlockSupportedOnPlatform(Block, WorkingBlockPos + FVector(SafeStepX, 0.0f, 0.0f)))
		{
			float Low = 0.0f;
			float High = 1.0f;
			for (int32 Iter = 0; Iter < 7; ++Iter)
			{
				const float Mid = 0.5f * (Low + High);
				if (IsBlockSupportedOnPlatform(Block, WorkingBlockPos + FVector(SafeStepX * Mid, 0.0f, 0.0f)))
				{
					Low = Mid;
				}
				else
				{
					High = Mid;
				}
			}
			SafeStepX *= Low;
		}

		// Prevent pulling player backward off a cliff edge while attached.
		if (!IsPlayerSupportedAtLocation(WorkingPlayerPos + FVector(SafeStepX, 0.0f, 0.0f), Block))
		{
			float Low = 0.0f;
			float High = 1.0f;
			for (int32 Iter = 0; Iter < 7; ++Iter)
			{
				const float Mid = 0.5f * (Low + High);
				if (IsPlayerSupportedAtLocation(WorkingPlayerPos + FVector(SafeStepX * Mid, 0.0f, 0.0f), Block))
				{
					Low = Mid;
				}
				else
				{
					High = Mid;
				}
			}
			SafeStepX *= Low;
		}

		if (FMath::IsNearlyZero(SafeStepX, 0.005f))
		{
			break;
		}

		const FVector CandidatePlayer = WorkingPlayerPos + FVector(SafeStepX, 0.0f, 0.0f);
		const FVector CandidateBlock = WorkingBlockPos + FVector(SafeStepX, 0.0f, 0.0f);
		// Test relative separation against Capsule's current unmoved transform rather than comparing
		// CandidateBlock against stale Owner->GetActorLocation() before Owner is moved at loop end.
		const FVector RelativeBlockAtOwnerOrigin = Owner->GetActorLocation() + (CandidateBlock - CandidatePlayer);
		if (DoesBlockOverlapPlayerCapsule(Block, RelativeBlockAtOwnerOrigin))
		{
			break;
		}

		WorkingPlayerPos = CandidatePlayer;
		WorkingBlockPos = CandidateBlock;
		bMovedAny = true;
	}

	if (bMovedAny)
	{
		Owner->SetActorLocation(WorkingPlayerPos, false, nullptr, ETeleportType::TeleportPhysics);
		Block->SetActorLocation(WorkingBlockPos, false, nullptr, ETeleportType::TeleportPhysics);
		UpdateTargetingFromPlayerCursor();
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
	bHasActiveBeam = !IsManipulationLocked() && (Length > 5.0f);

	if (LaserBeamMesh)
	{
		if (!bHasActiveBeam)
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
