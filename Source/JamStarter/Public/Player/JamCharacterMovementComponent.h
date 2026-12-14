#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "JamCharacterMovementComponent.generated.h"

class UPrimitiveComponent;

/** Tracks a block's colliders temporarily ignored while the character falls through a non-Blue block. */
USTRUCT()
struct FIgnoredBlockBodyEntry
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<UPrimitiveComponent> BodyCollider;

	UPROPERTY()
	TWeakObjectPtr<UPrimitiveComponent> SecondarySupportCollider;

	FVector BoundsMin = FVector::ZeroVector;
	FVector BoundsMax = FVector::ZeroVector;
};

/**
 * Character movement component enforcing the 2.5D X/Z gameplay plane at a fixed Y depth,
 * provisional jump velocity, and bounded component-level collision handling for non-Blue blocks.
 */
UCLASS()
class JAMSTARTER_API UJamCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	UJamCharacterMovementComponent();

	/** Fixed world Y coordinate for the 2.5D gameplay plane. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Plane")
	float FixedPlaneY = 0.0f;

	/** Controlled horizontal slide speed (cm/s) when obstructed atop a floor-resting Neutral/Green block. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Collision", meta = (ClampMin = "50.0"))
	float FloorRestingEdgeSlideSpeed = 350.0f;

	/** Component tag identifying a non-Blue puzzle block BodyCollider. */
	static const FName NonBlueBodyTag;

	/** Applies the X/Z plane constraint and snaps the owning character's Y coordinate to FixedPlaneY. */
	UFUNCTION(BlueprintCallable, Category = "Movement|Plane")
	void ApplyPlaneConstraintAndSnap();

	/**
	 * Called when a supporting Blue block loses support (e.g. Blue -> Non-Blue).
	 * Invalidates the movement base only if this character is currently standing on SupportComp.
	 */
	void NotifyBlockSupportRemoved(UPrimitiveComponent* SupportComp, UPrimitiveComponent* BodyColliderToIgnore);

	/** Called when a block becomes Blue mid-overlap or mid-slide. */
	void NotifyBlockBecameBlue(UPrimitiveComponent* BodyCollider, UPrimitiveComponent* TopSupportCollider);

	/** Removes any active ignore or slide tracking for a destroyed block. */
	void NotifyBlockDestroyed(UPrimitiveComponent* BodyCollider, UPrimitiveComponent* TopSupportCollider);

	/** Clears all temporary block ignore and floor-slide state (called on retry, map transition, or death). */
	void ClearAllIgnoredBlockBodies();

	/** Returns true while the character is actively performing a floor-resting non-Blue edge slide. */
	bool IsPerformingFloorRestingEdgeSlide() const { return ActiveFloorSlideBody.IsValid(); }

protected:
	virtual void InitializeComponent() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void PhysFalling(float deltaTime, int32 Iterations) override;
	virtual void HandleImpact(const FHitResult& Hit, float TimeSlice = 0.0f, const FVector& MoveDelta = FVector::ZeroVector) override;

private:
	UPROPERTY(Transient)
	TArray<FIgnoredBlockBodyEntry> ActiveIgnoredBodies;

	UPROPERTY(Transient)
	TWeakObjectPtr<UPrimitiveComponent> ActiveFloorSlideBody;

	UPROPERTY(Transient)
	TWeakObjectPtr<UPrimitiveComponent> LastWarnedBlockedSlideBody;

	float ActiveFloorSlideDirX = 0.0f;
	bool bFloorSlideTriedOpposite = false;

	bool CanPassThroughVertically(UPrimitiveComponent* BodyCollider) const;
	void PreparePassThroughNonBlueBlocks(float DeltaTime);
	void AddIgnoredBodyCollider(UPrimitiveComponent* BodyCollider);
	void UpdateIgnoredBodyCleanup();

	bool TryStartFloorRestingEdgeSlide(UPrimitiveComponent* BodyCollider);
	bool HasEdgeClearance(UPrimitiveComponent* BodyCollider, float DirX) const;
	void UpdateFloorRestingEdgeSlide(float DeltaTime);
	void ClearFloorRestingEdgeSlide();
};
