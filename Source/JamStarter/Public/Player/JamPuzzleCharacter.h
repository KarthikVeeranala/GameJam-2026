#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Core/JamPuzzleTypes.h"
#include "JamPuzzleCharacter.generated.h"

class AJamPuzzlePlayerController;
class APropertyBlock;
class AWallStairwellActor;
class UInputAction;
class UJamCharacterMovementComponent;
class UManipulationComponent;
class USoundBase;
class UStaticMeshComponent;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWallStairwellHintChanged, const FString&, NewHintText);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWallStairwellTraversalChanged, bool, bIsTraversing);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWallStairwellPromptStateChanged, const FWallStairwellPromptState&, PromptState);

/**
 * Playable 2.5D puzzle character constrained to the X/Z gameplay plane.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamPuzzleCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	explicit AJamPuzzleCharacter(const FObjectInitializer& ObjectInitializer);

	/** Returns the custom plane-constrained movement component. */
	UFUNCTION(BlueprintPure, Category = "Movement")
	UJamCharacterMovementComponent* GetJamMovementComponent() const;

	/** Returns the cursor-directed manipulation component. */
	UFUNCTION(BlueprintPure, Category = "Manipulation")
	UManipulationComponent* GetManipulationComponent() const { return ManipulationComponent; }

	/** Attempts to enter an overlapping AWallStairwellActor (bAscending=true for W, false for S). */
	UFUNCTION(BlueprintCallable, Category = "Wall Stairwell")
	bool TryEnterWallStairwell(bool bAscending);

	/** Returns true while walking through an interior AWallStairwellActor passage. */
	UFUNCTION(BlueprintPure, Category = "Wall Stairwell")
	bool IsTraversingWallStairwell() const { return bIsTraversingWallStairwell; }

	/** Returns an interaction prompt when standing at a wall stairwell doorway, or empty string otherwise. */
	UFUNCTION(BlueprintPure, Category = "Wall Stairwell")
	FString GetWallStairwellHintText() const;

	/** Returns prompt availability, traversal state, hint text, and eligible doorway world location. */
	UFUNCTION(BlueprintPure, Category = "Wall Stairwell")
	FWallStairwellPromptState GetWallStairwellPromptState() const;

	/** Returns the eligible stairwell doorway world location (ZeroVector when no prompt is active). */
	UFUNCTION(BlueprintPure, Category = "Wall Stairwell")
	FVector GetWallStairwellPromptWorldLocation() const;

	/** Broadcast ONLY when the effective wall-stairwell prompt text changes. */
	UPROPERTY(BlueprintAssignable, Category = "Wall Stairwell|Events")
	FOnWallStairwellHintChanged OnWallStairwellHintChanged;

	/** Broadcast ONLY when entering or exiting an interior wall-stairwell traversal. */
	UPROPERTY(BlueprintAssignable, Category = "Wall Stairwell|Events")
	FOnWallStairwellTraversalChanged OnWallStairwellTraversalChanged;

	/** Broadcast ONLY when prompt availability, traversal flag, hint text, or doorway world position changes. */
	UPROPERTY(BlueprintAssignable, Category = "Wall Stairwell|Events")
	FOnWallStairwellPromptStateChanged OnWallStairwellPromptStateChanged;

	/** Re-evaluates stairwell overlap state and broadcasts OnWallStairwellHintChanged if changed. */
	UFUNCTION(BlueprintCallable, Category = "Wall Stairwell")
	void RefreshWallStairwellHint();

	/** Safely aborts any in-progress wall-stairwell traversal (called on retry, failure, or teardown). */
	UFUNCTION(BlueprintCallable, Category = "Wall Stairwell")
	void CancelWallStairwellTraversal();

	/** Triggers a short multi-syllable robotic mumble/chirp phrase (gated by cooldown & lock state). */
	UFUNCTION(BlueprintCallable, Category = "Audio|Chatter")
	void TriggerRobotChatter(int32 PhraseVariant = 0, bool bBypassCooldown = false);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void OnJumped_Implementation() override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Optional non-colliding visual mesh for greybox testing and Blueprint customization. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> VisualMesh;

	/** Cursor-directed laser targeting, preview, confirmation, and block manipulation component. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Manipulation")
	TObjectPtr<UManipulationComponent> ManipulationComponent;

	/** Enhanced Input action for horizontal movement along world X (+X right, -X left). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	/** Enhanced Input action for jumping. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	/** Selects Red manipulation property (1). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SelectRedAction;

	/** Selects Blue manipulation property (2). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SelectBlueAction;

	/** Selects Green manipulation property (3). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SelectGreenAction;

	/** Confirms group property change on targeted block (LMB). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ConfirmManipulationAction;

	/** Grabs/releases individual Green block or destroys individual Red block (E). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	/** Toggles pulled-back Map Overview camera mode (Tab). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ToggleOverviewAction;

	/** Pans Overview camera horizontally via mouse wheel. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> PanOverviewAction;

	/** Enters a lower wall-stairwell doorway and climbs to the upper terrace (W). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Stairwell")
	TObjectPtr<UInputAction> WallStairwellUpAction;

	/** Descends an upper wall-stairwell doorway back down to the lower terrace (S). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input|Stairwell")
	TObjectPtr<UInputAction> WallStairwellDownAction;

	/** Logs jump apex height and horizontal displacement in non-shipping builds for layout calibration. */
	UPROPERTY(EditDefaultsOnly, Category = "Debug|Metrics")
	bool bLogJumpMetrics = true;

	/** Configurable spatial/grounded gameplay sounds assigned cleanly in BP_JamPuzzleCharacter or C++ defaults. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> JumpSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> LandSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> WallStairwellSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> LockedStairwellSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> FootstepSounds;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio")
	TObjectPtr<USoundBase> FootstepServoSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio|Chatter")
	TObjectPtr<USoundBase> ChatterPrimarySound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio|Chatter")
	TObjectPtr<USoundBase> ChatterCuriousSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio|Chatter")
	bool bEnableRobotChatter = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "40.0"))
	float FootstepStrideDistance = 135.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Audio", meta = (ClampMin = "0.0", ClampMax = "1.5"))
	float FootstepVolume = 0.78f;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleJumpStart();
	void HandleSelectRed();
	void HandleSelectBlue();
	void HandleSelectGreen();
	void HandleConfirmManipulation();
	void HandleInteract();
	void HandleToggleOverview();
	void HandlePanOverview(const FInputActionValue& Value);
	void HandleWallStairwellUp();
	void HandleWallStairwellDown();
	void UpdateWallStairwellTraversal(float DeltaSeconds);
	void FinishWallStairwellTraversal();
	bool FindSafeStairwellCarriedPlacement(const AWallStairwellActor* Stairwell, const APropertyBlock* Carried, const FVector& DestPlayerPos, float BlockOffsetX, float BlockOffsetZ, FVector& OutChosenLoc) const;
	void QueueRobotSyllable(float DelaySeconds, float PitchMultiplier, float VolumeMultiplier, bool bUseCuriousVoice = false);
	void UpdateRobotChatter(float DeltaSeconds);

	UFUNCTION()
	void HandleManipulationFeedbackForChatter(bool bSucceeded, EManipulationRejectionReason RejectionReason, const FString& FeedbackMessage);

	UFUNCTION()
	void HandleHeldBlockChangedForChatter(APropertyBlock* NewHeldBlock);

	struct FRobotChatterNote
	{
		float DelayRemaining = 0.0f;
		float Pitch = 1.0f;
		float Volume = 0.30f;
		bool bUseCuriousVoice = false;
	};
	TArray<FRobotChatterNote> PendingChatterNotes;
	float IdleChatterCountdown = 5.5f;
	float LastChatterCooldownRemaining = 0.0f;
	int32 ChatterPatternCursor = 0;

	UPROPERTY(Transient)
	TWeakObjectPtr<AWallStairwellActor> ActiveWallStairwell;

	UPROPERTY(Transient)
	TWeakObjectPtr<APropertyBlock> CarriedStairwellBlock;

	TArray<FVector> WallStairwellWaypoints;
	int32 CurrentStairwellWaypointIndex = 0;
	bool bIsTraversingWallStairwell = false;
	float CarriedBlockOffsetX = 0.0f;
	float CarriedBlockOffsetZ = 0.0f;
	float FootstepDistanceAccum = 0.0f;
	float LastFootstepActorX = 0.0f;
	int32 FootstepSoundIndex = 0;
	bool bHasFootstepSampleX = false;
	FString CachedWallStairwellHint;
	FWallStairwellPromptState CachedWallStairwellPromptState;

#if !UE_BUILD_SHIPPING
	bool bTrackingJump = false;
	FVector JumpStartLocation = FVector::ZeroVector;
	float JumpPeakZ = 0.0f;
#endif
};
