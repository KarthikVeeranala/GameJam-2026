#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "JamAudioSubsystem.generated.h"

class UAudioComponent;
class USoundBase;

USTRUCT(BlueprintType)
struct JAMSTARTER_API FJamAudioPlaybackRecord
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	FName EventTag = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	FName SoundAssetName = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	bool bIs2D = true;

	UPROPERTY(BlueprintReadOnly, Category = "Audio")
	bool bWasActuallyStarted = false;
};

/**
 * Lightweight GameInstance-scoped audio coordinator.
 * Prevents duplicate ambient stacking across OpenLevel room transitions, ensures short
 * clear/completion stingers survive synchronous map travel, and suppresses gameplay SFX
 * during room initialization and R retry snapshot restoration.
 */
UCLASS()
class JAMSTARTER_API UJamAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Starts AmbientSound once with bPersistAcrossLevelTransition if not already active (no stacking). */
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void EnsureChamberAmbient(USoundBase* AmbientSound, float VolumeMultiplier = 0.22f);

	/** Stops any active chamber ambient loop cleanly (used when returning to Main Menu). */
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void StopChamberAmbient();

	/** Plays a 2D UI or progression sound (supports surviving synchronous OpenLevel when requested). */
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void Play2DSound(const UObject* WorldContext, USoundBase* Sound, FName EventTag = NAME_None, float VolumeMultiplier = 1.0f, float PitchMultiplier = 1.0f, bool bPersistAcrossLevelTransition = false);

	/** Plays a 3D world-positioned gameplay SFX unless currently restoring a room snapshot. */
	UFUNCTION(BlueprintCallable, Category = "Audio")
	void PlayWorldSound(const UObject* WorldContext, USoundBase* Sound, const FVector& Location, FName EventTag = NAME_None, float VolumeMultiplier = 1.0f, float PitchMultiplier = 1.0f);

	UFUNCTION(BlueprintPure, Category = "Audio")
	bool HasActiveChamberAmbient() const { return bAmbientRequested; }

	UFUNCTION(BlueprintPure, Category = "Audio|Diagnostics")
	bool IsAmbientActivelyPlaying() const;

	UFUNCTION(BlueprintPure, Category = "Audio")
	USoundBase* GetCurrentAmbientSound() const { return CurrentAmbientSound.Get(); }

	UFUNCTION(BlueprintPure, Category = "Audio|Diagnostics")
	int32 GetAmbientStartCount() const { return AmbientStartCount; }

	UFUNCTION(BlueprintPure, Category = "Audio|Diagnostics")
	TArray<FJamAudioPlaybackRecord> GetRecentPlaybackRecords() const { return RecentPlaybackRecords; }

	UFUNCTION(BlueprintCallable, Category = "Audio|Diagnostics")
	void ResetDiagnostics();

	/** Helper for any UObject to look up the GameInstance's audio subsystem safely. */
	static UJamAudioSubsystem* Get(const UObject* WorldContext);

private:
	bool CanEmitAudioInWorld(const UWorld* World) const;
	bool IsWorldRestoringSnapshot(const UWorld* World) const;
	void RecordPlayback(FName EventTag, const USoundBase* Sound, bool bIs2D, bool bStarted);

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ActiveAmbientComponent;

	UPROPERTY(Transient)
	TWeakObjectPtr<USoundBase> CurrentAmbientSound;

	UPROPERTY(Transient)
	TObjectPtr<class USoundClass> UIClass;

	UPROPERTY(Transient)
	TObjectPtr<class USoundAttenuation> ChamberSFXAttenuation;

	bool bAmbientRequested = false;
	int32 AmbientStartCount = 0;

	UPROPERTY(Transient)
	TArray<FJamAudioPlaybackRecord> RecentPlaybackRecords;
};
