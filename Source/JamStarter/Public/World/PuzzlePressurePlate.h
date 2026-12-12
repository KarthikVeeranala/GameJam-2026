#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/JamPuzzleTypes.h"
#include "PuzzlePressurePlate.generated.h"

class ACharacter;
class APropertyBlock;
class UBoxComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;
class UTextRenderComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnPressurePlateStateChangedSignature, APuzzlePressurePlate*, Plate, const FPressurePlateStateInfo&, StateInfo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTimedPressurePlateExpiredSignature, APuzzlePressurePlate*, Plate);

/**
 * Reusable flush architectural pressure plate supporting Hold, Latch, and Timed modes.
 * Maintains physical occupancy separately from Green eligibility so stationary Green->Blue->Green
 * transitions cannot rearm Timed plates without physical departure and re-entry.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API APuzzlePressurePlate : public AActor
{
	GENERATED_BODY()

public:
	APuzzlePressurePlate();

	/** Unique room-local identifier for Level Builder, mechanism wiring, and validation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate")
	FName PlateId = NAME_None;

	/** Hold (Green only), Latch (Player or Green), or Timed (Green only). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate")
	EPressurePlateMode PlateMode = EPressurePlateMode::Hold;

	/** Countdown duration (seconds) when PlateMode == Timed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Pressure Plate|Timed", meta = (ClampMin = "0.5", EditCondition = "PlateMode == EPressurePlateMode::Timed"))
	float TimedDurationSeconds = 5.0f;

	/** Dimensions in cm; top gameplay support sits flush at ActorLocation.Z. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure Plate|Geometry", meta = (ClampMin = "20.0"))
	FVector PlateDimensions = FVector(120.0f, 100.0f, 16.0f);

	/** Fraction of min(block width, plate width) required horizontally to count as occupying. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure Plate|Occupancy", meta = (ClampMin = "0.1", ClampMax = "0.95"))
	float RequiredHorizontalOverlapFraction = 0.40f;

	/** Maximum vertical distance (cm) from plate top surface for block bottom resting contact. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pressure Plate|Occupancy", meta = (ClampMin = "1.0", ClampMax = "25.0"))
	float VerticalContactTolerance = 8.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pressure Plate|Visuals")
	TObjectPtr<UMaterialInterface> BaseMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pressure Plate|Visuals")
	FLinearColor InactiveColor = FLinearColor(0.28f, 0.30f, 0.34f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pressure Plate|Visuals")
	FLinearColor HoldActiveColor = FLinearColor(0.18f, 0.78f, 0.38f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pressure Plate|Visuals")
	FLinearColor LatchActiveColor = FLinearColor(0.20f, 0.68f, 0.95f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pressure Plate|Visuals")
	FLinearColor TimedActiveColor = FLinearColor(0.95f, 0.65f, 0.16f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pressure Plate|Audio")
	TObjectPtr<USoundBase> ActivationSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Pressure Plate|Audio")
	TObjectPtr<USoundBase> DeactivationSound;

	/** Fired whenever active state, timer expiry, or relevant state transitions occur. */
	UPROPERTY(BlueprintAssignable, Category = "Pressure Plate|Events")
	FOnPressurePlateStateChangedSignature OnPlateStateChanged;

	/** Fired specifically when a Timed plate's countdown expires. */
	UPROPERTY(BlueprintAssignable, Category = "Pressure Plate|Events")
	FOnTimedPressurePlateExpiredSignature OnTimedPlateExpired;

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	FName GetPlateId() const { return PlateId; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	EPressurePlateMode GetPlateMode() const { return PlateMode; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	bool IsPlateActive() const { return bIsActive; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	float GetRemainingTime() const { return (PlateMode == EPressurePlateMode::Timed && bIsActive) ? RemainingTime : 0.0f; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	float GetTimedDuration() const { return TimedDurationSeconds; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	int32 GetPhysicalOccupyingBlockCount() const { return PhysicallyOccupyingBlocks.Num(); }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	bool IsPlayerPhysicallyOccupying() const { return bPlayerPhysicallyOccupying; }

	UFUNCTION(BlueprintPure, Category = "Pressure Plate")
	FPressurePlateStateInfo GetPlateStateInfo() const;

	/** Forces synchronous evaluation (or defers when ARoomManager atomic batching is active). */
	void RequestEvaluatePlateState();

	/** Flushes a deferred evaluation at the end of an atomic ARoomManager group batch. */
	void FlushPendingEvaluation();

	/** Clears latches/timers/consumed set and recomputes physical occupancy from the restored world. */
	void ResetAndRecomputeForSnapshot();

#if WITH_AUTOMATION_TESTS
	void ConfigurePlateForTest(FName InPlateId, EPressurePlateMode InMode, float InTimedDuration = 5.0f, const FVector& InDimensions = FVector(120.0f, 100.0f, 16.0f));
#endif

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|Components")
	TObjectPtr<USceneComponent> RootScene;

	/** Solid flush support surface aligned with surrounding floor top (ActorLocation.Z). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|Components")
	TObjectPtr<UBoxComponent> PlateBaseCollider;

	/** Query-only overlap sensor immediately above the flush surface. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|Components")
	TObjectPtr<UBoxComponent> OccupancySensorBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|Components")
	TObjectPtr<UStaticMeshComponent> PlateFrameMesh;

	/** Visual-only pad cap (NoCollision) that animates downward when active without changing collision height. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|Components")
	TObjectPtr<UStaticMeshComponent> PlatePadMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pressure Plate|Components")
	TObjectPtr<UTextRenderComponent> ModeText;

private:
	UFUNCTION()
	void HandleSensorBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleSensorEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	UFUNCTION()
	void HandleCandidateBlockPropertyApplied(EPuzzleProperty AppliedProperty);

	UFUNCTION()
	void HandleCandidateBlockDestroyed(APropertyBlock* DestroyedBlock);

	void SynchronizeComponents();
	void RefreshOccupancyFromSensorOverlaps(bool bInitialSetup);
	void EvaluatePlateState(bool bBroadcastIfChanged, bool bInitialSetup = false);
	bool DoesBlockPhysicallyOccupyPlate(const APropertyBlock* Block) const;
	bool DoesPlayerPhysicallyOccupyPlate(const ACharacter* Char) const;
	void TrackCandidateBlock(APropertyBlock* Block);
	void UntrackCandidateBlock(APropertyBlock* Block);
	void UntrackAllCandidates();
	void UpdateVisuals();
	void UpdateTickEnabled();
	void BroadcastStateChanged();

	TArray<TWeakObjectPtr<APropertyBlock>> CandidateBlocks;
	TArray<TWeakObjectPtr<APropertyBlock>> PhysicallyOccupyingBlocks;
	TArray<TWeakObjectPtr<APropertyBlock>> TimedConsumedBlocks;
	TWeakObjectPtr<ACharacter> CandidatePlayer;

	bool bPlayerPhysicallyOccupying = false;
	bool bIsActive = false;
	bool bHasLatched = false;
	bool bPendingDeferredEval = false;
	float RemainingTime = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FrameMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PadMaterial;
};
