#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraActor.h"
#include "RoomCameraActor.generated.h"

UENUM(BlueprintType)
enum class ERoomCameraMode : uint8
{
	FollowPlayer UMETA(DisplayName = "2.5D Follow Player"),
	RoomOverview UMETA(DisplayName = "Map Overview (Pan)")
};

/**
 * Side-on 2.5D room camera (+Y facing -Y so +X is screen-right and +Z is screen-up).
 * Supports close 2.5D player follow framing and a zoomed-out Tab overview pan mode.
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

	/** Switch between Perspective (2.5D depth) and Orthographic projection. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera")
	bool bUseOrthographic = false;

	/** Horizontal field of view in degrees when using Perspective mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera", meta = (EditCondition = "!bUseOrthographic", ClampMin = "10.0", ClampMax = "120.0"))
	float PerspectiveFOV = 45.0f;

	/** Desired orthographic width in world units (cm) when using Orthographic mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera", meta = (EditCondition = "bUseOrthographic", ClampMin = "200.0"))
	float RoomOrthoWidth = 1200.0f;

	/** Optional aspect ratio lock for predictable framing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera")
	bool bLockAspectRatio = true;

	/** Target aspect ratio when bLockAspectRatio is enabled (default 16:9). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera", meta = (EditCondition = "bLockAspectRatio", ClampMin = "0.5", ClampMax = "3.0"))
	float TargetAspectRatio = 1.777778f;

	/** Enables smooth 2.5D follow tracking of the active player pawn. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|2.5D Follow")
	bool bFollowTarget = true;

	/** Camera +Y distance from the gameplay plane in normal 2.5D follow mode (closer feels more platformer-like). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|2.5D Follow", meta = (ClampMin = "400.0"))
	float FollowDistanceY = 1250.0f;

	/** Vertical camera height offset above the player capsule center in Follow mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|2.5D Follow")
	float FollowOffsetZ = 80.0f;

	/** Interpolation speed in normal Follow mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|2.5D Follow", meta = (ClampMin = "0.5"))
	float CameraFollowInterpSpeed = 8.0f;

	/** Clamps camera center within authored room bounds so edges do not drift far past walls. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Bounds")
	bool bClampToRoomBounds = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Bounds")
	float RoomMinX = -950.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Bounds")
	float RoomMaxX = 1450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Bounds")
	float RoomMinZ = -40.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Bounds")
	float RoomMaxZ = 320.0f;

	/** Camera +Y pull-back distance in Tab Map Overview mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Overview", meta = (ClampMin = "800.0"))
	float OverviewDistanceY = 3000.0f;

	/** Vertical camera height in Tab Map Overview mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Overview")
	float OverviewOffsetZ = 100.0f;

	/** Horizontal camera pan limits (X) while scrolling in Tab Overview mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Overview")
	float OverviewMinX = -900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Overview")
	float OverviewMaxX = 1400.0f;

	/** Horizontal pan step (cm) per mouse scroll wheel notch in Overview mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Overview", meta = (ClampMin = "50.0"))
	float OverviewPanStep = 260.0f;

	/** Minimum zoomed-in +Y distance in Overview mode (inspect blocks closely). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Overview", meta = (ClampMin = "800.0"))
	float OverviewMinDistanceY = 1150.0f;

	/** Maximum zoomed-out +Y distance in Overview mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Overview", meta = (ClampMin = "1200.0"))
	float OverviewMaxDistanceY = 4800.0f;

	/** Zoom distance step (cm) per Ctrl+Wheel notch in Overview mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Overview", meta = (ClampMin = "50.0"))
	float OverviewZoomStep = 360.0f;

	/** Interpolation speed when pulling back/returning or scrolling in Overview mode. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Camera|Overview", meta = (ClampMin = "0.5"))
	float OverviewInterpSpeed = 7.0f;

	/** Applies camera projection, FOV/OrthoWidth, and optional side-on alignment. */
	UFUNCTION(BlueprintCallable, Category = "Room Camera")
	void ApplyCameraSettings();

	/** Assigns the target actor tracked in Follow mode and snaps camera immediately to its framed position. */
	UFUNCTION(BlueprintCallable, Category = "Room Camera")
	void SetFollowTargetActor(AActor* NewTarget, bool bSnapImmediately = true);

	/** Toggles between 2.5D FollowPlayer mode and pulled-back Map Overview mode. */
	UFUNCTION(BlueprintCallable, Category = "Room Camera")
	void ToggleOverviewMode();

	UFUNCTION(BlueprintCallable, Category = "Room Camera")
	void SetOverviewMode(bool bEnableOverview);

	/** Pans the camera horizontally across the room when in Overview mode (via mouse wheel). */
	UFUNCTION(BlueprintCallable, Category = "Room Camera")
	void PanOverviewByWheel(float WheelAxisDelta);

	/** Zooms the camera in/out smoothly when in Overview mode (Ctrl + Mouse Wheel or Up/Down). */
	UFUNCTION(BlueprintCallable, Category = "Room Camera")
	void ZoomOverviewByWheel(float WheelAxisDelta);

	UFUNCTION(BlueprintPure, Category = "Room Camera")
	float GetCurrentOverviewDistanceY() const { return CurrentOverviewDistanceY; }

	UFUNCTION(BlueprintPure, Category = "Room Camera")
	float GetEffectiveOverviewMaxDistanceY() const;

	UFUNCTION(BlueprintPure, Category = "Room Camera")
	void GetEffectiveOverviewPanBounds(float& OutMinX, float& OutMaxX) const;

	UFUNCTION(BlueprintPure, Category = "Room Camera")
	bool IsInOverviewMode() const { return CameraMode == ERoomCameraMode::RoomOverview; }

	UFUNCTION(BlueprintPure, Category = "Room Camera")
	ERoomCameraMode GetCameraMode() const { return CameraMode; }

	/** Computes target camera world position for the current mode and bounds. */
	UFUNCTION(BlueprintPure, Category = "Room Camera")
	FVector ComputeDesiredCameraLocation() const;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	ERoomCameraMode CameraMode = ERoomCameraMode::FollowPlayer;
	TWeakObjectPtr<AActor> FollowTarget;
	float OverviewPanX = 0.0f;
	float CurrentOverviewDistanceY = 0.0f;
};
