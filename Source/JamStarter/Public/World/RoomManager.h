#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/JamPuzzleTypes.h"
#include "RoomManager.generated.h"

class APropertyBlock;
class APuzzlePressurePlate;
class UJamMechanismReceiverComponent;
class UJamRunSubsystem;
class USoundBase;

USTRUCT()
struct FBlockEntrySnapshot
{
	GENERATED_BODY()

	UPROPERTY()
	TWeakObjectPtr<APropertyBlock> Block;

	FName BlockId = NAME_None;
	FTransform InitialTransform = FTransform::Identity;
};

/**
 * World-local puzzle room coordinator.
 * Maintains a weak-reference registry of living APropertyBlock instances, applies inherited
 * group state on room entry/registration, captures initial room-entry transforms for R retry,
 * and propagates group changes without per-frame actor scans.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API ARoomManager : public AActor
{
	GENERATED_BODY()

public:
	ARoomManager();

	/** Optional authored stable room ID override (uses CampaignRooms metadata when None). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle|Room")
	FName RoomId = NAME_None;

	/** Optional player-facing room display name override (uses CampaignRooms metadata when empty). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle|Room")
	FText RoomDisplayName;

	/** Optional player-facing room objective text override (uses CampaignRooms metadata when empty). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle|Room")
	FText RoomObjective;

	/** Optional safety-net KillZ check below the room (disabled unless enabled for rooms with open bounds). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle|Room")
	bool bEnableKillZFailure = false;

	/** World Z below which the player triggers FellOutOfBounds failure when bEnableKillZFailure is true. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle|Room", meta = (EditCondition = "bEnableKillZFailure"))
	float KillZThreshold = -550.0f;

	/** Optional override restricting selectable properties inside standalone/technical maps not configured via CampaignRooms. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle|Room")
	bool bOverrideAllowedProperties = false;

	/** Allowed manipulation properties when bOverrideAllowedProperties is true. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Puzzle|Room", meta = (Bitmask, BitmaskEnum = "/Script/JamStarter.EPuzzlePropertyMask", EditCondition = "bOverrideAllowedProperties"))
	uint8 AllowedPropertiesOverrideMask = JamPuzzleUtils::AllPropertiesMask;

	/** Configurable ambient sound loop started once per gameplay session without stacking across room loads. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle|Audio")
	TObjectPtr<USoundBase> RoomAmbientSound;

	/** Volume multiplier applied to RoomAmbientSound. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Puzzle|Audio", meta = (ClampMin = "0.0", ClampMax = "1.5"))
	float RoomAmbientVolume = 0.20f;

	/** Returns the primary ARoomManager in the given world, or nullptr if none exists. */
	static ARoomManager* FindForWorld(UWorld* World);

	/** Registers a block idempotently, validates its BlockId, and applies its group's inherited state. */
	void RegisterBlock(APropertyBlock* Block);

	/** Unregisters a block when destroyed or leaving the world. */
	void UnregisterBlock(APropertyBlock* Block);

	/** Records player entry spawn transform if not already captured before possession. */
	void RecordInitialPlayerTransform(const FTransform& PlayerTransform);

	/** Restores all block transforms/alive states, movement/stairwell/held state, and player spawn transform. */
	void RestoreEntrySnapshot();

	/** Returns all currently registered living blocks belonging to Group (including permanently locked ones). */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Room")
	TArray<APropertyBlock*> GetLivingBlocksForGroup(EPuzzleGroup Group) const;

	/** Returns all currently registered living UNLOCKED blocks belonging to Group. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Room")
	TArray<APropertyBlock*> GetUnlockedLivingBlocksForGroup(EPuzzleGroup Group) const;

	/** Evaluates preview/transaction impact counts for Group -> CandidateProperty without mutating state. */
	void EvaluateGroupImpactForProperty(EPuzzleGroup Group, EPuzzleProperty CandidateProperty, int32& OutUnlockedCount, int32& OutLockedCount, int32& OutNewlyLockingCount) const;

	/** Atomically propagates an authoritative group transformation before public delegates notify UI/Manipulation. */
	void PropagateAuthoritativeGroupChange(EPuzzleGroup Group, EPuzzleProperty NewProperty, bool bFromPlayerManipulation, int32& OutUnlockedAffected, int32& OutLockedUnaffected, TArray<FName>& OutNewlyLockedBlockIds);

	/** Registers/unregisters world pressure plates and mechanism receivers for atomic batching and deterministic retry. */
	void RegisterPressurePlate(APuzzlePressurePlate* Plate);
	void UnregisterPressurePlate(APuzzlePressurePlate* Plate);
	APuzzlePressurePlate* FindPressurePlateById(FName PlateId) const;
	void RegisterMechanismReceiver(UJamMechanismReceiverComponent* Receiver);
	void UnregisterMechanismReceiver(UJamMechanismReceiverComponent* Receiver);
	void MarkPressurePlateDirty(APuzzlePressurePlate* Plate);
	void MarkMechanismReceiverDirty(UJamMechanismReceiverComponent* Receiver);

	/** Atomic batching helpers suppressing intermediate plate/mechanism reactions until EndAtomicGroupBatch(). */
	void BeginAtomicGroupBatch();
	void EndAtomicGroupBatch();
	bool IsInAtomicGroupBatch() const { return AtomicGroupBatchDepth > 0; }
	bool IsRestoringSnapshot() const { return bIsRestoringSnapshot; }

	/** Returns the number of currently registered living blocks in this room. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Room")
	int32 GetRegisteredBlockCount() const;

	/** Re-evaluates gravity sleep/wake across all living Green blocks in this room. */
	void WakeAllGreenBlocksGravity();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	UFUNCTION()
	void HandleSubsystemGroupPropertyChanged(EPuzzleGroup Group, EPuzzleProperty OldProperty, EPuzzleProperty NewProperty);

	UJamRunSubsystem* GetRunSubsystem() const;
	void BindToSubsystem();
	void UnbindFromSubsystem();
	void PruneStaleBlocks();
	void CapturePlayerEntryTransformIfMissing();

	TArray<TWeakObjectPtr<APropertyBlock>> RegisteredBlocks;
	TArray<TWeakObjectPtr<APuzzlePressurePlate>> RegisteredPlates;
	TArray<TWeakObjectPtr<UJamMechanismReceiverComponent>> RegisteredMechanisms;
	TArray<TWeakObjectPtr<APuzzlePressurePlate>> DirtyPlates;
	TArray<TWeakObjectPtr<UJamMechanismReceiverComponent>> DirtyMechanisms;
	TArray<FBlockEntrySnapshot> BlockEntrySnapshots;
	FTransform EntryPlayerTransform = FTransform::Identity;
	bool bHasCapturedPlayerEntryTransform = false;
	bool bIsBoundToSubsystem = false;
	bool bIsPropagatingAuthoritativeGroup = false;
	bool bIsRestoringSnapshot = false;
	int32 AtomicGroupBatchDepth = 0;
};
