#pragma once

#include "CoreMinimal.h"
#include "Presentation/JamPresentationTypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "JamCinematicSubsystem.generated.h"

class AJamCinematicBotActor;
class AJamCinematicDirectorActor;
class AJamEndingPlayerController;
class AJamLorePlayerController;
class AJamPuzzleCharacter;
class AJamPuzzlePlayerController;
class ARoomCameraActor;
class UJamCinematicOverlayWidget;
class UJamPresentationSubsystem;
class UJamRunSubsystem;
class USoundBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnJamCinematicStateChanged, bool, bIsActive, EJamCinematicKind, Kind, int32, ChapterIndex);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnJamCinematicFinished, EJamCinematicKind, Kind, int32, ChapterIndex, bool, bWasSkipped);

/**
 * Authoritative GameInstance-scoped narrative and cinematic director for Small Beginnings.
 * Coordinates Opening (L_Level00), Chapter Intros (00-07), Ending (L_EndingTerrace),
 * camera handoffs, CapsuleBot pose overrides, dialogue subtitles, HUD visibility,
 * entry-tutorial deferral, and idempotent skip behavior.
 */
UCLASS()
class JAMSTARTER_API UJamCinematicSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* LorePrologueMapName = TEXT("L_LorePrologue");
	static constexpr const TCHAR* LoreProloguePackagePath = TEXT("/Game/Maps/L_LorePrologue");
	static constexpr const TCHAR* EndingTerraceMapName = TEXT("L_EndingTerrace");
	static constexpr const TCHAR* EndingTerracePackagePath = TEXT("/Game/Maps/L_EndingTerrace");
	static constexpr const TCHAR* LoreSequencePath = TEXT("/Game/Cinematics/Sequences/LS_LorePrologue.LS_LorePrologue");
	static constexpr const TCHAR* OpeningSequencePath = TEXT("/Game/Cinematics/Sequences/LS_OpeningCinematic.LS_OpeningCinematic");
	static constexpr const TCHAR* ChapterSequencePath = TEXT("/Game/Cinematics/Sequences/LS_ChapterIntroTemplate.LS_ChapterIntroTemplate");
	static constexpr const TCHAR* EndingSequencePath = TEXT("/Game/Cinematics/Sequences/LS_EndingCinematic.LS_EndingCinematic");

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	// --- FTickableGameObject ---
	virtual void Tick(float DeltaTime) override;
	virtual bool IsTickable() const override;
	virtual bool IsTickableInEditor() const override { return false; }
	virtual TStatId GetStatId() const override;
	virtual UWorld* GetTickableGameObjectWorld() const override;

	static UJamCinematicSubsystem* Get(const UObject* WorldContext);
	static bool IsCinematicActiveForWorld(const UObject* WorldContext);

	UPROPERTY(BlueprintAssignable, Category = "Presentation|Cinematics")
	FOnJamCinematicStateChanged OnCinematicStateChanged;

	UPROPERTY(BlueprintAssignable, Category = "Presentation|Cinematics")
	FOnJamCinematicFinished OnCinematicFinished;

	// --- Queries ---
	UFUNCTION(BlueprintPure, Category = "Presentation|Cinematics")
	bool IsCinematicActive() const { return ActiveKind != EJamCinematicKind::None || bPendingEndingTransition; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Cinematics")
	bool IsGameplayInputGated() const { return IsCinematicActive(); }

	UFUNCTION(BlueprintPure, Category = "Presentation|Cinematics")
	EJamCinematicKind GetActiveCinematicKind() const { return ActiveKind; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Cinematics")
	int32 GetActiveChapterIndex() const { return ActiveChapterIndex; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Cinematics")
	float GetActiveTimelineElapsed() const { return TimelineElapsed; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Cinematics")
	float GetActiveTimelineDuration() const { return TimelineDuration; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Cinematics")
	FText GetActiveSubtitleText() const;

	UFUNCTION(BlueprintPure, Category = "Presentation|Cinematics")
	UJamCinematicOverlayWidget* GetActiveOverlayWidget() const { return ActiveOverlayWidget; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Cinematics")
	bool GetChapterCinematicConfig(int32 ChapterIndex, FJamChapterCinematicConfig& OutConfig) const;

	UFUNCTION(BlueprintPure, Category = "Presentation|Cinematics")
	TArray<FJamChapterCinematicConfig> GetAllChapterCinematicConfigs() const { return ChapterCinematicConfigs; }

	// --- Control & Integration ---
	/** Called by AJamPuzzlePlayerController when pawn/camera setup finishes so late-spawning pawns attach cleanly. */
	void NotifyGameplayControllerReady(AJamPuzzlePlayerController* PC);

	/** Starts the Opening Cinematic explicitly (primarily for tests/showcase). */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Cinematics")
	bool StartOpeningCinematic();

	/** Starts a parameterized Chapter Intro sequence explicitly. */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Cinematics")
	bool StartChapterIntroCinematic(int32 ChapterIndex);

	/** Starts the 4-beat Fallen Civilization Lore Prologue inside L_LorePrologue (called by AJamLorePlayerController). */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Cinematics")
	bool StartLorePrologueCinematic(AJamLorePlayerController* LorePC, UObject* WorldContextOverride = nullptr);

	/** Starts the Ending Cinematic inside L_EndingTerrace (called by AJamEndingPlayerController). */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Cinematics")
	bool StartEndingCinematicOnTerrace(AJamEndingPlayerController* EndingPC, UObject* WorldContextOverride = nullptr);

	/** Idempotently skips the active cinematic and cleanly restores gameplay or ending summary state. */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Cinematics")
	bool SkipActiveCinematic();

	/** Deterministically advances active cinematic playback (used both by Tick and automation tests). */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Cinematics")
	void AdvanceCinematicTimeline(float DeltaSeconds);

	/** Enables/disables automatic travel to L_EndingTerrace when Chamber 07 completes (true by default). */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Cinematics")
	void SetAutoLaunchEndingOnCampaignComplete(bool bEnable) { bAutoLaunchEndingOnCampaignComplete = bEnable; }

	/** Forces clean shutdown when returning to main menu or tearing down transient test worlds. */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Cinematics")
	void AbortCinematicForMapExit();

private:
	void BuildDefaultChapterConfigs();
	void BindRunSubsystemDelegates();
	void UnbindRunSubsystemDelegates();
	void CacheAudioAssets();

	void BeginCinematicSession(EJamCinematicKind Kind, int32 ChapterIndex, float TotalDuration);
	UWorld* ResolveActiveWorld() const;
	void AttachToCurrentWorldActors();
	void EnsureOverlayCreated(APlayerController* PC);
	void DestroyOverlay();
	void UpdateLorePrologueTimeline(float Elapsed, float DeltaSeconds);
	void UpdateOpeningTimeline(float Elapsed, float DeltaSeconds);
	void UpdateChapterIntroTimeline(float Elapsed, float DeltaSeconds);
	void UpdateEndingTimeline(float Elapsed, float DeltaSeconds);
	void ApplyLorePrologueAtmosphere(float ElapsedSeconds);
	void TriggerLoreFractureShatterBurst();
	void CompleteActiveCinematic(bool bWasSkipped);
	void SetPuzzleWorldCinematicLocks(AJamPuzzlePlayerController* PC, bool bLocked);
	void PlayCinematicCue2D(USoundBase* Sound, const TCHAR* DebugTag, float PitchMultiplier = 1.0f, float VolumeMultiplier = 0.85f);

	UFUNCTION()
	void HandleRunRoomEntered(int32 RoomIndex, int32 RoomNumber, int32 TotalRooms, const FText& RoomDisplayName, int32 RemainingPoints);

	UFUNCTION()
	void HandleRunRoomRetried(int32 RoomIndex, int32 RoomNumber, int32 RemainingPoints);

	UFUNCTION()
	void HandleRunCampaignCompleted(int32 CompletedRoomCount, int32 FinalRemainingPoints);

	UFUNCTION()
	void HandleOverlayFinished(bool bWasSkipped);

	UPROPERTY(Transient)
	TArray<FJamChapterCinematicConfig> ChapterCinematicConfigs;

	UPROPERTY(Transient)
	TObjectPtr<UJamCinematicOverlayWidget> ActiveOverlayWidget;

	UPROPERTY(Transient)
	TObjectPtr<AJamCinematicDirectorActor> ActiveDirector;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> AwakeningChimeSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> ChirpPrimarySound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> ChirpQuestionSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> PowerScanSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> TerraceFootstepSoundA;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> TerraceFootstepSoundB;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> LandingSettleSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> ServoTickSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> RedDestroySound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> ActionRejectedSound;

	bool bLoreMonolithsFracturedRed = false;

	TWeakObjectPtr<UJamRunSubsystem> BoundRunSubsystem;
	TWeakObjectPtr<UWorld> ExplicitCinematicWorld;
	TWeakObjectPtr<AJamPuzzlePlayerController> BoundPuzzleController;
	TWeakObjectPtr<AJamPuzzleCharacter> BoundPuzzleCharacter;
	TWeakObjectPtr<ARoomCameraActor> BoundRoomCamera;
	TWeakObjectPtr<AJamEndingPlayerController> BoundEndingController;
	TWeakObjectPtr<AJamCinematicBotActor> BoundEndingBot;
	TWeakObjectPtr<AJamLorePlayerController> BoundLoreController;
	TWeakObjectPtr<AJamCinematicBotActor> BoundLoreBot;
	TWeakObjectPtr<AActor> LoreDirLightActor;
	TWeakObjectPtr<AActor> LoreMoonLightActor;
	TWeakObjectPtr<AActor> LoreSkyLightActor;
	TWeakObjectPtr<AActor> LoreHeightFogActor;
	TWeakObjectPtr<AActor> LoreSkyDomeActor;
	TWeakObjectPtr<AActor> LoreBotEmberLightActor;
	TArray<TWeakObjectPtr<AActor>> LoreGoldenActors;
	TArray<TWeakObjectPtr<AActor>> LoreCollapsedActors;
	TArray<TWeakObjectPtr<AActor>> LoreOvergrownActors;
	TArray<TWeakObjectPtr<AActor>> LoreAlcoveActors;
	TArray<TWeakObjectPtr<AActor>> LoreActiveMonoliths;
	TArray<TWeakObjectPtr<AActor>> LoreFallenMonoliths;
	TArray<TWeakObjectPtr<AActor>> LoreMonolithBeams;
	TArray<TWeakObjectPtr<AActor>> LoreMonolithLights;
	TArray<FVector> LoreActiveMonolithBaseLocations;
	TArray<FTransform> LoreGoldenInitialTransforms;
	TArray<FTransform> LoreCollapsedInitialTransforms;
	TArray<FTransform> LoreOvergrownInitialTransforms;
	TArray<FTransform> LoreFallenMonolithInitialTransforms;
	TArray<FLinearColor> LoreBeamInitialColors;
	TArray<FLinearColor> LoreLightInitialColors;
	TArray<TWeakObjectPtr<class UFXSystemComponent>> LoreFractureFXComps;

	EJamCinematicKind ActiveKind = EJamCinematicKind::None;
	int32 ActiveChapterIndex = INDEX_NONE;
	float TimelineElapsed = 0.0f;
	float TimelineDuration = 0.0f;
	int32 ExecutedBeatMask = 0;
	bool bWorldActorsAttached = false;
	bool bFinishingSession = false;
	bool bAutoLaunchEndingOnCampaignComplete = true;
	bool bPendingEndingTransition = false;
	float PendingEndingDelayRemaining = 0.0f;
	float FootstepTimer = 0.0f;
	bool bNextFootstepAlt = false;

	FVector CachedBotStartLocation = FVector::ZeroVector;
	FVector CachedBotEndLocation = FVector(650.0f, 0.0f, 0.0f);
	FVector CachedFollowCameraLocation = FVector(0.0f, 1250.0f, 120.0f);
	FRotator CachedFollowCameraRotation = FRotator(0.0f, -90.0f, 0.0f);
	float CachedFollowCameraFOV = 45.0f;
	FJamChapterCinematicConfig ActiveChapterConfig;
	FJamChapterPresentationEntry ActiveChapterEntry;
};
