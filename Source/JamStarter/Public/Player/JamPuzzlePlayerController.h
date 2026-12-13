#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/JamPuzzleTypes.h"
#include "JamPuzzlePlayerController.generated.h"

class AJamPuzzleCharacter;
class ARoomCameraActor;
class UInputAction;
class UInputMappingContext;
class UUserWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCameraOverviewChanged, bool, bInOverviewMode);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnControllerPauseChanged, bool, bIsPaused);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnControlledPawnReady, AJamPuzzleCharacter*, PuzzleCharacter);

/**
 * Player controller for 2.5D puzzle gameplay:
 * - Installs Enhanced Input (including Esc Pause and R Retry).
 * - Owns the single authoritative pause pathway and modal input-mode coordination.
 * - Spawns configurable GameplayHUDWidgetClass (with Shipping-safe UJamFallbackHUDWidget fallback).
 * - Binds the fixed room camera and Tab Overview toggle.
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

	/** Pause toggle action (Esc; must keep bTriggerWhenPaused = true on the InputAction asset). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> PauseAction;

	/** Retry current room snapshot action (R). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> RetryRoomAction;

	/**
	 * Configurable production HUD class spawned once per local player.
	 * Assign WBP_GameHUD in BP_JamPuzzlePlayerController Class Defaults; when unset,
	 * spawns UJamFallbackHUDWidget automatically.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI")
	TSubclassOf<UUserWidget> GameplayHUDWidgetClass;

	/** Map name used by the non-shipping M debug transition shortcut. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Debug")
	FName DebugTransitionMapName = TEXT("L_PersistenceTest");

	UPROPERTY(BlueprintAssignable, Category = "Camera|Events")
	FOnCameraOverviewChanged OnCameraOverviewChanged;

	/** Broadcast whenever pause state toggles through this controller. */
	UPROPERTY(BlueprintAssignable, Category = "Game Flow|Events")
	FOnControllerPauseChanged OnPauseStateChanged;

	/** Broadcast when a valid AJamPuzzleCharacter is possessed and ready for HUD initialization. */
	UPROPERTY(BlueprintAssignable, Category = "UI|Events")
	FOnControlledPawnReady OnControlledPawnReady;

	/** Returns the active local HUD instance spawned for this controller (WBP_GameHUD or UJamFallbackHUDWidget). */
	UFUNCTION(BlueprintPure, Category = "UI")
	UUserWidget* GetGameplayHUDWidget() const { return ActiveGameplayHUD; }

	/** Assigns the fixed room camera as the active view target and binds player tracking. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void BindRoomCamera();

	/** Toggles between normal 2.5D follow camera and pulled-back overview pan mode (Tab). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ToggleCameraOverview();

	/** Pans the camera horizontally or zooms with Ctrl when Overview mode is active (Mouse Wheel). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void PanOverviewCamera(float WheelDelta);

	/** Zooms the camera in/out when Overview mode is active. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ZoomOverviewCamera(float WheelDelta);

	UFUNCTION(BlueprintPure, Category = "Camera")
	bool IsCameraOverviewActive() const;

	UFUNCTION(BlueprintPure, Category = "Camera")
	ARoomCameraActor* GetRoomCameraActor() const { return CachedRoomCamera.Get(); }

	/** Returns true when gameplay is currently paused. */
	UFUNCTION(BlueprintPure, Category = "Game Flow")
	bool IsGamePausedState() const;

	/** Returns true when movement, jumping, overview, and manipulation must be blocked (Paused, Failed, Completed, CampaignCompleted). */
	UFUNCTION(BlueprintPure, Category = "Game Flow")
	bool IsGameplayInputBlocked() const;

	/** Authoritative pause request (safe for UI buttons or Esc key). */
	UFUNCTION(BlueprintCallable, Category = "Game Flow")
	bool RequestPauseGame();

	/** Authoritative resume request (safe for UI buttons or Esc key while paused). */
	UFUNCTION(BlueprintCallable, Category = "Game Flow")
	bool RequestResumeGame();

	/** Toggles between paused and unpaused states. */
	UFUNCTION(BlueprintCallable, Category = "Game Flow")
	bool TogglePauseGame();

	/** Requests immediate room entry-snapshot restoration (unpauses if paused, clears failures). */
	UFUNCTION(BlueprintCallable, Category = "Game Flow")
	bool RequestRetryRoom();

	/** Re-applies cursor and GameAndUI input mode matching current lifecycle state. */
	void RefreshGameplayInputMode();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

private:
	void EnsureGameplayHUD();
	void DestroyGameplayHUD();
	bool SetGamePausedInternal(bool bShouldPause);
	void HandlePauseTriggered();
	void HandleRetryTriggered();
	void HandleCinematicSkipTriggered();

#if !UE_BUILD_SHIPPING
	void DrawDebugManipulationHUD() const;
	void DebugSwitchMap();
#endif

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ActiveGameplayHUD;

	TWeakObjectPtr<ARoomCameraActor> CachedRoomCamera;
};
