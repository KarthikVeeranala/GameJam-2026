#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Presentation/JamPresentationTypes.h"
#include "Presentation/JamSaveGame.h"
#include "JamPresentationSubsystem.generated.h"

class UJamRunSubsystem;
class UFont;
class UFontFace;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPresentationSettingsApplied, const UJamSettingsSaveGame*, Settings);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMusicSectionRequested, EJamMusicSection, Section, float, CrossfadeSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCampaignSaveStateChanged, bool, bHasValidSave);

/**
 * Isolated GameInstance-scoped presentation, chapter metadata, save/replay persistence,
 * and settings coordinator. Subscribes to UJamRunSubsystem without altering gameplay mechanics.
 */
UCLASS()
class JAMSTARTER_API UJamPresentationSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* CampaignSaveSlotName = TEXT("SmallBeginnings_CampaignSave");
	static constexpr const TCHAR* SettingsSaveSlotName = TEXT("SmallBeginnings_UserSettings");
	static constexpr int32 SaveUserIndex = 0;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UJamPresentationSubsystem* Get(const UObject* WorldContext);

	UPROPERTY(BlueprintAssignable, Category = "Presentation|Events")
	FOnPresentationSettingsApplied OnSettingsApplied;

	UPROPERTY(BlueprintAssignable, Category = "Presentation|Events")
	FOnMusicSectionRequested OnMusicSectionRequested;

	UPROPERTY(BlueprintAssignable, Category = "Presentation|Events")
	FOnCampaignSaveStateChanged OnCampaignSaveStateChanged;

	// --- Canonical Chapter Metadata (00-07) ---
	UFUNCTION(BlueprintPure, Category = "Presentation|Chapters")
	TArray<FJamChapterPresentationEntry> GetChapterCatalog() const { return ChapterCatalog; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Chapters")
	bool FindChapterEntry(FName RoomId, FName MapName, int32 FallbackIndex, FJamChapterPresentationEntry& OutEntry) const;

	UFUNCTION(BlueprintPure, Category = "Presentation|Chapters")
	bool GetChapterByIndex(int32 ChapterIndex, FJamChapterPresentationEntry& OutEntry) const;

	UFUNCTION(BlueprintPure, Category = "Presentation|Chapters")
	EJamMusicSection GetMusicSectionForRoomIndex(int32 RoomIndex) const;

	// --- Campaign Save & Replay Isolation ---
	UFUNCTION(BlueprintPure, Category = "Presentation|Save")
	bool HasValidCampaignSave() const;

	UFUNCTION(BlueprintPure, Category = "Presentation|Save")
	bool IsReplaySessionActive() const { return bIsReplaySessionActive; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Save")
	bool ShouldPlayOpeningCinematicOnRoomEnter() const { return bPendingOpeningCinematic; }

	UFUNCTION(BlueprintCallable, Category = "Presentation|Cinematic")
	void MarkOpeningCinematicConsumed();

	UFUNCTION(BlueprintPure, Category = "Presentation|Cinematic")
	bool ShouldPlayChapterIntroOnRoomEnter() const { return bPendingChapterIntro; }

	UFUNCTION(BlueprintCallable, Category = "Presentation|Cinematic")
	void MarkChapterIntroConsumed();

	/** Starts a fresh campaign (resets campaign save if present, never wipes user settings). */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Flow")
	bool StartNewJourney(bool bPlayOpeningCinematic = true, bool bOpenFirstMapIfAvailable = true);

	/** Resumes from the last committed room-entry snapshot without replaying the opening cinematic. */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Flow")
	bool ContinueSavedJourney();

	/** Launches a standalone chamber replay from its recorded room-entry snapshot without altering campaign progress. */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Flow")
	bool LaunchChamberReplay(int32 ChapterIndex);

	/** Exits replay mode cleanly (called when returning to Main Menu / Select Chamber). */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Flow")
	void EndReplaySession();

	/** Queries unlock/completion/replay snapshot availability and best spend for Select Chamber UI. */
	UFUNCTION(BlueprintPure, Category = "Presentation|Chapters")
	void GetChapterProgressInfo(int32 ChapterIndex, bool& bOutUnlocked, bool& bOutCompleted, bool& bOutHasReplaySnapshot, int32& OutBestSpend, bool& bOutMapAvailable) const;

	/** Builds canonical fallback entry groups & points for a chamber index (0..7). */
	bool BuildDefaultChamberEntryState(int32 ChapterIndex, int32& OutPoints, TArray<EPuzzleProperty>& OutGroups, uint8& OutAllowedMask) const;

	/** Looks up a recorded campaign entry snapshot for RoomId if available. */
	bool GetRecordedEntrySnapshotForRoom(FName RoomId, int32& OutPoints, TArray<EPuzzleProperty>& OutGroups, uint8& OutAllowedMask) const;

	/** Returns the authoritative energy summary for the most recently completed (or active) chamber. */
	UFUNCTION(BlueprintPure, Category = "Presentation|Summary")
	FJamRoomEnergySummary GetLastRoomEnergySummary() const { return LastRoomEnergySummary; }

	/** Returns authoritative campaign summary stats for the Journey Complete screen. */
	UFUNCTION(BlueprintPure, Category = "Presentation|Summary")
	FJamCampaignSummaryData GetCampaignSummaryData() const;

	// --- Persistent Settings ---
	UFUNCTION(BlueprintPure, Category = "Presentation|Settings")
	UJamSettingsSaveGame* GetSettingsSave() const { return CachedSettingsSave; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Settings")
	bool AreCutscenesEnabled() const { return !CachedSettingsSave || CachedSettingsSave->bCutscenesEnabled; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Settings")
	bool AreTutorialsEnabled() const { return !CachedSettingsSave || CachedSettingsSave->bTutorialsEnabled; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Settings")
	bool AreReducedCameraEffectsEnabled() const { return CachedSettingsSave && CachedSettingsSave->bReducedCameraEffects; }

	UFUNCTION(BlueprintPure, Category = "Presentation|Settings")
	int32 GetMaxFPSLimit() const { return CachedSettingsSave ? CachedSettingsSave->MaxFPS : 60; }

	UFUNCTION(BlueprintCallable, Category = "Presentation|Settings")
	void SetMaxFPSLimit(int32 NewMaxFPS, bool bApplyDisplaySettings = true);

	UFUNCTION(BlueprintCallable, Category = "Presentation|Settings")
	void ApplyAndSaveSettings(
		float MusicVol,
		float SFXVol,
		float AmbienceVol,
		float UIVol,
		bool bTutorialsEnabled,
		bool bReducedCameraEffects,
		int32 WindowModeIndex,
		int32 ResX,
		int32 ResY,
		int32 QualityPreset,
		bool bApplyDisplaySettings = true,
		bool bInCutscenesEnabled = true);

	UFUNCTION(BlueprintCallable, Category = "Presentation|Settings")
	void ResetSettingsToDefaults(bool bApplyDisplaySettings = true);

	/** Reloads save/settings from disk (primarily for verification & unit tests). */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Save")
	void ReloadPersistenceFromDisk();

	/** Deletes campaign save slot cleanly (primarily for testing). */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Save")
	void ClearCampaignSave();

	/** Configures a Runtime UFont asset with UFontFace typefaces (Regular/Medium/SemiBold/Italic). */
	UFUNCTION(BlueprintCallable, Category = "Presentation|Fonts")
	static UFont* ConfigureCompositeRuntimeFont(
		UFont* TargetFont,
		const FString& PackageDir,
		const FString& AssetName,
		UFontFace* RegularFace,
		UFontFace* MediumFace = nullptr,
		UFontFace* SemiBoldFace = nullptr,
		UFontFace* ItalicFace = nullptr);

private:
	void BuildCanonicalChapterCatalog();
	void BindRunSubsystemDelegates();
	void UnbindRunSubsystemDelegates();
	void LoadOrCreateSettings();
	void LoadCampaignSaveFromDisk();
	void PersistCampaignSaveToDisk();
	void ApplyVolumeSettingsToAudioSubsystem();
	void ApplyDisplaySettingsToEngine();
	bool DoesMapAssetExist(FName MapName) const;

	UFUNCTION()
	void HandleRunRoomEntered(int32 RoomIndex, int32 RoomNumber, int32 TotalRooms, const FText& RoomDisplayName, int32 RemainingPoints);

	UFUNCTION()
	void HandleRunRoomCompleted(int32 RoomIndex, int32 RoomNumber, FName NextMapName, int32 RemainingPoints);

	UFUNCTION()
	void HandleRunRoomRetried(int32 RoomIndex, int32 RoomNumber, int32 RemainingPoints);

	UFUNCTION()
	void HandleRunCampaignCompleted(int32 CompletedRoomCount, int32 FinalRemainingPoints);

	UPROPERTY(Transient)
	TArray<FJamChapterPresentationEntry> ChapterCatalog;

	UPROPERTY(Transient)
	TObjectPtr<UJamCampaignSaveGame> CachedCampaignSave;

	UPROPERTY(Transient)
	TObjectPtr<UJamSettingsSaveGame> CachedSettingsSave;

	UPROPERTY(Transient)
	TWeakObjectPtr<UJamRunSubsystem> BoundRunSubsystem;

	bool bIsReplaySessionActive = false;
	bool bPresentationJourneyActive = false;
	int32 ActiveReplayChapterIndex = INDEX_NONE;
	bool bPendingOpeningCinematic = false;
	bool bPendingChapterIntro = false;

	int32 ActiveRoomEntryPoints = 10;
	double JourneyStartPlatformSeconds = -1.0;
	FJamRoomEnergySummary LastRoomEnergySummary;
};
