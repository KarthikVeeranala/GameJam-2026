#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/StaticArray.h"
#include "Core/JamPuzzleTypes.h"
#include "JamRunSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnPuzzleGroupPropertyChanged, EPuzzleGroup, Group, EPuzzleProperty, OldProperty, EPuzzleProperty, NewProperty);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnManipulationPointsChanged, int32, OldBalance, int32, NewBalance);

/**
 * Authoritative GameInstance-scoped owner of persistent linked-group states and manipulation points.
 * Stores no world actor pointers so state persists cleanly across map transitions.
 */
UCLASS()
class JAMSTARTER_API UJamRunSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Fired whenever a group's authoritative property changes. */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Events")
	FOnPuzzleGroupPropertyChanged OnGroupPropertyChanged;

	/** Fired whenever the manipulation point balance changes. */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Events")
	FOnManipulationPointsChanged OnManipulationPointsChanged;

	/** Returns the current authoritative property of a linked group. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|State")
	EPuzzleProperty GetGroupProperty(EPuzzleGroup Group) const;

	/** Returns the current global manipulation point balance. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Economy")
	int32 GetManipulationPoints() const { return ManipulationPoints; }

	/** Returns the current room index in the active run. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Progression")
	int32 GetCurrentRoomIndex() const { return CurrentRoomIndex; }

	/** Returns the provisional cost per successful group change. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Economy")
	int32 GetChangeCost() const { return PrototypeChangeCost; }

	/** Authoritative validation shared by manipulation preview and confirmation. Does not mutate state or debit points. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Economy")
	bool CanChangeGroupProperty(EPuzzleGroup Group, EPuzzleProperty NewProperty, EManipulationRejectionReason& OutReason, int32& OutCost) const;

	/**
	 * Authoritative production group-change transaction.
	 * Rejects Neutral, no-op (same property), and insufficient balance without partial debit.
	 * Returns true only if the group state changed and cost was debited once.
	 */
	bool TryChangeGroupProperty(EPuzzleGroup Group, EPuzzleProperty NewProperty);

	/** Updates the tracked room index on room transitions. */
	void SetCurrentRoomIndex(int32 NewRoomIndex);

	/** Resets all groups to Neutral and restores default prototype starting points. */
	void ResetRunState();

#if !UE_BUILD_SHIPPING
	/**
	 * Isolated non-shipping debug setter for Sprint 1A verification and keyboard shortcuts.
	 * Never compiled into Shipping builds and not callable from Blueprints.
	 */
	bool DebugSetGroupProperty(EPuzzleGroup Group, EPuzzleProperty NewProperty, bool bAllowNeutral = false);

	/** Non-shipping helper for unit/automation tests to verify insufficient-point behavior. */
	void DebugSetManipulationPoints(int32 NewPoints);
#endif

private:
	static constexpr int32 NumGroups = 3;
	static constexpr int32 DefaultStartingPoints = 10;

	TStaticArray<EPuzzleProperty, NumGroups> GroupProperties;
	int32 ManipulationPoints = DefaultStartingPoints;
	int32 PrototypeChangeCost = 1;
	int32 CurrentRoomIndex = 0;
};
