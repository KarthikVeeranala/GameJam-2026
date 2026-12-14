#include "Player/JamCharacterMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Core/JamPuzzleTypes.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Player/JamPuzzleCharacter.h"
#include "World/PropertyBlock.h"

const FName UJamCharacterMovementComponent::NonBlueBodyTag(TEXT("PuzzleBlock_NonBlueBody"));

UJamCharacterMovementComponent::UJamCharacterMovementComponent()
{
	bWantsInitializeComponent = true;
	bOrientRotationToMovement = false;
	JumpZVelocity = 500.0f;
	bEnablePhysicsInteraction = false;
	bImpartBaseVelocityX = false;
	bImpartBaseVelocityY = false;
	bImpartBaseVelocityZ = false;
	bImpartBaseAngularVelocity = false;
	MaxDepenetrationWithGeometry = 60.0f;
	MaxDepenetrationWithGeometryAsProxy = 40.0f;
	MaxDepenetrationWithPawn = 60.0f;
	MaxDepenetrationWithPawnAsProxy = 40.0f;
	SetPlaneConstraintEnabled(true);
	SetPlaneConstraintAxisSetting(EPlaneConstraintAxisSetting::Y);
	SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
	SetPlaneConstraintOrigin(FVector::ZeroVector);
}

void UJamCharacterMovementComponent::InitializeComponent()
{
	Super::InitializeComponent();
	SetPlaneConstraintEnabled(true);
	SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
	SetPlaneConstraintOrigin(FVector(0.0f, FixedPlaneY, 0.0f));
}

void UJamCharacterMovementComponent::BeginPlay()
{
	Super::BeginPlay();
	ApplyPlaneConstraintAndSnap();
}

void UJamCharacterMovementComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearAllIgnoredBlockBodies();
	Super::EndPlay(EndPlayReason);
}

void UJamCharacterMovementComponent::ApplyPlaneConstraintAndSnap()
{
	SetPlaneConstraintEnabled(true);
	SetPlaneConstraintNormal(FVector(0.0f, 1.0f, 0.0f));
	SetPlaneConstraintOrigin(FVector(0.0f, FixedPlaneY, 0.0f));

	if (UpdatedComponent)
	{
		FVector Location = UpdatedComponent->GetComponentLocation();
		if (!FMath::IsNearlyEqual(Location.Y, FixedPlaneY, 0.01f))
		{
			Location.Y = FixedPlaneY;
			UpdatedComponent->SetWorldLocation(Location, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
}

void UJamCharacterMovementComponent::NotifyBlockSupportRemoved(UPrimitiveComponent* SupportComp, UPrimitiveComponent* BodyColliderToIgnore)
{
	if (!CharacterOwner || !SupportComp)
	{
		return;
	}

	if (CharacterOwner->GetMovementBase() == SupportComp)
	{
		SetBase(nullptr);
		SetMovementMode(MOVE_Falling);
		bForceNextFloorCheck = true;

		if (BodyColliderToIgnore)
		{
			if (CanPassThroughVertically(BodyColliderToIgnore))
			{
				AddIgnoredBodyCollider(BodyColliderToIgnore);
			}
			else
			{
				TryStartFloorRestingEdgeSlide(BodyColliderToIgnore);
			}
		}
	}
}

void UJamCharacterMovementComponent::NotifyBlockBecameBlue(UPrimitiveComponent* BodyCollider, UPrimitiveComponent* TopSupportCollider)
{
	if (!BodyCollider || !TopSupportCollider || !CharacterOwner)
	{
		return;
	}

	if (ActiveFloorSlideBody.Get() == BodyCollider)
	{
		ClearFloorRestingEdgeSlide();
	}

	UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	if (!Capsule)
	{
		return;
	}

	for (FIgnoredBlockBodyEntry& Entry : ActiveIgnoredBodies)
	{
		if (Entry.BodyCollider.Get() == BodyCollider)
		{
			Entry.SecondarySupportCollider = TopSupportCollider;
			Capsule->IgnoreComponentWhenMoving(TopSupportCollider, true);
			return;
		}
	}
}

void UJamCharacterMovementComponent::NotifyBlockDestroyed(UPrimitiveComponent* BodyCollider, UPrimitiveComponent* TopSupportCollider)
{
	if (ActiveFloorSlideBody.Get() == BodyCollider)
	{
		ClearFloorRestingEdgeSlide();
	}

	UCapsuleComponent* Capsule = CharacterOwner ? CharacterOwner->GetCapsuleComponent() : nullptr;

	for (int32 Index = ActiveIgnoredBodies.Num() - 1; Index >= 0; --Index)
	{
		const FIgnoredBlockBodyEntry& Entry = ActiveIgnoredBodies[Index];
		if (Entry.BodyCollider.Get() == BodyCollider || Entry.SecondarySupportCollider.Get() == TopSupportCollider)
		{
			if (Capsule)
			{
				if (BodyCollider) { Capsule->IgnoreComponentWhenMoving(BodyCollider, false); }
				if (TopSupportCollider) { Capsule->IgnoreComponentWhenMoving(TopSupportCollider, false); }
			}
			ActiveIgnoredBodies.RemoveAtSwap(Index);
		}
	}
}

void UJamCharacterMovementComponent::ClearAllIgnoredBlockBodies()
{
	ClearFloorRestingEdgeSlide();
	LastWarnedBlockedSlideBody.Reset();

	if (UCapsuleComponent* Capsule = CharacterOwner ? CharacterOwner->GetCapsuleComponent() : nullptr)
	{
		for (const FIgnoredBlockBodyEntry& Entry : ActiveIgnoredBodies)
		{
			if (UPrimitiveComponent* Comp = Entry.BodyCollider.Get())
			{
				Capsule->IgnoreComponentWhenMoving(Comp, false);
			}
			if (UPrimitiveComponent* SecComp = Entry.SecondarySupportCollider.Get())
			{
				Capsule->IgnoreComponentWhenMoving(SecComp, false);
			}
		}
	}
	ActiveIgnoredBodies.Reset();
}

void UJamCharacterMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateIgnoredBodyCleanup();
	UpdateFloorRestingEdgeSlide(DeltaTime);

	// Prevent abnormal depenetration or corner-seam collision impulses from catapulting the player.
	Velocity.Y = 0.0f;
	const float MaxAllowedHoriz = FMath::Max(MaxWalkSpeed * 1.25f, 750.0f);
	Velocity.X = FMath::Clamp(Velocity.X, -MaxAllowedHoriz, MaxAllowedHoriz);
	const float MaxAllowedUpwardZ = FMath::Max(JumpZVelocity * 1.15f, 575.0f);
	if (Velocity.Z > MaxAllowedUpwardZ)
	{
		Velocity.Z = MaxAllowedUpwardZ;
	}
	const AJamPuzzleCharacter* PuzzleChar = Cast<AJamPuzzleCharacter>(CharacterOwner);
	if (UpdatedComponent && (!PuzzleChar || !PuzzleChar->IsTraversingWallStairwell()))
	{
		FVector Loc = UpdatedComponent->GetComponentLocation();
		if (!FMath::IsNearlyEqual(Loc.Y, FixedPlaneY, 0.05f))
		{
			Loc.Y = FixedPlaneY;
			UpdatedComponent->SetWorldLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
}

void UJamCharacterMovementComponent::PhysFalling(float deltaTime, int32 Iterations)
{
	PreparePassThroughNonBlueBlocks(deltaTime);
	Super::PhysFalling(deltaTime, Iterations);
}

void UJamCharacterMovementComponent::PreparePassThroughNonBlueBlocks(float DeltaTime)
{
	UWorld* World = GetWorld();
	if (!World || !CharacterOwner || Velocity.Z > 15.0f)
	{
		return;
	}

	UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	if (!Capsule)
	{
		return;
	}

	float PawnRadius = 0.0f;
	float PawnHalfHeight = 0.0f;
	Capsule->GetScaledCapsuleSize(PawnRadius, PawnHalfHeight);

	const FVector CapLoc = Capsule->GetComponentLocation();
	const float CapBottomZ = CapLoc.Z - PawnHalfHeight;
	const float HorizontalReach = PawnRadius + FMath::Abs(Velocity.X) * FMath::Max(DeltaTime, 0.0f) + 12.0f;
	const float VerticalReach = FMath::Max(48.0f, (-Velocity.Z * FMath::Max(DeltaTime, 0.0f)) + 32.0f);

	for (TActorIterator<APropertyBlock> It(World); It; ++It)
	{
		const APropertyBlock* Block = *It;
		if (!IsValid(Block) || !Block->IsAlive())
		{
			continue;
		}

		const EPuzzleProperty Prop = Block->GetCurrentProperty();
		if (Prop != EPuzzleProperty::Neutral && Prop != EPuzzleProperty::Red)
		{
			continue;
		}

		UPrimitiveComponent* Body = Block->GetBodyCollider();
		if (!Body || !Body->IsCollisionEnabled())
		{
			continue;
		}

		const FBox CompBox = Body->Bounds.GetBox();
		if (CapLoc.X + HorizontalReach < CompBox.Min.X || CapLoc.X - HorizontalReach > CompBox.Max.X)
		{
			continue;
		}

		// Proactively ignore open-air Neutral/Red blocks before falling into their top face so PhysFalling does not zero Velocity.Z for one frame.
		if (CapBottomZ >= CompBox.Max.Z - 6.0f && CapBottomZ <= CompBox.Max.Z + VerticalReach && CanPassThroughVertically(Body))
		{
			AddIgnoredBodyCollider(Body);
		}
	}
}

void UJamCharacterMovementComponent::HandleImpact(const FHitResult& Hit, float TimeSlice, const FVector& MoveDelta)
{
	Super::HandleImpact(Hit, TimeSlice, MoveDelta);

	UPrimitiveComponent* HitComp = Hit.GetComponent();
	if (!HitComp || !CharacterOwner || !HitComp->ComponentHasTag(NonBlueBodyTag))
	{
		return;
	}

	// Do not edge-slide on Red, Blue, or Green blocks (Green blocks allow jumping/climbing over cleanly).
	if (const APropertyBlock* BlockOwner = Cast<APropertyBlock>(HitComp->GetOwner()))
	{
		const EPuzzleProperty Prop = BlockOwner->GetCurrentProperty();
		if (!BlockOwner->IsAlive() || Prop == EPuzzleProperty::Red || Prop == EPuzzleProperty::Blue || Prop == EPuzzleProperty::Green)
		{
			return;
		}
	}

	if (IsFalling() && Hit.ImpactNormal.Z > 0.7f && Velocity.Z <= 5.0f)
	{
		UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
		if (!Capsule)
		{
			return;
		}

		float PawnRadius = 0.0f;
		float PawnHalfHeight = 0.0f;
		Capsule->GetScaledCapsuleSize(PawnRadius, PawnHalfHeight);

		const float CapsuleBottomZ = Capsule->GetComponentLocation().Z - PawnHalfHeight;
		const FBox CompBox = HitComp->Bounds.GetBox();

		if (CapsuleBottomZ >= CompBox.Max.Z - 6.0f)
		{
			if (CanPassThroughVertically(HitComp))
			{
				AddIgnoredBodyCollider(HitComp);
			}
			else
			{
				TryStartFloorRestingEdgeSlide(HitComp);
			}
		}
	}
}

bool UJamCharacterMovementComponent::CanPassThroughVertically(UPrimitiveComponent* BodyCollider) const
{
	UWorld* World = GetWorld();
	if (!World || !BodyCollider || !CharacterOwner)
	{
		return false;
	}

	UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	if (!Capsule)
	{
		return false;
	}

	float PawnRadius = 0.0f;
	float PawnHalfHeight = 0.0f;
	Capsule->GetScaledCapsuleSize(PawnRadius, PawnHalfHeight);

	const FBox CompBox = BodyCollider->Bounds.GetBox();
	const FVector TraceStart(Capsule->GetComponentLocation().X, FixedPlaneY, CompBox.Min.Z + 2.0f);
	const FVector TraceEnd(TraceStart.X, FixedPlaneY, CompBox.Min.Z - 20.0f);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(CanPassThroughVertically), false, CharacterOwner);
	Params.AddIgnoredActor(BodyCollider->GetOwner());

	FHitResult FloorCheckHit;
	const bool bBlockedDirectlyBelow = World->SweepSingleByChannel(
		FloorCheckHit,
		TraceStart,
		TraceEnd,
		FQuat::Identity,
		UpdatedComponent ? UpdatedComponent->GetCollisionObjectType() : ECC_Pawn,
		FCollisionShape::MakeSphere(FMath::Max(10.0f, PawnRadius * 0.5f)),
		Params);

	return !bBlockedDirectlyBelow;
}

void UJamCharacterMovementComponent::AddIgnoredBodyCollider(UPrimitiveComponent* BodyCollider)
{
	if (!BodyCollider || !CharacterOwner)
	{
		return;
	}

	UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	if (!Capsule)
	{
		return;
	}

	for (const FIgnoredBlockBodyEntry& Existing : ActiveIgnoredBodies)
	{
		if (Existing.BodyCollider.Get() == BodyCollider)
		{
			return;
		}
	}

	Capsule->IgnoreComponentWhenMoving(BodyCollider, true);

	FIgnoredBlockBodyEntry NewEntry;
	NewEntry.BodyCollider = BodyCollider;
	const FBox CompBox = BodyCollider->Bounds.GetBox();
	NewEntry.BoundsMin = CompBox.Min;
	NewEntry.BoundsMax = CompBox.Max;
	ActiveIgnoredBodies.Add(NewEntry);
}

void UJamCharacterMovementComponent::UpdateIgnoredBodyCleanup()
{
	if (ActiveIgnoredBodies.Num() == 0 || !CharacterOwner)
	{
		return;
	}

	UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	if (!Capsule)
	{
		ActiveIgnoredBodies.Reset();
		return;
	}

	float PawnRadius = 0.0f;
	float PawnHalfHeight = 0.0f;
	Capsule->GetScaledCapsuleSize(PawnRadius, PawnHalfHeight);

	const FVector CapLoc = Capsule->GetComponentLocation();
	const float CapMinX = CapLoc.X - PawnRadius;
	const float CapMaxX = CapLoc.X + PawnRadius;
	const float CapMinZ = CapLoc.Z - PawnHalfHeight;
	const float CapMaxZ = CapLoc.Z + PawnHalfHeight;

	for (int32 Index = ActiveIgnoredBodies.Num() - 1; Index >= 0; --Index)
	{
		UPrimitiveComponent* Comp = ActiveIgnoredBodies[Index].BodyCollider.Get();
		UPrimitiveComponent* SecComp = ActiveIgnoredBodies[Index].SecondarySupportCollider.Get();
		if (!Comp)
		{
			if (SecComp)
			{
				Capsule->IgnoreComponentWhenMoving(SecComp, false);
			}
			ActiveIgnoredBodies.RemoveAtSwap(Index);
			continue;
		}

		FBox Box = Comp->Bounds.GetBox();
		if (SecComp && SecComp->IsCollisionEnabled())
		{
			Box += SecComp->Bounds.GetBox();
		}
		const bool bClearedHorizontally = (CapMaxX < Box.Min.X - 2.0f) || (CapMinX > Box.Max.X + 2.0f);
		const bool bClearedBelow = (CapMaxZ < Box.Min.Z - 2.0f);
		const bool bClearedAbove = (CapMinZ > Box.Max.Z + 8.0f);

		if (bClearedHorizontally || bClearedBelow || bClearedAbove)
		{
			Capsule->IgnoreComponentWhenMoving(Comp, false);
			if (SecComp)
			{
				Capsule->IgnoreComponentWhenMoving(SecComp, false);
			}
			ActiveIgnoredBodies.RemoveAtSwap(Index);
		}
	}
}

bool UJamCharacterMovementComponent::TryStartFloorRestingEdgeSlide(UPrimitiveComponent* BodyCollider)
{
	if (!BodyCollider || !CharacterOwner || !IsFalling())
	{
		return false;
	}

	if (ActiveFloorSlideBody.Get() == BodyCollider)
	{
		return true;
	}

	const FBox Box = BodyCollider->Bounds.GetBox();
	const float BlockCenterX = (Box.Min.X + Box.Max.X) * 0.5f;
	const float DeltaFromCenter = CharacterOwner->GetActorLocation().X - BlockCenterX;

	// Deterministic selection: exact/near-center ties (|DeltaX| <= 0.5 cm) always prefer -X.
	const float PrimaryDirX = (FMath::Abs(DeltaFromCenter) <= 0.5f) ? -1.0f : (DeltaFromCenter > 0.0f ? 1.0f : -1.0f);

	if (HasEdgeClearance(BodyCollider, PrimaryDirX))
	{
		ActiveFloorSlideBody = BodyCollider;
		LastWarnedBlockedSlideBody.Reset();
		ActiveFloorSlideDirX = PrimaryDirX;
		bFloorSlideTriedOpposite = false;
		return true;
	}

	if (HasEdgeClearance(BodyCollider, -PrimaryDirX))
	{
		ActiveFloorSlideBody = BodyCollider;
		LastWarnedBlockedSlideBody.Reset();
		ActiveFloorSlideDirX = -PrimaryDirX;
		bFloorSlideTriedOpposite = true;
		return true;
	}

	if (LastWarnedBlockedSlideBody.Get() != BodyCollider)
	{
		LastWarnedBlockedSlideBody = BodyCollider;
		UE_LOG(LogTemp, Warning, TEXT("[EdgeSlide] Both X edges obstructed above '%s'; aborting edge slide."), *GetNameSafe(BodyCollider->GetOwner()));
	}
	return false;
}

bool UJamCharacterMovementComponent::HasEdgeClearance(UPrimitiveComponent* BodyCollider, float DirX) const
{
	UWorld* World = GetWorld();
	UCapsuleComponent* Capsule = CharacterOwner ? CharacterOwner->GetCapsuleComponent() : nullptr;
	if (!World || !Capsule || !BodyCollider)
	{
		return false;
	}

	float PawnRadius = 0.0f;
	float PawnHalfHeight = 0.0f;
	Capsule->GetScaledCapsuleSize(PawnRadius, PawnHalfHeight);

	const FBox Box = BodyCollider->Bounds.GetBox();
	const FVector StartLoc(Capsule->GetComponentLocation().X, FixedPlaneY, Capsule->GetComponentLocation().Z);
	const float TargetEdgeX = (DirX > 0.0f) ? (Box.Max.X + PawnRadius + 4.0f) : (Box.Min.X - PawnRadius - 4.0f);
	const FVector EndLoc(TargetEdgeX, FixedPlaneY, StartLoc.Z);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(EdgeSlideClearance), false, CharacterOwner);
	Params.AddIgnoredActor(BodyCollider->GetOwner());

	FHitResult Hit;
	const bool bBlocked = World->SweepSingleByChannel(
		Hit,
		StartLoc,
		EndLoc,
		FQuat::Identity,
		UpdatedComponent ? UpdatedComponent->GetCollisionObjectType() : ECC_Pawn,
		FCollisionShape::MakeCapsule(PawnRadius * 0.9f, PawnHalfHeight * 0.9f),
		Params);

	return !bBlocked;
}

void UJamCharacterMovementComponent::UpdateFloorRestingEdgeSlide(float DeltaTime)
{
	UPrimitiveComponent* SlideBody = ActiveFloorSlideBody.Get();
	if (!SlideBody || !CharacterOwner || !UpdatedComponent)
	{
		ClearFloorRestingEdgeSlide();
		return;
	}

	if (!IsFalling() || !SlideBody->IsCollisionEnabled())
	{
		ClearFloorRestingEdgeSlide();
		return;
	}

	if (const APropertyBlock* BlockOwner = Cast<APropertyBlock>(SlideBody->GetOwner()))
	{
		const EPuzzleProperty Prop = BlockOwner->GetCurrentProperty();
		if (!BlockOwner->IsAlive() || Prop == EPuzzleProperty::Blue || Prop == EPuzzleProperty::Red || Prop == EPuzzleProperty::Green)
		{
			ClearFloorRestingEdgeSlide();
			return;
		}
	}

	UCapsuleComponent* Capsule = CharacterOwner->GetCapsuleComponent();
	if (!Capsule)
	{
		ClearFloorRestingEdgeSlide();
		return;
	}

	float PawnRadius = 0.0f;
	float PawnHalfHeight = 0.0f;
	Capsule->GetScaledCapsuleSize(PawnRadius, PawnHalfHeight);

	const FBox Box = SlideBody->Bounds.GetBox();
	const FVector CapLoc = Capsule->GetComponentLocation();
	const float CapMinX = CapLoc.X - PawnRadius;
	const float CapMaxX = CapLoc.X + PawnRadius;
	const float CapBottomZ = CapLoc.Z - PawnHalfHeight;

	// Terminate once the capsule has cleared the block horizontally or fallen below its top plane.
	if (CapMinX > Box.Max.X + 2.0f || CapMaxX < Box.Min.X - 2.0f || CapBottomZ < Box.Max.Z - 12.0f)
	{
		ClearFloorRestingEdgeSlide();
		return;
	}

	// Suppress player velocity opposing the slide while clearing the unsupported top.
	Velocity.X = 0.0f;
	const FVector StepDelta(ActiveFloorSlideDirX * FloorRestingEdgeSlideSpeed * DeltaTime, 0.0f, 0.0f);
	FHitResult SlideHit;
	SafeMoveUpdatedComponent(StepDelta, UpdatedComponent->GetComponentQuat(), true, SlideHit);

	if (SlideHit.bBlockingHit)
	{
		if (!bFloorSlideTriedOpposite && HasEdgeClearance(SlideBody, -ActiveFloorSlideDirX))
		{
			ActiveFloorSlideDirX = -ActiveFloorSlideDirX;
			bFloorSlideTriedOpposite = true;
		}
		else
		{
			ClearFloorRestingEdgeSlide();
		}
	}
}

void UJamCharacterMovementComponent::ClearFloorRestingEdgeSlide()
{
	ActiveFloorSlideBody.Reset();
	ActiveFloorSlideDirX = 0.0f;
	bFloorSlideTriedOpposite = false;
}
