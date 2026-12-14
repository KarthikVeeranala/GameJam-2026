#include "Core/JamAudioSubsystem.h"
#include "Components/AudioComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundClass.h"
#include "World/RoomManager.h"

void UJamAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ResetDiagnostics();
	UIClass = LoadObject<USoundClass>(nullptr, TEXT("/Game/Audio/Mix/SC_UI.SC_UI"));

	ChamberSFXAttenuation = NewObject<USoundAttenuation>(this, TEXT("Jam25DChamberSFXAttenuation"));
	if (ChamberSFXAttenuation)
	{
		ChamberSFXAttenuation->Attenuation.bAttenuate = true;
		ChamberSFXAttenuation->Attenuation.bSpatialize = true;
		ChamberSFXAttenuation->Attenuation.AttenuationShape = EAttenuationShape::Sphere;
		ChamberSFXAttenuation->Attenuation.AttenuationShapeExtents = FVector(2600.0f, 2600.0f, 2600.0f);
		ChamberSFXAttenuation->Attenuation.FalloffDistance = 4200.0f;
		ChamberSFXAttenuation->Attenuation.dBAttenuationAtMax = -10.0f;
	}
}

void UJamAudioSubsystem::Deinitialize()
{
	StopChamberAmbient();
	RecentPlaybackRecords.Reset();
	Super::Deinitialize();
}

UJamAudioSubsystem* UJamAudioSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UJamAudioSubsystem>() : nullptr;
}

bool UJamAudioSubsystem::CanEmitAudioInWorld(const UWorld* World) const
{
	return World && !IsRunningCommandlet() && GEngine && GEngine->UseSound();
}

bool UJamAudioSubsystem::IsWorldRestoringSnapshot(const UWorld* World) const
{
	const ARoomManager* RoomMgr = World ? ARoomManager::FindForWorld(const_cast<UWorld*>(World)) : nullptr;
	return RoomMgr && RoomMgr->IsRestoringSnapshot();
}

void UJamAudioSubsystem::RecordPlayback(FName EventTag, const USoundBase* Sound, bool bIs2D, bool bStarted)
{
	if (RecentPlaybackRecords.Num() >= 128)
	{
		RecentPlaybackRecords.RemoveAt(0, 32);
	}
	FJamAudioPlaybackRecord Rec;
	Rec.EventTag = EventTag;
	Rec.SoundAssetName = Sound ? Sound->GetFName() : NAME_None;
	Rec.bIs2D = bIs2D;
	Rec.bWasActuallyStarted = bStarted;
	RecentPlaybackRecords.Add(Rec);
	UE_LOG(LogTemp, Verbose, TEXT("JamAudio %s wave=%s submitted=%d"), *EventTag.ToString(), *Rec.SoundAssetName.ToString(), bStarted);
}

void UJamAudioSubsystem::EnsureChamberAmbient(USoundBase* AmbientSound, float VolumeMultiplier)
{
	if (!AmbientSound)
	{
		return;
	}

	const float TargetVol = FMath::Clamp(VolumeMultiplier * 2.8f, 0.0f, 1.45f);
	const bool bAlreadyMatches = bAmbientRequested && CurrentAmbientSound.Get() == AmbientSound;
	UAudioComponent* ExistingComp = ActiveAmbientComponent.Get();
	if (bAlreadyMatches && (IsValid(ExistingComp) && ExistingComp->IsPlaying() || !CanEmitAudioInWorld(GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)))
	{
		if (IsValid(ExistingComp) && ExistingComp->IsPlaying())
		{
			ExistingComp->bIgnoreForFlushing = true;
			ExistingComp->bShouldRemainActiveIfDropped = true;
			ExistingComp->AdjustVolume(0.2f, TargetVol);
		}
		return;
	}

	if (IsValid(ExistingComp) && CurrentAmbientSound.Get() != AmbientSound)
	{
		ExistingComp->Stop();
		ActiveAmbientComponent = nullptr;
	}

	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	bAmbientRequested = true;
	CurrentAmbientSound = AmbientSound;
	++AmbientStartCount;

	bool bStartedAudio = false;
	if (CanEmitAudioInWorld(World))
	{
		UAudioComponent* Spawned = UGameplayStatics::SpawnSound2D(
			World,
			AmbientSound,
			TargetVol,
			1.0f,
			0.0f,
			nullptr,
			true,
			false);
		if (Spawned)
		{
			Spawned->bIsUISound = false;
			Spawned->bIgnoreForFlushing = true;
			Spawned->bShouldRemainActiveIfDropped = true;
			ActiveAmbientComponent = Spawned;
			bStartedAudio = true;
		}
	}

	RecordPlayback(TEXT("ChamberAmbient"), AmbientSound, true, bStartedAudio);
}

void UJamAudioSubsystem::StopChamberAmbient()
{
	if (UAudioComponent* ExistingComp = ActiveAmbientComponent.Get())
	{
		ExistingComp->Stop();
	}
	ActiveAmbientComponent = nullptr;
	CurrentAmbientSound.Reset();
	bAmbientRequested = false;
}

void UJamAudioSubsystem::Play2DSound(const UObject* WorldContext, USoundBase* Sound, FName EventTag, float VolumeMultiplier, float PitchMultiplier, bool bPersistAcrossLevelTransition)
{
	if (!Sound)
	{
		return;
	}

	UWorld* World = WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : (GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr);
	bool bStarted = false;
	if (CanEmitAudioInWorld(World))
	{
		// Configure before Play so a pause in the same frame cannot swallow a result.
		const bool bUIEvent = EventTag == TEXT("UI_Click") || EventTag == TEXT("UI_Hover")
			|| EventTag == TEXT("RoomClear") || EventTag == TEXT("RoomFail")
			|| EventTag == TEXT("CampaignClear") || EventTag == TEXT("TutorialOpen")
			|| EventTag == TEXT("TutorialDismiss") || EventTag == TEXT("SelectProperty")
			|| EventTag.ToString().StartsWith(TEXT("UI"));
		if (EventTag == TEXT("CampaignClear")) PitchMultiplier *= 0.81f;
		if (EventTag == TEXT("TutorialDismiss")) PitchMultiplier *= 0.78f;
		if (EventTag == TEXT("PropertyUnlock")) PitchMultiplier *= 1.24f;
		if (UAudioComponent* Cue = UGameplayStatics::CreateSound2D(World, Sound, VolumeMultiplier, PitchMultiplier,
			0.0f, nullptr, bPersistAcrossLevelTransition, true))
		{
			Cue->bIsUISound = true;
			if (bUIEvent && UIClass) Cue->SoundClassOverride = UIClass;
			Cue->Play();
			bStarted = Cue->IsPlaying();
		}
	}

	RecordPlayback(EventTag, Sound, true, bStarted);
}

void UJamAudioSubsystem::PlayWorldSound(const UObject* WorldContext, USoundBase* Sound, const FVector& Location, FName EventTag, float VolumeMultiplier, float PitchMultiplier)
{
	if (!Sound)
	{
		return;
	}

	UWorld* World = WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : (GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr);
	if (IsWorldRestoringSnapshot(World))
	{
		return;
	}

	bool bStarted = false;
	if (CanEmitAudioInWorld(World))
	{
		const bool bChamberWideCue =
			EventTag == TEXT("GateOpen") || EventTag == TEXT("GateClose") ||
			EventTag == TEXT("WallStairwell") || EventTag == TEXT("WallStairwellExit") ||
			EventTag == TEXT("PlateActivate") || EventTag == TEXT("PlateDeactivate") ||
			EventTag == TEXT("PropertyLock") || EventTag == TEXT("RedDestroy");

		if (ChamberSFXAttenuation)
		{
			UGameplayStatics::PlaySoundAtLocation(World, Sound, Location, VolumeMultiplier, PitchMultiplier, 0.0f, ChamberSFXAttenuation);
			if (bChamberWideCue)
			{
				// Guarantee soft chamber-wide clarity even when zoomed out in Overview or far across a 4500 cm hall.
				if (UAudioComponent* Cue2D = UGameplayStatics::CreateSound2D(World, Sound, VolumeMultiplier * 0.38f, PitchMultiplier, 0.0f, nullptr, false, true))
				{
					Cue2D->bIsUISound = false;
					Cue2D->Play();
				}
			}
		}
		else
		{
			UGameplayStatics::PlaySoundAtLocation(World, Sound, Location, VolumeMultiplier, PitchMultiplier);
		}
		bStarted = true;
	}

	RecordPlayback(EventTag, Sound, false, bStarted);
}

void UJamAudioSubsystem::ResetDiagnostics()
{
	AmbientStartCount = 0;
	RecentPlaybackRecords.Reset();
}

bool UJamAudioSubsystem::IsAmbientActivelyPlaying() const
{
	const UAudioComponent* Comp = ActiveAmbientComponent.Get();
	return IsValid(Comp) && Comp->IsPlaying();
}
