#include "World/RoomCameraActor.h"
#include "Camera/CameraComponent.h"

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

void ARoomCameraActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const FVector DesiredLoc = ComputeDesiredCameraLocation();
	const float InterpSpeed = (CameraMode == ERoomCameraMode::RoomOverview) ? OverviewInterpSpeed : CameraFollowInterpSpeed;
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
