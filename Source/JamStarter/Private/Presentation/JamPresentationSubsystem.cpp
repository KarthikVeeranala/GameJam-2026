#include "Presentation/JamPresentationSubsystem.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "Engine/GameInstance.h"
#include "Fonts/CompositeFont.h"
#include "Engine/World.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/PackageName.h"

namespace
{
	static FJamChapterPresentationEntry MakeChapter(
		int32 Index,
		const TCHAR* RoomId,
		const TCHAR* MapName,
		const TCHAR* IndexText,
		const TCHAR* Title,
		const TCHAR* Stage,
		const TCHAR* Line,
		const TCHAR* Beat,
		EJamMusicSection Music,
		int32 RewardPoints,
		uint8 AllowedMask,
		const TCHAR* TutorialId = TEXT(""))
	{
		FJamChapterPresentationEntry Entry;
		Entry.ChapterIndex = Index;
		Entry.RoomId = FName(RoomId);
		Entry.MapName = FName(MapName);
		Entry.ChapterIndexText = FText::FromString(IndexText);
		Entry.ChapterTitle = FText::FromString(Title);
		Entry.NarrativeStage = FText::FromString(Stage);
		Entry.ChapterLine = FText::FromString(Line);
		Entry.EnvironmentalBeat = FText::FromString(Beat);
		Entry.MusicSection = Music;
		Entry.ThumbnailAssetPath = FString::Printf(TEXT("/Game/UI/Assets/Thumbnails/T_Thumb_Chamber%02d"), Index);
		Entry.DefaultCompletionRewardPoints = RewardPoints;
		Entry.DefaultAllowedPropertiesMask = AllowedMask;
		Entry.DefaultEntryTutorialId = (TutorialId && TutorialId[0] != TEXT('\0')) ? FName(TutorialId) : NAME_None;
		return Entry;
	}
}

void UJamPresentationSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UJamRunSubsystem>();
	Collection.InitializeDependency<UJamAudioSubsystem>();

	BuildCanonicalChapterCatalog();
	LoadOrCreateSettings();
	LoadCampaignSaveFromDisk();
	BindRunSubsystemDelegates();
	ApplyVolumeSettingsToAudioSubsystem();
	if (!IsRunningCommandlet() && !GIsAutomationTesting)
	{
		ApplyDisplaySettingsToEngine();
	}
}

void UJamPresentationSubsystem::Deinitialize()
{
	UnbindRunSubsystemDelegates();
	Super::Deinitialize();
}

UJamPresentationSubsystem* UJamPresentationSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UJamPresentationSubsystem>() : nullptr;
}

void UJamPresentationSubsystem::BuildCanonicalChapterCatalog()
{
	ChapterCatalog.Reset();

	const uint8 MaskBlue = static_cast<uint8>(EPuzzlePropertyMask::Blue);
	const uint8 MaskRedBlue = static_cast<uint8>(EPuzzlePropertyMask::Red) | static_cast<uint8>(EPuzzlePropertyMask::Blue);
	const uint8 MaskAll = JamPuzzleUtils::AllPropertiesMask;

	ChapterCatalog.Add(MakeChapter(
		0, TEXT("L00_TheBeginning"), TEXT("L_Level00"),
		TEXT("CHAMBER 00"), TEXT("THE BEGINNING"), TEXT("Awakening"),
		TEXT("Everything begins somewhere."),
		TEXT("Quiet, simple awakening chamber; first alteration."),
		EJamMusicSection::Chambers00_02, 1, MaskBlue, TEXT("Tut_BlueSupport")));

	ChapterCatalog.Add(MakeChapter(
		1, TEXT("L01_SealedPassage"), TEXT("L_Level01"),
		TEXT("CHAMBER 01"), TEXT("THE SEALED PASSAGE"), TEXT("Discovery"),
		TEXT("Not every barrier is meant to remain."),
		TEXT("Sealed corridors; change sometimes requires destruction."),
		EJamMusicSection::Chambers00_02, 1, MaskRedBlue));

	ChapterCatalog.Add(MakeChapter(
		2, TEXT("L02_TheMechanism"), TEXT("L_Level02"),
		TEXT("CHAMBER 02"), TEXT("THE MECHANISM"), TEXT("Understanding"),
		TEXT("Even the smallest movement can set greater things in motion."),
		TEXT("Visible mechanisms and connected structures."),
		EJamMusicSection::Chambers00_02, 1, MaskAll));

	ChapterCatalog.Add(MakeChapter(
		3, TEXT("L03_TheContradiction"), TEXT("L_Level03"),
		TEXT("CHAMBER 03"), TEXT("THE CONTRADICTION"), TEXT("Balance"),
		TEXT("What opens one path may close another."),
		TEXT("Intersecting galleries and opposing consequences."),
		EJamMusicSection::Chambers03_07, 1, MaskAll));

	ChapterCatalog.Add(MakeChapter(
		4, TEXT("L04_PointOfNoReturn"), TEXT("L_Level04"),
		TEXT("CHAMBER 04"), TEXT("THE POINT OF NO RETURN"), TEXT("Commitment"),
		TEXT("Some changes cannot be undone."),
		TEXT("Permanently altered matter, prominent muted motifs."),
		EJamMusicSection::Chambers03_07, 1, MaskAll));

	ChapterCatalog.Add(MakeChapter(
		5, TEXT("L05_TheCounterweight"), TEXT("L_Level05"),
		TEXT("CHAMBER 05"), TEXT("THE COUNTERWEIGHT"), TEXT("Connection"),
		TEXT("Things that stand alone can achieve more together."),
		TEXT("Connected engineering chambers and vertical scale."),
		EJamMusicSection::Chambers03_07, 1, MaskAll));

	ChapterCatalog.Add(MakeChapter(
		6, TEXT("L06_TheFork"), TEXT("L_Level06"),
		TEXT("CHAMBER 06"), TEXT("THE FORK"), TEXT("Ingenuity"),
		TEXT("There is rarely only one way forward."),
		TEXT("Abandoned experimental workshop; alternate solutions."),
		EJamMusicSection::Chambers03_07, 1, MaskAll));

	ChapterCatalog.Add(MakeChapter(
		7, TEXT("L07_TheIrreversible"), TEXT("L_Level07"),
		TEXT("CHAMBER 07"), TEXT("THE IRREVERSIBLE"), TEXT("Growth"),
		TEXT("Even a mistake can become a beginning."),
		TEXT("Monumental architecture opens toward a greater world."),
		EJamMusicSection::Chambers03_07, 0, MaskAll));
}

bool UJamPresentationSubsystem::FindChapterEntry(FName RoomId, FName MapName, int32 FallbackIndex, FJamChapterPresentationEntry& OutEntry) const
{
	for (const FJamChapterPresentationEntry& Entry : ChapterCatalog)
	{
		if (!RoomId.IsNone() && Entry.RoomId == RoomId)
		{
			OutEntry = Entry;
			return true;
		}
	}
	for (const FJamChapterPresentationEntry& Entry : ChapterCatalog)
	{
		if (!MapName.IsNone() && Entry.MapName == MapName)
		{
			OutEntry = Entry;
			return true;
		}
	}
	if (ChapterCatalog.IsValidIndex(FallbackIndex))
	{
		OutEntry = ChapterCatalog[FallbackIndex];
		return true;
	}
	return false;
}

bool UJamPresentationSubsystem::GetChapterByIndex(int32 ChapterIndex, FJamChapterPresentationEntry& OutEntry) const
{
	if (ChapterCatalog.IsValidIndex(ChapterIndex))
	{
		OutEntry = ChapterCatalog[ChapterIndex];
		return true;
	}
	return false;
}

EJamMusicSection UJamPresentationSubsystem::GetMusicSectionForRoomIndex(int32 RoomIndex) const
{
	if (RoomIndex <= 2)
	{
		return EJamMusicSection::Chambers00_02;
	}
	return EJamMusicSection::Chambers03_07;
}

void UJamPresentationSubsystem::BindRunSubsystemDelegates()
{
	UGameInstance* GI = GetGameInstance();
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (!RunSub)
	{
		return;
	}

	BoundRunSubsystem = RunSub;
	RunSub->OnRoomEntered.AddUniqueDynamic(this, &UJamPresentationSubsystem::HandleRunRoomEntered);
	RunSub->OnRoomCompleted.AddUniqueDynamic(this, &UJamPresentationSubsystem::HandleRunRoomCompleted);
	RunSub->OnRoomRetried.AddUniqueDynamic(this, &UJamPresentationSubsystem::HandleRunRoomRetried);
	RunSub->OnCampaignCompleted.AddUniqueDynamic(this, &UJamPresentationSubsystem::HandleRunCampaignCompleted);
}

void UJamPresentationSubsystem::UnbindRunSubsystemDelegates()
{
	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		RunSub->OnRoomEntered.RemoveDynamic(this, &UJamPresentationSubsystem::HandleRunRoomEntered);
		RunSub->OnRoomCompleted.RemoveDynamic(this, &UJamPresentationSubsystem::HandleRunRoomCompleted);
		RunSub->OnRoomRetried.RemoveDynamic(this, &UJamPresentationSubsystem::HandleRunRoomRetried);
		RunSub->OnCampaignCompleted.RemoveDynamic(this, &UJamPresentationSubsystem::HandleRunCampaignCompleted);
	}
	BoundRunSubsystem.Reset();
}

void UJamPresentationSubsystem::LoadOrCreateSettings()
{
	if (UGameplayStatics::DoesSaveGameExist(SettingsSaveSlotName, SaveUserIndex))
	{
		if (UJamSettingsSaveGame* Loaded = Cast<UJamSettingsSaveGame>(UGameplayStatics::LoadGameFromSlot(SettingsSaveSlotName, SaveUserIndex)))
		{
			CachedSettingsSave = Loaded;
			return;
		}
	}
	CachedSettingsSave = Cast<UJamSettingsSaveGame>(UGameplayStatics::CreateSaveGameObject(UJamSettingsSaveGame::StaticClass()));
}

void UJamPresentationSubsystem::LoadCampaignSaveFromDisk()
{
	CachedCampaignSave = nullptr;
	if (UGameplayStatics::DoesSaveGameExist(CampaignSaveSlotName, SaveUserIndex))
	{
		UJamCampaignSaveGame* Loaded = Cast<UJamCampaignSaveGame>(UGameplayStatics::LoadGameFromSlot(CampaignSaveSlotName, SaveUserIndex));
		if (Loaded && (Loaded->SaveVersion == 1 || Loaded->SaveVersion == 2) && Loaded->bHasActiveCampaign)
		{
			CachedCampaignSave = Loaded;
		}
	}
	OnCampaignSaveStateChanged.Broadcast(HasValidCampaignSave());
}

void UJamPresentationSubsystem::PersistCampaignSaveToDisk()
{
	if (CachedCampaignSave)
	{
		UGameplayStatics::SaveGameToSlot(CachedCampaignSave, CampaignSaveSlotName, SaveUserIndex);
	}
	OnCampaignSaveStateChanged.Broadcast(HasValidCampaignSave());
}

bool UJamPresentationSubsystem::HasValidCampaignSave() const
{
	return CachedCampaignSave != nullptr && CachedCampaignSave->bHasActiveCampaign && !CachedCampaignSave->CurrentRoomId.IsNone();
}

void UJamPresentationSubsystem::ReloadPersistenceFromDisk()
{
	LoadOrCreateSettings();
	LoadCampaignSaveFromDisk();
	ApplyVolumeSettingsToAudioSubsystem();
}

void UJamPresentationSubsystem::ClearCampaignSave()
{
	if (UGameplayStatics::DoesSaveGameExist(CampaignSaveSlotName, SaveUserIndex))
	{
		UGameplayStatics::DeleteGameInSlot(CampaignSaveSlotName, SaveUserIndex);
	}
	CachedCampaignSave = nullptr;
	bIsReplaySessionActive = false;
	bPresentationJourneyActive = false;
	ActiveReplayChapterIndex = INDEX_NONE;
	bPendingOpeningCinematic = false;
	bPendingChapterIntro = false;
	OnCampaignSaveStateChanged.Broadcast(false);
}

void UJamPresentationSubsystem::MarkOpeningCinematicConsumed()
{
	bPendingOpeningCinematic = false;
	if (!bIsReplaySessionActive && CachedCampaignSave)
	{
		CachedCampaignSave->bHasWatchedOpeningCinematic = true;
		PersistCampaignSaveToDisk();
	}
}

void UJamPresentationSubsystem::MarkChapterIntroConsumed()
{
	bPendingChapterIntro = false;
}

bool UJamPresentationSubsystem::DoesMapAssetExist(FName MapName) const
{
	if (MapName.IsNone())
	{
		return false;
	}
	const FString PackagePath = FString::Printf(TEXT("/Game/Maps/%s"), *MapName.ToString());
	return FPackageName::DoesPackageExist(PackagePath);
}

bool UJamPresentationSubsystem::StartNewJourney(bool bPlayOpeningCinematic, bool bOpenFirstMapIfAvailable)
{
	const bool bPlayCutscenes = AreCutscenesEnabled();
	const bool bEffectiveOpening = bPlayOpeningCinematic && bPlayCutscenes;
	bIsReplaySessionActive = false;
	bPresentationJourneyActive = true;
	ActiveReplayChapterIndex = INDEX_NONE;
	bPendingOpeningCinematic = bEffectiveOpening;
	bPendingChapterIntro = !bEffectiveOpening && bPlayCutscenes;
	JourneyStartPlatformSeconds = FPlatformTime::Seconds();

	TMap<FName, int32> PreservedBestSpend;
	if (CachedCampaignSave)
	{
		PreservedBestSpend = CachedCampaignSave->BestSpendPerRoom;
	}
	else if (UGameplayStatics::DoesSaveGameExist(CampaignSaveSlotName, SaveUserIndex))
	{
		if (const UJamCampaignSaveGame* DiskSave = Cast<UJamCampaignSaveGame>(UGameplayStatics::LoadGameFromSlot(CampaignSaveSlotName, SaveUserIndex)))
		{
			if (DiskSave->SaveVersion == 1 || DiskSave->SaveVersion == 2)
			{
				PreservedBestSpend = DiskSave->BestSpendPerRoom;
			}
		}
	}

	UJamCampaignSaveGame* FreshSave = Cast<UJamCampaignSaveGame>(UGameplayStatics::CreateSaveGameObject(UJamCampaignSaveGame::StaticClass()));
	if (!FreshSave)
	{
		return false;
	}

	FreshSave->SaveVersion = 2;
	FreshSave->BestSpendPerRoom = MoveTemp(PreservedBestSpend);
	FreshSave->bHasActiveCampaign = true;
	FreshSave->bHasCompletedCampaign = false;
	FreshSave->bHasWatchedOpeningCinematic = !bPlayOpeningCinematic;
	FreshSave->CurrentRoomIndex = 0;
	FreshSave->CampaignManipulationPoints = 10;
	FreshSave->RoomEntryGroupProperties = { EPuzzleProperty::Neutral, EPuzzleProperty::Neutral, EPuzzleProperty::Neutral };
	FreshSave->AccumulatedPlaySeconds = 0.0f;
	FreshSave->bDurationReliable = true;

	UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	if (RunSub)
	{
		const TArray<FRoomCampaignEntry> ActiveRooms = RunSub->GetCampaignRooms();
		if (ActiveRooms.IsValidIndex(0))
		{
			FreshSave->CurrentRoomId = ActiveRooms[0].RoomId;
			FreshSave->CurrentMapName = ActiveRooms[0].MapName;
			FreshSave->RoomEntryAllowedPropertiesMask = ActiveRooms[0].AllowedPropertiesMask;
		}
		else if (ChapterCatalog.IsValidIndex(0))
		{
			FreshSave->CurrentRoomId = ChapterCatalog[0].RoomId;
			FreshSave->CurrentMapName = ChapterCatalog[0].MapName;
			FreshSave->RoomEntryAllowedPropertiesMask = ChapterCatalog[0].DefaultAllowedPropertiesMask;
		}
	}
	else if (ChapterCatalog.IsValidIndex(0))
	{
		FreshSave->CurrentRoomId = ChapterCatalog[0].RoomId;
		FreshSave->CurrentMapName = ChapterCatalog[0].MapName;
		FreshSave->RoomEntryAllowedPropertiesMask = ChapterCatalog[0].DefaultAllowedPropertiesMask;
	}

	if (!FreshSave->CurrentRoomId.IsNone())
	{
		FreshSave->UnlockedRoomIds.AddUnique(FreshSave->CurrentRoomId);

		FJamRoomReplaySnapshot EntrySnap;
		EntrySnap.RoomId = FreshSave->CurrentRoomId;
		EntrySnap.MapName = FreshSave->CurrentMapName;
		EntrySnap.RoomIndex = 0;
		EntrySnap.EntryPoints = FreshSave->CampaignManipulationPoints;
		EntrySnap.EntryGroupProperties = FreshSave->RoomEntryGroupProperties;
		EntrySnap.AllowedPropertiesMask = FreshSave->RoomEntryAllowedPropertiesMask;
		EntrySnap.bIsValid = true;
		FreshSave->RoomReplaySnapshots.Add(FreshSave->CurrentRoomId, EntrySnap);
	}

	CachedCampaignSave = FreshSave;
	PersistCampaignSaveToDisk();

	if (RunSub)
	{
		if (RunSub->GetCampaignRooms().Num() <= 1)
		{
			RunSub->ResetCampaignRoomsToDefault();
		}
		RunSub->SetRequireConfirmationToAdvance(true);
		const bool bCanOpenLorePrologue =
			bOpenFirstMapIfAvailable &&
			bEffectiveOpening &&
			FreshSave->CurrentMapName == FName(TEXT("L_Level00")) &&
			DoesMapAssetExist(TEXT("L_LorePrologue"));
		if (bCanOpenLorePrologue)
		{
			RunSub->StartNewRun(false);
			if (UWorld* World = GetWorld())
			{
				UGameplayStatics::OpenLevel(World, FName(TEXT("L_LorePrologue")));
			}
			return true;
		}
		RunSub->StartNewRun(bOpenFirstMapIfAvailable && DoesMapAssetExist(FreshSave->CurrentMapName));
		return true;
	}
	return false;
}

bool UJamPresentationSubsystem::ContinueSavedJourney()
{
	if (!HasValidCampaignSave())
	{
		return false;
	}

	bIsReplaySessionActive = false;
	bPresentationJourneyActive = true;
	ActiveReplayChapterIndex = INDEX_NONE;
	bPendingOpeningCinematic = false;
	bPendingChapterIntro = false;
	JourneyStartPlatformSeconds = FPlatformTime::Seconds();

	UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	if (!RunSub)
	{
		return false;
	}

	const FName TargetMap = CachedCampaignSave->CurrentMapName;
	if (!DoesMapAssetExist(TargetMap))
	{
		return false;
	}

	if (RunSub->GetCampaignRooms().Num() <= 1)
	{
		RunSub->ResetCampaignRoomsToDefault();
	}
	RunSub->SetRequireConfirmationToAdvance(true);
	RunSub->ResetRunState();
	RunSub->RestoreSavedRoomEntryState(
		CachedCampaignSave->CurrentRoomIndex,
		CachedCampaignSave->CampaignManipulationPoints,
		CachedCampaignSave->RoomEntryGroupProperties,
		CachedCampaignSave->RoomEntryAllowedPropertiesMask);

	if (UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		UGameplayStatics::OpenLevel(World, TargetMap);
		return true;
	}
	return false;
}

bool UJamPresentationSubsystem::LaunchChamberReplay(int32 ChapterIndex)
{
	bool bUnlocked = false;
	bool bCompleted = false;
	bool bHasSnapshot = false;
	int32 BestSpend = INDEX_NONE;
	bool bMapAvailable = false;
	GetChapterProgressInfo(ChapterIndex, bUnlocked, bCompleted, bHasSnapshot, BestSpend, bMapAvailable);

	if (!bUnlocked || !bMapAvailable)
	{
		return false;
	}

	FJamChapterPresentationEntry Entry;
	if (!GetChapterByIndex(ChapterIndex, Entry))
	{
		return false;
	}

	FJamRoomReplaySnapshot ResolvedSnapshot;
	const FJamRoomReplaySnapshot* SavedSnapshot = CachedCampaignSave
		? CachedCampaignSave->RoomReplaySnapshots.Find(Entry.RoomId)
		: nullptr;
	if (SavedSnapshot && SavedSnapshot->bIsValid)
	{
		ResolvedSnapshot = *SavedSnapshot;
	}
	else
	{
		ResolvedSnapshot.RoomId = Entry.RoomId;
		ResolvedSnapshot.MapName = Entry.MapName;
		ResolvedSnapshot.RoomIndex = ChapterIndex;
		BuildDefaultChamberEntryState(
			ChapterIndex,
			ResolvedSnapshot.EntryPoints,
			ResolvedSnapshot.EntryGroupProperties,
			ResolvedSnapshot.AllowedPropertiesMask);
		ResolvedSnapshot.bIsValid = true;
	}

	UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	if (!RunSub)
	{
		return false;
	}

	bIsReplaySessionActive = true;
	ActiveReplayChapterIndex = ChapterIndex;
	bPendingOpeningCinematic = false;
	bPendingChapterIntro = AreCutscenesEnabled();

	FRoomCampaignEntry ReplayRoom;
	ReplayRoom.MapName = ResolvedSnapshot.MapName.IsNone() ? Entry.MapName : ResolvedSnapshot.MapName;
	ReplayRoom.RoomId = Entry.RoomId;
	ReplayRoom.RoomDisplayName = Entry.ChapterTitle;
	ReplayRoom.CompletionRewardPoints = 0; // Replay never grants campaign points.
	ReplayRoom.AllowedPropertiesMask = ResolvedSnapshot.AllowedPropertiesMask;
	ReplayRoom.EntryTutorialId = NAME_None;

	RunSub->ConfigureCampaignRooms({ ReplayRoom });
	RunSub->SetRequireConfirmationToAdvance(true);
	RunSub->ResetRunState();
	RunSub->RestoreSavedRoomEntryState(
		0,
		ResolvedSnapshot.EntryPoints,
		ResolvedSnapshot.EntryGroupProperties,
		ResolvedSnapshot.AllowedPropertiesMask);

	if (UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		UGameplayStatics::OpenLevel(World, ReplayRoom.MapName);
		return true;
	}
	return false;
}

void UJamPresentationSubsystem::EndReplaySession()
{
	const bool bWasReplay = bIsReplaySessionActive;
	bIsReplaySessionActive = false;
	bPresentationJourneyActive = false;
	ActiveReplayChapterIndex = INDEX_NONE;
	if (bWasReplay)
	{
		if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
		{
			RunSub->ResetCampaignRoomsToDefault();
		}
	}
}

bool UJamPresentationSubsystem::BuildDefaultChamberEntryState(int32 ChapterIndex, int32& OutPoints, TArray<EPuzzleProperty>& OutGroups, uint8& OutAllowedMask) const
{
	OutPoints = 10;
	OutGroups = { EPuzzleProperty::Neutral, EPuzzleProperty::Neutral, EPuzzleProperty::Neutral };
	OutAllowedMask = JamPuzzleUtils::AllPropertiesMask;

	FJamChapterPresentationEntry Entry;
	if (GetChapterByIndex(ChapterIndex, Entry))
	{
		OutAllowedMask = Entry.DefaultAllowedPropertiesMask;
	}

	switch (ChapterIndex)
	{
	case 0:
		OutGroups = { EPuzzleProperty::Neutral, EPuzzleProperty::Neutral, EPuzzleProperty::Neutral };
		break;
	case 1:
		OutGroups = { EPuzzleProperty::Blue, EPuzzleProperty::Neutral, EPuzzleProperty::Neutral };
		break;
	case 2:
		OutGroups = { EPuzzleProperty::Blue, EPuzzleProperty::Red, EPuzzleProperty::Neutral };
		break;
	case 3:
	case 4:
	case 5:
		OutGroups = { EPuzzleProperty::Blue, EPuzzleProperty::Red, EPuzzleProperty::Green };
		break;
	case 6:
	case 7:
	default:
		OutGroups = { EPuzzleProperty::Green, EPuzzleProperty::Blue, EPuzzleProperty::Green };
		break;
	}
	return true;
}

bool UJamPresentationSubsystem::GetRecordedEntrySnapshotForRoom(FName RoomId, int32& OutPoints, TArray<EPuzzleProperty>& OutGroups, uint8& OutAllowedMask) const
{
	if (!CachedCampaignSave || RoomId.IsNone())
	{
		return false;
	}
	if (const FJamRoomReplaySnapshot* Snap = CachedCampaignSave->RoomReplaySnapshots.Find(RoomId))
	{
		if (Snap->bIsValid && Snap->EntryGroupProperties.Num() >= 3)
		{
			OutPoints = Snap->EntryPoints;
			OutGroups = Snap->EntryGroupProperties;
			OutAllowedMask = Snap->AllowedPropertiesMask;
			return true;
		}
	}
	return false;
}

void UJamPresentationSubsystem::GetChapterProgressInfo(int32 ChapterIndex, bool& bOutUnlocked, bool& bOutCompleted, bool& bOutHasReplaySnapshot, int32& OutBestSpend, bool& bOutMapAvailable) const
{
	bOutUnlocked = false;
	bOutCompleted = false;
	bOutHasReplaySnapshot = false;
	OutBestSpend = INDEX_NONE;
	bOutMapAvailable = false;

	FJamChapterPresentationEntry Entry;
	if (!GetChapterByIndex(ChapterIndex, Entry))
	{
		return;
	}

	bOutMapAvailable = DoesMapAssetExist(Entry.MapName);
	// All campaign chambers are openly selectable/replayable when the map exists.
	bOutUnlocked = bOutMapAvailable;
	bOutHasReplaySnapshot = bOutMapAvailable;

	if (!CachedCampaignSave)
	{
		return;
	}

	bOutCompleted = CachedCampaignSave->CompletedRoomIds.Contains(Entry.RoomId);

	if (const int32* Best = CachedCampaignSave->BestSpendPerRoom.Find(Entry.RoomId))
	{
		OutBestSpend = *Best;
	}
}

FJamCampaignSummaryData UJamPresentationSubsystem::GetCampaignSummaryData() const
{
	FJamCampaignSummaryData Summary;
	Summary.TotalChambers = ChapterCatalog.Num();

	if (CachedCampaignSave)
	{
		Summary.ChambersCompleted = CachedCampaignSave->CompletedRoomIds.Num();
		Summary.RemainingEnergy = CachedCampaignSave->CampaignManipulationPoints;
		Summary.ElapsedSeconds = CachedCampaignSave->AccumulatedPlaySeconds;
		Summary.bHasReliableDuration = CachedCampaignSave->bDurationReliable && CachedCampaignSave->AccumulatedPlaySeconds > 0.0f;
	}
	else if (const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		Summary.TotalChambers = RunSub->GetTotalRoomCount();
		Summary.ChambersCompleted = RunSub->GetCurrentRoomNumber();
		Summary.RemainingEnergy = RunSub->GetManipulationPoints();
		Summary.bHasReliableDuration = false;
	}

	return Summary;
}

void UJamPresentationSubsystem::HandleRunRoomEntered(int32 RoomIndex, int32 RoomNumber, int32 TotalRooms, const FText& RoomDisplayName, int32 RemainingPoints)
{
	ActiveRoomEntryPoints = RemainingPoints;

	UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	const FName RoomId = RunSub ? RunSub->GetCurrentRoomId() : NAME_None;
	const FName MapName = FName(*UGameplayStatics::GetCurrentLevelName(this, true));

	FJamChapterPresentationEntry Chapter;
	const bool bFoundChapter = FindChapterEntry(RoomId, MapName, RoomIndex, Chapter);

	LastRoomEnergySummary = FJamRoomEnergySummary();
	LastRoomEnergySummary.ChapterIndex = bFoundChapter ? Chapter.ChapterIndex : RoomIndex;
	LastRoomEnergySummary.TotalChapters = bFoundChapter ? ChapterCatalog.Num() : TotalRooms;
	LastRoomEnergySummary.RoomId = RoomId;
	LastRoomEnergySummary.ChapterIndexText = bFoundChapter ? Chapter.ChapterIndexText : FText::FromString(FString::Printf(TEXT("CHAMBER %02d"), RoomIndex));
	LastRoomEnergySummary.ChapterTitle = bFoundChapter ? Chapter.ChapterTitle : RoomDisplayName;
	LastRoomEnergySummary.EntryEnergy = RemainingPoints;
	LastRoomEnergySummary.ConsumedEnergy = 0;
	LastRoomEnergySummary.RecoveredEnergy = 0;
	LastRoomEnergySummary.CarriedForwardEnergy = RemainingPoints;
	LastRoomEnergySummary.bIsReplay = bIsReplaySessionActive;

	const bool bOpeningPendingForStart = ShouldPlayOpeningCinematicOnRoomEnter() && (MapName == FName(TEXT("L_Level00")) || RoomId == FName(TEXT("L00_TheBeginning")));
	if (!bOpeningPendingForStart)
	{
		const EJamMusicSection DesiredMusic = bFoundChapter ? Chapter.MusicSection : GetMusicSectionForRoomIndex(RoomIndex);
		OnMusicSectionRequested.Broadcast(DesiredMusic, 2.0f);
	}

	// Do NOT overwrite campaign progression during independent replay!
	if (bIsReplaySessionActive || !RunSub)
	{
		return;
	}

	if (!CachedCampaignSave)
	{
		CachedCampaignSave = Cast<UJamCampaignSaveGame>(UGameplayStatics::CreateSaveGameObject(UJamCampaignSaveGame::StaticClass()));
	}

	if (CachedCampaignSave)
	{
		CachedCampaignSave->bHasActiveCampaign = true;
		CachedCampaignSave->CurrentRoomIndex = RoomIndex;
		CachedCampaignSave->CurrentRoomId = RoomId.IsNone() ? Chapter.RoomId : RoomId;
		CachedCampaignSave->CurrentMapName = MapName;
		CachedCampaignSave->CampaignManipulationPoints = RemainingPoints;
		CachedCampaignSave->RoomEntryAllowedPropertiesMask = RunSub->GetCurrentAllowedPropertiesMask();
		CachedCampaignSave->RoomEntryGroupProperties = {
			RunSub->GetGroupProperty(EPuzzleGroup::X),
			RunSub->GetGroupProperty(EPuzzleGroup::Triangle),
			RunSub->GetGroupProperty(EPuzzleGroup::Circle)
		};

		if (!CachedCampaignSave->CurrentRoomId.IsNone())
		{
			CachedCampaignSave->UnlockedRoomIds.AddUnique(CachedCampaignSave->CurrentRoomId);

			FJamRoomReplaySnapshot EntrySnap;
			EntrySnap.RoomId = CachedCampaignSave->CurrentRoomId;
			EntrySnap.MapName = MapName;
			EntrySnap.RoomIndex = RoomIndex;
			EntrySnap.EntryPoints = RemainingPoints;
			EntrySnap.EntryGroupProperties = CachedCampaignSave->RoomEntryGroupProperties;
			EntrySnap.AllowedPropertiesMask = CachedCampaignSave->RoomEntryAllowedPropertiesMask;
			EntrySnap.bIsValid = true;
			CachedCampaignSave->RoomReplaySnapshots.Add(CachedCampaignSave->CurrentRoomId, EntrySnap);
		}

		PersistCampaignSaveToDisk();
	}
}

void UJamPresentationSubsystem::HandleRunRoomCompleted(int32 RoomIndex, int32 RoomNumber, FName NextMapName, int32 RemainingPoints)
{
	UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	const int32 Spent = RunSub ? RunSub->GetPointsSpentInCurrentRoom() : FMath::Max(0, ActiveRoomEntryPoints - RemainingPoints);
	const int32 PostSpendBalance = FMath::Max(0, ActiveRoomEntryPoints - Spent);
	const int32 Recovered = FMath::Max(0, RemainingPoints - PostSpendBalance);

	LastRoomEnergySummary.EntryEnergy = ActiveRoomEntryPoints;
	LastRoomEnergySummary.ConsumedEnergy = Spent;
	LastRoomEnergySummary.RecoveredEnergy = Recovered;
	LastRoomEnergySummary.CarriedForwardEnergy = RemainingPoints;
	LastRoomEnergySummary.bIsReplay = bIsReplaySessionActive;

	if (!CachedCampaignSave)
	{
		return;
	}

	const FName CompletedId = LastRoomEnergySummary.RoomId;
	if (!CompletedId.IsNone())
	{
		// Best spend is allowed to update on both campaign and replay runs without mutating campaign energy!
		if (int32* ExistingBest = CachedCampaignSave->BestSpendPerRoom.Find(CompletedId))
		{
			*ExistingBest = FMath::Min(*ExistingBest, Spent);
		}
		else
		{
			CachedCampaignSave->BestSpendPerRoom.Add(CompletedId, Spent);
		}
	}

	// Independent replay must NEVER mutate active campaign energy, group states, or unlocked progression.
	if (bIsReplaySessionActive)
	{
		PersistCampaignSaveToDisk();
		return;
	}

	if (!CompletedId.IsNone())
	{
		CachedCampaignSave->CompletedRoomIds.AddUnique(CompletedId);
	}

	if (JourneyStartPlatformSeconds > 0.0)
	{
		const double Now = FPlatformTime::Seconds();
		CachedCampaignSave->AccumulatedPlaySeconds += static_cast<float>(FMath::Max(0.0, Now - JourneyStartPlatformSeconds));
		JourneyStartPlatformSeconds = Now;
	}

	if (RunSub)
	{
		CachedCampaignSave->CampaignManipulationPoints = RemainingPoints;
		CachedCampaignSave->RoomEntryGroupProperties = {
			RunSub->GetGroupProperty(EPuzzleGroup::X),
			RunSub->GetGroupProperty(EPuzzleGroup::Triangle),
			RunSub->GetGroupProperty(EPuzzleGroup::Circle)
		};

		const TArray<FRoomCampaignEntry> Rooms = RunSub->GetCampaignRooms();
		const int32 NextIdx = RoomIndex + 1;
		if (Rooms.IsValidIndex(NextIdx) && !NextMapName.IsNone())
		{
			CachedCampaignSave->CurrentRoomIndex = NextIdx;
			CachedCampaignSave->CurrentRoomId = Rooms[NextIdx].RoomId;
			CachedCampaignSave->CurrentMapName = Rooms[NextIdx].MapName;
			CachedCampaignSave->RoomEntryAllowedPropertiesMask = Rooms[NextIdx].AllowedPropertiesMask;
			CachedCampaignSave->UnlockedRoomIds.AddUnique(Rooms[NextIdx].RoomId);
			if (bPresentationJourneyActive && AreCutscenesEnabled())
			{
				bPendingChapterIntro = true;
			}
		}
	}

	PersistCampaignSaveToDisk();
}

void UJamPresentationSubsystem::HandleRunRoomRetried(int32 RoomIndex, int32 RoomNumber, int32 RemainingPoints)
{
	ActiveRoomEntryPoints = RemainingPoints;
	LastRoomEnergySummary.EntryEnergy = RemainingPoints;
	LastRoomEnergySummary.ConsumedEnergy = 0;
	LastRoomEnergySummary.RecoveredEnergy = 0;
	LastRoomEnergySummary.CarriedForwardEnergy = RemainingPoints;
}

void UJamPresentationSubsystem::HandleRunCampaignCompleted(int32 CompletedRoomCount, int32 FinalRemainingPoints)
{
	OnMusicSectionRequested.Broadcast(EJamMusicSection::EndingCredits, 2.5f);

	if (bIsReplaySessionActive || !CachedCampaignSave)
	{
		return;
	}

	CachedCampaignSave->bHasCompletedCampaign = true;
	CachedCampaignSave->CampaignManipulationPoints = FinalRemainingPoints;
	if (JourneyStartPlatformSeconds > 0.0)
	{
		const double Now = FPlatformTime::Seconds();
		CachedCampaignSave->AccumulatedPlaySeconds += static_cast<float>(FMath::Max(0.0, Now - JourneyStartPlatformSeconds));
		JourneyStartPlatformSeconds = -1.0;
	}
	PersistCampaignSaveToDisk();
}

void UJamPresentationSubsystem::ApplyAndSaveSettings(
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
	bool bApplyDisplaySettings,
	bool bInCutscenesEnabled)
{
	if (!CachedSettingsSave)
	{
		CachedSettingsSave = Cast<UJamSettingsSaveGame>(UGameplayStatics::CreateSaveGameObject(UJamSettingsSaveGame::StaticClass()));
	}

	if (!CachedSettingsSave)
	{
		return;
	}

	CachedSettingsSave->MusicVolume = FMath::Clamp(MusicVol, 0.0f, 1.0f);
	CachedSettingsSave->SFXVolume = FMath::Clamp(SFXVol, 0.0f, 1.0f);
	CachedSettingsSave->AmbienceVolume = FMath::Clamp(AmbienceVol, 0.0f, 1.0f);
	CachedSettingsSave->UIVolume = FMath::Clamp(UIVol, 0.0f, 1.0f);
	CachedSettingsSave->bTutorialsEnabled = bTutorialsEnabled;
	CachedSettingsSave->bCutscenesEnabled = bInCutscenesEnabled;
	CachedSettingsSave->bReducedCameraEffects = bReducedCameraEffects;
	CachedSettingsSave->WindowModeIndex = FMath::Clamp(WindowModeIndex, 0, 2);
	CachedSettingsSave->ResolutionX = FMath::Max(800, ResX);
	CachedSettingsSave->ResolutionY = FMath::Max(600, ResY);
	CachedSettingsSave->QualityPreset = FMath::Clamp(QualityPreset, 0, 3);

	UGameplayStatics::SaveGameToSlot(CachedSettingsSave, SettingsSaveSlotName, SaveUserIndex);

	ApplyVolumeSettingsToAudioSubsystem();
	if (bApplyDisplaySettings)
	{
		ApplyDisplaySettingsToEngine();
	}
}

void UJamPresentationSubsystem::ResetSettingsToDefaults(bool bApplyDisplaySettings)
{
	if (CachedSettingsSave)
	{
		CachedSettingsSave->MaxFPS = 60;
	}
	ApplyAndSaveSettings(0.65f, 0.85f, 0.70f, 0.45f, true, false, 1, 1920, 1080, 2, bApplyDisplaySettings, true);
}

void UJamPresentationSubsystem::SetMaxFPSLimit(int32 NewMaxFPS, bool bApplyDisplaySettings)
{
	if (!CachedSettingsSave)
	{
		CachedSettingsSave = Cast<UJamSettingsSaveGame>(UGameplayStatics::CreateSaveGameObject(UJamSettingsSaveGame::StaticClass()));
	}
	if (!CachedSettingsSave)
	{
		return;
	}
	const int32 SanitizedFPS = (NewMaxFPS == 30 || NewMaxFPS == 60 || NewMaxFPS == 120 || NewMaxFPS == 0) ? NewMaxFPS : 60;
	CachedSettingsSave->MaxFPS = SanitizedFPS;
	UGameplayStatics::SaveGameToSlot(CachedSettingsSave, SettingsSaveSlotName, SaveUserIndex);
	OnSettingsApplied.Broadcast(CachedSettingsSave);
	if (bApplyDisplaySettings)
	{
		ApplyDisplaySettingsToEngine();
	}
}

void UJamPresentationSubsystem::ApplyVolumeSettingsToAudioSubsystem()
{
	if (CachedSettingsSave)
	{
		OnSettingsApplied.Broadcast(CachedSettingsSave);
	}
}

void UJamPresentationSubsystem::ApplyDisplaySettingsToEngine()
{
	if (!CachedSettingsSave || IsRunningCommandlet())
	{
		return;
	}
	const float DesiredLimit = (CachedSettingsSave->MaxFPS > 0) ? static_cast<float>(CachedSettingsSave->MaxFPS) : 0.0f;
	if (GEngine)
	{
		GEngine->SetMaxFPS(DesiredLimit);
	}
	if (UGameUserSettings* UserSettings = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		EWindowMode::Type Mode = EWindowMode::WindowedFullscreen;
		if (CachedSettingsSave->WindowModeIndex == 0)
		{
			Mode = EWindowMode::Fullscreen;
		}
		else if (CachedSettingsSave->WindowModeIndex == 2)
		{
			Mode = EWindowMode::Windowed;
		}
		UserSettings->SetFullscreenMode(Mode);
		UserSettings->SetScreenResolution(FIntPoint(CachedSettingsSave->ResolutionX, CachedSettingsSave->ResolutionY));
		UserSettings->SetOverallScalabilityLevel(CachedSettingsSave->QualityPreset);
		UserSettings->SetFrameRateLimit(DesiredLimit);
		UserSettings->ApplySettings(false);
	}
}

UFont* UJamPresentationSubsystem::ConfigureCompositeRuntimeFont(
	UFont* TargetFont,
	const FString& PackageDir,
	const FString& AssetName,
	UFontFace* RegularFace,
	UFontFace* MediumFace,
	UFontFace* SemiBoldFace,
	UFontFace* ItalicFace)
{
	if (!RegularFace)
	{
		return nullptr;
	}

	if (!TargetFont && !PackageDir.IsEmpty() && !AssetName.IsEmpty())
	{
		const FString PackageName = PackageDir / AssetName;
		if (UPackage* Pkg = CreatePackage(*PackageName))
		{
			TargetFont = NewObject<UFont>(Pkg, *AssetName, RF_Public | RF_Standalone);
		}
	}

	if (!TargetFont)
	{
		return nullptr;
	}

	TargetFont->Modify();
	TargetFont->FontCacheType = EFontCacheType::Runtime;
	if (TargetFont->LegacyFontSize <= 0)
	{
		TargetFont->LegacyFontSize = 18;
	}
	TargetFont->LegacyFontName = FName(TEXT("Regular"));

	FCompositeFont& Composite = TargetFont->GetMutableInternalCompositeFont();
	Composite.DefaultTypeface.Fonts.Reset();

	auto AddEntry = [&Composite](const FName EntryName, UFontFace* Face)
	{
		if (Face)
		{
			FTypefaceEntry& Entry = Composite.DefaultTypeface.Fonts.AddDefaulted_GetRef();
			Entry.Name = EntryName;
			Entry.Font = FFontData(Face);
		}
	};

	UFontFace* ResolvedMedium = MediumFace ? MediumFace : RegularFace;
	UFontFace* ResolvedSemiBold = SemiBoldFace ? SemiBoldFace : ResolvedMedium;
	UFontFace* ResolvedItalic = ItalicFace ? ItalicFace : RegularFace;

	AddEntry(FName(TEXT("Regular")), RegularFace);
	AddEntry(FName(TEXT("Default")), RegularFace);
	AddEntry(FName(TEXT("Medium")), ResolvedMedium);
	AddEntry(FName(TEXT("SemiBold")), ResolvedSemiBold);
	AddEntry(FName(TEXT("Bold")), ResolvedSemiBold);
	AddEntry(FName(TEXT("Italic")), ResolvedItalic);

#if WITH_EDITOR
	TargetFont->PostEditChange();
#endif
	TargetFont->MarkPackageDirty();
	return TargetFont;
}
