#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Presentation/JamPresentationTypes.h"
#include "JamMusicSubsystem.generated.h"

class UAudioComponent;
class UJamPresentationSubsystem;
class UJamSettingsSaveGame;
class USoundBase;
class USoundClass;
class USoundMix;

/**
 * GameInstance-scoped peaceful music & mixing subsystem.
 * Handles seamless crossfades across Menu/Opening, Chambers 00-02, Chambers 03-07,
 * and Ending/Credits without restarting continuous tracks on transitions or room retry,
 * plus persistent independent Music/SFX/Ambience/UI volume channels and gentle ducking.
 */
UCLASS()
class JAMSTARTER_API UJamMusicSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	static UJamMusicSubsystem* Get(const UObject* WorldContext);

	/** Switches to TargetSection with a smooth crossfade; no-ops if TargetSection is already playing. */
	UFUNCTION(BlueprintCallable, Category = "Audio|Music")
	void TransitionToSection(EJamMusicSection TargetSection, float CrossfadeSeconds = 2.0f);

	/** Stops music smoothly (e.g., for testing or silence beats). */
	UFUNCTION(BlueprintCallable, Category = "Audio|Music")
	void StopMusic(float FadeOutSeconds = 1.5f);

	/** Gently ducks music volume during tutorial modals, completion summaries, or narrative lines. */
	UFUNCTION(BlueprintCallable, Category = "Audio|Music")
	void SetMusicDucked(bool bDucked, float DuckScale = 0.52f, float FadeSeconds = 0.45f);

	/** Applies current Music/SFX/Ambience/UI volumes to SoundMix/SoundClasses cleanly. */
	UFUNCTION(BlueprintCallable, Category = "Audio|Mixing")
	void ApplyVolumeMix(float MusicVol, float SFXVol, float AmbienceVol, float UIVol);

	UFUNCTION(BlueprintPure, Category = "Audio|Music")
	EJamMusicSection GetCurrentSection() const { return CurrentSection; }

	UFUNCTION(BlueprintPure, Category = "Audio|Music")
	bool IsMusicDucked() const { return bIsDucked; }

	UFUNCTION(BlueprintPure, Category = "Audio|Music")
	USoundBase* GetSoundForSection(EJamMusicSection Section) const;

	UFUNCTION(BlueprintPure, Category = "Audio|Diagnostics")
	int32 GetTrackSwitchCount() const { return TrackSwitchCount; }

	UFUNCTION(BlueprintPure, Category = "Audio|Diagnostics")
	bool IsMusicActivelyPlaying() const;

private:
	void LoadAudioCatalog();
	void EnsureSoundMixActive(const UWorld* World);
	float ResolveTargetMusicVolume() const;
	float ResolveTrackGainForSection(EJamMusicSection Section) const;
	float ResolveStartTimeForSection(EJamMusicSection Section) const;
	void EnsureActiveSectionPlaying();

	UFUNCTION()
	void HandleMusicSectionRequested(EJamMusicSection Section, float CrossfadeSeconds);

	UFUNCTION()
	void HandleSettingsApplied(const UJamSettingsSaveGame* Settings);

	void HandlePostLoadMapWithWorld(UWorld* LoadedWorld);

	FDelegateHandle PostLoadMapHandle;
	FTSTicker::FDelegateHandle RecoveryTickerHandle;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> MenuOpeningTrack;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> EarlyExplorationTrack;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> DeepExplorationTrack;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> EndingCreditsTrack;

	UPROPERTY(Transient)
	TObjectPtr<USoundMix> MasterSoundMix;

	UPROPERTY(Transient)
	TObjectPtr<USoundClass> MusicSoundClass;

	UPROPERTY(Transient)
	TObjectPtr<USoundClass> SFXSoundClass;

	UPROPERTY(Transient)
	TObjectPtr<USoundClass> AmbienceSoundClass;

	UPROPERTY(Transient)
	TObjectPtr<USoundClass> UISoundClass;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ActiveMusicComponent;

	UPROPERTY(Transient)
	TWeakObjectPtr<UJamPresentationSubsystem> BoundPresSubsystem;

	EJamMusicSection CurrentSection = EJamMusicSection::None;
	bool bIsDucked = false;
	float ActiveDuckScale = 1.0f;
	float CachedMusicVolume = 0.65f;
	float CachedSFXVolume = 0.85f;
	float CachedAmbienceVolume = 0.70f;
	float CachedUIVolume = 0.45f;
	int32 TrackSwitchCount = 0;
};
