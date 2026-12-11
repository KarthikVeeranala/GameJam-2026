#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/JamPuzzleTypes.h"
#include "RoomManager.generated.h"

class APropertyBlock;
class UJamRunSubsystem;

/**
 * World-local puzzle room coordinator.
 * Maintains a weak-reference registry of living APropertyBlock instances, applies inherited
 * group state on room entry/registration, and propagates group changes without per-frame actor scans.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API ARoomManager : public AActor
{
	GENERATED_BODY()

public:
	ARoomManager();

	/** Returns the primary ARoomManager in the given world, or nullptr if none exists. */
	static ARoomManager* FindForWorld(UWorld* World);

	/** Registers a block idempotently, validates its BlockId, and applies its group's inherited state. */
	void RegisterBlock(APropertyBlock* Block);

	/** Unregisters a block when destroyed or leaving the world. */
	void UnregisterBlock(APropertyBlock* Block);

	/** Returns all currently registered living blocks belonging to Group. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Room")
	TArray<APropertyBlock*> GetLivingBlocksForGroup(EPuzzleGroup Group) const;

	/** Returns the number of currently registered living blocks in this room. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Room")
	int32 GetRegisteredBlockCount() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleSubsystemGroupPropertyChanged(EPuzzleGroup Group, EPuzzleProperty OldProperty, EPuzzleProperty NewProperty);

	UJamRunSubsystem* GetRunSubsystem() const;
	void BindToSubsystem();
	void UnbindFromSubsystem();
	void PruneStaleBlocks();

	TArray<TWeakObjectPtr<APropertyBlock>> RegisteredBlocks;
	bool bIsBoundToSubsystem = false;
};
