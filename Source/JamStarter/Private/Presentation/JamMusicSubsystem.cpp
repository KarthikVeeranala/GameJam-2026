#include "Presentation/JamMusicSubsystem.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Presentation/JamSaveGame.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

void UJamMusicSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UJamPresentationSubsystem>();

	LoadAudioCatalog();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UJamPresentationSubsystem* Pres = GI->GetSubsystem<UJamPresentationSubsystem>())
		{
			BoundPresSubsystem = Pres;
			Pres->OnMusicSectionRequested.AddUniqueDynamic(this, &UJamMusicSubsystem::HandleMusicSectionRequested);
			Pres->OnSettingsApplied.AddUniqueDynamic(this, &UJamMusicSubsystem::HandleSettingsApplied);

			if (const UJamSettingsSaveGame* S = Pres->GetSettingsSave())
			{
				ApplyVolumeMix(S->MusicVolume, S->SFXVolume, S->AmbienceVolume, S->UIVolume);
			}
		}
	}

	PostLoadMapHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &UJamMusicSubsystem::HandlePostLoadMapWithWorld);
}

void UJamMusicSubsystem::Deinitialize()
{
	if (PostLoadMapHandle.IsValid())
	{
		FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(PostLoadMapHandle);
		PostLoadMapHandle.Reset();
	}
	if (RecoveryTickerHandle.IsValid())
	{
		FTSTicker::GetCoreTicker().RemoveTicker(RecoveryTickerHandle);
		RecoveryTickerHandle.Reset();
	}
	if (UJamPresentationSubsystem* Pres = BoundPresSubsystem.Get())
	{
		Pres->OnMusicSectionRequested.RemoveDynamic(this, &UJamMusicSubsystem::HandleMusicSectionRequested);
		Pres->OnSettingsApplied.RemoveDynamic(this, &UJamMusicSubsystem::HandleSettingsApplied);
	}
	BoundPresSubsystem.Reset();

	if (UAudioComponent* Comp = ActiveMusicComponent.Get())
	{
		Comp->Stop();
	}
	ActiveMusicComponent = nullptr;
	CurrentSection = EJamMusicSection::None;

	Super::Deinitialize();
}

UJamMusicSubsystem* UJamMusicSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UJamMusicSubsystem>() : nullptr;
}

void UJamMusicSubsystem::LoadAudioCatalog()
{
	auto TryLoadSound = [](const TCHAR* Path) -> USoundBase*
	{
		return LoadObject<USoundBase>(nullptr, Path);
	};

	MenuOpeningTrack = TryLoadSound(TEXT("/Game/Audio/Music/M_Moonlight.M_Moonlight"));
	EarlyExplorationTrack = TryLoadSound(TEXT("/Game/Audio/Music/M_RiverFlute.M_RiverFlute"));
	DeepExplorationTrack = TryLoadSound(TEXT("/Game/Audio/Music/M_Reverie.M_Reverie"));
	EndingCreditsTrack = TryLoadSound(TEXT("/Game/Audio/Music/M_Solace.M_Solace"));

	MasterSoundMix = LoadObject<USoundMix>(nullptr, TEXT("/Game/Audio/Mix/SM_SmallBeginnings.SM_SmallBeginnings"));
	MusicSoundClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/Audio/Mix/SC_Music.SC_Music"));
	SFXSoundClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/Audio/Mix/SC_SFX.SC_SFX"));
	AmbienceSoundClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/Audio/Mix/SC_Ambience.SC_Ambience"));
	UISoundClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/Audio/Mix/SC_UI.SC_UI"));
	if (UISoundClass)
	{
		UISoundClass->Properties.bIsUISound = true;
	}
}

USoundBase* UJamMusicSubsystem::GetSoundForSection(EJamMusicSection Section) const
{
	switch (Section)
	{
	case EJamMusicSection::MenuOpening:
		return MenuOpeningTrack;
	case EJamMusicSection::Chambers00_02:
		return EarlyExplorationTrack;
	case EJamMusicSection::Chambers03_07:
		return DeepExplorationTrack;
	case EJamMusicSection::EndingCredits:
		return EndingCreditsTrack;
	case EJamMusicSection::None:
	default:
		return nullptr;
	}
}

void UJamMusicSubsystem::EnsureSoundMixActive(const UWorld* World)
{
	if (!World || IsRunningCommandlet() || !GEngine || !GEngine->UseSound() || !MasterSoundMix)
	{
		return;
	}
	UGameplayStatics::SetBaseSoundMix(World, MasterSoundMix);
}

float UJamMusicSubsystem::ResolveTrackGainForSection(EJamMusicSection Section) const
{
	switch (Section)
	{
	case EJamMusicSection::Chambers00_02:
		// M_RiverFlute averages ~-28 dB RMS compared to ~-17 dB on M_Reverie; apply gentle makeup gain.
		return 1.65f;
	case EJamMusicSection::MenuOpening:
		return 1.15f;
	default:
		return 1.0f;
	}
}

float UJamMusicSubsystem::ResolveStartTimeForSection(EJamMusicSection Section) const
{
	// Skip M_RiverFlute's 12s nearly silent lead-in so early chambers have immediate audible melody.
	return (Section == EJamMusicSection::Chambers00_02) ? 12.2f : 0.0f;
}

float UJamMusicSubsystem::ResolveTargetMusicVolume() const
{
	return FMath::Clamp(ActiveDuckScale * ResolveTrackGainForSection(CurrentSection), 0.0f, 1.85f);
}

void UJamMusicSubsystem::TransitionToSection(EJamMusicSection TargetSection, float CrossfadeSeconds)
{
	if (TargetSection == EJamMusicSection::None)
	{
		StopMusic(CrossfadeSeconds);
		return;
	}

	// Lazy reload if assets were imported after subsystem initialization in editor sessions.
	if (!GetSoundForSection(TargetSection))
	{
		LoadAudioCatalog();
	}

	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	UAudioComponent* ExistingComp = ActiveMusicComponent.Get();
	const bool bAlreadyPlayingSame = (CurrentSection == TargetSection) &&
		(IsValid(ExistingComp) && ExistingComp->IsPlaying());
	const bool bNoActiveAudioDevice = !World || !World->GetAudioDevice() || !GEngine || !GEngine->UseSound() || IsRunningCommandlet();
	if (bAlreadyPlayingSame || (CurrentSection == TargetSection && bNoActiveAudioDevice))
	{
		return;
	}

	CurrentSection = TargetSection;
	++TrackSwitchCount;

	const float FadeTime = FMath::Max(0.1f, CrossfadeSeconds);
	if (IsValid(ExistingComp))
	{
		ExistingComp->FadeOut(FadeTime, 0.0f);
		ActiveMusicComponent = nullptr;
	}

	USoundBase* NextTrack = GetSoundForSection(TargetSection);
	if (!World || !NextTrack || IsRunningCommandlet() || !GEngine || !GEngine->UseSound())
	{
		return;
	}

	EnsureSoundMixActive(World);

	UAudioComponent* NewComp = UGameplayStatics::CreateSound2D(
		World,
		NextTrack,
		1.0f,
		1.0f,
		ResolveStartTimeForSection(TargetSection),
		nullptr,
		true,
		false);
	if (NewComp)
	{
		// Keep the persistent 2D component independent of the departing world across L00 -> L01 -> L02 travel.
		NewComp->bIsUISound = true;
		NewComp->bIgnoreForFlushing = true;
		NewComp->bShouldRemainActiveIfDropped = true;
		NewComp->SetPaused(false);
		NewComp->FadeIn(FadeTime, ResolveTargetMusicVolume(), ResolveStartTimeForSection(TargetSection));
		ActiveMusicComponent = NewComp;
	}
}

void UJamMusicSubsystem::EnsureActiveSectionPlaying()
{
	if (CurrentSection == EJamMusicSection::None || IsRunningCommandlet() || !GEngine || !GEngine->UseSound())
	{
		return;
	}

	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World || !World->IsGameWorld())
	{
		return;
	}

	EnsureSoundMixActive(World);
	UAudioComponent* ExistingComp = ActiveMusicComponent.Get();
	if (!IsValid(ExistingComp) || !ExistingComp->IsPlaying())
	{
		const EJamMusicSection Desired = CurrentSection;
		ActiveMusicComponent = nullptr;
		CurrentSection = EJamMusicSection::None;
		TransitionToSection(Desired, 0.65f);
	}
	else
	{
		ExistingComp->bIgnoreForFlushing = true;
		ExistingComp->bShouldRemainActiveIfDropped = true;
		ExistingComp->SetPaused(false);
		ExistingComp->AdjustVolume(0.20f, ResolveTargetMusicVolume());
	}
}

void UJamMusicSubsystem::StopMusic(float FadeOutSeconds)
{
	CurrentSection = EJamMusicSection::None;
	if (UAudioComponent* Existing = ActiveMusicComponent.Get())
	{
		if (FadeOutSeconds > 0.01f)
		{
			Existing->FadeOut(FadeOutSeconds, 0.0f);
		}
		else
		{
			Existing->Stop();
		}
	}
	ActiveMusicComponent = nullptr;
}

void UJamMusicSubsystem::SetMusicDucked(bool bDucked, float DuckScale, float FadeSeconds)
{
	bIsDucked = bDucked;
	ActiveDuckScale = bDucked ? FMath::Clamp(DuckScale, 0.1f, 1.0f) : 1.0f;

	if (UAudioComponent* Comp = ActiveMusicComponent.Get())
	{
		if (IsValid(Comp) && Comp->IsPlaying())
		{
			Comp->AdjustVolume(FMath::Max(0.05f, FadeSeconds), ResolveTargetMusicVolume());
		}
	}
}

void UJamMusicSubsystem::ApplyVolumeMix(float MusicVol, float SFXVol, float AmbienceVol, float UIVol)
{
	CachedMusicVolume = FMath::Clamp(MusicVol, 0.0f, 1.0f);
	CachedSFXVolume = FMath::Clamp(SFXVol, 0.0f, 1.0f);
	CachedAmbienceVolume = FMath::Clamp(AmbienceVol, 0.0f, 1.0f);
	CachedUIVolume = FMath::Clamp(UIVol, 0.0f, 1.0f);

	if (UAudioComponent* Comp = ActiveMusicComponent.Get())
	{
		if (IsValid(Comp) && Comp->IsPlaying())
		{
			Comp->AdjustVolume(0.15f, ResolveTargetMusicVolume());
		}
	}

	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World || IsRunningCommandlet() || !GEngine || !GEngine->UseSound() || !MasterSoundMix)
	{
		return;
	}

	EnsureSoundMixActive(World);
	if (MusicSoundClass)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, MasterSoundMix, MusicSoundClass, CachedMusicVolume, 1.0f, 0.15f, true);
	}
	if (SFXSoundClass)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, MasterSoundMix, SFXSoundClass, CachedSFXVolume, 1.0f, 0.15f, true);
	}
	if (AmbienceSoundClass)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, MasterSoundMix, AmbienceSoundClass, CachedAmbienceVolume, 1.0f, 0.15f, true);
	}
	if (UISoundClass)
	{
		UGameplayStatics::SetSoundMixClassOverride(World, MasterSoundMix, UISoundClass, CachedUIVolume, 1.0f, 0.15f, true);
	}
}

void UJamMusicSubsystem::HandleMusicSectionRequested(EJamMusicSection Section, float CrossfadeSeconds)
{
	// World travel can flush class overrides even if the same song continues.
	ApplyVolumeMix(CachedMusicVolume, CachedSFXVolume, CachedAmbienceVolume, CachedUIVolume);
	TransitionToSection(Section, CrossfadeSeconds);
}

void UJamMusicSubsystem::HandleSettingsApplied(const UJamSettingsSaveGame* Settings)
{
	if (Settings)
	{
		ApplyVolumeMix(Settings->MusicVolume, Settings->SFXVolume, Settings->AmbienceVolume, Settings->UIVolume);
	}
}

void UJamMusicSubsystem::HandlePostLoadMapWithWorld(UWorld* LoadedWorld)
{
	if (LoadedWorld && LoadedWorld->IsGameWorld())
	{
		ApplyVolumeMix(CachedMusicVolume, CachedSFXVolume, CachedAmbienceVolume, CachedUIVolume);
		EnsureActiveSectionPlaying();

		if (RecoveryTickerHandle.IsValid())
		{
			FTSTicker::GetCoreTicker().RemoveTicker(RecoveryTickerHandle);
			RecoveryTickerHandle.Reset();
		}
		TWeakObjectPtr<UJamMusicSubsystem> WeakSelf(this);
		RecoveryTickerHandle = FTSTicker::GetCoreTicker().AddTicker(
			FTickerDelegate::CreateLambda([WeakSelf](float)
			{
				if (UJamMusicSubsystem* Self = WeakSelf.Get())
				{
					Self->RecoveryTickerHandle.Reset();
					Self->EnsureActiveSectionPlaying();
				}
				return false;
			}),
			0.25f);
	}
}

bool UJamMusicSubsystem::IsMusicActivelyPlaying() const
{
	const UAudioComponent* Comp = ActiveMusicComponent.Get();
	return IsValid(Comp) && Comp->IsPlaying();
}
