#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "RoomCameraActor.generated.h"

/**
 * Fixed whole-room camera positioned on +Y facing -Y so +X appears screen-right and +Z screen-up.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API ARoomCameraActor : public ACameraActor
{
	GENERATED_BODY()

public:
	ARoomCameraActor();

	/** When true, enforces side-on rotation facing -Y (Yaw = -90, Pitch = 0, Roll = 0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera")
	bool bEnforceSideOnOrientation = true;

	/** Switch between Perspective (2.5D depth) and Orthographic projection for framing checks. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera")
	bool bUseOrthographic = false;

	/** Horizontal field of view in degrees when using Perspective mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera", meta = (EditCondition = "!bUseOrthographic", ClampMin = "10.0", ClampMax = "120.0"))
	float PerspectiveFOV = 45.0f;

	/** Desired orthographic width in world units (cm) when using Orthographic mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera", meta = (EditCondition = "bUseOrthographic", ClampMin = "200.0"))
	float RoomOrthoWidth = 2400.0f;

	/** Optional aspect ratio lock for predictable whole-room framing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera")
	bool bLockAspectRatio = true;

	/** Target aspect ratio when bLockAspectRatio is enabled (default 16:9). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera", meta = (EditCondition = "bLockAspectRatio", ClampMin = "0.5", ClampMax = "3.0"))
	float TargetAspectRatio = 1.777778f;

	/** Applies camera projection, FOV/OrthoWidth, and optional side-on alignment. */
	UFUNCTION(BlueprintCallable, Category = "Room Camera")
	void ApplyCameraSettings();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
};
