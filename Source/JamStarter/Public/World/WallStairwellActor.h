#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "WallStairwellActor.generated.h"

class UBoxComponent;
class UJamMechanismReceiverComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Reusable architectural wall-stairwell traversal volume.
 * Players walking horizontally (A/D) pass the doorway normally; pressing W at the bottom
 * doorway enters the enclosed wall staircase and emerges on the upper terrace, while S
 * at the top doorway walks back down cleanly. Parameterized by TopExitLocalOffset for
 * automated per-level architectural construction.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AWallStairwellActor : public AActor
{
	GENERATED_BODY()

public:
	AWallStairwellActor();

	/** Local offset from bottom threshold center to upper doorway threshold center. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall Stairwell")
	FVector TopExitLocalOffset = FVector(-300.0f, 0.0f, 345.0f);

	/** Subtle recessed Y depth (cm) while the character climbs inside the wall behind the cutaway facade. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall Stairwell")
	float InteriorDepthY = -65.0f;

	/** Controlled walking speed (cm/s) inside the enclosed wall stairway. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall Stairwell", meta = (ClampMin = "80.0"))
	float TraversalSpeed = 250.0f;

	/** Half-extents of the bottom/top doorway entry overlap triggers. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall Stairwell")
	FVector EntryTriggerExtent = FVector(50.0f, 80.0f, 95.0f);

	/** Allow walking back down the enclosed wall staircase from the upper doorway using S. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall Stairwell")
	bool bAllowDescendFromTop = true;

	/** When true, entry requires MechanismReceiver activation (active mid-wall climbs still finish safely to Y=0). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall Stairwell|Mechanism")
	bool bRequireMechanismActivation = false;

	/** Draw a glowing Red (locked) / Green (unlocked) frame around doorways requiring mechanism activation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall Stairwell|Visuals")
	bool bShowLockHighlightFrames = true;

	/** Half-width (cm) of the lock highlight doorway border around X=0 and TopExitLocalOffset.X. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall Stairwell|Visuals", meta = (ClampMin = "20.0"))
	float DoorwayFrameHalfWidth = 58.0f;

	/** Height (cm) of the lock highlight doorway border. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall Stairwell|Visuals", meta = (ClampMin = "80.0"))
	float DoorwayFrameHeight = 216.0f;

	/** Recessed Y offset (cm) for doorway highlight borders behind gameplay lane Y=0. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Wall Stairwell|Visuals")
	float DoorwayFrameOffsetY = -56.0f;

	/** Returns 0.0 when visually Red (locked) and 1.0 when visually Green (unlocked). */
	UFUNCTION(BlueprintPure, Category = "Wall Stairwell|Visuals")
	float GetLockVisualGreenBlend() const { return LockVisualGreenBlend; }

	/** Returns true if stairwell entry is unlocked (always true when bRequireMechanismActivation == false). */
	UFUNCTION(BlueprintPure, Category = "Wall Stairwell")
	bool IsStairwellAvailable() const;

	/** Returns true when TestActor stands at a doorway of a currently mechanism-locked stairwell. */
	bool IsActorAtLockedDoorway(const AActor* TestActor, FVector& OutDoorwayLocation) const;

	UFUNCTION(BlueprintPure, Category = "Wall Stairwell|Mechanism")
	UJamMechanismReceiverComponent* GetMechanismReceiver() const { return MechanismReceiver; }

	/** World position of the bottom doorway floor threshold. */
	UFUNCTION(BlueprintPure, Category = "Wall Stairwell")
	FVector GetBottomThresholdWorld() const { return GetActorLocation(); }

	/** World position of the upper doorway floor threshold. */
	UFUNCTION(BlueprintPure, Category = "Wall Stairwell")
	FVector GetTopThresholdWorld() const { return GetActorTransform().TransformPosition(TopExitLocalOffset); }

	/** Returns true when TestActor is overlapping the bottom doorway entry trigger. */
	UFUNCTION(BlueprintPure, Category = "Wall Stairwell")
	bool IsActorAtBottomEntry(const AActor* TestActor) const;

	/** Returns true when TestActor is overlapping the top doorway entry trigger. */
	UFUNCTION(BlueprintPure, Category = "Wall Stairwell")
	bool IsActorAtTopEntry(const AActor* TestActor) const;

	/** Builds the 4-point continuous traversal path (Entry -> InsideWall -> UpperWall -> UpperExit) for PlayerChar. */
	void BuildTraversalPath(bool bAscending, float CapsuleHalfHeight, TArray<FVector>& OutWaypoints) const;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UFUNCTION()
	void HandleMechanismActivationChanged(bool bIsActivated);

	void SynchronizeTriggers();
	void SynchronizeLockFrameVisuals();
	void ApplyLockFrameMaterialParams();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wall Stairwell", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wall Stairwell", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> BottomTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wall Stairwell", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> TopTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Wall Stairwell|Mechanism", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UJamMechanismReceiverComponent> MechanismReceiver;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> LockFrameSegments;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LockFrameMID;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CachedCubeMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> CachedBaseMaterial;

	float LockVisualGreenBlend = 0.0f;
	float StartLockGreenBlend = 0.0f;
	float TargetLockGreenBlend = 0.0f;
	float VisualBlendElapsed = 0.0f;
	bool bVisualRevealDelayActive = false;
};
