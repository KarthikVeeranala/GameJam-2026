#include "World/RoomCameraActor.h"
#include "Camera/CameraComponent.h"

ARoomCameraActor::ARoomCameraActor()
{
	PrimaryActorTick.bCanEverTick = false;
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
