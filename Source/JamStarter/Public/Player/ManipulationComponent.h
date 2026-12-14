#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/JamPuzzleTypes.h"
#include "ManipulationComponent.generated.h"

class APropertyBlock;
class UJamRunSubsystem;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USoundBase;
class UStaticMesh;
class UStaticMeshComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSelectedPropertyChanged, EPuzzleProperty, NewProperty);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnManipulationTargetChanged, APropertyBlock*, NewTarget, bool, bInRangeAndLOS);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnManipulationPreviewChanged, const FManipulationPreviewState&, PreviewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnManipulationFeedback, bool, bSucceeded, EManipulationRejectionReason, RejectionReason, const FString&, FeedbackMessage);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHeldBlockChanged, APropertyBlock*, NewHeldBlock);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnLaserBeamUpdated, FVector, StartPoint, FVector, EndPoint, bool, bHasTarget, bool, bTargetValid, EPuzzleProperty, ActiveProperty);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnManipulationLockChanged, bool, bIsLocked);

/**
 * Owns cursor-directed laser targeting, direct range/LOS validation,
 * manipulation previews/confirmations, Overview locking, and E-attached horizontal Green Push/Pull + Red break.
 */
UCLASS(ClassGroup = (Puzzle), meta = (BlueprintSpawnableComponent))
class JAMSTARTER_API UManipulationComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UManipulationComponent();

	/** Maximum distance (cm) from player manipulation origin to direct laser hit point. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Manipulation|Config", meta = (ClampMin = "50.0"))
	float DirectManipulationRange = 300.0f;

	/** Maximum horizontal air gap (cm) between player capsule side and a Green block face to allow contact-only grab/push/pull. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Manipulation|Config", meta = (ClampMin = "5.0"))
	float MaxGrabRadius = 25.0f;

	/** Target flush contact gap (cm) between player capsule side and block face when snapping on Green grab. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Manipulation|Config", meta = (ClampMin = "0.5", ClampMax = "15.0"))
	float GrabFlushPadding = 2.0f;

	/** Fixed gameplay plane Y coordinate matching UJamCharacterMovementComponent::FixedPlaneY. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Manipulation|Config")
	float PlaneY = 0.0f;

	/** Vertical offset (cm) above owning actor center for laser/LOS origin. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Manipulation|Config")
	float ManipulationOriginZOffset = 0.0f;

	/** Maximum camera deprojection trace distance for cursor target picking. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Manipulation|Config", meta = (ClampMin = "1000.0"))
	float MaxCursorTraceDistance = 50000.0f;

	/** Speed multiplier while pushing/pulling an attached Green block with A/D. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Manipulation|Config", meta = (ClampMin = "0.1", ClampMax = "1.5"))
	float PushPullSpeedScale = 0.35f;

	/** Visual Y offset for cosmetic beam mesh so it renders cleanly in front of Y=0 blocks without self-occlusion. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Manipulation|Visuals")
	float CosmeticBeamYOffset = 15.0f;

	/** Thickness (cm) of the lightweight Shipping-compatible laser beam mesh. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Manipulation|Visuals", meta = (ClampMin = "1.0"))
	float LaserBeamThickness = 4.0f;

	/** Configurable gameplay SFX for Green grab/release/slide and subtle laser target acquire. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Manipulation|Audio")
	TObjectPtr<USoundBase> GreenGrabSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Manipulation|Audio")
	TObjectPtr<USoundBase> GreenReleaseSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Manipulation|Audio")
	TObjectPtr<USoundBase> GreenSlideSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Manipulation|Audio")
	TObjectPtr<USoundBase> TargetLaserHumSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Manipulation|Audio", meta = (ClampMin = "10.0"))
	float SlideSoundDistanceStep = 48.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Manipulation|Audio", meta = (ClampMin = "0.05"))
	float SlideSoundCooldown = 0.22f;

	UPROPERTY(BlueprintAssignable, Category = "Manipulation|Events")
	FOnSelectedPropertyChanged OnSelectedPropertyChanged;

	UPROPERTY(BlueprintAssignable, Category = "Manipulation|Events")
	FOnManipulationTargetChanged OnTargetChanged;

	UPROPERTY(BlueprintAssignable, Category = "Manipulation|Events")
	FOnManipulationPreviewChanged OnPreviewChanged;

	UPROPERTY(BlueprintAssignable, Category = "Manipulation|Events")
	FOnManipulationFeedback OnManipulationFeedback;

	UPROPERTY(BlueprintAssignable, Category = "Manipulation|Events")
	FOnHeldBlockChanged OnHeldBlockChanged;

	UPROPERTY(BlueprintAssignable, Category = "Manipulation|Events")
	FOnLaserBeamUpdated OnLaserBeamUpdated;

	/** Broadcast ONLY when the effective manipulation lock state changes across all active lock reasons. */
	UPROPERTY(BlueprintAssignable, Category = "Manipulation|Events")
	FOnManipulationLockChanged OnManipulationLockChanged;

	/** Sets or clears a specific independent manipulation lock reason (Overview, Stairwell, Pause, Failure, Transition, CampaignComplete). */
	void SetManipulationLockReason(EManipulationLockReason Reason, bool bLocked);

	/** Returns true if a specific lock reason is currently active. */
	bool HasManipulationLockReason(EManipulationLockReason Reason) const;

	/** Clears all active manipulation lock reasons (used on room entry/retry restoration). */
	void ClearAllManipulationLocks();

	/** Emits a standardized player feedback message (used for contextual rejections such as obstructed stairwell exits). */
	void NotifyExternalFeedback(bool bSucceeded, EManipulationRejectionReason Reason, const FString& FeedbackMessage);

	/** Locks/unlocks manipulation via the External lock reason (releases held block and clears beam/previews). */
	UFUNCTION(BlueprintCallable, Category = "Manipulation|Actions")
	void SetManipulationLocked(bool bLocked);

	UFUNCTION(BlueprintPure, Category = "Manipulation|State")
	bool IsManipulationLocked() const { return ManipulationLockMask != 0; }

	/** Selects active manipulation property (Red, Blue, or Green only). Does not mutate world state. */
	UFUNCTION(BlueprintCallable, Category = "Manipulation|Actions")
	bool SelectProperty(EPuzzleProperty NewProperty);

	/** Revalidates target, LOS, range, and point balance, then commits a single group change if valid. */
	UFUNCTION(BlueprintCallable, Category = "Manipulation|Actions")
	bool ConfirmManipulation();

	/** Attaches/detaches an individual platform-supported Green block or destroys an individual Red block (E key). */
	UFUNCTION(BlueprintCallable, Category = "Manipulation|Actions")
	bool Interact();

	/** Immediately detaches any currently held Green block at its current platform position. */
	UFUNCTION(BlueprintCallable, Category = "Manipulation|Actions")
	void ReleaseHeldBlock();

	/** Moves both the player and attached Green block horizontally along its supporting platform using A/D input. */
	bool MoveAttachedBlockAndPlayerHorizontally(float AxisInput, float DeltaSeconds);

	/** Moves both the player and attached Green block together by DesiredDeltaX along the supporting platform. */
	UFUNCTION(BlueprintCallable, Category = "Manipulation|Grab")
	bool MovePlayerAndHeldBlockByDeltaX(float DesiredDeltaX);

	/** Returns true when Block has valid permanent or Blue platform support beneath both bottom corners at CandidateLocation. */
	UFUNCTION(BlueprintPure, Category = "Manipulation|Grab")
	bool IsBlockSupportedOnPlatform(const APropertyBlock* Block, const FVector& CandidateLocation) const;

	/** Computes world intersection between a ray and the fixed Y=TargetPlaneY plane. Returns false if parallel or behind ray origin. */
	UFUNCTION(BlueprintPure, Category = "Manipulation|Targeting")
	static bool IntersectRayWithPlaneY(const FVector& RayOrigin, const FVector& RayDirection, float TargetPlaneY, FVector& OutPlanePoint);

	/** Evaluates cursor targeting and player-origin LOS/range from an arbitrary world camera ray (used by PlayerController mouse and tests). */
	UFUNCTION(BlueprintCallable, Category = "Manipulation|Targeting")
	void UpdateTargetingFromWorldRay(const FVector& RayOrigin, const FVector& RayDirection);

	/** Evaluates targeting from a world ray without marking it as an explicit per-frame test override. */
	void EvaluateTargetingFromWorldRay(const FVector& RayOrigin, const FVector& RayDirection);

	/** Updates targeting from the owning PlayerController's current mouse cursor position. */
	void UpdateTargetingFromPlayerCursor();

	/** Returns the player's manipulation origin snapped to PlaneY. */
	UFUNCTION(BlueprintPure, Category = "Manipulation|Targeting")
	FVector GetManipulationOrigin() const;

	UFUNCTION(BlueprintPure, Category = "Manipulation|Targeting")
	APropertyBlock* GetTargetBlock() const { return CurrentTargetBlock.Get(); }

	UFUNCTION(BlueprintPure, Category = "Manipulation|Targeting")
	bool HasValidDirectTarget() const { return CurrentTargetBlock.IsValid() && bHasValidDirectTarget; }

	UFUNCTION(BlueprintPure, Category = "Manipulation|Targeting")
	EManipulationRejectionReason GetTargetRejectionReason() const { return CurrentTargetRejection; }

	UFUNCTION(BlueprintPure, Category = "Manipulation|Targeting")
	float GetTargetDistance() const { return LastTargetDistance; }

	UFUNCTION(BlueprintPure, Category = "Manipulation|Config")
	float GetDirectManipulationRange() const { return DirectManipulationRange; }

	UFUNCTION(BlueprintPure, Category = "Manipulation|Config")
	float GetMaxGrabRadius() const { return MaxGrabRadius; }

	UFUNCTION(BlueprintPure, Category = "Manipulation|Targeting")
	FVector GetLastLaserEndPoint() const { return LastLaserEndPoint; }

	UFUNCTION(BlueprintPure, Category = "Manipulation|Targeting")
	FVector GetLastCursorPlanePoint() const { return LastCursorPlanePoint; }

	UFUNCTION(BlueprintPure, Category = "Manipulation|Preview")
	EPuzzleProperty GetSelectedProperty() const { return SelectedProperty; }

	/** Returns the active room's unlocked property bitmask from UJamRunSubsystem. */
	UFUNCTION(BlueprintPure, Category = "Manipulation|Availability")
	uint8 GetAllowedPropertiesMask() const;

	/** Returns true when Property is non-Neutral and currently unlocked for selection. */
	UFUNCTION(BlueprintPure, Category = "Manipulation|Availability")
	bool IsPropertySelectable(EPuzzleProperty Property) const;

	/** Ensures SelectedProperty remains legal under the active room's allowed properties, falling back cleanly if needed. */
	UFUNCTION(BlueprintCallable, Category = "Manipulation|Availability")
	void EnsureLegalSelectedProperty();

	UFUNCTION(BlueprintPure, Category = "Manipulation|Preview")
	FManipulationPreviewState GetCurrentPreviewState() const { return CurrentPreviewState; }

	UFUNCTION(BlueprintPure, Category = "Manipulation|Grab")
	APropertyBlock* GetHeldBlock() const { return HeldBlock.Get(); }

	UFUNCTION(BlueprintPure, Category = "Manipulation|Grab")
	bool IsHoldingBlock() const { return HeldBlock.IsValid(); }

	// Cosmetic sample only. Input runs before the character and mesh ticks.
	float GetGrabTravelSpeed() const { return IsHoldingBlock() && GrabTravelFrame == GFrameCounter ? GrabTravelSpeed : 0.0f; }

	/** Returns the closest alive, platform-supported Green block currently in physical side-contact range (or nullptr if none). */
	UFUNCTION(BlueprintPure, Category = "Manipulation|Grab")
	APropertyBlock* GetAdjacentGrabbableBlock() const;

	/** Returns true when Block is a supported Green cube immediately beside the player capsule (within MaxGrabRadius). */
	bool IsBlockInGrabContact(const APropertyBlock* Block, float* OutFaceGap = nullptr, bool bAllowHeldSlack = false) const;

	/** Marks/clears whether HeldBlock is actively being carried through an off-plane wall stairwell. */
	void SetHoldingInWallStairwell(bool bInStairwell);

	UFUNCTION(BlueprintPure, Category = "Manipulation|UI")
	FString GetLastFeedbackMessage() const { return LastFeedbackMessage; }

	/** Returns true when current state supports the Interact action (holding block, adjacent Green grab, or laser-targeted Red break). */
	UFUNCTION(BlueprintPure, Category = "Manipulation|UI")
	bool CanInteractWithTarget() const;

	/** Hides the built-in debug LaserBeamMesh cube while preserving beam updates for presentation subsystems. */
	void SetSuppressLegacyLaserBeamMesh(bool bInSuppress);

protected:
	virtual void OnRegister() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UFUNCTION()
	void HandleSubsystemGroupPropertyChanged(EPuzzleGroup Group, EPuzzleProperty OldProperty, EPuzzleProperty NewProperty);

	UFUNCTION()
	void HandleSubsystemManipulationPointsChanged(int32 OldBalance, int32 NewBalance);

	UFUNCTION()
	void HandleSubsystemAllowedPropertiesChanged(uint8 NewAllowedPropertiesMask);

	UFUNCTION()
	void HandleHeldBlockDestroyed(APropertyBlock* DestroyedBlock);

	UJamRunSubsystem* GetRunSubsystem() const;
	void BindSubsystemDelegates();
	void UnbindSubsystemDelegates();
	bool TryGrabBlock(APropertyBlock* Block);
	bool ValidateHeldBlockStillReachable() const;
	bool DoesBlockOverlapPlayerCapsule(const APropertyBlock* Block, const FVector& CandidateLocation) const;
	bool IsPlayerSupportedAtLocation(const FVector& CandidatePlayerLoc, const APropertyBlock* IgnoredBlock, float MaxDropDistance = 42.0f) const;
	bool ResolveBlockSurfaceZ(const APropertyBlock* Block, const FVector& CandidateLocation, float MaxStepUp, float MaxStepDown, float& OutResolvedCenterZ, bool& OutShouldTipOverEdge) const;
	bool StepPlayerHorizontallyWithStairs(const FVector& StartPos, float StepX, const APropertyBlock* IgnoredBlock, FVector& OutNextPos) const;
	bool StepBlockHorizontallyWithStairs(const APropertyBlock* Block, const FVector& StartPos, float StepX, FVector& OutNextPos, const TArray<const AActor*>* AdditionalIgnored = nullptr) const;
	float ComputeMaxHorizontalStepFractionForPlayer(const FVector& PlayerPos, float StepX, const APropertyBlock* IgnoredBlock) const;
	float ComputeMaxHorizontalStepFractionForBlock(const FVector& BlockPos, float StepX, const APropertyBlock* Block, const TArray<const AActor*>* AdditionalIgnored = nullptr) const;
	void GetAllGreenBlockCandidates(TArray<APropertyBlock*>& OutBlocks) const;
	void CollectPushedGreenChain(APropertyBlock* RootBlock, float StepX, const TMap<APropertyBlock*, FVector>& WorkingPositions, const TSet<APropertyBlock*>& ExcludedBlocks, TArray<APropertyBlock*>& OutChain) const;
	void CollectStackedGreenRiders(const TArray<APropertyBlock*>& BaseBlocks, const TMap<APropertyBlock*, FVector>& WorkingPositions, TArray<APropertyBlock*>& OutRiders) const;
	void RefreshPreviewState(bool bForceBroadcast = false);
	void ClearAllPreviewHighlights();
	void EnsureLaserBeamMesh();
	void UpdateLaserBeamVisual(const FVector& StartPoint, const FVector& EndPoint, bool bHasTarget, bool bValidTarget);
	void ClearTargetingState(bool bBroadcastIfChanged);
	FString GetActiveLockFeedbackMessage() const;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CachedBeamMeshAsset;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> CachedBeamBaseMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> LaserBeamMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LaserBeamMaterial;

	TWeakObjectPtr<UJamRunSubsystem> BoundRunSubsystem;
	TWeakObjectPtr<APropertyBlock> CurrentTargetBlock;
	TWeakObjectPtr<APropertyBlock> HeldBlock;
	TArray<TWeakObjectPtr<APropertyBlock>> PreviewedBlocks;
	EPuzzleProperty SelectedProperty = EPuzzleProperty::Blue;
	FManipulationPreviewState CurrentPreviewState;
	EManipulationRejectionReason CurrentTargetRejection = EManipulationRejectionReason::NoTarget;
	uint16 ManipulationLockMask = 0;
	bool bHasValidDirectTarget = false;
	bool bHasActiveBeam = false;
	bool bHoldingInWallStairwell = false;
	bool bSuppressLegacyLaserBeamMesh = false;
	bool bHasExplicitTargetingFrame = false;
	bool bIsTearingDown = false;
	float LastTargetDistance = 0.0f;
	float SlideSoundDistanceAccum = 0.0f;
	float GrabTravelSpeed = 0.0f;
	uint64 GrabTravelFrame = 0;
	double LastSlideSoundTime = -10.0;
	double LastLaserHumTime = -10.0;
	uint64 LastExplicitTargetingFrame = 0;
	FVector LastCursorPlanePoint = FVector::ZeroVector;
	FVector LastLaserEndPoint = FVector::ZeroVector;
	FString LastFeedbackMessage;
};
