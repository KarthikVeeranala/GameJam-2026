#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/JamPuzzleTypes.h"
#include "JamPuzzlePlayerController.generated.h"

class UInputMappingContext;
class ARoomCameraActor;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCameraOverviewChanged, bool, bInOverviewMode);

/**
 * Player controller for 2.5D puzzle gameplay: installs Enhanced Input and locks the fixed room camera.
 * Non-shipping map-transition shortcut (M) and viewport HUD are compiled out in Shipping builds.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamPuzzlePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AJamPuzzlePlayerController();

	/** Enhanced Input mapping context applied to the local player at startup. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	/** Map name used by the non-shipping M debug transition shortcut. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Debug")
	FName DebugTransitionMapName = TEXT("L_PersistenceTest");

	UPROPERTY(BlueprintAssignable, Category = "Camera|Events")
	FOnCameraOverviewChanged OnCameraOverviewChanged;

	/** Assigns the fixed room camera as the active view target and binds player tracking. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void BindRoomCamera();

	/** Toggles between normal 2.5D follow camera and pulled-back overview pan mode (Tab). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ToggleCameraOverview();

	/** Pans the camera horizontally when Overview mode is active (Mouse Wheel). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void PanOverviewCamera(float WheelDelta);

	UFUNCTION(BlueprintPure, Category = "Camera")
	bool IsCameraOverviewActive() const;

	UFUNCTION(BlueprintPure, Category = "Camera")
	ARoomCameraActor* GetRoomCameraActor() const { return CachedRoomCamera.Get(); }

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void SetupInputComponent() override;
#if !UE_BUILD_SHIPPING
	virtual void PlayerTick(float DeltaTime) override;
#endif

private:
#if !UE_BUILD_SHIPPING
	void DrawDebugManipulationHUD() const;
	void DebugSwitchMap();
#endif

	TWeakObjectPtr<ARoomCameraActor> CachedRoomCamera;
};
