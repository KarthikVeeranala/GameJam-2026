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
		const float AnchorX = FollowTarget.IsValid() ? FollowTarget->GetActorLocation().X : GetActorLocation().X;
		OverviewPanX = (OverviewMinX <= OverviewMaxX) ? FMath::Clamp(AnchorX, OverviewMinX, OverviewMaxX) : AnchorX;
	}
}

void ARoomCameraActor::PanOverviewByWheel(float WheelAxisDelta)
{
	if (CameraMode != ERoomCameraMode::RoomOverview || FMath::IsNearlyZero(WheelAxisDelta))
	{
		return;
	}

	// Scroll wheel up (+1) scans right (+X); scroll down (-1) scans left (-X), clamped to room overview limits.
	OverviewPanX += WheelAxisDelta * OverviewPanStep;
	if (OverviewMinX <= OverviewMaxX)
	{
		OverviewPanX = FMath::Clamp(OverviewPanX, OverviewMinX, OverviewMaxX);
	}
}

FVector ARoomCameraActor::ComputeDesiredCameraLocation() const
{
	if (CameraMode == ERoomCameraMode::RoomOverview)
	{
		const float ClampedX = (OverviewMinX <= OverviewMaxX) ? FMath::Clamp(OverviewPanX, OverviewMinX, OverviewMaxX) : OverviewPanX;
		return FVector(ClampedX, OverviewDistanceY, OverviewOffsetZ);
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
