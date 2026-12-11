#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/StaticArray.h"
#include "Core/JamPuzzleTypes.h"
#include "JamRunSubsystem.generated.h"

class ARoomExitActor;
class ARoomManager;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnPuzzleGroupPropertyChanged, EPuzzleGroup, Group, EPuzzleProperty, OldProperty, EPuzzleProperty, NewProperty);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnManipulationPointsChanged, int32, OldBalance, int32, NewBalance);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnRoomEnteredSignature, int32, RoomIndex, int32, RoomNumber, int32, TotalRooms, const FText&, RoomDisplayName, int32, RemainingPoints);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FOnRoomCompletedSignature, int32, RoomIndex, int32, RoomNumber, FName, NextMapName, int32, RemainingPoints);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRoomRetriedSignature, int32, RoomIndex, int32, RoomNumber, int32, RemainingPoints);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnRoomFailureOccurredSignature, ERoomFailureReason, FailureReason, const FText&, FailureMessage, int32, RoomIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnCampaignCompletedSignature, int32, CompletedRoomCount, int32, FinalRemainingPoints);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRoomLifecycleStateChangedSignature, ERoomLifecycleState, NewState);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPauseStateChangedSignature, bool, bIsPaused);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRoomPointsSpentChangedSignature, int32, OldSpentInRoom, int32, NewSpentInRoom);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnManipulationCommittedSignature, const FManipulationCommittedInfo&, CommittedInfo);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnTutorialMessageRequestedSignature, FName, MessageId, const FText&, MessageText, float, DisplayDurationSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTutorialMessageClearedSignature, FName, MessageId);

/**
 * Authoritative GameInstance-scoped owner of persistent linked-group states, manipulation points,
 * configurable campaign progression metadata, room entry run-state snapshots, and lifecycle events.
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

	/** Fired when a room begins play and finishes initial entry snapshot capture. */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Events")
	FOnRoomEnteredSignature OnRoomEntered;

	/** Fired once when a room exit is reached (before OpenLevel or confirmation hold). */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Events")
	FOnRoomCompletedSignature OnRoomCompleted;

	/** Fired after a room entry snapshot has been restored cleanly. */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Events")
	FOnRoomRetriedSignature OnRoomRetried;

	/** Fired when an actual hazard/out-of-bounds failure occurs (never solely due to 0 points). */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Events")
	FOnRoomFailureOccurredSignature OnRoomFailureOccurred;

	/** Fired when the final room in the configured campaign completes. */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Events")
	FOnCampaignCompletedSignature OnCampaignCompleted;

	/** Fired whenever room lifecycle state transitions (Playing, Paused, Failed, Completed, CampaignCompleted). */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Events")
	FOnRoomLifecycleStateChangedSignature OnRoomLifecycleStateChanged;

	/** Fired whenever pause state toggles through the single pause flow. */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Events")
	FOnPauseStateChangedSignature OnPauseStateChanged;

	/** Fired whenever points spent inside the active room change (including reset to 0 on entry/retry). */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Events")
	FOnRoomPointsSpentChangedSignature OnRoomPointsSpentChanged;

	/** Fired on every successful group property transaction with group, transition, affected living count, and points spent. */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Events")
	FOnManipulationCommittedSignature OnManipulationCommitted;

	/** Future tutorial hook: broadcast when a tutorial message should be displayed on HUD. */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Tutorial")
	FOnTutorialMessageRequestedSignature OnTutorialMessageRequested;

	/** Future tutorial hook: broadcast when an active tutorial message should be cleared from HUD. */
	UPROPERTY(BlueprintAssignable, Category = "Puzzle|Tutorial")
	FOnTutorialMessageClearedSignature OnTutorialMessageCleared;

	/** Returns the current authoritative property of a linked group. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|State")
	EPuzzleProperty GetGroupProperty(EPuzzleGroup Group) const;

	/** Returns the current global manipulation point balance. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Economy")
	int32 GetManipulationPoints() const { return ManipulationPoints; }

	/** Returns the zero-based current room index in the active run. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Progression")
	int32 GetCurrentRoomIndex() const { return CurrentRoomIndex; }

	/** Returns the player-facing 1-based current room number (CurrentRoomIndex + 1). */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Progression")
	int32 GetCurrentRoomNumber() const { return CurrentRoomIndex + 1; }

	/** Returns the total number of rooms in the active configured campaign (never hardcoded to 7). */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Progression")
	int32 GetTotalRoomCount() const { return FMath::Max(1, CampaignRooms.Num()); }

	/** Returns the stable identifier of the current room. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Progression")
	FName GetCurrentRoomId() const { return CurrentRoomId; }

	/** Returns the player-facing display name of the current room. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Progression")
	FText GetCurrentRoomDisplayName() const { return CurrentRoomDisplayName; }

	/** Returns the configurable player-facing objective text for the current room. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Progression")
	FText GetCurrentRoomObjective() const { return CurrentRoomObjective; }

	/** Returns cumulative points spent inside the current room (reset to 0 on entry and retry; unaffected by rewards). */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Economy")
	int32 GetPointsSpentInCurrentRoom() const { return PointsSpentInCurrentRoom; }

	/** Returns all currently configured campaign rooms. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Progression")
	TArray<FRoomCampaignEntry> GetCampaignRooms() const { return CampaignRooms; }

	/** Returns the current lifecycle state of the active room. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Lifecycle")
	ERoomLifecycleState GetRoomLifecycleState() const { return LifecycleState; }

	/** Returns the failure reason from the active failed attempt (None otherwise). */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Lifecycle")
	ERoomFailureReason GetLastFailureReason() const { return LastFailureReason; }

	/** Returns the human-readable failure message for HUD/overlay presentation. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Lifecycle")
	FText GetLastFailureMessage() const { return LastFailureMessage; }

	/** Returns true when gameplay is currently paused. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Lifecycle")
	bool IsPaused() const { return bIsPaused; }

	/** Returns true when the current room attempt has failed and awaits retry. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Lifecycle")
	bool IsRoomFailed() const { return LifecycleState == ERoomLifecycleState::Failed; }

	/** Returns true when the current room or entire campaign is in a completed state. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Lifecycle")
	bool IsRoomCompleted() const { return LifecycleState == ERoomLifecycleState::Completed || LifecycleState == ERoomLifecycleState::CampaignCompleted; }

	/** Returns true when the final configured campaign room has been completed. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Lifecycle")
	bool IsCampaignCompleted() const { return LifecycleState == ERoomLifecycleState::CampaignCompleted; }

	/** Returns true if room completion holds for explicit UI confirmation before calling AdvanceFromCompletedRoom(). */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Lifecycle")
	bool ShouldRequireConfirmationToAdvance() const { return bRequireConfirmationToAdvance; }

	/** Returns true if a non-empty MainMenuMapName is configured. */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Campaign")
	bool HasMainMenuMap() const { return !MainMenuMapName.IsNone(); }

	/** Returns the configured Main Menu map name (None if no main menu map is configured yet). */
	UFUNCTION(BlueprintPure, Category = "Puzzle|Campaign")
	FName GetMainMenuMapName() const { return MainMenuMapName; }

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

	/** Replaces the campaign room list at runtime (for tests, campaign variants, or custom GameInstance setup). */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Campaign")
	void ConfigureCampaignRooms(const TArray<FRoomCampaignEntry>& NewRooms);

	/** Restores the default Sprint 1C 2-room vertical slice campaign configuration. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Campaign")
	void ResetCampaignRoomsToDefault();

	/** Configures the map opened by ReturnToMainMenu() without hardcoding nonexistent assets. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Campaign")
	void SetMainMenuMapName(FName InMainMenuMapName);

	/** When true, OnRoomCompleted waits in Completed state until AdvanceFromCompletedRoom() triggers OpenLevel. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Lifecycle")
	void SetRequireConfirmationToAdvance(bool bRequireConfirmation);

	/** Updates the tracked room index on room transitions. */
	void SetCurrentRoomIndex(int32 NewRoomIndex);

	/** Resets all groups to Neutral and restores default prototype starting points without changing map. */
	void ResetRunState();

	/** Resets run state for a fresh playthrough and optionally loads the first configured campaign room. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Run")
	void StartNewRun(bool bOpenFirstCampaignMap = true);

	/** Restarts the campaign from room 0 with reset run state. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Run")
	void ReplayCampaign();

	/** Unpauses and travels to MainMenuMapName if configured. Returns false safely when no main menu map is set. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Run")
	bool ReturnToMainMenu();

	/** Single-pathway pause request (routes through the local AJamPuzzlePlayerController). */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Lifecycle")
	bool RequestPause();

	/** Single-pathway resume request (routes through the local AJamPuzzlePlayerController). */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Lifecycle")
	bool RequestResume();

	/** Single-pathway pause toggle (routes through the local AJamPuzzlePlayerController). */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Lifecycle")
	bool TogglePause();

	/** Restores the active room's captured entry snapshot (groups, points, blocks, player spawn, state). */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Lifecycle")
	bool RequestRetryCurrentRoom();

	/** Continues from a completed room to PendingNextMapName when ShouldRequireConfirmationToAdvance() is true. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Lifecycle")
	bool AdvanceFromCompletedRoom();

	/** Registers/unregisters the active world's ARoomManager during level play (never persists across maps). */
	void RegisterActiveRoomManager(ARoomManager* RoomManager);
	void UnregisterActiveRoomManager(ARoomManager* RoomManager);
	ARoomManager* GetActiveRoomManager() const;

	/** Called by ARoomManager on room start to capture the room's entry group tuple and points. */
	void NotifyRoomEntered(ARoomManager* RoomManager, FName MapName, FName AuthoredRoomId, const FText& AuthoredDisplayName, const FText& AuthoredObjective = FText());

	/** Future tutorial hook: emits OnTutorialMessageRequested and records active tutorial message metadata. */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Tutorial")
	void RequestTutorialMessage(FName MessageId, const FText& MessageText, float DisplayDurationSeconds = 0.0f);

	/** Future tutorial hook: emits OnTutorialMessageCleared (MessageId=None clears whichever message is active). */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Tutorial")
	void ClearTutorialMessage(FName MessageId = NAME_None);

	UFUNCTION(BlueprintPure, Category = "Puzzle|Tutorial")
	bool HasActiveTutorialMessage() const { return bHasActiveTutorialMessage; }

	UFUNCTION(BlueprintPure, Category = "Puzzle|Tutorial")
	FName GetActiveTutorialMessageId() const { return ActiveTutorialMessageId; }

	UFUNCTION(BlueprintPure, Category = "Puzzle|Tutorial")
	FText GetActiveTutorialMessageText() const { return ActiveTutorialMessageText; }

	/** Authoritative room completion handler called by ARoomExitActor / ARoomManager (guarded once per room). */
	bool TriggerRoomCompletion(ARoomExitActor* ExitActor = nullptr, FName ExplicitNextMapName = NAME_None, int32 ExplicitBonusPoints = 0);

	/** Authoritative failure handler called by hazards/out-of-bounds triggers (never triggered solely by 0 points). */
	UFUNCTION(BlueprintCallable, Category = "Puzzle|Lifecycle")
	bool TriggerRoomFailure(ERoomFailureReason Reason, const FText& FailureMessage);

	/** Synchronized by AJamPuzzlePlayerController (single pause owner) when pause state changes. */
	void SyncPauseStateFromController(bool bNowPaused);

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
	void SetLifecycleState(ERoomLifecycleState NewState);
	int32 FindCampaignRoomIndexByMapName(FName MapName) const;

	static constexpr int32 NumGroups = 3;
	static constexpr int32 DefaultStartingPoints = 10;

	TStaticArray<EPuzzleProperty, NumGroups> GroupProperties;
	TStaticArray<EPuzzleProperty, NumGroups> RoomEntryGroupProperties;
	int32 ManipulationPoints = DefaultStartingPoints;
	int32 RoomEntryManipulationPoints = DefaultStartingPoints;
	int32 PrototypeChangeCost = 1;
	int32 CurrentRoomIndex = 0;

	TArray<FRoomCampaignEntry> CampaignRooms;
	FName MainMenuMapName = NAME_None;
	FName CurrentRoomId = NAME_None;
	FText CurrentRoomDisplayName;
	FText CurrentRoomObjective;
	FName PendingNextMapName = NAME_None;
	int32 PointsSpentInCurrentRoom = 0;
	bool bRequireConfirmationToAdvance = false;

	bool bHasActiveTutorialMessage = false;
	FName ActiveTutorialMessageId = NAME_None;
	FText ActiveTutorialMessageText;

	ERoomLifecycleState LifecycleState = ERoomLifecycleState::Playing;
	ERoomLifecycleState PrePauseLifecycleState = ERoomLifecycleState::Playing;
	ERoomFailureReason LastFailureReason = ERoomFailureReason::None;
	FText LastFailureMessage;
	bool bIsPaused = false;
	bool bRoomCompletedThisEntry = false;
	bool bRoomFailedThisEntry = false;

	/** Ephemeral active-world handle cleared on ARoomManager::EndPlay (never persisted across maps). */
	TWeakObjectPtr<ARoomManager> ActiveRoomManager;
};
