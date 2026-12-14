#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/JamPuzzleTypes.h"
#include "PropertyBlock.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;
namespace JamStone { struct FArtifact; }
class UTextRenderComponent;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBlockPropertyAppliedSignature, EPuzzleProperty, AppliedProperty);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnBlockDestroyedSignature, APropertyBlock*, DestroyedBlock);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnBlockPropertyLockedSignature, APropertyBlock*, LockedBlock, EPuzzleGroup, Group, EPuzzleProperty, LockedProperty);

/**
 * Universal reusable puzzle block actor.
 * Designers configure Group, BlockId, and BlockDimensions; runtime property is inherited
 * exclusively from UJamRunSubsystem via ARoomManager (no authored color overrides).
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API APropertyBlock : public AActor
{
	GENERATED_BODY()

public:
	APropertyBlock();

	/** Fired after this block applies a new group property (for Blueprint VFX/audio). */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle Block|Events")
	FOnBlockPropertyAppliedSignature OnBlockPropertyApplied;

	/** Fired once when this block instance is destroyed. */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle Block|Events")
	FOnBlockDestroyedSignature OnBlockDestroyed;

	/** Fired when a lockable block permanently locks into an eligible property during player manipulation. */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle Block|Events")
	FOnBlockPropertyLockedSignature OnPropertyLocked;

	UFUNCTION(BlueprintPure, Category = "Puzzle Block")
	EPuzzleGroup GetGroup() const { return Group; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Block")
	FName GetBlockId() const { return BlockId; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Block")
	FVector GetBlockDimensions() const { return BlockDimensions; }

	/** Read-only current property inherited from this block's permanent linked group. */
	UFUNCTION(BlueprintPure, Category = "Puzzle Block|State")
	EPuzzleProperty GetCurrentProperty() const { return CurrentProperty; }

	/** Returns true while this instance has not been destroyed. */
	UFUNCTION(BlueprintPure, Category = "Puzzle Block|State")
	bool IsAlive() const { return bIsAlive; }

	/** Returns true if this block is configured to lock on eligible player transformations. */
	UFUNCTION(BlueprintPure, Category = "Puzzle Block|Locking")
	bool CanPermanentlyLockProperty() const { return bCanPermanentlyLockProperty; }

	/** Returns the bitmask of properties that can trigger permanent locking on this instance. */
	UFUNCTION(BlueprintPure, Category = "Puzzle Block|Locking")
	uint8 GetAllowedLockPropertiesMask() const { return AllowedLockProperties; }

	/** Returns true if applying CandidateProperty by player manipulation would permanently lock this instance. */
	UFUNCTION(BlueprintPure, Category = "Puzzle Block|Locking")
	bool WouldPropertyTriggerLock(EPuzzleProperty CandidateProperty) const;

	/** Returns true once this block instance has permanently locked its property for the current room attempt. */
	UFUNCTION(BlueprintPure, Category = "Puzzle Block|Locking")
	bool IsPropertyLocked() const { return bIsPropertyLocked; }

	/** Returns the locked property when IsPropertyLocked() is true, or Neutral otherwise. */
	UFUNCTION(BlueprintPure, Category = "Puzzle Block|Locking")
	EPuzzleProperty GetLockedProperty() const { return LockedProperty; }

	/** Returns true when this block is currently eligible for Green laser grab (Sprint 1B). */
	UFUNCTION(BlueprintPure, Category = "Puzzle Block|State")
	bool CanGrab() const { return bIsAlive && CurrentProperty == EPuzzleProperty::Green; }

	/** Returns the top support collider (active when Blue or resting Green). */
	UBoxComponent* GetTopSupportCollider() const { return TopSupportCollider; }

	/** Returns true when this Green cube is currently falling under gravity. */
	UFUNCTION(BlueprintPure, Category = "Puzzle Block|Physics")
	bool IsFallingUnderGravity() const { return bIsFallingUnderGravity; }

	/** True when this block sits on solid support (floor, ramp, plate, or Blue/resting Green block). */
	bool HasGravityFloorSupport(FVector* OutSupportSnapLoc = nullptr) const;

	/** Evaluates whether gravity should be active and wakes/sleeps Tick accordingly. */
	void WakeGravityUpdate();

	/** Marks held state so gravity does not fight active ManipulationComponent drag. */
	void SetHeldByPlayer(bool bInHeld);

	/** Enables/disables off-plane collisionless travel while carried through an internal wall stairwell. */
	void SetCarriedInWallStairwell(bool bInCarried);

	/** Returns the lateral body collider. */
	UBoxComponent* GetBodyCollider() const { return BodyCollider; }

	/** Returns the query-only laser targeting collider. */
	UBoxComponent* GetLaserTargetCollider() const { return LaserTargetCollider; }

	/** Applies property state from ARoomManager/UJamRunSubsystem. Internal authoritative path only. Returns true if changed. */
	bool ApplyProperty(EPuzzleProperty NewProperty, bool bFromPlayerManipulation = false);

	/** Restores transform, visibility, collision, living status, and property from room entry snapshot. */
	void RestoreFromEntrySnapshot(const FTransform& InitialTransform, EPuzzleProperty RestoredProperty);

	/** Applies visual-only manipulation preview highlight without altering property state or collision. */
	void SetPreviewHighlight(bool bHighlighted, EPuzzleProperty InPreviewProperty);

	UFUNCTION(BlueprintPure, Category = "Puzzle Block|State")
	bool IsPreviewHighlighted() const { return bIsPreviewHighlighted; }

	UFUNCTION(BlueprintPure, Category = "Puzzle Block|State")
	EPuzzleProperty GetPreviewHighlightProperty() const { return PreviewHighlightProperty; }

	/** Idempotent single-instance destruction (used by Red top-contact and Red wall interact). */
	UFUNCTION(BlueprintCallable, Category = "Puzzle Block|Actions")
	void DestroyInstance();

#if WITH_AUTOMATION_TESTS
	/** Configures test block metadata prior to FinishSpawning/BeginPlay. */
	void ConfigureForTest(EPuzzleGroup InGroup, FName InBlockId, const FVector& InDimensions);

	/** Configures permanent property-locking rules for automated tests. */
	void ConfigureLockingForTest(bool bInCanLock, uint8 InAllowedLockPropertiesMask);
#endif

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Permanent linked group identity (X, Triangle, Circle). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle Block")
	EPuzzleGroup Group = EPuzzleGroup::X;

	/** Unique stable identifier within the room (required for validation and snapshots). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle Block")
	FName BlockId = NAME_None;

	/** Full block dimensions in Unreal units (cm): X width, Y depth, Z height. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle Block", meta = (ClampMin = "20.0"))
	FVector BlockDimensions = FVector(100.0f, 100.0f, 100.0f);

	/** When true, the first player-triggered group change into AllowedLockProperties permanently locks this block for the room attempt. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle Block|Locking")
	bool bCanPermanentlyLockProperty = false;

	/** Subset of Red/Blue/Green properties eligible to permanently lock this instance. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle Block|Locking", meta = (Bitmask, BitmaskEnum = "/Script/JamStarter.EPuzzlePropertyMask", EditCondition = "bCanPermanentlyLockProperty"))
	uint8 AllowedLockProperties = 0;

	/** Optional sound cue played when this instance permanently locks. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Locking")
	TObjectPtr<USoundBase> LockConfirmSound;

	/** Optional world-space sound played when this instance is destroyed (Red break / drop). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Audio")
	TObjectPtr<USoundBase> DestroySound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> ImpactSound;

	/** Enables vertical 2.5D gravity when this block is Green and unsupported. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Block|Physics")
	bool bSimulateGravityWhenGreen = true;

	/** Vertical downward gravity acceleration (cm/s^2) while falling in Green state. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Block|Physics", meta = (ClampMin = "100.0"))
	float GravityAccelerationZ = 980.0f;

	/** Maximum downward falling speed (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle Block|Physics", meta = (ClampMin = "200.0"))
	float MaxFallSpeedZ = 1800.0f;

	/** Thickness of the Blue-only top support cap (clamped to <= half block height). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Collision", meta = (ClampMin = "2.0", ClampMax = "20.0"))
	float BlueTopCapThickness = 6.0f;

	/** Optional base material supporting a vector parameter named by ColorParameterName. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Visuals")
	TObjectPtr<UMaterialInterface> BaseMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Visuals")
	FName ColorParameterName = TEXT("Color");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Visuals")
	FName HighlightColorParameterName = TEXT("HighlightColor");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Visuals")
	FName HighlightStrengthParameterName = TEXT("HighlightStrength");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Visuals", meta = (ClampMin = "0.0"))
	float PreviewHighlightStrength = 0.65f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Visuals")
	FLinearColor NeutralColor = FLinearColor(0.35f, 0.37f, 0.40f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Visuals")
	FLinearColor RedColor = FLinearColor(0.82f, 0.16f, 0.16f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Visuals")
	FLinearColor BlueColor = FLinearColor(0.14f, 0.42f, 0.88f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Puzzle Block|Visuals")
	FLinearColor GreenColor = FLinearColor(0.14f, 0.65f, 0.30f, 1.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle Block|Components")
	TObjectPtr<USceneComponent> RootScene;

	/** Visual mesh only (NoCollision). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle Block|Components")
	TObjectPtr<UStaticMeshComponent> BlockMesh;

	/** Camera-facing group symbol indicator (+Y face). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle Block|Components")
	TObjectPtr<UTextRenderComponent> SymbolText;

	/** Non-colliding visual bezel indicating lockable / locked instances. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle Block|Components")
	TObjectPtr<UStaticMeshComponent> LockTrimMesh;

	/** Camera-facing lock status indicator (+Y face). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle Block|Components")
	TObjectPtr<UTextRenderComponent> LockIndicatorText;

	/** Query-only bounds for cursor/player laser targeting (ignores Pawn). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle Block|Components")
	TObjectPtr<UBoxComponent> LaserTargetCollider;

	/** Disjoint top support cap enabled exclusively when CurrentProperty == Blue. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle Block|Components")
	TObjectPtr<UBoxComponent> TopSupportCollider;

	/** Lateral blocking body below TopSupportCollider (unwalkable slope override). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle Block|Components")
	TObjectPtr<UBoxComponent> BodyCollider;

	/** Overlap sensor on top face enabled exclusively when CurrentProperty == Red. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Puzzle Block|Components")
	TObjectPtr<UBoxComponent> RedTopTrigger;

private:
	UFUNCTION()
	void HandleRedTopBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleBodyHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit);

	void TryDestroyRedFromTopContact(AActor* OtherActor);

	TSharedPtr<JamStone::FArtifact> Artifact;
	void SyncDimensionsAndSymbol();
	void UpdateVisualAppearance();
	void UpdateCollisionState();
	void NotifyStandingCharactersOfSupportLoss();
	bool WouldOverlapAnyCharacterAt(const FVector& CandidateCenter) const;
	FLinearColor GetColorForProperty(EPuzzleProperty Property) const;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Puzzle Block|State", meta = (AllowPrivateAccess = "true"))
	EPuzzleProperty CurrentProperty = EPuzzleProperty::Neutral;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Puzzle Block|State", meta = (AllowPrivateAccess = "true"))
	bool bIsAlive = true;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Puzzle Block|Locking", meta = (AllowPrivateAccess = "true"))
	bool bIsPropertyLocked = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Puzzle Block|Locking", meta = (AllowPrivateAccess = "true"))
	EPuzzleProperty LockedProperty = EPuzzleProperty::Neutral;

	bool bIsPreviewHighlighted = false;
	EPuzzleProperty PreviewHighlightProperty = EPuzzleProperty::Neutral;
	float VerticalVelocityZ = 0.0f;
	bool bIsFallingUnderGravity = false;
	bool bIsHeldByPlayer = false;
	bool bIsCarriedInWallStairwell = false;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LockTrimMaterial;
};
