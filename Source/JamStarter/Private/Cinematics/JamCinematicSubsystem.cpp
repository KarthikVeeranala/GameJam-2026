#include "Cinematics/JamCinematicSubsystem.h"
#include "Blueprint/UserWidget.h"
#include "Camera/CameraComponent.h"
#include "Cinematics/JamCinematicDirectorActor.h"
#include "Cinematics/JamEndingGameMode.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "LevelSequence.h"
#include "Misc/PackageName.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "Presentation/JamCapsuleBotAnimInstance.h"
#include "Presentation/JamMusicSubsystem.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Sound/SoundBase.h"
#include "UI/JamCinematicOverlayWidget.h"
#include "World/RoomCameraActor.h"
#include "World/RoomManager.h"
#include "UObject/SoftObjectPath.h"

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
	if (MapName == FName(EndingTerraceMapName))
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
		BeginCinematicSession(EJamCinematicKind::Opening, ResolvedChapterIndex, 35.4f);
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
	BeginCinematicSession(EJamCinematicKind::Opening, 0, 35.4f);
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

void UJamCinematicSubsystem::UpdateOpeningTimeline(float Elapsed, float DeltaSeconds)
{
	const FVector Anchor = CachedBotStartLocation;

	if ((ExecutedBeatMask & JamCinematicBeatFlags::Beat0) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat0;
		if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
		{
			Pres->OnMusicSectionRequested.Broadcast(EJamMusicSection::MenuOpening, 1.5f);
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

	// Beat 2 (10.0s): Awakening cue + stand up
	if (Elapsed >= 10.0f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat1) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat1;
		PlayCinematicCue2D(AwakeningChimeSound, TEXT("OpeningAwaken"), 1.08f, 0.80f);
		if (AJamPuzzleCharacter* Char = BoundPuzzleCharacter.Get())
		{
			if (USkeletalMeshComponent* SkelMesh = Char->FindComponentByClass<USkeletalMeshComponent>())
			{
				if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(SkelMesh->GetAnimInstance()))
				{
					BotAnim->SetCinematicPoseOverride(EJamCinematicBotPose::Standing, 0.85f, false, true);
				}
			}
		}
	}

	// Beat 3 (14.0s): Curiosity / looking around + faint laser scanner pulse
	if (Elapsed >= 14.0f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat2) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat2;
		PlayCinematicCue2D(PowerScanSound, TEXT("OpeningScan"), 1.0f, 0.38f);
		if (AJamPuzzleCharacter* Char = BoundPuzzleCharacter.Get())
		{
			if (USkeletalMeshComponent* SkelMesh = Char->FindComponentByClass<USkeletalMeshComponent>())
			{
				if (UJamCapsuleBotAnimInstance* BotAnim = Cast<UJamCapsuleBotAnimInstance>(SkelMesh->GetAnimInstance()))
				{
					BotAnim->SetCinematicPoseOverride(EJamCinematicBotPose::Wave, 0.90f, false, true);
				}
			}
		}
	}

	// Beat 3b (16.8s): Settle smoothly from Wave back into attentive Idle before speaking
	if (Elapsed >= 16.8f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat7) == 0)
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

	// Beat 4a (19.0s): Self-dialogue line 1 + multi-syllable robotic speech chirps
	if (Elapsed >= 19.0f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat3) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat3;
		PlayCinematicCue2D(ChirpPrimarySound, TEXT("OpeningChirp1"), 1.24f, 0.70f);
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
			ActiveOverlayWidget->SetSubtitleLine(FText::FromString(TEXT("Systems online. No instructions found.")));
		}
	}
	if (Elapsed >= 19.22f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat8) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat8;
		PlayCinematicCue2D(ChirpQuestionSound, TEXT("OpeningChirp1_Syl2"), 1.42f, 0.56f);
	}
	if (Elapsed >= 19.55f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat9) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat9;
		PlayCinematicCue2D(ServoTickSound, TEXT("OpeningChirp1_Syl3"), 1.68f, 0.42f);
	}
	if (Elapsed >= 19.86f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat10) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat10;
		PlayCinematicCue2D(ChirpPrimarySound, TEXT("OpeningChirp1_Syl4"), 1.12f, 0.62f);
	}

	// Beat 4b (22.2s): Self-dialogue line 2 + rising questioning robotic chirps
	if (Elapsed >= 22.2f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat4) == 0)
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
	if (Elapsed >= 22.52f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat11) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat11;
		PlayCinematicCue2D(ServoTickSound, TEXT("OpeningChirp2_Syl2"), 1.52f, 0.44f);
	}
	if (Elapsed >= 22.78f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat12) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat12;
		PlayCinematicCue2D(ChirpPrimarySound, TEXT("OpeningChirp2_Syl3"), 1.28f, 0.64f);
	}
	if (Elapsed >= 23.06f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat13) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat13;
		PlayCinematicCue2D(ChirpQuestionSound, TEXT("OpeningChirp2_Syl4"), 1.36f, 0.74f);
	}

	// Beat 5 (25.4s): Subtitle clears, poetic Opening Title reveal over darkened live world
	if (Elapsed >= 25.4f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat5) == 0)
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
			ActiveOverlayWidget->ShowOpeningTitle(6.2f, true);
		}
	}

	// Beat 6 (31.6s): Seamless Chapter 00 card while music bridges to Chambers 00-02
	if (Elapsed >= 31.6f && (ExecutedBeatMask & JamCinematicBeatFlags::Beat6) == 0)
	{
		ExecutedBeatMask |= JamCinematicBeatFlags::Beat6;
		if (const UJamPresentationSubsystem* Pres = (GetGameInstance() ? GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>() : nullptr))
		{
			Pres->OnMusicSectionRequested.Broadcast(EJamMusicSection::Chambers00_02, 2.2f);
		}
		if (ActiveOverlayWidget)
		{
			ActiveOverlayWidget->SetScrimOpacityOverride(0.40f);
			ActiveOverlayWidget->ShowChapterIntro(ActiveChapterEntry, 3.8f, true);
		}
	}

	// Smooth camera choreography framing rightward into L_Level00's illuminated limestone interior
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

		if (Elapsed < 5.0f)
		{
			const float Alpha = FMath::SmoothStep(0.0f, 5.0f, Elapsed);
			CamPos = FMath::Lerp(Anchor + FVector(860.0f, 1280.0f, 250.0f), Anchor + FVector(560.0f, 1020.0f, 175.0f), Alpha);
			LookAt = FMath::Lerp(Anchor + FVector(640.0f, 0.0f, 105.0f), Anchor + FVector(340.0f, 0.0f, 65.0f), Alpha);
			FOV = FMath::Lerp(45.0f, 43.0f, Alpha);
		}
		else if (Elapsed < 10.0f)
		{
			const float Alpha = FMath::SmoothStep(5.0f, 10.0f, Elapsed);
			CamPos = FMath::Lerp(Anchor + FVector(560.0f, 1020.0f, 175.0f), Anchor + FVector(155.0f, 490.0f, 56.0f), Alpha);
			LookAt = FMath::Lerp(Anchor + FVector(340.0f, 0.0f, 65.0f), Anchor + FVector(70.0f, 0.0f, 20.0f), Alpha);
			FOV = FMath::Lerp(43.0f, 39.0f, Alpha);
		}
		else if (Elapsed < 14.0f)
		{
			const float Alpha = FMath::SmoothStep(10.0f, 14.0f, Elapsed);
			CamPos = FMath::Lerp(Anchor + FVector(155.0f, 490.0f, 56.0f), Anchor + FVector(95.0f, 430.0f, 42.0f), Alpha);
			LookAt = FMath::Lerp(Anchor + FVector(70.0f, 0.0f, 20.0f), Anchor + FVector(45.0f, 0.0f, 42.0f), Alpha);
			FOV = FMath::Lerp(39.0f, 39.5f, Alpha);
		}
		else if (Elapsed < 19.0f)
		{
			const float Alpha = FMath::SmoothStep(14.0f, 19.0f, Elapsed);
			CamPos = FMath::Lerp(Anchor + FVector(95.0f, 430.0f, 42.0f), Anchor + FVector(175.0f, 480.0f, 56.0f), Alpha);
			LookAt = FMath::Lerp(Anchor + FVector(45.0f, 0.0f, 42.0f), Anchor + FVector(105.0f, 0.0f, 46.0f), Alpha);
			FOV = 39.5f;
		}
		else if (Elapsed < 25.4f)
		{
			const float Alpha = FMath::SmoothStep(19.0f, 25.4f, Elapsed);
			CamPos = FMath::Lerp(Anchor + FVector(175.0f, 480.0f, 56.0f), Anchor + FVector(240.0f, 620.0f, 80.0f), Alpha);
			LookAt = FMath::Lerp(Anchor + FVector(105.0f, 0.0f, 46.0f), Anchor + FVector(160.0f, 0.0f, 52.0f), Alpha);
			FOV = FMath::Lerp(39.5f, 41.5f, Alpha);
		}
		else
		{
			const float Alpha = FMath::SmoothStep(25.4f, 34.8f, Elapsed);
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
