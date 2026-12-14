#include "Cinematics/JamCinematicSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "Cinematics/JamCinematicDirectorActor.h"
#include "Cinematics/JamEndingGameMode.h"
#include "Cinematics/JamLoreGameMode.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/LightComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Engine.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/GameInstance.h"
#include "Engine/PointLight.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "LevelSequence.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/App.h"
#include "Misc/PackageName.h"
#include "Particles/ParticleSystemComponent.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "Presentation/JamCapsuleBotAnimInstance.h"
#include "Presentation/JamMusicSubsystem.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Sound/SoundBase.h"
#include "UI/JamCinematicOverlayWidget.h"
#include "UObject/SoftObjectPath.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "World/RoomCameraActor.h"
#include "World/RoomManager.h"

namespace JamCinematicBeatFlags
{
	constexpr int32 Beat0 = 1 << 0;
	constexpr int32 Beat1 = 1 << 1;
	constexpr int32 Beat2 = 1 << 2;
	constexpr int32 Beat3 = 1 << 3;
	constexpr int32 Beat4 = 1 << 4;
	constexpr int32 Beat5 = 1 << 5;
	constexpr int32 Beat6 = 1 << 6;
	constexpr int32 Beat7 = 1 << 7;
	constexpr int32 Beat8 = 1 << 8;
	constexpr int32 Beat9 = 1 << 9;
	constexpr int32 Beat10 = 1 << 10;
	constexpr int32 Beat11 = 1 << 11;
	constexpr int32 Beat12 = 1 << 12;
	constexpr int32 Beat13 = 1 << 13;
	constexpr int32 Beat14 = 1 << 14;
	constexpr int32 Beat15 = 1 << 15;
	constexpr int32 Beat16 = 1 << 16;
}

void UJamCinematicSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency(UJamRunSubsystem::StaticClass());
	Collection.InitializeDependency(UJamPresentationSubsystem::StaticClass());

	BuildDefaultChapterConfigs();
	CacheAudioAssets();
	BindRunSubsystemDelegates();
}

void UJamCinematicSubsystem::Deinitialize()
{
	AbortCinematicForMapExit();
	UnbindRunSubsystemDelegates();
	Super::Deinitialize();
}

TStatId UJamCinematicSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UJamCinematicSubsystem, STATGROUP_Tickables);
}

UWorld* UJamCinematicSubsystem::ResolveActiveWorld() const
{
	if (UWorld* Explicit = ExplicitCinematicWorld.Get())
	{
		return Explicit;
	}
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UWorld* GIWorld = GI->GetWorld())
		{
			return GIWorld;
		}
	}
	if (const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		if (const ARoomManager* Mgr = RunSub->GetActiveRoomManager())
		{
			return Mgr->GetWorld();
		}
	}
	if (const AJamEndingPlayerController* EndingPC = BoundEndingController.Get())
	{
		return EndingPC->GetWorld();
	}
	return nullptr;
}

UWorld* UJamCinematicSubsystem::GetTickableGameObjectWorld() const
{
	return ResolveActiveWorld();
}

bool UJamCinematicSubsystem::IsTickable() const
{
	return !IsTemplate() && IsValid(GetGameInstance()) && (ActiveKind != EJamCinematicKind::None || bPendingEndingTransition);
}

UJamCinematicSubsystem* UJamCinematicSubsystem::Get(const UObject* WorldContext)
{
	if (!WorldContext)
	{
		return nullptr;
	}
	const UWorld* World = WorldContext->GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UJamCinematicSubsystem>() : nullptr;
}

bool UJamCinematicSubsystem::IsCinematicActiveForWorld(const UObject* WorldContext)
{
	if (const UJamCinematicSubsystem* Cine = Get(WorldContext))
	{
		return Cine->IsCinematicActive();
	}
	return false;
}

void UJamCinematicSubsystem::BuildDefaultChapterConfigs()
{
	ChapterCinematicConfigs.Reset();

	auto AddConfig = [this](int32 Index, const TCHAR* MapName, float Duration, const FVector& StartOff, const FVector& MidOff, float StartFOV, EJamCinematicBotPose Pose)
	{
		FJamChapterCinematicConfig Cfg;
		Cfg.ChapterIndex = Index;
		Cfg.MapName = FName(MapName);
		Cfg.IntroDurationSeconds = Duration;
		Cfg.StartCameraOffset = StartOff;
		Cfg.MidCameraOffset = MidOff;
		Cfg.StartFOV = StartFOV;
		Cfg.BotPose = Pose;
		Cfg.LevelSequencePath = FSoftObjectPath(ChapterSequencePath);
		ChapterCinematicConfigs.Add(Cfg);
	};

	AddConfig(0, TEXT("L_Level00"), 3.8f, FVector(-200.0f, 360.0f, 140.0f), FVector(-55.0f, 165.0f, 65.0f), 41.5f, EJamCinematicBotPose::Idle);
	AddConfig(1, TEXT("L_Level01"), 3.8f, FVector(-230.0f, 410.0f, 155.0f), FVector(-70.0f, 190.0f, 75.0f), 41.0f, EJamCinematicBotPose::Idle);
	AddConfig(2, TEXT("L_Level02"), 4.0f, FVector(215.0f, 430.0f, 165.0f), FVector(65.0f, 200.0f, 80.0f), 41.5f, EJamCinematicBotPose::Idle);
	AddConfig(3, TEXT("L_Level03"), 4.0f, FVector(-250.0f, 460.0f, 185.0f), FVector(-80.0f, 210.0f, 85.0f), 41.0f, EJamCinematicBotPose::Idle);
	AddConfig(4, TEXT("L_Level04"), 4.0f, FVector(235.0f, 450.0f, 175.0f), FVector(75.0f, 200.0f, 82.0f), 41.5f, EJamCinematicBotPose::Idle);
	AddConfig(5, TEXT("L_Level05"), 4.2f, FVector(-220.0f, 490.0f, 200.0f), FVector(-65.0f, 215.0f, 92.0f), 40.5f, EJamCinematicBotPose::Idle);
	AddConfig(6, TEXT("L_Level06"), 4.2f, FVector(250.0f, 510.0f, 195.0f), FVector(80.0f, 220.0f, 88.0f), 41.0f, EJamCinematicBotPose::Idle);
	AddConfig(7, TEXT("L_Level07"), 4.4f, FVector(-245.0f, 540.0f, 210.0f), FVector(-75.0f, 235.0f, 96.0f), 40.5f, EJamCinematicBotPose::Idle);
}

void UJamCinematicSubsystem::CacheAudioAssets()
{
	AwakeningChimeSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_Confirm_Blue.SFX_Confirm_Blue"));
	ChirpPrimarySound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_SelectProperty.SFX_SelectProperty"));
	ChirpQuestionSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_InteractPrompt.SFX_InteractPrompt"));
	PowerScanSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_LaserHum.SFX_LaserHum"));
	TerraceFootstepSoundA = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_Footstep_Stone_01.SFX_Footstep_Stone_01"));
	TerraceFootstepSoundB = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_Footstep_Stone_02.SFX_Footstep_Stone_02"));
	LandingSettleSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_Land.SFX_Land"));
	ServoTickSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_UI_Click.SFX_UI_Click"));
	RedDestroySound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_Red_Destroy.SFX_Red_Destroy"));
	ActionRejectedSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_ActionRejected.SFX_ActionRejected"));
}

void UJamCinematicSubsystem::BindRunSubsystemDelegates()
{
	UGameInstance* GI = GetGameInstance();
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!RunSub || BoundRunSubsystem.Get() == RunSub)
	{
		return;
	}

	RunSub->OnRoomEntered.AddUniqueDynamic(this, &UJamCinematicSubsystem::HandleRunRoomEntered);
	RunSub->OnRoomRetried.AddUniqueDynamic(this, &UJamCinematicSubsystem::HandleRunRoomRetried);
	RunSub->OnCampaignCompleted.AddUniqueDynamic(this, &UJamCinematicSubsystem::HandleRunCampaignCompleted);
	BoundRunSubsystem = RunSub;
}

void UJamCinematicSubsystem::UnbindRunSubsystemDelegates()
{
	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		RunSub->OnRoomEntered.RemoveDynamic(this, &UJamCinematicSubsystem::HandleRunRoomEntered);
		RunSub->OnRoomRetried.RemoveDynamic(this, &UJamCinematicSubsystem::HandleRunRoomRetried);
		RunSub->OnCampaignCompleted.RemoveDynamic(this, &UJamCinematicSubsystem::HandleRunCampaignCompleted);
	}
	BoundRunSubsystem = nullptr;
}

bool UJamCinematicSubsystem::GetChapterCinematicConfig(int32 ChapterIndex, FJamChapterCinematicConfig& OutConfig) const
{
	for (const FJamChapterCinematicConfig& Cfg : ChapterCinematicConfigs)
	{
		if (Cfg.ChapterIndex == ChapterIndex)
		{
			OutConfig = Cfg;
			return true;
		}
	}
	return false;
}

FText UJamCinematicSubsystem::GetActiveSubtitleText() const
{
	return ActiveOverlayWidget ? ActiveOverlayWidget->GetActiveSubtitleText() : FText::GetEmpty();
}

void UJamCinematicSubsystem::HandleRunRoomEntered(int32 RoomIndex, int32 RoomNumber, int32 TotalRooms, const FText& RoomDisplayName, int32 RemainingPoints)
{
	UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr);
	UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	if (!Pres || !RunSub)
	{
		return;
	}

	if (!Pres->AreCutscenesEnabled())
	{
		Pres->MarkOpeningCinematicConsumed();
		Pres->MarkChapterIntroConsumed();
		RunSub->SetDeferEntryTutorial(false);
		return;
	}

	UWorld* World = (RunSub && RunSub->GetActiveRoomManager())
		? RunSub->GetActiveRoomManager()->GetWorld()
		: ResolveActiveWorld();
	ExplicitCinematicWorld = World;
	const FName MapName = World ? FName(*UGameplayStatics::GetCurrentLevelName(World, true)) : NAME_None;
	if (MapName == FName(EndingTerraceMapName) || MapName == FName(LorePrologueMapName))
	{
		return;
	}

	const FName RoomId = RunSub->GetCurrentRoomId();
	FJamChapterPresentationEntry MatchedChapter;
	const bool bHasChapter = Pres->FindChapterEntry(RoomId, MapName, RoomIndex, MatchedChapter);
	const bool bMatchesCanonicalMap = bHasChapter && (MapName.ToString().StartsWith(TEXT("L_Level")) || MatchedChapter.RoomId == RoomId);
	const int32 ResolvedChapterIndex = bHasChapter ? MatchedChapter.ChapterIndex : RoomIndex;

	if (Pres->ShouldPlayOpeningCinematicOnRoomEnter() && bMatchesCanonicalMap && MatchedChapter.ChapterIndex == 0)
	{
		RunSub->SetDeferEntryTutorial(true);
		ActiveChapterEntry = MatchedChapter;
		GetChapterCinematicConfig(ResolvedChapterIndex, ActiveChapterConfig);
		BeginCinematicSession(EJamCinematicKind::Opening, ResolvedChapterIndex, 20.0f);
		return;
	}

	if (Pres->ShouldPlayChapterIntroOnRoomEnter() && bMatchesCanonicalMap)
	{
		RunSub->SetDeferEntryTutorial(true);
		ActiveChapterEntry = MatchedChapter;
		if (!GetChapterCinematicConfig(ResolvedChapterIndex, ActiveChapterConfig))
		{
			ActiveChapterConfig = FJamChapterCinematicConfig();
			ActiveChapterConfig.ChapterIndex = ResolvedChapterIndex;
			ActiveChapterConfig.MapName = MapName;
			ActiveChapterConfig.IntroDurationSeconds = 3.8f;
		}
		BeginCinematicSession(EJamCinematicKind::ChapterIntro, ResolvedChapterIndex, ActiveChapterConfig.IntroDurationSeconds);
	}
}

void UJamCinematicSubsystem::HandleRunRoomRetried(int32 RoomIndex, int32 RoomNumber, int32 RemainingPoints)
{
	// Retry must never replay cinematics; if somehow active, ensure clean release.
	if (ActiveKind != EJamCinematicKind::None)
	{
		AbortCinematicForMapExit();
	}
}

void UJamCinematicSubsystem::HandleRunCampaignCompleted(int32 CompletedRoomCount, int32 FinalRemainingPoints)
{
	if (!bAutoLaunchEndingOnCampaignComplete)
	{
		return;
	}

	const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr);
	if (Pres && Pres->IsReplaySessionActive())
	{
		return;
	}

	UWorld* World = ResolveActiveWorld();
	if (!World || !World->IsGameWorld() || World->IsPreviewWorld())
	{
		return;
	}
	const FString CurrentMap = UGameplayStatics::GetCurrentLevelName(World, true);
	if (CompletedRoomCount < 8 && !CurrentMap.Contains(TEXT("L_Level07")))
	{
		return;
	}
	if (!GEngine || !GEngine->GetWorldContextFromWorld(World))
	{
		return;
	}
	if (!FPackageName::DoesPackageExist(EndingTerracePackagePath))
	{
		return;
	}

	// Defer ending summary overlay on the puzzle map and transition cleanly into L_EndingTerrace.
	bPendingEndingTransition = true;
	PendingEndingDelayRemaining = 0.35f;
	OnCinematicStateChanged.Broadcast(true, EJamCinematicKind::Ending, 7);
}

void UJamCinematicSubsystem::NotifyGameplayControllerReady(AJamPuzzlePlayerController* PC)
{
	if (ActiveKind == EJamCinematicKind::Opening || ActiveKind == EJamCinematicKind::ChapterIntro)
	{
		BoundPuzzleController = PC;
		AttachToCurrentWorldActors();
	}
}

bool UJamCinematicSubsystem::StartOpeningCinematic()
{
	if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
	{
		Pres->GetChapterByIndex(0, ActiveChapterEntry);
	}
	GetChapterCinematicConfig(0, ActiveChapterConfig);
	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		RunSub->SetDeferEntryTutorial(true);
	}
	BeginCinematicSession(EJamCinematicKind::Opening, 0, 20.0f);
	return true;
}

bool UJamCinematicSubsystem::StartLorePrologueCinematic(AJamLorePlayerController* LorePC, UObject* WorldContextOverride)
{
	if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
	{
		Pres->OnMusicSectionRequested.Broadcast(EJamMusicSection::MenuOpening, 1.5f);
	}

	bLoreMonolithsFracturedRed = false;
	BeginCinematicSession(EJamCinematicKind::LorePrologue, 0, 25.0f);
	BoundLoreController = LorePC;
	if (LorePC && LorePC->GetWorld())
	{
		ExplicitCinematicWorld = LorePC->GetWorld();
	}
	else if (WorldContextOverride && WorldContextOverride->GetWorld())
	{
		ExplicitCinematicWorld = WorldContextOverride->GetWorld();
	}
	AttachToCurrentWorldActors();
	if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
	{
		if (!Pres->AreCutscenesEnabled())
		{
			SkipActiveCinematic();
		}
	}
	return true;
}

bool UJamCinematicSubsystem::StartChapterIntroCinematic(int32 ChapterIndex)
{
	if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
	{
		if (!Pres->GetChapterByIndex(ChapterIndex, ActiveChapterEntry))
		{
			ActiveChapterEntry = FJamChapterPresentationEntry();
			ActiveChapterEntry.ChapterIndex = ChapterIndex;
			ActiveChapterEntry.ChapterIndexText = FText::FromString(FString::Printf(TEXT("CHAMBER %02d"), ChapterIndex));
			ActiveChapterEntry.ChapterTitle = FText::FromString(TEXT("THE CHAMBER"));
		}
	}
	if (!GetChapterCinematicConfig(ChapterIndex, ActiveChapterConfig))
	{
		ActiveChapterConfig = FJamChapterCinematicConfig();
		ActiveChapterConfig.ChapterIndex = ChapterIndex;
		ActiveChapterConfig.IntroDurationSeconds = 3.8f;
	}
	BeginCinematicSession(EJamCinematicKind::ChapterIntro, ChapterIndex, ActiveChapterConfig.IntroDurationSeconds);
	return true;
}

bool UJamCinematicSubsystem::StartEndingCinematicOnTerrace(AJamEndingPlayerController* EndingPC, UObject* WorldContextOverride)
{
	if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
	{
		// Keep ending track (M_Solace) cleanly playing across L_EndingTerrace.
		Pres->OnMusicSectionRequested.Broadcast(EJamMusicSection::EndingCredits, 2.0f);
	}

	BeginCinematicSession(EJamCinematicKind::Ending, 7, 33.5f);
	BoundEndingController = EndingPC;
	if (EndingPC && EndingPC->GetWorld())
	{
		ExplicitCinematicWorld = EndingPC->GetWorld();
	}
	else if (WorldContextOverride && WorldContextOverride->GetWorld())
	{
		ExplicitCinematicWorld = WorldContextOverride->GetWorld();
	}
	AttachToCurrentWorldActors();
	if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
	{
		if (!Pres->AreCutscenesEnabled())
		{
			SkipActiveCinematic();
		}
	}
	return true;
}

void UJamCinematicSubsystem::BeginCinematicSession(EJamCinematicKind Kind, int32 ChapterIndex, float TotalDuration)
{
	AbortCinematicForMapExit();

	ActiveKind = Kind;
	ActiveChapterIndex = ChapterIndex;
	TimelineElapsed = 0.0f;
	TimelineDuration = FMath::Max(0.5f, TotalDuration);
	ExecutedBeatMask = 0;
	bWorldActorsAttached = false;
	bFinishingSession = false;
	FootstepTimer = 0.0f;
	bNextFootstepAlt = false;

	OnCinematicStateChanged.Broadcast(true, ActiveKind, ActiveChapterIndex);

	AttachToCurrentWorldActors();
	AdvanceCinematicTimeline(0.0f);
}

void UJamCinematicSubsystem::AttachToCurrentWorldActors()
{
	if (bWorldActorsAttached || ActiveKind == EJamCinematicKind::None)
	{
		return;
	}

	UWorld* World = GetTickableGameObjectWorld();
	if (!World)
	{
		return;
	}

	if (ActiveKind == EJamCinematicKind::Ending)
	{
		APlayerController* PC = BoundEndingController.Get();
		if (!PC)
		{
			PC = UGameplayStatics::GetPlayerController(World, 0);
			BoundEndingController = Cast<AJamEndingPlayerController>(PC);
		}

		AJamCinematicBotActor* FoundBot = nullptr;
		for (TActorIterator<AJamCinematicBotActor> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				FoundBot = *It;
				break;
			}
		}
		BoundEndingBot = FoundBot;
		CachedBotStartLocation = FoundBot ? FoundBot->GetActorLocation() : FVector(-220.0f, 0.0f, 0.0f);
		CachedBotEndLocation = CachedBotStartLocation + FVector(500.0f, 0.0f, 0.0f);
		if (FoundBot)
		{
			FoundBot->SetMeshFacingYaw(-90.0f);
			FoundBot->SetCinematicPose(EJamCinematicBotPose::Walking, 0.92f, true, true);
		}

		if (!ActiveDirector && PC)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Params.ObjectFlags |= RF_Transient;
			ActiveDirector = World->SpawnActor<AJamCinematicDirectorActor>(AJamCinematicDirectorActor::StaticClass(), CachedBotStartLocation, FRotator::ZeroRotator, Params);
			if (ActiveDirector)
			{
				ULevelSequence* SeqAsset = LoadObject<ULevelSequence>(nullptr, EndingSequencePath);
				ActiveDirector->BeginPlayback(PC, SeqAsset, true);
			}
		}

		EnsureOverlayCreated(PC);
		bWorldActorsAttached = (PC != nullptr);
		return;
	}
	else if (ActiveKind == EJamCinematicKind::LorePrologue)
	{
		APlayerController* PC = BoundLoreController.Get();
		if (!PC)
		{
			PC = UGameplayStatics::GetPlayerController(World, 0);
			BoundLoreController = Cast<AJamLorePlayerController>(PC);
		}

		LoreGoldenActors.Reset();
		LoreCollapsedActors.Reset();
		LoreOvergrownActors.Reset();
		LoreAlcoveActors.Reset();
		LoreActiveMonoliths.Reset();
		LoreFallenMonoliths.Reset();
		LoreMonolithBeams.Reset();
		LoreMonolithLights.Reset();
		LoreFractureFXComps.Reset();
		LoreActiveMonolithBaseLocations.Reset();
		LoreGoldenInitialTransforms.Reset();
		LoreCollapsedInitialTransforms.Reset();
		LoreOvergrownInitialTransforms.Reset();
		LoreFallenMonolithInitialTransforms.Reset();
		LoreBeamInitialColors.Reset();
		LoreLightInitialColors.Reset();
		LoreDirLightActor.Reset();
		LoreMoonLightActor.Reset();
		LoreSkyLightActor.Reset();
		LoreHeightFogActor.Reset();
		LoreSkyDomeActor.Reset();
		LoreBotEmberLightActor.Reset();
		BoundLoreBot.Reset();

		for (TActorIterator<AActor> It(World); It; ++It)
		{
			AActor* Act = *It;
			if (!IsValid(Act))
			{
				continue;
			}
			if (AJamCinematicBotActor* Bot = Cast<AJamCinematicBotActor>(Act))
			{
				BoundLoreBot = Bot;
				Bot->SetMeshFacingYaw(34.0f);
				if (Bot->BotMesh)
				{
					if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(Bot->BotMesh->GetAnimInstance()))
					{
						BotAnim->SetCinematicPoseOverride(EJamCinematicBotPose::Sitting, 0.0f, false, true, 0.45f);
					}
				}
			}
			if (Act->ActorHasTag(TEXT("LoreDirLight"))) { LoreDirLightActor = Act; }
			if (Act->ActorHasTag(TEXT("LoreMoonLight"))) { LoreMoonLightActor = Act; }
			if (Act->ActorHasTag(TEXT("LoreSkyLight"))) { LoreSkyLightActor = Act; }
			if (Act->ActorHasTag(TEXT("LoreHeightFog"))) { LoreHeightFogActor = Act; }
			if (Act->ActorHasTag(TEXT("LoreSkyDome"))) { LoreSkyDomeActor = Act; }
			if (Act->ActorHasTag(TEXT("LoreBotEmberLight"))) { LoreBotEmberLightActor = Act; }
			if (Act->ActorHasTag(TEXT("LoreGolden")))
			{
				LoreGoldenActors.Add(Act);
				LoreGoldenInitialTransforms.Add(Act->GetActorTransform());
			}
			if (Act->ActorHasTag(TEXT("LoreCollapsed")))
			{
				LoreCollapsedActors.Add(Act);
				LoreCollapsedInitialTransforms.Add(Act->GetActorTransform());
			}
			if (Act->ActorHasTag(TEXT("LoreOvergrown")))
			{
				LoreOvergrownActors.Add(Act);
				LoreOvergrownInitialTransforms.Add(Act->GetActorTransform());
			}
			if (Act->ActorHasTag(TEXT("LoreAlcove"))) { LoreAlcoveActors.Add(Act); }
			if (Act->ActorHasTag(TEXT("LoreFallenMonolith")))
			{
				LoreFallenMonoliths.Add(Act);
				LoreFallenMonolithInitialTransforms.Add(Act->GetActorTransform());
			}
			if (Act->ActorHasTag(TEXT("LoreActiveMonolith")))
			{
				LoreActiveMonoliths.Add(Act);
				LoreActiveMonolithBaseLocations.Add(Act->GetActorLocation());
			}
			if (Act->ActorHasTag(TEXT("LoreMonolithBeam")))
			{
				LoreMonolithBeams.Add(Act);
				FLinearColor BeamColor(0.28f, 0.65f, 1.0f, 1.0f);
				if (UStaticMeshComponent* Mesh = Act->FindComponentByClass<UStaticMeshComponent>())
				{
					if (UMaterialInterface* Mat = Mesh->GetMaterial(0))
					{
						UMaterialInstanceDynamic* MID = Mesh->CreateDynamicMaterialInstance(0, Mat);
						if (MID)
						{
							MID->GetVectorParameterValue(FMaterialParameterInfo(TEXT("Color")), BeamColor);
						}
					}
				}
				LoreBeamInitialColors.Add(BeamColor);
			}
			if (Act->ActorHasTag(TEXT("LoreMonolithLight")))
			{
				LoreMonolithLights.Add(Act);
				FLinearColor LightColor(0.35f, 0.72f, 1.0f, 1.0f);
				if (UPointLightComponent* PL = Act->FindComponentByClass<UPointLightComponent>())
				{
					LightColor = PL->GetLightColor();
				}
				LoreLightInitialColors.Add(LightColor);
			}
		}

		if (!ActiveDirector && PC)
		{
			FActorSpawnParameters Params;
			Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Params.ObjectFlags |= RF_Transient;
			ActiveDirector = World->SpawnActor<AJamCinematicDirectorActor>(
				AJamCinematicDirectorActor::StaticClass(),
				FVector(-90.0f, 1380.0f, 360.0f),
				FRotator::ZeroRotator,
				Params);
			if (ActiveDirector)
			{
				ActiveDirector->BeginPlayback(PC, nullptr, true);
			}
		}

		ApplyLorePrologueAtmosphere(0.0f);
		EnsureOverlayCreated(PC);
		bWorldActorsAttached = (PC != nullptr);
		return;
	}

	// Opening / Chapter Intro in puzzle map
	AJamPuzzlePlayerController* PC = BoundPuzzleController.Get();
	if (!PC)
	{
		PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
		BoundPuzzleController = PC;
	}
	AJamPuzzleCharacter* Char = PC ? Cast<AJamPuzzleCharacter>(PC->GetPawn()) : Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));
	BoundPuzzleCharacter = Char;

	ARoomCameraActor* RoomCam = PC ? PC->GetRoomCameraActor() : nullptr;
	if (!RoomCam)
	{
		for (TActorIterator<ARoomCameraActor> It(World); It; ++It)
		{
			if (IsValid(*It))
			{
				RoomCam = *It;
				break;
			}
		}
	}
	BoundRoomCamera = RoomCam;

	if (Char)
	{
		CachedBotStartLocation = Char->GetActorLocation();
		if (USkeletalMeshComponent* SkelMesh = Char->FindComponentByClass<USkeletalMeshComponent>())
		{
			SkelMesh->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
			if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(SkelMesh->GetAnimInstance()))
			{
				if (ActiveKind == EJamCinematicKind::Opening)
				{
					BotAnim->SetCinematicPoseOverride(EJamCinematicBotPose::Sitting, 0.0f, false, true, 0.45f);
				}
				else
				{
					BotAnim->SetCinematicPoseOverride(ActiveChapterConfig.BotPose, 1.0f, true, true, 0.0f);
				}
			}
		}
	}

	if (RoomCam)
	{
		if (Char)
		{
			RoomCam->SetFollowTargetActor(Char, true);
		}
		CachedFollowCameraLocation = RoomCam->GetActorLocation();
		CachedFollowCameraRotation = RoomCam->GetActorRotation();
		CachedFollowCameraFOV = RoomCam->PerspectiveFOV;
	}

	SetPuzzleWorldCinematicLocks(PC, true);

	if (PC && !ActiveDirector)
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Params.ObjectFlags |= RF_Transient;
		ActiveDirector = World->SpawnActor<AJamCinematicDirectorActor>(AJamCinematicDirectorActor::StaticClass(), CachedFollowCameraLocation, CachedFollowCameraRotation, Params);
		if (ActiveDirector)
		{
			const TCHAR* SeqPath = (ActiveKind == EJamCinematicKind::Opening) ? OpeningSequencePath : ChapterSequencePath;
			ULevelSequence* SeqAsset = LoadObject<ULevelSequence>(nullptr, SeqPath);
			ActiveDirector->BeginPlayback(PC, SeqAsset, true);
		}
	}

	EnsureOverlayCreated(PC);
	bWorldActorsAttached = (PC != nullptr && Char != nullptr);
}

void UJamCinematicSubsystem::EnsureOverlayCreated(APlayerController* PC)
{
	const UWorld* World = GetTickableGameObjectWorld();
	if (!World || !PC || !PC->IsLocalController() || !PC->GetLocalPlayer() || !FSlateApplication::IsInitialized())
	{
		return;
	}

	if (!ActiveOverlayWidget)
	{
		static const FSoftClassPath OverlayBPPath(TEXT("/Game/UI/Widgets/Menus/WBP_CinematicOverlay.WBP_CinematicOverlay_C"));
		TSubclassOf<UUserWidget> OverlayClass = OverlayBPPath.TryLoadClass<UUserWidget>();
		if (!OverlayClass)
		{
			OverlayClass = UJamCinematicOverlayWidget::StaticClass();
		}

		ActiveOverlayWidget = Cast<UJamCinematicOverlayWidget>(CreateWidget<UUserWidget>(PC, OverlayClass));
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->OnOverlayFinished.AddUniqueDynamic(this, &UJamCinematicSubsystem::HandleOverlayFinished);
			ActiveOverlayWidget->ApplyPresentationDefaults();
		}
	}

	if (ActiveOverlayWidget && !ActiveOverlayWidget->IsInViewport())
	{
		ActiveOverlayWidget->AddToViewport(50);
	}
}

void UJamCinematicSubsystem::DestroyOverlay()
{
	if (ActiveOverlayWidget)
	{
		ActiveOverlayWidget->OnOverlayFinished.RemoveDynamic(this, &UJamCinematicSubsystem::HandleOverlayFinished);
		ActiveOverlayWidget->HideOverlayImmediate();
		if (ActiveOverlayWidget->IsInViewport())
		{
			ActiveOverlayWidget->RemoveFromParent();
		}
		ActiveOverlayWidget = nullptr;
	}
}

void UJamCinematicSubsystem::Tick(float DeltaTime)
{
	if (bPendingEndingTransition)
	{
		PendingEndingDelayRemaining -= FMath::Clamp(DeltaTime, 0.0f, 0.05f);
		if (PendingEndingDelayRemaining <= 0.0f)
		{
			bPendingEndingTransition = false;
			if (UWorld* World = GetTickableGameObjectWorld())
			{
				UGameplayStatics::OpenLevel(World, FName(EndingTerraceMapName));
			}
		}
		return;
	}

	if (ActiveKind == EJamCinematicKind::None)
	{
		return;
	}

	// Ensure late-possessed players attach seamlessly without missing opening frame beats.
	if (!bWorldActorsAttached)
	{
		AttachToCurrentWorldActors();
	}

	AdvanceCinematicTimeline(DeltaTime);
}

void UJamCinematicSubsystem::AdvanceCinematicTimeline(float DeltaSeconds)
{
	if (ActiveKind == EJamCinematicKind::None || bFinishingSession)
	{
		return;
	}

	const float ClampedDt = FMath::Clamp(DeltaSeconds, 0.0f, 0.05f);
	TimelineElapsed += ClampedDt;

	switch (ActiveKind)
	{
	case EJamCinematicKind::LorePrologue:
		UpdateLorePrologueTimeline(TimelineElapsed, ClampedDt);
		break;
	case EJamCinematicKind::Opening:
		UpdateOpeningTimeline(TimelineElapsed, ClampedDt);
		break;
	case EJamCinematicKind::ChapterIntro:
		UpdateChapterIntroTimeline(TimelineElapsed, ClampedDt);
		break;
	case EJamCinematicKind::Ending:
		UpdateEndingTimeline(TimelineElapsed, ClampedDt);
		break;
	default:
		break;
	}

	if (TimelineElapsed >= TimelineDuration && ActiveKind != EJamCinematicKind::None && !bFinishingSession)
	{
		CompleteActiveCinematic(false);
	}
}

void UJamCinematicSubsystem::UpdateLorePrologueTimeline(float Elapsed, float DeltaSeconds)
{
	const auto SetGroupVisible = [](const TArray<TWeakObjectPtr<AActor>>& List, bool bVisible)
	{
		for (const TWeakObjectPtr<AActor>& Ptr : List)
		{
			if (AActor* Act = Ptr.Get())
			{
				Act->SetActorHiddenInGame(!bVisible);
			}
		}
	};

	// Smoothly interpolate monolith material color/glow, vertical light beam opacity, and light intensity
	// (RedFractureBlend: 0 -> original X/O/Triangle, 1 -> fractured crimson; ExtinctionAlpha: 0 -> full power, 1 -> inert grey stone)
	const auto UpdateMonolithsAndBeams = [this](float ElapsedSec, float RedFractureBlend, float ExtinctionAlpha)
	{
		static const FLinearColor InitialBaseColors[3] = {
			FLinearColor(0.18f, 0.25f, 0.34f, 1.0f),
			FLinearColor(0.16f, 0.29f, 0.20f, 1.0f),
			FLinearColor(0.32f, 0.17f, 0.14f, 1.0f)
		};
		static const FLinearColor InitialGlowColors[3] = {
			FLinearColor(0.24f, 0.78f, 1.00f, 1.0f),
			FLinearColor(0.18f, 0.96f, 0.44f, 1.0f),
			FLinearColor(1.00f, 0.28f, 0.16f, 1.0f)
		};
		const FLinearColor RedBase(0.24f, 0.11f, 0.09f, 1.0f);
		const FLinearColor RedGlow(1.00f, 0.16f, 0.08f, 1.0f);
		const FLinearColor DeadBase(0.32f, 0.33f, 0.36f, 1.0f);
		const FLinearColor DeadGlow(0.05f, 0.06f, 0.08f, 1.0f);

		for (int32 i = 0; i < LoreActiveMonoliths.Num(); ++i)
		{
			if (AActor* Act = LoreActiveMonoliths[i].Get())
			{
				if (UStaticMeshComponent* Mesh = Act->FindComponentByClass<UStaticMeshComponent>())
				{
					UMaterialInterface* Mat = Mesh->GetMaterial(0);
					UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mat);
					if (!MID && Mat)
					{
						MID = Mesh->CreateDynamicMaterialInstance(0, Mat);
					}
					if (MID)
					{
						const int32 Slot = FMath::Clamp(i, 0, 2);
						FLinearColor BaseCol = FMath::Lerp(InitialBaseColors[Slot], RedBase, RedFractureBlend);
						FLinearColor GlowCol = FMath::Lerp(InitialGlowColors[Slot], RedGlow, RedFractureBlend);
						const float PulseBoost = 5.5f + 2.5f * FMath::Abs(FMath::Sin(ElapsedSec * 7.5f + i * 1.1f));
						float GlowStrength = FMath::Lerp(3.2f, PulseBoost, RedFractureBlend);

						if (ExtinctionAlpha > 0.0f)
						{
							BaseCol = FMath::Lerp(BaseCol, DeadBase, ExtinctionAlpha);
							GlowCol = FMath::Lerp(GlowCol, DeadGlow, ExtinctionAlpha);
							GlowStrength = FMath::Lerp(GlowStrength, 0.0f, ExtinctionAlpha);
						}

						MID->SetVectorParameterValue(TEXT("Color"), BaseCol);
						MID->SetVectorParameterValue(TEXT("GlowColor"), GlowCol);
						MID->SetScalarParameterValue(TEXT("GlowStrength"), GlowStrength);
					}
				}
			}
		}

		for (int32 i = 0; i < LoreMonolithBeams.Num(); ++i)
		{
			if (AActor* Act = LoreMonolithBeams[i].Get())
			{
				if (UStaticMeshComponent* Mesh = Act->FindComponentByClass<UStaticMeshComponent>())
				{
					UMaterialInterface* Mat = Mesh->GetMaterial(0);
					UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mat);
					if (!MID && Mat)
					{
						MID = Mesh->CreateDynamicMaterialInstance(0, Mat);
					}
					if (MID)
					{
						const FLinearColor InitCol = LoreBeamInitialColors.IsValidIndex(i) ? LoreBeamInitialColors[i] : FLinearColor(0.35f, 0.72f, 1.0f, 1.0f);
						const FLinearColor TargetCol = FMath::Lerp(InitCol, FLinearColor(1.0f, 0.18f, 0.09f, 1.0f), RedFractureBlend);
						MID->SetVectorParameterValue(TEXT("Color"), TargetCol);
						MID->SetScalarParameterValue(TEXT("Opacity"), 0.30f * (1.0f - ExtinctionAlpha));
					}
				}
			}
		}

		for (int32 i = 0; i < LoreMonolithLights.Num(); ++i)
		{
			if (AActor* Act = LoreMonolithLights[i].Get())
			{
				if (UPointLightComponent* PL = Act->FindComponentByClass<UPointLightComponent>())
				{
					const FLinearColor InitCol = LoreLightInitialColors.IsValidIndex(i) ? LoreLightInitialColors[i] : FLinearColor::White;
					const FLinearColor TargetCol = FMath::Lerp(InitCol, FLinearColor(1.0f, 0.20f, 0.10f, 1.0f), RedFractureBlend);
					const float BaseInt = FMath::Lerp(95.0f, 180.0f, RedFractureBlend);
					PL->SetLightColor(TargetCol);
					PL->SetIntensity(BaseInt * (1.0f - ExtinctionAlpha));
				}
			}
		}
	};

	// Beat 0 (0.0s): Initialize Golden Sanctuary (all actors start in known smooth initial states)
	if ((ExecutedBeatMask & JamCinematicBeatFlags::Beat0) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat0;
		for (int32 i = 0; i < LoreGoldenActors.Num(); ++i)
		{
			if (AActor* Act = LoreGoldenActors[i].Get())
			{
				if (LoreGoldenInitialTransforms.IsValidIndex(i))
				{
					Act->SetActorTransform(LoreGoldenInitialTransforms[i]);
				}
				Act->SetActorHiddenInGame(false);
			}
		}
		SetGroupVisible(LoreActiveMonoliths, true);
		SetGroupVisible(LoreMonolithBeams, true);
		SetGroupVisible(LoreMonolithLights, true);
		SetGroupVisible(LoreCollapsedActors, false);
		SetGroupVisible(LoreOvergrownActors, false);
		SetGroupVisible(LoreAlcoveActors, false);
		SetGroupVisible(LoreFallenMonoliths, false);
		if (AActor* SkyDome = LoreSkyDomeActor.Get())
		{
			SkyDome->SetActorHiddenInGame(true);
		}
		if (AActor* Ember = LoreBotEmberLightActor.Get())
		{
			Ember->SetActorHiddenInGame(true);
			if (UPointLightComponent* PL = Ember->FindComponentByClass<UPointLightComponent>())
			{
				PL->SetIntensity(0.0f);
			}
		}
		if (AJamCinematicBotActor* Bot = BoundLoreBot.Get())
		{
			Bot->SetActorHiddenInGame(true);
		}

		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->ShowLiveSequence(true, true);
			ActiveOverlayWidget->SetScrimOpacityOverride(0.02f);
			ActiveOverlayWidget->SetSubtitleLine(FText::FromString(TEXT("Before silence took the citadel, stone answered light.")));
		}
	}

	// Audio & Niagara cues triggered gently without abrupt scene jumps
	if (Elapsed >= 6.5f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat1) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat1;
		bLoreMonolithsFracturedRed = true;
		PlayCinematicCue2D(RedDestroySound, TEXT("LoreFractureBurst"), 0.80f, 0.95f);
		PlayCinematicCue2D(ActionRejectedSound, TEXT("LoreFractureLow"), 0.72f, 0.85f);
		TriggerLoreFractureShatterBurst();
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->SetSubtitleLine(FText::FromString(TEXT("Until a single Resonance fault fractured the sanctuary.")));
		}
	}
	if (Elapsed >= 8.2f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat5) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat5;
		TriggerLoreFractureShatterBurst();
	}
	if (Elapsed >= 10.1f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat6) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat6;
		PlayCinematicCue2D(RedDestroySound, TEXT("LoreFractureBurst2"), 0.74f, 0.85f);
		TriggerLoreFractureShatterBurst();
	}
	if (Elapsed >= 13.0f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat2) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat2;
		bLoreMonolithsFracturedRed = false;
		PlayCinematicCue2D(LandingSettleSound, TEXT("LoreNightSettle"), 0.75f, 0.55f);
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->SetSubtitleLine(FText::FromString(TEXT("The citadel fell still. Generations drifted into dust.")));
		}
	}
	if (Elapsed >= 18.8f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat3) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat3;
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->SetSubtitleLine(FText::FromString(TEXT("Deep beneath broken stone... one small spark stirred.")));
		}
	}
	if (Elapsed >= 20.2f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat4) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat4;
		PlayCinematicCue2D(AwakeningChimeSound, TEXT("LoreBotSpark"), 1.05f, 0.72f);
		PlayCinematicCue2D(PowerScanSound, TEXT("LoreBotHum"), 0.94f, 0.30f);
	}

	// 1. Continuous cross-phase lighting, fog, moonlight, and star dome
	ApplyLorePrologueAtmosphere(Elapsed);
	if (AActor* SkyDome = LoreSkyDomeActor.Get())
	{
		// Keep starry night dome veiled by heavy fracture fog cleanly from 9.2s onward (no pop-on or pop-off!)
		SkyDome->SetActorHiddenInGame(Elapsed < 9.2f);
	}

	// 2. Smooth colonnade collapse (6.2s -> 8.2s) & rubble emergence
	const float GoldenSinkAlpha = FMath::SmoothStep(6.2f, 8.2f, Elapsed);
	const bool bShowGolden = (Elapsed < 8.3f);
	for (int32 i = 0; i < LoreGoldenActors.Num(); ++i)
	{
		if (AActor* Act = LoreGoldenActors[i].Get())
		{
			Act->SetActorHiddenInGame(!bShowGolden);
			if (bShowGolden && LoreGoldenInitialTransforms.IsValidIndex(i))
			{
				const FTransform& InitXf = LoreGoldenInitialTransforms[i];
				const FVector SinkOffset(0.0f, 0.0f, -460.0f * (GoldenSinkAlpha * GoldenSinkAlpha));
				const FRotator TiltRot = InitXf.Rotator() + FRotator(GoldenSinkAlpha * 14.0f * ((i % 2 == 0) ? 1.0f : -1.0f), 0.0f, GoldenSinkAlpha * 10.0f);
				Act->SetActorLocationAndRotation(InitXf.GetLocation() + SinkOffset, TiltRot);
			}
		}
	}

	const float CollapsedEmergeAlpha = FMath::SmoothStep(6.6f, 7.8f, Elapsed);
	const bool bShowCollapsed = (Elapsed >= 6.6f && Elapsed < 13.6f);
	const float CollapsedRetireAlpha = FMath::SmoothStep(12.0f, 13.5f, Elapsed);
	for (int32 i = 0; i < LoreCollapsedActors.Num(); ++i)
	{
		if (AActor* Act = LoreCollapsedActors[i].Get())
		{
			Act->SetActorHiddenInGame(!bShowCollapsed);
			if (bShowCollapsed && LoreCollapsedInitialTransforms.IsValidIndex(i))
			{
				const FTransform& InitXf = LoreCollapsedInitialTransforms[i];
				const float OffsetZ = -130.0f * (1.0f - CollapsedEmergeAlpha) - 180.0f * CollapsedRetireAlpha;
				Act->SetActorLocationAndRotation(InitXf.GetLocation() + FVector(0.0f, 0.0f, OffsetZ), InitXf.Rotator());
			}
		}
	}

	// 3. Smooth monolith lifecycle: levitate & shimmer -> crimson tremor -> power-down & plummet to fallen stone poses
	const float RedModeBlend = FMath::SmoothStep(6.0f, 7.6f, Elapsed);
	const float ExtinctionAlpha = FMath::SmoothStep(11.4f, 13.4f, Elapsed);
	UpdateMonolithsAndBeams(Elapsed, RedModeBlend, ExtinctionAlpha);

	const bool bActiveMonolithsVisible = (Elapsed < 13.5f);
	SetGroupVisible(LoreActiveMonoliths, bActiveMonolithsVisible);
	SetGroupVisible(LoreMonolithBeams, Elapsed < 13.2f);
	SetGroupVisible(LoreMonolithLights, Elapsed < 13.2f);

	if (Elapsed >= 13.5f && LoreFractureFXComps.Num() > 0)
	{
		for (const TWeakObjectPtr<UFXSystemComponent>& FXPtr : LoreFractureFXComps)
		{
			if (UFXSystemComponent* FX = FXPtr.Get())
			{
				FX->DeactivateImmediate();
				FX->DestroyComponent();
			}
		}
		LoreFractureFXComps.Reset();
	}

	if (bActiveMonolithsVisible)
	{
		const float TremorAlpha = FMath::SmoothStep(6.2f, 7.4f, Elapsed) * (1.0f - FMath::SmoothStep(11.4f, 12.8f, Elapsed));
		const float FallAlpha = FMath::SmoothStep(11.6f, 13.5f, Elapsed);
		for (int32 i = 0; i < LoreActiveMonoliths.Num(); ++i)
		{
			if (AActor* Act = LoreActiveMonoliths[i].Get())
			{
				const FVector HoverBase = LoreActiveMonolithBaseLocations.IsValidIndex(i) ? LoreActiveMonolithBaseLocations[i] : Act->GetActorLocation();
				const FVector FloatOff(
					FMath::Sin(Elapsed * 27.0f + i * 2.3f) * 8.5f * TremorAlpha,
					0.0f,
					(FMath::Sin(Elapsed * 1.45f + i * 1.9f) * 14.0f * (1.0f - FallAlpha))
					+ FMath::Cos(Elapsed * 23.0f + i * 1.7f) * 10.5f * TremorAlpha);
				const FRotator HoverRot(
					FMath::Sin(Elapsed * 15.0f + i) * 6.0f * TremorAlpha,
					0.0f,
					FMath::Sin(Elapsed * 0.9f + i) * 1.2f * (1.0f - FallAlpha) + FMath::Cos(Elapsed * 12.0f + i) * 7.5f * TremorAlpha);

				if (LoreFallenMonolithInitialTransforms.IsValidIndex(i))
				{
					const FTransform& FallenXf = LoreFallenMonolithInitialTransforms[i];
					const float FallEase = FallAlpha * FallAlpha;
					const FVector TargetLoc = FMath::Lerp(HoverBase + FloatOff, FallenXf.GetLocation(), FallEase);
					const FRotator TargetRot = FMath::Lerp(HoverRot, FallenXf.Rotator(), FallEase);
					Act->SetActorLocationAndRotation(TargetLoc, TargetRot);
				}
				else
				{
					Act->SetActorLocationAndRotation(HoverBase + FloatOff, HoverRot);
				}
			}
		}
	}

	// Inert fallen monoliths remain once active monoliths settle smoothly at 13.5s
	SetGroupVisible(LoreFallenMonoliths, Elapsed >= 13.45f);

	// 4. Overgrown ruins emerge gradually out of the clearing dusk (12.4s -> 14.4s)
	const bool bShowOvergrown = (Elapsed >= 12.4f);
	const float OvergrownEmerge = FMath::SmoothStep(12.4f, 14.4f, Elapsed);
	for (int32 i = 0; i < LoreOvergrownActors.Num(); ++i)
	{
		if (AActor* Act = LoreOvergrownActors[i].Get())
		{
			Act->SetActorHiddenInGame(!bShowOvergrown);
			if (bShowOvergrown && LoreOvergrownInitialTransforms.IsValidIndex(i))
			{
				const FTransform& InitXf = LoreOvergrownInitialTransforms[i];
				Act->SetActorLocationAndRotation(
					InitXf.GetLocation() + FVector(0.0f, 0.0f, -95.0f * (1.0f - OvergrownEmerge)),
					InitXf.Rotator());
			}
		}
	}

	// 5. Alcove and dormant robot sit quietly in the deep night corner starting at 12.8s so the camera
	//    sweeps continuously right up to them without any abrupt cut or actor pop!
	const bool bShowAlcove = (Elapsed >= 12.8f);
	SetGroupVisible(LoreAlcoveActors, bShowAlcove);
	if (AJamCinematicBotActor* Bot = BoundLoreBot.Get())
	{
		Bot->SetActorHiddenInGame(!bShowAlcove);
		if (bShowAlcove && (ExecutedBeatMask & JamCinematicBeatFlags::Beat7) == 0)
		{
			ExecutedBeatMask |= JamCinematicBeatFlags::Beat7;
			Bot->SetMeshFacingYaw(34.0f);
			if (Bot->BotMesh)
			{
				if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(Bot->BotMesh->GetAnimInstance()))
				{
					BotAnim->SetCinematicPoseOverride(EJamCinematicBotPose::Sitting, 0.0f, false, true, 0.45f);
				}
			}
		}
	}
	if (AActor* Ember = LoreBotEmberLightActor.Get())
	{
		const float SparkAlpha = FMath::SmoothStep(19.4f, 21.8f, Elapsed);
		Ember->SetActorHiddenInGame(SparkAlpha <= 0.01f);
		if (UPointLightComponent* PL = Ember->FindComponentByClass<UPointLightComponent>())
		{
			const float Pulse = 1.0f + 0.14f * FMath::Sin(Elapsed * 4.5f);
			PL->SetIntensity(9.5f * SparkAlpha * Pulse);
		}
	}

	// 6. Single continuous C1-smooth Catmull-Rom crane trajectory (0.0s -> 25.0s, zero camera cuts!)
	if (ActiveDirector)
	{
		const bool bReduced = (GetGameInstance() && GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>())
			? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>()->AreReducedCameraEffectsEnabled()
			: false;

		struct FLoreCamKey
		{
			float Time;
			FVector Pos;
			FVector Look;
			float FOV;
		};
		static const FLoreCamKey CamKeys[5] = {
			{  0.0f, FVector(-115.0f, 1455.0f, 375.0f), FVector( 45.0f, -260.0f, 200.0f), 47.0f },
			{  6.5f, FVector( -48.0f, 1335.0f, 345.0f), FVector( 70.0f, -255.0f, 205.0f), 48.5f },
			{ 13.0f, FVector( -10.0f, 1240.0f, 285.0f), FVector( 95.0f, -195.0f, 165.0f), 49.0f },
			{ 19.0f, FVector( 125.0f,  790.0f, 152.0f), FVector(225.0f,   45.0f,  80.0f), 51.0f },
			{ 25.0f, FVector( 190.0f,  615.0f, 108.0f), FVector(272.0f,  110.0f,  58.0f), 50.0f },
		};

		const float EvalT = bReduced ? FMath::Clamp(Elapsed, 0.0f, 25.0f) : FMath::Clamp(Elapsed, 0.0f, 25.0f);
		int32 SegIdx = 0;
		for (int32 k = 0; k < 4; ++k)
		{
			if (EvalT >= CamKeys[k].Time)
			{
				SegIdx = k;
			}
		}
		const FLoreCamKey& K0 = CamKeys[FMath::Max(0, SegIdx - 1)];
		const FLoreCamKey& K1 = CamKeys[SegIdx];
		const FLoreCamKey& K2 = CamKeys[FMath::Min(4, SegIdx + 1)];
		const FLoreCamKey& K3 = CamKeys[FMath::Min(4, SegIdx + 2)];

		const float SegLen = FMath::Max(0.01f, K2.Time - K1.Time);
		const float Alpha = FMath::Clamp((EvalT - K1.Time) / SegLen, 0.0f, 1.0f);

		const FVector TanPos1 = 0.5f * (K2.Pos - K0.Pos);
		const FVector TanPos2 = 0.5f * (K3.Pos - K1.Pos);
		FVector CamPos = FMath::CubicInterp(K1.Pos, TanPos1, K2.Pos, TanPos2, Alpha);

		const FVector TanLook1 = 0.5f * (K2.Look - K0.Look);
		const FVector TanLook2 = 0.5f * (K3.Look - K1.Look);
		const FVector LookAt = FMath::CubicInterp(K1.Look, TanLook1, K2.Look, TanLook2, Alpha);

		const float FOV = FMath::Lerp(K1.FOV, K2.FOV, FMath::SmoothStep(0.0f, 1.0f, Alpha));

		if (!bReduced)
		{
			const float QuakeEnv = FMath::SmoothStep(6.3f, 7.2f, Elapsed) * (1.0f - FMath::SmoothStep(10.8f, 12.6f, Elapsed));
			if (QuakeEnv > 0.001f)
			{
				const float QuakeAmp = 10.5f * QuakeEnv;
				CamPos += FVector(FMath::Sin(Elapsed * 31.0f) * QuakeAmp, 0.0f, FMath::Cos(Elapsed * 37.0f) * QuakeAmp * 0.7f);
			}
		}

		ActiveDirector->SetCameraPose(CamPos, UKismetMathLibrary::FindLookAtRotation(CamPos, LookAt), FOV);
	}
}

void UJamCinematicSubsystem::ApplyLorePrologueAtmosphere(float ElapsedSeconds)
{
	struct FPhaseAtmos
	{
		float Time;
		FLinearColor SunColor;
		float SunIntensity;
		FRotator SunRot;
		FLinearColor SkyColor;
		float SkyIntensity;
		FLinearColor FogColor;
		float FogDensity;
		float FogFalloff;
		FLinearColor DomeColor;
		float MoonIntensity;
	};

	static const FPhaseAtmos Keys[6] = {
		{  0.0f, FLinearColor(1.00f, 0.90f, 0.70f, 1.0f), 4.60f, FRotator(-24.0f, -118.0f, 0.0f), FLinearColor(1.00f, 0.93f, 0.80f, 1.0f), 1.90f, FLinearColor(0.960f, 0.860f, 0.650f, 1.0f), 0.0020f, 0.14f, FLinearColor(0.840f, 0.790f, 0.640f, 1.0f), 0.00f },
		{  5.6f, FLinearColor(1.00f, 0.90f, 0.70f, 1.0f), 4.60f, FRotator(-24.0f, -118.0f, 0.0f), FLinearColor(1.00f, 0.93f, 0.80f, 1.0f), 1.90f, FLinearColor(0.960f, 0.860f, 0.650f, 1.0f), 0.0020f, 0.14f, FLinearColor(0.840f, 0.790f, 0.640f, 1.0f), 0.00f },
		{  7.8f, FLinearColor(0.96f, 0.24f, 0.12f, 1.0f), 4.20f, FRotator( -5.0f, -122.0f, 0.0f), FLinearColor(0.54f, 0.16f, 0.12f, 1.0f), 1.10f, FLinearColor(0.420f, 0.100f, 0.070f, 1.0f), 0.0160f, 0.06f, FLinearColor(0.280f, 0.070f, 0.050f, 1.0f), 0.00f },
		{ 11.2f, FLinearColor(0.96f, 0.24f, 0.12f, 1.0f), 4.00f, FRotator( -5.0f, -122.0f, 0.0f), FLinearColor(0.50f, 0.16f, 0.12f, 1.0f), 1.05f, FLinearColor(0.380f, 0.095f, 0.075f, 1.0f), 0.0155f, 0.07f, FLinearColor(0.240f, 0.065f, 0.055f, 1.0f), 0.15f },
		{ 14.8f, FLinearColor(0.20f, 0.30f, 0.50f, 1.0f), 0.05f, FRotator( 14.0f,  -72.0f, 0.0f), FLinearColor(0.14f, 0.24f, 0.42f, 1.0f), 0.65f, FLinearColor(0.030f, 0.060f, 0.140f, 1.0f), 0.0024f, 0.14f, FLinearColor(0.010f, 0.020f, 0.048f, 1.0f), 1.75f },
		{ 22.5f, FLinearColor(0.18f, 0.26f, 0.45f, 1.0f), 0.02f, FRotator( 16.0f,  -72.0f, 0.0f), FLinearColor(0.10f, 0.18f, 0.34f, 1.0f), 0.45f, FLinearColor(0.020f, 0.042f, 0.095f, 1.0f), 0.0028f, 0.14f, FLinearColor(0.005f, 0.010f, 0.028f, 1.0f), 1.25f },
	};

	const float T = FMath::Clamp(ElapsedSeconds, 0.0f, 25.0f);
	int32 Idx = 0;
	for (int32 k = 0; k < 5; ++k)
	{
		if (T >= Keys[k].Time)
		{
			Idx = k;
		}
	}
	const FPhaseAtmos& From = Keys[Idx];
	const FPhaseAtmos& To = Keys[FMath::Min(5, Idx + 1)];
	const float Span = FMath::Max(0.01f, To.Time - From.Time);
	const float A = (Idx >= 5 || T >= To.Time) ? 1.0f : FMath::SmoothStep(0.0f, 1.0f, (T - From.Time) / Span);

	const FLinearColor SunCol = FMath::Lerp(From.SunColor, To.SunColor, A);
	const float SunInt = FMath::Lerp(From.SunIntensity, To.SunIntensity, A);
	const FRotator SunRot = FMath::Lerp(From.SunRot, To.SunRot, A);
	const FLinearColor SkyCol = FMath::Lerp(From.SkyColor, To.SkyColor, A);
	const float SkyInt = FMath::Lerp(From.SkyIntensity, To.SkyIntensity, A);
	const FLinearColor FogCol = FMath::Lerp(From.FogColor, To.FogColor, A);
	const float FogDens = FMath::Lerp(From.FogDensity, To.FogDensity, A);
	const float FogFall = FMath::Lerp(From.FogFalloff, To.FogFalloff, A);
	const FLinearColor DomeCol = FMath::Lerp(From.DomeColor, To.DomeColor, A);
	const float MoonInt = FMath::Lerp(From.MoonIntensity, To.MoonIntensity, A);

	if (AActor* DirAct = LoreDirLightActor.Get())
	{
		DirAct->SetActorRotation(SunRot);
		if (ULightComponent* LC = DirAct->FindComponentByClass<ULightComponent>())
		{
			LC->SetLightColor(SunCol);
			LC->SetIntensity(SunInt);
		}
	}
	if (AActor* MoonAct = LoreMoonLightActor.Get())
	{
		MoonAct->SetActorHiddenInGame(MoonInt <= 0.02f);
		if (ULightComponent* MLC = MoonAct->FindComponentByClass<ULightComponent>())
		{
			MLC->SetIntensity(MoonInt);
		}
	}
	if (AActor* SkyAct = LoreSkyLightActor.Get())
	{
		if (USkyLightComponent* SLC = SkyAct->FindComponentByClass<USkyLightComponent>())
		{
			SLC->SetLightColor(SkyCol);
			SLC->SetIntensity(SkyInt);
		}
	}
	if (AActor* FogAct = LoreHeightFogActor.Get())
	{
		if (UExponentialHeightFogComponent* FC = FogAct->FindComponentByClass<UExponentialHeightFogComponent>())
		{
			FC->SetFogInscatteringColor(FogCol);
			FC->SetFogDensity(FogDens);
			FC->SetFogHeightFalloff(FogFall);
		}
	}
	if (AActor* DomeAct = LoreSkyDomeActor.Get())
	{
		if (UStaticMeshComponent* Mesh = DomeAct->FindComponentByClass<UStaticMeshComponent>())
		{
			UMaterialInterface* Mat = Mesh->GetMaterial(0);
			UMaterialInstanceDynamic* MID = Cast<UMaterialInstanceDynamic>(Mat);
			if (!MID && Mat)
			{
				MID = Mesh->CreateDynamicMaterialInstance(0, Mat);
			}
			if (MID)
			{
				MID->SetVectorParameterValue(TEXT("SkyColor"), DomeCol);
			}
		}
	}
}

void UJamCinematicSubsystem::TriggerLoreFractureShatterBurst()
{
	UWorld* World = GetTickableGameObjectWorld();
	if (!World || !World->bIsWorldInitialized || !World->Scene || !ActiveDirector || !ActiveDirector->GetRootComponent() || IsRunningCommandlet() || !FApp::CanEverRender())
	{
		return;
	}

	UObject* SystemAsset = StaticLoadObject(UObject::StaticClass(), nullptr, TEXT("/Game/VFX/NS_RedShatter.NS_RedShatter"));
	UClass* NiagaraCompClass = FindObject<UClass>(nullptr, TEXT("/Script/Niagara.NiagaraComponent"));
	if (!NiagaraCompClass)
	{
		NiagaraCompClass = LoadObject<UClass>(nullptr, TEXT("/Script/Niagara.NiagaraComponent"));
	}
	if (!SystemAsset || !NiagaraCompClass || !NiagaraCompClass->IsChildOf(UFXSystemComponent::StaticClass()))
	{
		return;
	}

	for (const TWeakObjectPtr<AActor>& MonPtr : LoreActiveMonoliths)
	{
		AActor* Mon = MonPtr.Get();
		if (!Mon)
		{
			continue;
		}
		UFXSystemComponent* FXComp = NewObject<UFXSystemComponent>(ActiveDirector, NiagaraCompClass);
		if (!FXComp)
		{
			continue;
		}
		FXComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FXComp->SetGenerateOverlapEvents(false);
		FXComp->bAutoActivate = false;
		FXComp->SetupAttachment(ActiveDirector->GetRootComponent());
		FXComp->SetUsingAbsoluteLocation(true);
		FXComp->SetUsingAbsoluteRotation(true);
		FXComp->SetUsingAbsoluteScale(true);
		FXComp->SetWorldLocationAndRotation(Mon->GetActorLocation(), FRotator::ZeroRotator);
		FXComp->SetWorldScale3D(FVector(1.0f));
		if (FBoolProperty* AutoDestroyProp = FindFProperty<FBoolProperty>(NiagaraCompClass, TEXT("bAutoDestroy")))
		{
			AutoDestroyProp->SetPropertyValue_InContainer(FXComp, true);
		}
		if (UFunction* SetAssetFn = NiagaraCompClass->FindFunctionByName(TEXT("SetAsset")))
		{
			FStructOnScope FuncParams(SetAssetFn);
			if (FObjectProperty* AssetProp = FindFProperty<FObjectProperty>(SetAssetFn, TEXT("InAsset")))
			{
				AssetProp->SetObjectPropertyValue_InContainer(FuncParams.GetStructMemory(), SystemAsset);
			}
			if (FBoolProperty* ResetProp = FindFProperty<FBoolProperty>(SetAssetFn, TEXT("bResetExistingOverrideParameters")))
			{
				ResetProp->SetPropertyValue_InContainer(FuncParams.GetStructMemory(), true);
			}
			FXComp->ProcessEvent(SetAssetFn, FuncParams.GetStructMemory());
		}
		FXComp->RegisterComponentWithWorld(World);
		if (FXComp->IsRegistered())
		{
			FXComp->SetColorParameter(TEXT("Color"), FLinearColor(1.0f, 0.22f, 0.10f, 1.0f));
			FXComp->SetColorParameter(TEXT("User.Color"), FLinearColor(1.0f, 0.22f, 0.10f, 1.0f));
			FXComp->ActivateSystem(true);
			LoreFractureFXComps.Add(FXComp);
		}
	}
}

void UJamCinematicSubsystem::UpdateOpeningTimeline(float Elapsed, float DeltaSeconds)
{
	const FVector Anchor = CachedBotStartLocation;

	// Beat 0 (0.0s): Dormant robot seated cleanly in Chamber 00 entrance alcove
	if ((ExecutedBeatMask & JamCinematicBeatFlags::Beat0) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat0;
		if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
		{
			Pres->OnMusicSectionRequested.Broadcast(EJamMusicSection::MenuOpening, 1.2f);
		}
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->ShowLiveSequence(true, true);
			ActiveOverlayWidget->ClearSubtitleLine();
		}
		if (AJamPuzzleCharacter* Char = BoundPuzzleCharacter.Get())
		{
			if (USkeletalMeshComponent* SkelMesh = Char->FindComponentByClass<USkeletalMeshComponent>())
			{
				if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(SkelMesh->GetAnimInstance()))
				{
					BotAnim->SetCinematicPoseOverride(EJamCinematicBotPose::Sitting, 0.0f, false, true, 0.45f);
				}
			}
		}
	}

	// Beat 1 (4.2s): Awakening cue + stand up
	if (Elapsed >= 4.2f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat1) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat1;
		PlayCinematicCue2D(AwakeningChimeSound, TEXT("OpeningAwaken"), 1.08f, 0.80f);
		if (AJamPuzzleCharacter* Char = BoundPuzzleCharacter.Get())
		{
			if (USkeletalMeshComponent* SkelMesh = Char->FindComponentByClass<USkeletalMeshComponent>())
			{
				if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(SkelMesh->GetAnimInstance()))
				{
					BotAnim->SetCinematicPoseOverride(EJamCinematicBotPose::Standing, 0.90f, false, true);
				}
			}
		}
	}

	// Beat 2 (6.8s): Curiosity scan wave + scanner hum
	if (Elapsed >= 6.8f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat2) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat2;
		PlayCinematicCue2D(PowerScanSound, TEXT("OpeningScan"), 1.0f, 0.38f);
		if (AJamPuzzleCharacter* Char = BoundPuzzleCharacter.Get())
		{
			if (USkeletalMeshComponent* SkelMesh = Char->FindComponentByClass<USkeletalMeshComponent>())
			{
				if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(SkelMesh->GetAnimInstance()))
				{
					BotAnim->SetCinematicPoseOverride(EJamCinematicBotPose::Wave, 0.95f, false, true);
				}
			}
		}
	}

	// Beat 2b (8.8s): Settle into attentive Idle before speaking
	if (Elapsed >= 8.8f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat7) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat7;
		if (AJamPuzzleCharacter* Char = BoundPuzzleCharacter.Get())
		{
			if (USkeletalMeshComponent* SkelMesh = Char->FindComponentByClass<USkeletalMeshComponent>())
			{
				if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(SkelMesh->GetAnimInstance()))
				{
					BotAnim->SetCinematicPoseOverride(EJamCinematicBotPose::Idle, 1.0f, true, true);
				}
			}
		}
	}

	// Beat 3 (9.6s): Self-dialogue line 1 + multi-syllable robotic speech chirps
	if (Elapsed >= 9.6f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat3) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat3;
		PlayCinematicCue2D(ChirpPrimarySound, TEXT("OpeningChirp1"), 1.24f, 0.70f);
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->SetSubtitleLine(FText::FromString(TEXT("Systems online. No instructions found.")));
		}
	}
	if (Elapsed >= 9.82f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat8) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat8;
		PlayCinematicCue2D(ChirpQuestionSound, TEXT("OpeningChirp1_Syl2"), 1.42f, 0.56f);
	}
	if (Elapsed >= 10.12f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat9) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat9;
		PlayCinematicCue2D(ServoTickSound, TEXT("OpeningChirp1_Syl3"), 1.68f, 0.42f);
	}
	if (Elapsed >= 10.40f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat10) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat10;
		PlayCinematicCue2D(ChirpPrimarySound, TEXT("OpeningChirp1_Syl4"), 1.12f, 0.62f);
	}

	// Beat 4 (12.2s): Self-dialogue line 2 + rising questioning chirps
	if (Elapsed >= 12.2f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat4) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat4;
		PlayCinematicCue2D(ChirpQuestionSound, TEXT("OpeningChirp2"), 1.06f, 0.72f);
		if (AJamPuzzleCharacter* Char = BoundPuzzleCharacter.Get())
		{
			if (USkeletalMeshComponent* SkelMesh = Char->FindComponentByClass<USkeletalMeshComponent>())
			{
				if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(SkelMesh->GetAnimInstance()))
				{
					BotAnim->SetCinematicPoseOverride(EJamCinematicBotPose::Yes, 0.95f, false, true);
				}
			}
		}
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->SetSubtitleLine(FText::FromString(TEXT("Then... where do I begin?")));
		}
	}
	if (Elapsed >= 12.48f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat11) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat11;
		PlayCinematicCue2D(ServoTickSound, TEXT("OpeningChirp2_Syl2"), 1.52f, 0.44f);
	}
	if (Elapsed >= 12.74f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat12) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat12;
		PlayCinematicCue2D(ChirpPrimarySound, TEXT("OpeningChirp2_Syl3"), 1.28f, 0.64f);
	}
	if (Elapsed >= 13.00f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat13) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat13;
		PlayCinematicCue2D(ChirpQuestionSound, TEXT("OpeningChirp2_Syl4"), 1.36f, 0.74f);
	}

	// Beat 5 (14.2s): Subtitle clears, poetic Opening Title reveal over darkened live world
	if (Elapsed >= 14.2f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat5) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat5;
		if (AJamPuzzleCharacter* Char = BoundPuzzleCharacter.Get())
		{
			if (USkeletalMeshComponent* SkelMesh = Char->FindComponentByClass<USkeletalMeshComponent>())
			{
				if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(SkelMesh->GetAnimInstance()))
				{
					BotAnim->SetCinematicPoseOverride(EJamCinematicBotPose::Idle, 1.0f, true, true);
				}
			}
		}
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->ShowOpeningTitle(3.6f, true);
		}
	}

	// Beat 6 (17.8s): Seamless Chapter 00 card while music bridges to Chambers 00-02
	if (Elapsed >= 17.8f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat6) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat6;
		if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
		{
			Pres->OnMusicSectionRequested.Broadcast(EJamMusicSection::Chambers00_02, 2.0f);
		}
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->SetScrimOpacityOverride(0.40f);
			ActiveOverlayWidget->ShowChapterIntro(ActiveChapterEntry, 2.2f, true);
		}
	}

	// Smooth 20.0s camera choreography framing rightward into L_Level00's illuminated limestone interior
	if (ActiveDirector)
	{
		if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
		{
			if (Pres->AreReducedCameraEffectsEnabled())
			{
				ActiveDirector->SetCameraPose(CachedFollowCameraLocation, CachedFollowCameraRotation, CachedFollowCameraFOV);
				return;
			}
		}

		FVector CamPos = CachedFollowCameraLocation;
		FVector LookAt = Anchor + FVector(120.0f, 0.0f, 35.0f);
		float FOV = 45.0f;

		if (Elapsed < 2.2f)
		{
			const float Alpha = FMath::SmoothStep(0.0f, 2.2f, Elapsed);
			CamPos = FMath::Lerp(Anchor + FVector(780.0f, 1180.0f, 225.0f), Anchor + FVector(520.0f, 960.0f, 165.0f), Alpha);
			LookAt = FMath::Lerp(Anchor + FVector(560.0f, 0.0f, 95.0f), Anchor + FVector(310.0f, 0.0f, 60.0f), Alpha);
			FOV = FMath::Lerp(45.0f, 43.0f, Alpha);
		}
		else if (Elapsed < 4.2f)
		{
			const float Alpha = FMath::SmoothStep(2.2f, 4.2f, Elapsed);
			CamPos = FMath::Lerp(Anchor + FVector(520.0f, 960.0f, 165.0f), Anchor + FVector(155.0f, 490.0f, 56.0f), Alpha);
			LookAt = FMath::Lerp(Anchor + FVector(310.0f, 0.0f, 60.0f), Anchor + FVector(70.0f, 0.0f, 20.0f), Alpha);
			FOV = FMath::Lerp(43.0f, 39.0f, Alpha);
		}
		else if (Elapsed < 6.8f)
		{
			const float Alpha = FMath::SmoothStep(4.2f, 6.8f, Elapsed);
			CamPos = FMath::Lerp(Anchor + FVector(155.0f, 490.0f, 56.0f), Anchor + FVector(95.0f, 430.0f, 42.0f), Alpha);
			LookAt = FMath::Lerp(Anchor + FVector(70.0f, 0.0f, 20.0f), Anchor + FVector(45.0f, 0.0f, 42.0f), Alpha);
			FOV = FMath::Lerp(39.0f, 39.5f, Alpha);
		}
		else if (Elapsed < 9.6f)
		{
			const float Alpha = FMath::SmoothStep(6.8f, 9.6f, Elapsed);
			CamPos = FMath::Lerp(Anchor + FVector(95.0f, 430.0f, 42.0f), Anchor + FVector(175.0f, 480.0f, 56.0f), Alpha);
			LookAt = FMath::Lerp(Anchor + FVector(45.0f, 0.0f, 42.0f), Anchor + FVector(105.0f, 0.0f, 46.0f), Alpha);
			FOV = 39.5f;
		}
		else if (Elapsed < 14.2f)
		{
			const float Alpha = FMath::SmoothStep(9.6f, 14.2f, Elapsed);
			CamPos = FMath::Lerp(Anchor + FVector(175.0f, 480.0f, 56.0f), Anchor + FVector(240.0f, 620.0f, 80.0f), Alpha);
			LookAt = FMath::Lerp(Anchor + FVector(105.0f, 0.0f, 46.0f), Anchor + FVector(160.0f, 0.0f, 52.0f), Alpha);
			FOV = FMath::Lerp(39.5f, 41.5f, Alpha);
		}
		else
		{
			const float Alpha = FMath::SmoothStep(14.2f, 19.6f, Elapsed);
			CamPos = FMath::Lerp(Anchor + FVector(240.0f, 620.0f, 80.0f), CachedFollowCameraLocation, Alpha);
			const FRotator StartRot = UKismetMathLibrary::FindLookAtRotation(Anchor + FVector(240.0f, 620.0f, 80.0f), Anchor + FVector(160.0f, 0.0f, 52.0f));
			const FRotator InterpRot = FMath::Lerp(StartRot, CachedFollowCameraRotation, Alpha);
			FOV = FMath::Lerp(41.5f, CachedFollowCameraFOV, Alpha);
			ActiveDirector->SetCameraPose(CamPos, InterpRot, FOV);
			return;
		}

		ActiveDirector->SetCameraPose(CamPos, UKismetMathLibrary::FindLookAtRotation(CamPos, LookAt), FOV);
	}
}

void UJamCinematicSubsystem::UpdateChapterIntroTimeline(float Elapsed, float DeltaSeconds)
{
	if ((ExecutedBeatMask & JamCinematicBeatFlags::Beat0) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat0;
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->SetScrimOpacityOverride(0.32f);
			ActiveOverlayWidget->ShowChapterIntro(ActiveChapterEntry, TimelineDuration, true);
		}
	}

	if (ActiveDirector)
	{
		if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
		{
			if (Pres->AreReducedCameraEffectsEnabled())
			{
				ActiveDirector->SetCameraPose(CachedFollowCameraLocation, CachedFollowCameraRotation, CachedFollowCameraFOV);
				return;
			}
		}

		const float NormT = FMath::Clamp(Elapsed / FMath::Max(0.2f, TimelineDuration), 0.0f, 1.0f);
		const float SmoothT = FMath::SmoothStep(0.0f, 1.0f, NormT);
		const FVector StartLoc = CachedFollowCameraLocation + ActiveChapterConfig.StartCameraOffset;
		const FVector MidLoc = CachedFollowCameraLocation + ActiveChapterConfig.MidCameraOffset;
		const FVector EndLoc = CachedFollowCameraLocation;

		// Quadratic Bezier glide arriving smoothly onto ARoomCameraActor Follow position
		const FVector P01 = FMath::Lerp(StartLoc, MidLoc, SmoothT);
		const FVector P12 = FMath::Lerp(MidLoc, EndLoc, SmoothT);
		const FVector CamPos = FMath::Lerp(P01, P12, SmoothT);

		const FVector Anchor = CachedBotStartLocation + FVector(0.0f, 0.0f, 45.0f);
		const FRotator SweepLook = UKismetMathLibrary::FindLookAtRotation(CamPos, Anchor);
		const FRotator FinalRot = FMath::Lerp(SweepLook, CachedFollowCameraRotation, FMath::SmoothStep(0.55f, 1.0f, SmoothT));
		const float FOV = FMath::Lerp(ActiveChapterConfig.StartFOV, CachedFollowCameraFOV, SmoothT);

		ActiveDirector->SetCameraPose(CamPos, FinalRot, FOV);
	}
}

void UJamCinematicSubsystem::UpdateEndingTimeline(float Elapsed, float DeltaSeconds)
{
	if ((ExecutedBeatMask & JamCinematicBeatFlags::Beat0) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat0;
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->ShowLiveSequence(true, true);
			ActiveOverlayWidget->ClearSubtitleLine();
		}
	}

	// Bot walks serenely onto sunlit horizon overlook during first 7.5 seconds
	if (AJamCinematicBotActor* Bot = BoundEndingBot.Get())
	{
		if (Elapsed < 7.5f)
		{
			const float WalkAlpha = FMath::Clamp(Elapsed / 7.5f, 0.0f, 1.0f);
			Bot->SetActorLocation(FMath::Lerp(CachedBotStartLocation, CachedBotEndLocation, WalkAlpha));

			FootstepTimer += DeltaSeconds;
			if (FootstepTimer >= 0.56f)
			{
				FootstepTimer = 0.0f;
				USoundBase* StepSfx = bNextFootstepAlt ? TerraceFootstepSoundB.Get() : TerraceFootstepSoundA.Get();
				const float ServoPitch = bNextFootstepAlt ? 1.56f : 1.72f;
				bNextFootstepAlt = !bNextFootstepAlt;
				PlayCinematicCue2D(StepSfx, TEXT("TerraceWalk"), 1.18f, 0.24f);
				PlayCinematicCue2D(ServoTickSound, TEXT("TerraceWalkServo"), ServoPitch, 0.22f);
			}
		}
		else if ((ExecutedBeatMask & JamCinematicBeatFlags::Beat1) == 0)
		{
			ExecutedBeatMask |= JamCinematicBeatFlags::Beat1;
			Bot->SetActorLocation(CachedBotEndLocation);
			Bot->SetCinematicPose(EJamCinematicBotPose::Idle, 1.0f, true, true);
			PlayCinematicCue2D(LandingSettleSound, TEXT("TerraceArrive"), 0.94f, 0.28f);
		}
		else if (Elapsed >= 15.8f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat2) == 0)
		{
			ExecutedBeatMask |= JamCinematicBeatFlags::Beat2;
			Bot->SetCinematicPose(EJamCinematicBotPose::Idle, 1.0f, true, true);
		}
		else if (Elapsed >= 18.2f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat3) == 0)
		{
			ExecutedBeatMask |= JamCinematicBeatFlags::Beat3;
			Bot->SetCinematicPose(EJamCinematicBotPose::Idle, 1.0f, true, true);
		}
	}

	// Ending narrative title sequence over darkened live horizon shot (19.0s -> 33.5s)
	if (Elapsed >= 19.0f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat4) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat4;
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->ShowEndingTitle(14.5f, true);
		}
	}

	if (ActiveDirector)
	{
		if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
		{
			if (Pres->AreReducedCameraEffectsEnabled())
			{
				const FVector SteadyPos = CachedBotEndLocation + FVector(-360.0f, 125.0f, 125.0f);
				const FVector SteadyLook = CachedBotEndLocation + FVector(3600.0f, -60.0f, 380.0f);
				ActiveDirector->SetCameraPose(SteadyPos, UKismetMathLibrary::FindLookAtRotation(SteadyPos, SteadyLook), 52.0f);
				return;
			}
		}

		const FVector CurrentBot = BoundEndingBot.IsValid() ? BoundEndingBot->GetActorLocation() : CachedBotEndLocation;
		if (Elapsed < 7.5f)
		{
			const float Alpha = FMath::SmoothStep(0.0f, 7.5f, Elapsed);
			const FVector CamPos = FMath::Lerp(CachedBotStartLocation + FVector(210.0f, 440.0f, 70.0f), CachedBotEndLocation + FVector(140.0f, 520.0f, 95.0f), Alpha);
			const FVector LookAt = CurrentBot + FVector(35.0f, 0.0f, 48.0f);
			ActiveDirector->SetCameraPose(CamPos, UKismetMathLibrary::FindLookAtRotation(CamPos, LookAt), FMath::Lerp(41.0f, 43.0f, Alpha));
		}
		else
		{
			// Slowly orbit behind the robot (-X) to frame him against the colossal monument ahead (+X)
			const float Alpha = FMath::SmoothStep(7.5f, 19.5f, FMath::Min(Elapsed, 19.5f));
			const FVector StartPos = CachedBotEndLocation + FVector(140.0f, 520.0f, 95.0f);
			const FVector MidArcPos = CachedBotEndLocation + FVector(-220.0f, 380.0f, 145.0f);
			const FVector EndPos = CachedBotEndLocation + FVector(-360.0f, 125.0f, 125.0f);
			const FVector P01 = FMath::Lerp(StartPos, MidArcPos, Alpha);
			const FVector P12 = FMath::Lerp(MidArcPos, EndPos, Alpha);
			const FVector CamPos = FMath::Lerp(P01, P12, Alpha);

			const FVector StartLook = CachedBotEndLocation + FVector(35.0f, 0.0f, 48.0f);
			const FVector EndLook = CachedBotEndLocation + FVector(3600.0f, -60.0f, 380.0f);
			const FVector LookAt = FMath::Lerp(StartLook, EndLook, Alpha);
			ActiveDirector->SetCameraPose(CamPos, UKismetMathLibrary::FindLookAtRotation(CamPos, LookAt), FMath::Lerp(43.0f, 56.0f, Alpha));
		}
	}
}

void UJamCinematicSubsystem::HandleOverlayFinished(bool bWasSkipped)
{
	// LiveSequence never auto-finishes via overlay; OpeningTitle inside Opening passes straight into Chapter 00 card.
	if (bFinishingSession || ActiveKind == EJamCinematicKind::None)
	{
		return;
	}

	if (bWasSkipped)
	{
		CompleteActiveCinematic(true);
	}
}

bool UJamCinematicSubsystem::SkipActiveCinematic()
{
	if (bPendingEndingTransition)
	{
		bPendingEndingTransition = false;
		PendingEndingDelayRemaining = 0.0f;
		if (UWorld* World = GetTickableGameObjectWorld())
		{
			UGameplayStatics::OpenLevel(World, FName(EndingTerraceMapName));
			return true;
		}
		return false;
	}

	if (ActiveKind == EJamCinematicKind::None || bFinishingSession)
	{
		return false;
	}

	CompleteActiveCinematic(true);
	return true;
}

void UJamCinematicSubsystem::CompleteActiveCinematic(bool bWasSkipped)
{
	if (ActiveKind == EJamCinematicKind::None || bFinishingSession)
	{
		return;
	}
	bFinishingSession = true;

	const EJamCinematicKind FinishedKind = ActiveKind;
	const int32 FinishedChapter = ActiveChapterIndex;

	UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr);
	UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();

	if (FinishedKind == EJamCinematicKind::Opening)
	{
		if (Pres)
		{
			Pres->MarkOpeningCinematicConsumed();
			Pres->MarkChapterIntroConsumed();
			Pres->OnMusicSectionRequested.Broadcast(EJamMusicSection::Chambers00_02, 1.5f);
		}
	}
	else if (FinishedKind == EJamCinematicKind::ChapterIntro)
	{
		if (Pres)
		{
			Pres->MarkChapterIntroConsumed();
		}
	}

	DestroyOverlay();

	if (FinishedKind == EJamCinematicKind::LorePrologue)
	{
		if (ActiveDirector)
		{
			ActiveDirector->EndPlayback(nullptr, 0.0f, true);
			if (IsValid(ActiveDirector))
			{
				ActiveDirector->Destroy();
			}
			ActiveDirector = nullptr;
		}

		AJamLorePlayerController* LorePC = BoundLoreController.Get();
		ActiveKind = EJamCinematicKind::None;
		ActiveChapterIndex = INDEX_NONE;
		TimelineElapsed = 0.0f;
		TimelineDuration = 0.0f;
		bWorldActorsAttached = false;
		bFinishingSession = false;
		bLoreMonolithsFracturedRed = false;
		BoundLoreController = nullptr;
		BoundLoreBot = nullptr;

		OnCinematicStateChanged.Broadcast(false, FinishedKind, FinishedChapter);
		OnCinematicFinished.Broadcast(FinishedKind, FinishedChapter, bWasSkipped);

		if (LorePC)
		{
			LorePC->AdvanceToOpeningChamber();
		}
		return;
	}

	if (FinishedKind == EJamCinematicKind::Ending)
	{
		if (AJamCinematicBotActor* Bot = BoundEndingBot.Get())
		{
			Bot->SetActorLocation(CachedBotEndLocation);
			Bot->SetCinematicPose(EJamCinematicBotPose::Idle, 1.0f, true, true);
		}
		// Keep resting scenic camera view target intact while Journey Summary opens on top!
		if (ActiveDirector)
		{
			const FVector FinalCamPos = CachedBotEndLocation + FVector(-360.0f, 125.0f, 125.0f);
			const FVector FinalLookAt = CachedBotEndLocation + FVector(3600.0f, -60.0f, 380.0f);
			ActiveDirector->SetCameraPose(FinalCamPos, UKismetMathLibrary::FindLookAtRotation(FinalCamPos, FinalLookAt), 56.0f);
		}

		ActiveKind = EJamCinematicKind::None;
		bWorldActorsAttached = false;
		bFinishingSession = false;

		OnCinematicStateChanged.Broadcast(false, FinishedKind, FinishedChapter);
		OnCinematicFinished.Broadcast(FinishedKind, FinishedChapter, bWasSkipped);

		if (AJamEndingPlayerController* EndingPC = BoundEndingController.Get())
		{
			EndingPC->ShowCampaignCompleteSummary();
		}
		return;
	}

	// Restore Puzzle gameplay character, camera, locks, HUD, and deferred tutorial
	if (AJamPuzzleCharacter* Char = BoundPuzzleCharacter.Get())
	{
		if (USkeletalMeshComponent* SkelMesh = Char->FindComponentByClass<USkeletalMeshComponent>())
		{
			if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(SkelMesh->GetAnimInstance()))
			{
				BotAnim->ClearCinematicPoseOverride();
			}
		}
	}

	if (ActiveDirector)
	{
		ActiveDirector->EndPlayback(BoundRoomCamera.Get(), bWasSkipped ? 0.15f : 0.45f, true);
		ActiveDirector->Destroy();
		ActiveDirector = nullptr;
	}

	AJamPuzzlePlayerController* PC = BoundPuzzleController.Get();
	ActiveKind = EJamCinematicKind::None;
	ActiveChapterIndex = INDEX_NONE;
	TimelineElapsed = 0.0f;
	TimelineDuration = 0.0f;
	bWorldActorsAttached = false;
	bFinishingSession = false;

	SetPuzzleWorldCinematicLocks(PC, false);
	if (PC && BoundRoomCamera.IsValid())
	{
		PC->BindRoomCamera();
	}

	OnCinematicStateChanged.Broadcast(false, FinishedKind, FinishedChapter);
	OnCinematicFinished.Broadcast(FinishedKind, FinishedChapter, bWasSkipped);

	if (RunSub)
	{
		RunSub->ActivateDeferredEntryTutorial();
	}
}

void UJamCinematicSubsystem::SetPuzzleWorldCinematicLocks(AJamPuzzlePlayerController* PC, bool bLocked)
{
	if (AJamPuzzleCharacter* Char = BoundPuzzleCharacter.Get())
	{
		if (UManipulationComponent* Manip = Char->GetManipulationComponent())
		{
			Manip->SetManipulationLockReason(EManipulationLockReason::Cinematic, bLocked);
		}
	}
	if (PC)
	{
		PC->RefreshGameplayInputMode();
	}
}

void UJamCinematicSubsystem::AbortCinematicForMapExit()
{
	bPendingEndingTransition = false;
	PendingEndingDelayRemaining = 0.0f;
	DestroyOverlay();

	if (AJamPuzzleCharacter* Char = BoundPuzzleCharacter.Get())
	{
		if (USkeletalMeshComponent* SkelMesh = Char->FindComponentByClass<USkeletalMeshComponent>())
		{
			if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(SkelMesh->GetAnimInstance()))
			{
				BotAnim->ClearCinematicPoseOverride();
			}
		}
	}

	if (ActiveDirector)
	{
		ActiveDirector->EndPlayback(nullptr, 0.0f, true);
		if (IsValid(ActiveDirector))
		{
			ActiveDirector->Destroy();
		}
		ActiveDirector = nullptr;
	}

	if (AJamPuzzlePlayerController* PC = BoundPuzzleController.Get())
	{
		SetPuzzleWorldCinematicLocks(PC, false);
		PC->BindRoomCamera();
	}

	const EJamCinematicKind PrevKind = ActiveKind;
	const int32 PrevChapter = ActiveChapterIndex;
	ActiveKind = EJamCinematicKind::None;
	ActiveChapterIndex = INDEX_NONE;
	TimelineElapsed = 0.0f;
	TimelineDuration = 0.0f;
	bWorldActorsAttached = false;
	bFinishingSession = false;
	ExplicitCinematicWorld = nullptr;
	BoundPuzzleController = nullptr;
	BoundPuzzleCharacter = nullptr;
	BoundRoomCamera = nullptr;
	BoundEndingController = nullptr;
	BoundEndingBot = nullptr;
	BoundLoreController = nullptr;
	BoundLoreBot = nullptr;
	LoreDirLightActor.Reset();
	LoreMoonLightActor.Reset();
	LoreSkyLightActor.Reset();
	LoreHeightFogActor.Reset();
	LoreSkyDomeActor.Reset();
	LoreBotEmberLightActor.Reset();
	LoreGoldenActors.Reset();
	LoreCollapsedActors.Reset();
	LoreOvergrownActors.Reset();
	LoreAlcoveActors.Reset();
	LoreActiveMonoliths.Reset();
	LoreFallenMonoliths.Reset();
	LoreMonolithBeams.Reset();
	LoreMonolithLights.Reset();
	LoreFractureFXComps.Reset();
	LoreActiveMonolithBaseLocations.Reset();
	LoreBeamInitialColors.Reset();
	LoreLightInitialColors.Reset();
	bLoreMonolithsFracturedRed = false;

	if (PrevKind != EJamCinematicKind::None)
	{
		OnCinematicStateChanged.Broadcast(false, PrevKind, PrevChapter);
	}
}

void UJamCinematicSubsystem::PlayCinematicCue2D(USoundBase* Sound, const TCHAR* DebugTag, float PitchMultiplier, float VolumeMultiplier)
{
	if (!Sound)
	{
		return;
	}
	if (UWorld* World = GetTickableGameObjectWorld())
	{
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(World))
		{
			AudioSub->Play2DSound(World, Sound, DebugTag, VolumeMultiplier, PitchMultiplier, false);
		}
	}
}
