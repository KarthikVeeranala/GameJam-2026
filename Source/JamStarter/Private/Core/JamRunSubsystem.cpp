#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "World/RoomCameraActor.h"
#include "World/RoomExitActor.h"
#include "World/RoomManager.h"

void UJamRunSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ResetCampaignRoomsToDefault();
	ResetTutorialCatalogToDefault();
	ResetRunState();
}

void UJamRunSubsystem::Deinitialize()
{
	OnGroupPropertyChanged.Clear();
	OnManipulationPointsChanged.Clear();
	OnRoomEntered.Clear();
	OnRoomCompleted.Clear();
	OnRoomRetried.Clear();
	OnRoomFailureOccurred.Clear();
	OnCampaignCompleted.Clear();
	OnRoomLifecycleStateChanged.Clear();
	OnPauseStateChanged.Clear();
	OnRoomPointsSpentChanged.Clear();
	OnManipulationCommitted.Clear();
	OnTutorialMessageRequested.Clear();
	OnTutorialMessageCleared.Clear();
	OnAllowedPropertiesChanged.Clear();
	OnBlockPropertyLocked.Clear();
	OnTutorialDefinitionPresented.Clear();
	OnTutorialDismissed.Clear();
	OnTutorialReplayAvailabilityChanged.Clear();
	ActiveRoomManager.Reset();
	Super::Deinitialize();
}

EPuzzleProperty UJamRunSubsystem::GetGroupProperty(EPuzzleGroup Group) const
{
	const int32 Index = JamPuzzleUtils::GetGroupIndex(Group);
	if (Index >= 0 && Index < NumGroups)
	{
		return GroupProperties[Index];
	}
	return EPuzzleProperty::Neutral;
}

bool UJamRunSubsystem::IsPropertyUnlocked(EPuzzleProperty Property) const
{
	return JamPuzzleUtils::IsSelectableProperty(Property) &&
		JamPuzzleUtils::IsPropertyInMask(CurrentAllowedPropertiesMask, Property);
}

EPuzzleProperty UJamRunSubsystem::GetFirstAllowedProperty() const
{
	return JamPuzzleUtils::GetFirstAllowedProperty(CurrentAllowedPropertiesMask);
}

void UJamRunSubsystem::SetCurrentAllowedPropertiesMask(uint8 NewMask)
{
	const uint8 SanitizedMask = NewMask & JamPuzzleUtils::AllPropertiesMask;
	if (CurrentAllowedPropertiesMask != SanitizedMask)
	{
		CurrentAllowedPropertiesMask = SanitizedMask;
		OnAllowedPropertiesChanged.Broadcast(CurrentAllowedPropertiesMask);
	}
}

bool UJamRunSubsystem::CanChangeGroupProperty(EPuzzleGroup Group, EPuzzleProperty NewProperty, EManipulationRejectionReason& OutReason, int32& OutCost) const
{
	if (!JamPuzzleUtils::IsSelectableProperty(NewProperty))
	{
		OutReason = EManipulationRejectionReason::NonSelectableProperty;
		OutCost = 0;
		return false;
	}

	if (!IsPropertyUnlocked(NewProperty))
	{
		OutReason = EManipulationRejectionReason::PropertyUnavailable;
		OutCost = 0;
		return false;
	}

	const int32 Index = JamPuzzleUtils::GetGroupIndex(Group);
	if (Index < 0 || Index >= NumGroups)
	{
		OutReason = EManipulationRejectionReason::InvalidForAction;
		OutCost = 0;
		return false;
	}

	if (GroupProperties[Index] == NewProperty)
	{
		OutReason = EManipulationRejectionReason::SameProperty;
		OutCost = 0;
		return false;
	}

	OutCost = PrototypeChangeCost;
	if (ManipulationPoints < PrototypeChangeCost)
	{
		OutReason = EManipulationRejectionReason::InsufficientPoints;
		return false;
	}

	OutReason = EManipulationRejectionReason::None;
	return true;
}

bool UJamRunSubsystem::TryChangeGroupProperty(EPuzzleGroup Group, EPuzzleProperty NewProperty)
{
	EManipulationRejectionReason Reason = EManipulationRejectionReason::None;
	int32 Cost = 0;
	if (!CanChangeGroupProperty(Group, NewProperty, Reason, Cost))
	{
		return false;
	}

	const int32 Index = JamPuzzleUtils::GetGroupIndex(Group);
	const EPuzzleProperty OldProperty = GroupProperties[Index];
	const int32 OldBalance = ManipulationPoints;
	const int32 OldSpentInRoom = PointsSpentInCurrentRoom;

	ManipulationPoints -= Cost;
	PointsSpentInCurrentRoom += Cost;
	GroupProperties[Index] = NewProperty;

	int32 UnlockedAffectedCount = 0;
	int32 LockedUnaffectedCount = 0;
	TArray<FName> NewlyLockedIds;
	if (ARoomManager* RoomMgr = GetActiveRoomManager())
	{
		RoomMgr->PropagateAuthoritativeGroupChange(Group, NewProperty, true, UnlockedAffectedCount, LockedUnaffectedCount, NewlyLockedIds);
	}

	OnManipulationPointsChanged.Broadcast(OldBalance, ManipulationPoints);
	OnRoomPointsSpentChanged.Broadcast(OldSpentInRoom, PointsSpentInCurrentRoom);
	OnGroupPropertyChanged.Broadcast(Group, OldProperty, NewProperty);

	FManipulationCommittedInfo CommittedInfo;
	CommittedInfo.Group = Group;
	CommittedInfo.OldProperty = OldProperty;
	CommittedInfo.NewProperty = NewProperty;
	CommittedInfo.AffectedLivingBlockCount = UnlockedAffectedCount;
	CommittedInfo.UnlockedAffectedBlockCount = UnlockedAffectedCount;
	CommittedInfo.LockedUnaffectedBlockCount = LockedUnaffectedCount;
	CommittedInfo.NewlyLockedBlockCount = NewlyLockedIds.Num();
	CommittedInfo.NewlyLockedBlockIds = NewlyLockedIds;
	CommittedInfo.PointsSpent = Cost;
	OnManipulationCommitted.Broadcast(CommittedInfo);

	for (const FName& LockedId : NewlyLockedIds)
	{
		OnBlockPropertyLocked.Broadcast(LockedId, Group, NewProperty);
	}
	return true;
}

void UJamRunSubsystem::ConfigureCampaignRooms(const TArray<FRoomCampaignEntry>& NewRooms)
{
	CampaignRooms = NewRooms;
	if (CampaignRooms.IsValidIndex(CurrentRoomIndex))
	{
		CurrentRoomId = CampaignRooms[CurrentRoomIndex].RoomId;
		CurrentRoomDisplayName = CampaignRooms[CurrentRoomIndex].RoomDisplayName;
		if (!CampaignRooms[CurrentRoomIndex].RoomObjective.IsEmpty())
		{
			CurrentRoomObjective = CampaignRooms[CurrentRoomIndex].RoomObjective;
		}
		const ARoomManager* ActiveMgr = GetActiveRoomManager();
		const uint8 DesiredMask = (ActiveMgr && ActiveMgr->bOverrideAllowedProperties)
			? ActiveMgr->AllowedPropertiesOverrideMask
			: CampaignRooms[CurrentRoomIndex].AllowedPropertiesMask;
		RoomEntryAllowedPropertiesMask = DesiredMask & JamPuzzleUtils::AllPropertiesMask;
		SetCurrentAllowedPropertiesMask(DesiredMask);
	}
	else if (CurrentRoomIndex >= CampaignRooms.Num())
	{
		CurrentRoomIndex = FMath::Max(0, CampaignRooms.Num() - 1);
	}
}

void UJamRunSubsystem::ResetCampaignRoomsToDefault()
{
	CampaignRooms.Reset();

	FRoomCampaignEntry L00;
	L00.MapName = TEXT("L_Level00");
	L00.RoomId = TEXT("L00_TheBeginning");
	L00.RoomDisplayName = FText::FromString(TEXT("Level 00: The Beginning"));
	L00.RoomObjective = FText::FromString(TEXT("Bridge the chasm and reach the opposite platform."));
	L00.AllowedPropertiesMask = JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Blue);
	L00.CompletionRewardPoints = 1;
	L00.EntryTutorialId = TEXT("Tut_BlueSupport");
	CampaignRooms.Add(L00);

	FRoomCampaignEntry L01;
	L01.MapName = TEXT("L_Level01");
	L01.RoomId = TEXT("L01_SealedPassage");
	L01.RoomDisplayName = FText::FromString(TEXT("Level 01: The Sealed Passage"));
	L01.RoomObjective = FText::FromString(TEXT("Find a way through the sealed passage."));
	L01.AllowedPropertiesMask = JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Red) | JamPuzzleUtils::PropertyToMaskBit(EPuzzleProperty::Blue);
	L01.CompletionRewardPoints = 1;
	CampaignRooms.Add(L01);

	FRoomCampaignEntry L02;
	L02.MapName = TEXT("L_Level02");
	L02.RoomId = TEXT("L02_TheMechanism");
	L02.RoomDisplayName = FText::FromString(TEXT("Level 02: The Mechanism"));
	L02.RoomObjective = FText::FromString(TEXT("Activate the mechanism and reach the upper exit."));
	L02.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
	L02.CompletionRewardPoints = 1;
	CampaignRooms.Add(L02);

	FRoomCampaignEntry L03;
	L03.MapName = TEXT("L_Level03");
	L03.RoomId = TEXT("L03_TheContradiction");
	L03.RoomDisplayName = FText::FromString(TEXT("Level 03: The Contradiction"));
	L03.RoomObjective = FText::FromString(TEXT("Find a route through the linked chambers."));
	L03.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
	L03.CompletionRewardPoints = 1;
	CampaignRooms.Add(L03);

	FRoomCampaignEntry L04;
	L04.MapName = TEXT("L_Level04");
	L04.RoomId = TEXT("L04_PointOfNoReturn");
	L04.RoomDisplayName = FText::FromString(TEXT("Level 04: Point of No Return"));
	L04.RoomObjective = FText::FromString(TEXT("Reach the exit by choosing permanent changes wisely."));
	L04.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
	L04.CompletionRewardPoints = 1;
	CampaignRooms.Add(L04);

	FRoomCampaignEntry L05;
	L05.MapName = TEXT("L_Level05");
	L05.RoomId = TEXT("L05_TheCounterweight");
	L05.RoomDisplayName = FText::FromString(TEXT("Level 05: The Counterweight"));
	L05.RoomObjective = FText::FromString(TEXT("Activate both mechanisms to open the upper path."));
	L05.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
	L05.CompletionRewardPoints = 1;
	CampaignRooms.Add(L05);

	FRoomCampaignEntry L06;
	L06.MapName = TEXT("L_Level06");
	L06.RoomId = TEXT("L06_TheFork");
	L06.RoomDisplayName = FText::FromString(TEXT("Level 06: The Fork"));
	L06.RoomObjective = FText::FromString(TEXT("Discover a route up to the exit terrace."));
	L06.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
	L06.CompletionRewardPoints = 1;
	CampaignRooms.Add(L06);

	FRoomCampaignEntry L07;
	L07.MapName = TEXT("L_Level07");
	L07.RoomId = TEXT("L07_TheIrreversible");
	L07.RoomDisplayName = FText::FromString(TEXT("Level 07: The Irreversible"));
	L07.RoomObjective = FText::FromString(TEXT("Find a way beyond the final chamber."));
	L07.AllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
	L07.CompletionRewardPoints = 0;
	CampaignRooms.Add(L07);
}

void UJamRunSubsystem::SetMainMenuMapName(FName InMainMenuMapName)
{
	MainMenuMapName = InMainMenuMapName;
}

void UJamRunSubsystem::SetRequireConfirmationToAdvance(bool bRequireConfirmation)
{
	bRequireConfirmationToAdvance = bRequireConfirmation;
}

void UJamRunSubsystem::SetCurrentRoomIndex(int32 NewRoomIndex)
{
	CurrentRoomIndex = FMath::Max(0, NewRoomIndex);
}

void UJamRunSubsystem::RestoreSavedRoomEntryState(int32 NewRoomIndex, int32 SavedPoints, const TArray<EPuzzleProperty>& SavedGroups, uint8 AllowedPropertiesMask)
{
	const int32 OldBalance = ManipulationPoints;
	TStaticArray<EPuzzleProperty, NumGroups> OldProperties = GroupProperties;

	CurrentRoomIndex = FMath::Max(0, NewRoomIndex);
	ManipulationPoints = FMath::Max(0, SavedPoints);
	RoomEntryManipulationPoints = ManipulationPoints;
	PointsSpentInCurrentRoom = 0;

	if (CampaignRooms.IsValidIndex(CurrentRoomIndex))
	{
		CurrentRoomId = CampaignRooms[CurrentRoomIndex].RoomId;
		CurrentRoomDisplayName = CampaignRooms[CurrentRoomIndex].RoomDisplayName;
		CurrentRoomObjective = CampaignRooms[CurrentRoomIndex].RoomObjective;
	}

	const uint8 SanitizedMask = AllowedPropertiesMask & JamPuzzleUtils::AllPropertiesMask;
	RoomEntryAllowedPropertiesMask = SanitizedMask != 0 ? SanitizedMask : JamPuzzleUtils::AllPropertiesMask;
	SetCurrentAllowedPropertiesMask(RoomEntryAllowedPropertiesMask);

	for (int32 Index = 0; Index < NumGroups; ++Index)
	{
		const EPuzzleProperty RestoredProp = SavedGroups.IsValidIndex(Index) ? SavedGroups[Index] : EPuzzleProperty::Neutral;
		GroupProperties[Index] = RestoredProp;
		RoomEntryGroupProperties[Index] = RestoredProp;
	}

	if (OldBalance != ManipulationPoints)
	{
		OnManipulationPointsChanged.Broadcast(OldBalance, ManipulationPoints);
	}
	for (int32 Index = 0; Index < NumGroups; ++Index)
	{
		if (OldProperties[Index] != GroupProperties[Index])
		{
			OnGroupPropertyChanged.Broadcast(static_cast<EPuzzleGroup>(Index), OldProperties[Index], GroupProperties[Index]);
		}
	}
}

void UJamRunSubsystem::ResetRunState()
{
	RunEntryHistory.Reset();
	TStaticArray<EPuzzleProperty, NumGroups> OldProperties = GroupProperties;
	const int32 OldBalance = ManipulationPoints;
	const int32 OldSpentInRoom = PointsSpentInCurrentRoom;

	for (int32 Index = 0; Index < NumGroups; ++Index)
	{
		GroupProperties[Index] = EPuzzleProperty::Neutral;
		RoomEntryGroupProperties[Index] = EPuzzleProperty::Neutral;
	}
	ManipulationPoints = DefaultStartingPoints;
	RoomEntryManipulationPoints = DefaultStartingPoints;
	PointsSpentInCurrentRoom = 0;
	CurrentRoomIndex = 0;
	PendingNextMapName = NAME_None;
	bIsPaused = false;
	bRoomCompletedThisEntry = false;
	bRoomFailedThisEntry = false;
	LastFailureReason = ERoomFailureReason::None;
	LastFailureMessage = FText::GetEmpty();
	LifecycleState = ERoomLifecycleState::Playing;
	PrePauseLifecycleState = ERoomLifecycleState::Playing;

	if (CampaignRooms.IsValidIndex(0))
	{
		CurrentRoomId = CampaignRooms[0].RoomId;
		CurrentRoomDisplayName = CampaignRooms[0].RoomDisplayName;
		CurrentRoomObjective = CampaignRooms[0].RoomObjective;
		RoomEntryAllowedPropertiesMask = CampaignRooms[0].AllowedPropertiesMask & JamPuzzleUtils::AllPropertiesMask;
	}
	else
	{
		CurrentRoomId = NAME_None;
		CurrentRoomDisplayName = FText::GetEmpty();
		CurrentRoomObjective = FText::FromString(TEXT("Reach the chamber exit."));
		RoomEntryAllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
	}
	SetCurrentAllowedPropertiesMask(RoomEntryAllowedPropertiesMask);

	ClearTutorialMessage(NAME_None);
	ClearActiveTutorialModalInternal(true, false);
	DeferredEntryTutorialId = NAME_None;
	if (UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		if (UGameplayStatics::IsGamePaused(World))
		{
			UGameplayStatics::SetGamePaused(World, false);
		}
	}
	IntroducedTutorialIds.Reset();
	bDeferEntryTutorial = false;
	DeferredEntryTutorialId = NAME_None;

	if (OldBalance != ManipulationPoints)
	{
		OnManipulationPointsChanged.Broadcast(OldBalance, ManipulationPoints);
	}
	if (OldSpentInRoom != PointsSpentInCurrentRoom)
	{
		OnRoomPointsSpentChanged.Broadcast(OldSpentInRoom, PointsSpentInCurrentRoom);
	}
	for (int32 Index = 0; Index < NumGroups; ++Index)
	{
		if (OldProperties[Index] != GroupProperties[Index])
		{
			OnGroupPropertyChanged.Broadcast(static_cast<EPuzzleGroup>(Index), OldProperties[Index], GroupProperties[Index]);
		}
	}
}

void UJamRunSubsystem::StartNewRun(bool bOpenFirstCampaignMap)
{
	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (World)
	{
		if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
		{
			if (PC->IsPaused())
			{
				PC->RequestResumeGame();
			}
		}
		else if (UGameplayStatics::IsGamePaused(World))
		{
			UGameplayStatics::SetGamePaused(World, false);
		}
	}

	ResetRunState();

	if (bOpenFirstCampaignMap && World && CampaignRooms.IsValidIndex(0) && !CampaignRooms[0].MapName.IsNone())
	{
		if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
			{
				Manip->ClearAllManipulationLocks();
			}
		}
		UGameplayStatics::OpenLevel(World, CampaignRooms[0].MapName);
		return;
	}

	if (ARoomManager* RoomMgr = GetActiveRoomManager())
	{
		RoomMgr->RestoreEntrySnapshot();
	}
	OnRoomLifecycleStateChanged.Broadcast(LifecycleState);
}

void UJamRunSubsystem::ReplayCampaign()
{
	StartNewRun(true);
}

bool UJamRunSubsystem::ReturnToMainMenu()
{
	if (MainMenuMapName.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("[JamRunSubsystem] ReturnToMainMenu called, but MainMenuMapName is None (no production main menu map configured yet)."));
		return false;
	}

	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
	{
		if (PC->IsPaused())
		{
			PC->RequestResumeGame();
		}
	}
	else if (UGameplayStatics::IsGamePaused(World))
	{
		UGameplayStatics::SetGamePaused(World, false);
	}

	if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
	{
		if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
		{
			Manip->ClearAllManipulationLocks();
		}
	}

	ResetRunState();
	UGameplayStatics::OpenLevel(World, MainMenuMapName);
	return true;
}

bool UJamRunSubsystem::RequestPause()
{
	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
	{
		return PC->RequestPauseGame();
	}

	if (!bIsPaused && UGameplayStatics::SetGamePaused(World, true))
	{
		SyncPauseStateFromController(true);
		return true;
	}
	return bIsPaused;
}

bool UJamRunSubsystem::RequestResume()
{
	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
	{
		return PC->RequestResumeGame();
	}

	if (bIsPaused)
	{
		UGameplayStatics::SetGamePaused(World, false);
		SyncPauseStateFromController(false);
		return true;
	}
	return false;
}

bool UJamRunSubsystem::TogglePause()
{
	return bIsPaused ? RequestResume() : RequestPause();
}

bool UJamRunSubsystem::RequestRetryCurrentRoom()
{
	ARoomManager* RoomMgr = GetActiveRoomManager();
	UWorld* World = RoomMgr ? RoomMgr->GetWorld() : (GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr);
	if (!World || !RoomMgr)
	{
		return false;
	}

	if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
	{
		if (PC->IsPaused())
		{
			PC->RequestResumeGame();
		}
	}
	else if (bIsPaused || UGameplayStatics::IsGamePaused(World))
	{
		UGameplayStatics::SetGamePaused(World, false);
		SyncPauseStateFromController(false);
	}

	const TStaticArray<EPuzzleProperty, NumGroups> OldProperties = GroupProperties;
	const int32 OldBalance = ManipulationPoints;
	const int32 OldSpentInRoom = PointsSpentInCurrentRoom;

	for (int32 Index = 0; Index < NumGroups; ++Index)
	{
		GroupProperties[Index] = RoomEntryGroupProperties[Index];
	}
	SetCurrentAllowedPropertiesMask(RoomEntryAllowedPropertiesMask);
	ManipulationPoints = RoomEntryManipulationPoints;
	PointsSpentInCurrentRoom = 0;
	PendingNextMapName = NAME_None;
	bRoomCompletedThisEntry = false;
	bRoomFailedThisEntry = false;
	LastFailureReason = ERoomFailureReason::None;
	LastFailureMessage = FText::GetEmpty();
	bIsPaused = false;

	ClearTutorialMessage(NAME_None);
	ClearActiveTutorialModalInternal(false, false);
	RoomMgr->RestoreEntrySnapshot();
	SetLifecycleState(ERoomLifecycleState::Playing);

	if (OldBalance != ManipulationPoints)
	{
		OnManipulationPointsChanged.Broadcast(OldBalance, ManipulationPoints);
	}
	if (OldSpentInRoom != PointsSpentInCurrentRoom)
	{
		OnRoomPointsSpentChanged.Broadcast(OldSpentInRoom, PointsSpentInCurrentRoom);
	}
	for (int32 Index = 0; Index < NumGroups; ++Index)
	{
		if (OldProperties[Index] != GroupProperties[Index])
		{
			OnGroupPropertyChanged.Broadcast(static_cast<EPuzzleGroup>(Index), OldProperties[Index], GroupProperties[Index]);
		}
	}

	OnRoomRetried.Broadcast(CurrentRoomIndex, GetCurrentRoomNumber(), ManipulationPoints);
	return true;
}

bool UJamRunSubsystem::CanReturnToPreviousRoom() const
{
	return CurrentRoomIndex > 0 && CampaignRooms.IsValidIndex(CurrentRoomIndex - 1);
}

bool UJamRunSubsystem::RequestReturnToPreviousRoom()
{
	if (!CanReturnToPreviousRoom())
	{
		return false;
	}

	const int32 PrevIndex = CurrentRoomIndex - 1;
	const FRoomCampaignEntry& PrevEntry = CampaignRooms[PrevIndex];
	if (PrevEntry.MapName.IsNone())
	{
		return false;
	}

	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
	{
		if (PC->IsGamePausedState())
		{
			PC->RequestResumeGame();
		}
		else if (UGameplayStatics::IsGamePaused(World))
		{
			UGameplayStatics::SetGamePaused(World, false);
		}
		if (PC->IsCameraOverviewActive())
		{
			PC->ToggleCameraOverview();
		}
	}
	else if (UGameplayStatics::IsGamePaused(World))
	{
		UGameplayStatics::SetGamePaused(World, false);
	}

	if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
	{
		JamChar->CancelWallStairwellTraversal();
		if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
		{
			Manip->ReleaseHeldBlock();
			Manip->SetManipulationLockReason(EManipulationLockReason::RoomFailed, false);
			Manip->SetManipulationLockReason(EManipulationLockReason::Paused, false);
			Manip->SetManipulationLockReason(EManipulationLockReason::RoomTransition, false);
			Manip->SetManipulationLockReason(EManipulationLockReason::CampaignComplete, false);
			Manip->SetManipulationLockReason(EManipulationLockReason::MechanismReveal, false);
		}
	}
	ARoomCameraActor::CancelMechanismRevealForWorld(World);

	int32 TargetPoints = DefaultStartingPoints;
	TArray<EPuzzleProperty> TargetGroups = { EPuzzleProperty::Neutral, EPuzzleProperty::Neutral, EPuzzleProperty::Neutral };
	uint8 TargetAllowedMask = PrevEntry.AllowedPropertiesMask & JamPuzzleUtils::AllPropertiesMask;

	if (const FRoomHistoryEntry* Hist = RunEntryHistory.Find(PrevIndex))
	{
		if (Hist->bValid && Hist->EntryGroupProperties.Num() >= NumGroups)
		{
			TargetPoints = Hist->EntryPoints;
			TargetGroups = Hist->EntryGroupProperties;
			TargetAllowedMask = Hist->AllowedMask;
		}
	}
	else if (const UJamPresentationSubsystem* Pres = GetGameInstance()->GetSubsystem<UJamPresentationSubsystem>())
	{
		if (!Pres->GetRecordedEntrySnapshotForRoom(PrevEntry.RoomId, TargetPoints, TargetGroups, TargetAllowedMask))
		{
			Pres->BuildDefaultChamberEntryState(PrevIndex, TargetPoints, TargetGroups, TargetAllowedMask);
		}
	}

	ClearTutorialMessage(NAME_None);
	ClearActiveTutorialModalInternal(false, false);

	// Prune obsolete future chamber snapshots and reset transient attempt flags before reopening PrevEntry.
	TArray<int32> StaleKeys;
	for (const TPair<int32, FRoomHistoryEntry>& Pair : RunEntryHistory)
	{
		if (Pair.Key > PrevIndex)
		{
			StaleKeys.Add(Pair.Key);
		}
	}
	for (const int32 Key : StaleKeys)
	{
		RunEntryHistory.Remove(Key);
	}
	PendingNextMapName = NAME_None;
	bRoomCompletedThisEntry = false;
	bRoomFailedThisEntry = false;
	LastFailureReason = ERoomFailureReason::None;
	LastFailureMessage = FText::GetEmpty();
	bIsPaused = false;
	PrePauseLifecycleState = ERoomLifecycleState::Playing;
	SetLifecycleState(ERoomLifecycleState::Playing);

	RestoreSavedRoomEntryState(PrevIndex, TargetPoints, TargetGroups, TargetAllowedMask);
	UGameplayStatics::OpenLevel(World, PrevEntry.MapName);
	return true;
}

bool UJamRunSubsystem::AdvanceFromCompletedRoom()
{
	if (LifecycleState != ERoomLifecycleState::Completed || PendingNextMapName.IsNone())
	{
		return false;
	}

	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	const FName NextMap = PendingNextMapName;
	PendingNextMapName = NAME_None;
	UGameplayStatics::OpenLevel(World, NextMap);
	return true;
}

void UJamRunSubsystem::RegisterActiveRoomManager(ARoomManager* RoomManager)
{
	if (IsValid(RoomManager))
	{
		ActiveRoomManager = RoomManager;
	}
}

void UJamRunSubsystem::UnregisterActiveRoomManager(ARoomManager* RoomManager)
{
	if (ActiveRoomManager.Get() == RoomManager)
	{
		ActiveRoomManager.Reset();
	}
}

ARoomManager* UJamRunSubsystem::GetActiveRoomManager() const
{
	ARoomManager* Mgr = ActiveRoomManager.Get();
	const UWorld* GameWorld = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (IsValid(Mgr) && (!GameWorld || Mgr->GetWorld() == GameWorld))
	{
		return Mgr;
	}
	return nullptr;
}

void UJamRunSubsystem::NotifyRoomEntered(ARoomManager* RoomManager, FName MapName, FName AuthoredRoomId, const FText& AuthoredDisplayName, const FText& AuthoredObjective)
{
	RegisterActiveRoomManager(RoomManager);

	const int32 OldSpentInRoom = PointsSpentInCurrentRoom;
	PointsSpentInCurrentRoom = 0;
	ClearTutorialMessage(NAME_None);
	ClearActiveTutorialModalInternal(true, false);
	DeferredEntryTutorialId = NAME_None;

	const int32 MatchedIndex = FindCampaignRoomIndexByMapName(MapName);
	uint8 ResolvedAllowedMask = JamPuzzleUtils::AllPropertiesMask;
	FName PendingEntryTutorialId = NAME_None;
	if (MatchedIndex != INDEX_NONE)
	{
		CurrentRoomIndex = MatchedIndex;
		const FRoomCampaignEntry& Entry = CampaignRooms[MatchedIndex];
		CurrentRoomId = !AuthoredRoomId.IsNone() ? AuthoredRoomId : Entry.RoomId;
		CurrentRoomDisplayName = !AuthoredDisplayName.IsEmpty() ? AuthoredDisplayName : Entry.RoomDisplayName;
		const bool bIsCanonicalCampaignMap = MapName.ToString().StartsWith(TEXT("L_Level0"));
		CurrentRoomObjective = (bIsCanonicalCampaignMap && !Entry.RoomObjective.IsEmpty())
			? Entry.RoomObjective
			: (!AuthoredObjective.IsEmpty()
				? AuthoredObjective
				: (!Entry.RoomObjective.IsEmpty() ? Entry.RoomObjective : FText::FromString(TEXT("Reach the chamber exit."))));
		ResolvedAllowedMask = Entry.AllowedPropertiesMask;
		PendingEntryTutorialId = Entry.EntryTutorialId;
	}
	else
	{
		CurrentRoomId = !AuthoredRoomId.IsNone() ? AuthoredRoomId : MapName;
		CurrentRoomDisplayName = !AuthoredDisplayName.IsEmpty()
			? AuthoredDisplayName
			: FText::FromName(MapName);
		CurrentRoomObjective = !AuthoredObjective.IsEmpty()
			? AuthoredObjective
			: FText::FromString(TEXT("Reach the chamber exit."));
	}

	if (RoomManager && RoomManager->bOverrideAllowedProperties)
	{
		ResolvedAllowedMask = RoomManager->AllowedPropertiesOverrideMask;
	}
	RoomEntryAllowedPropertiesMask = ResolvedAllowedMask & JamPuzzleUtils::AllPropertiesMask;
	SetCurrentAllowedPropertiesMask(RoomEntryAllowedPropertiesMask);

	if (OldSpentInRoom != PointsSpentInCurrentRoom)
	{
		OnRoomPointsSpentChanged.Broadcast(OldSpentInRoom, PointsSpentInCurrentRoom);
	}

	for (int32 Index = 0; Index < NumGroups; ++Index)
	{
		RoomEntryGroupProperties[Index] = GroupProperties[Index];
	}
	RoomEntryManipulationPoints = ManipulationPoints;

	FRoomHistoryEntry& Hist = RunEntryHistory.FindOrAdd(CurrentRoomIndex);
	Hist.EntryPoints = ManipulationPoints;
	Hist.EntryGroupProperties = {
		GroupProperties[0],
		GroupProperties[1],
		GroupProperties[2]
	};
	Hist.AllowedMask = RoomEntryAllowedPropertiesMask;
	Hist.bValid = true;

	PendingNextMapName = NAME_None;
	bRoomCompletedThisEntry = false;
	bRoomFailedThisEntry = false;
	LastFailureReason = ERoomFailureReason::None;
	LastFailureMessage = FText::GetEmpty();
	bIsPaused = false;
	PrePauseLifecycleState = ERoomLifecycleState::Playing;

	if (UWorld* World = RoomManager ? RoomManager->GetWorld() : nullptr)
	{
		if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
			{
				Manip->SetManipulationLockReason(EManipulationLockReason::RoomTransition, false);
				Manip->SetManipulationLockReason(EManipulationLockReason::RoomFailed, false);
				Manip->SetManipulationLockReason(EManipulationLockReason::Paused, false);
				Manip->SetManipulationLockReason(EManipulationLockReason::CampaignComplete, false);
				Manip->SetManipulationLockReason(EManipulationLockReason::MechanismReveal, false);
			}
		}
		ARoomCameraActor::CancelMechanismRevealForWorld(World);
	}

	SetLifecycleState(ERoomLifecycleState::Playing);
	OnRoomEntered.Broadcast(CurrentRoomIndex, GetCurrentRoomNumber(), GetTotalRoomCount(), CurrentRoomDisplayName, ManipulationPoints);

	if (!PendingEntryTutorialId.IsNone())
	{
		if (bDeferEntryTutorial)
		{
			DeferredEntryTutorialId = PendingEntryTutorialId;
		}
		else
		{
			TriggerTutorial(PendingEntryTutorialId, false);
		}
	}
}

bool UJamRunSubsystem::TriggerRoomCompletion(ARoomExitActor* ExitActor, FName ExplicitNextMapName, int32 ExplicitBonusPoints)
{
	if (bRoomCompletedThisEntry || bRoomFailedThisEntry || LifecycleState != ERoomLifecycleState::Playing)
	{
		return false;
	}

	UWorld* World = ExitActor ? ExitActor->GetWorld() : (GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr);
	if (!World)
	{
		return false;
	}

	bRoomCompletedThisEntry = true;

	if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
	{
		if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
		{
			Manip->ReleaseHeldBlock();
			Manip->SetManipulationLockReason(EManipulationLockReason::RoomTransition, true);
		}
	}

	int32 RewardPoints = ExplicitBonusPoints;
	if (RewardPoints <= 0 && CampaignRooms.IsValidIndex(CurrentRoomIndex))
	{
		RewardPoints = CampaignRooms[CurrentRoomIndex].CompletionRewardPoints;
	}
	if (RewardPoints > 0)
	{
		const int32 OldBalance = ManipulationPoints;
		ManipulationPoints += RewardPoints;
		OnManipulationPointsChanged.Broadcast(OldBalance, ManipulationPoints);
	}

	FName ResolvedNextMap = ExplicitNextMapName;
	if (ResolvedNextMap.IsNone() && CampaignRooms.IsValidIndex(CurrentRoomIndex + 1))
	{
		ResolvedNextMap = CampaignRooms[CurrentRoomIndex + 1].MapName;
	}

	const int32 CompletedIndex = CurrentRoomIndex;
	const int32 CompletedNumber = GetCurrentRoomNumber();

	if (ResolvedNextMap.IsNone())
	{
		PendingNextMapName = NAME_None;
		if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
			{
				Manip->SetManipulationLockReason(EManipulationLockReason::CampaignComplete, true);
			}
		}
		if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
		{
			PC->RefreshGameplayInputMode();
		}

		SetLifecycleState(ERoomLifecycleState::CampaignCompleted);
		OnRoomCompleted.Broadcast(CompletedIndex, CompletedNumber, NAME_None, ManipulationPoints);
		OnCampaignCompleted.Broadcast(CompletedNumber, ManipulationPoints);
		return true;
	}

	PendingNextMapName = ResolvedNextMap;
	if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
	{
		PC->RefreshGameplayInputMode();
	}

	SetLifecycleState(ERoomLifecycleState::Completed);
	OnRoomCompleted.Broadcast(CompletedIndex, CompletedNumber, ResolvedNextMap, ManipulationPoints);

	if (!bRequireConfirmationToAdvance)
	{
		PendingNextMapName = NAME_None;
		UGameplayStatics::OpenLevel(World, ResolvedNextMap);
	}
	return true;
}

bool UJamRunSubsystem::TriggerRoomFailure(ERoomFailureReason Reason, const FText& FailureMessage)
{
	if (Reason == ERoomFailureReason::None || bRoomCompletedThisEntry || bRoomFailedThisEntry)
	{
		return false;
	}
	if (LifecycleState != ERoomLifecycleState::Playing)
	{
		return false;
	}

	bRoomFailedThisEntry = true;
	LastFailureReason = Reason;
	LastFailureMessage = !FailureMessage.IsEmpty()
		? FailureMessage
		: FText::FromString(TEXT("Room Failed — Press R to Retry"));

	UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	if (World)
	{
		if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
		{
			if (PC->IsCameraOverviewActive())
			{
				PC->ToggleCameraOverview();
			}
		}

		if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			JamChar->CancelWallStairwellTraversal();
			if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
			{
				Manip->ReleaseHeldBlock();
				Manip->SetManipulationLockReason(EManipulationLockReason::RoomFailed, true);
			}
			JamChar->RefreshWallStairwellHint();
		}
	}

	SetLifecycleState(ERoomLifecycleState::Failed);
	if (World)
	{
		if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0)))
		{
			PC->RefreshGameplayInputMode();
		}
	}

	OnRoomFailureOccurred.Broadcast(LastFailureReason, LastFailureMessage, CurrentRoomIndex);
	return true;
}

void UJamRunSubsystem::SyncPauseStateFromController(bool bNowPaused)
{
	if (bIsPaused == bNowPaused)
	{
		return;
	}

	bIsPaused = bNowPaused;
	if (bIsPaused)
	{
		PrePauseLifecycleState = (LifecycleState == ERoomLifecycleState::Paused) ? ERoomLifecycleState::Playing : LifecycleState;
		SetLifecycleState(ERoomLifecycleState::Paused);
	}
	else
	{
		SetLifecycleState(PrePauseLifecycleState);
	}

	OnPauseStateChanged.Broadcast(bIsPaused);
}

void UJamRunSubsystem::RequestTutorialMessage(FName MessageId, const FText& MessageText, float DisplayDurationSeconds)
{
	if (MessageText.IsEmpty())
	{
		return;
	}

	bHasActiveTutorialMessage = true;
	ActiveTutorialMessageId = MessageId;
	ActiveTutorialMessageText = MessageText;
	OnTutorialMessageRequested.Broadcast(ActiveTutorialMessageId, ActiveTutorialMessageText, FMath::Max(0.0f, DisplayDurationSeconds));
}

void UJamRunSubsystem::ClearTutorialMessage(FName MessageId)
{
	if (!bHasActiveTutorialMessage)
	{
		return;
	}
	if (!MessageId.IsNone() && ActiveTutorialMessageId != MessageId)
	{
		return;
	}

	const FName ClearedId = ActiveTutorialMessageId;
	bHasActiveTutorialMessage = false;
	ActiveTutorialMessageId = NAME_None;
	ActiveTutorialMessageText = FText::GetEmpty();
	OnTutorialMessageCleared.Broadcast(ClearedId);
}

void UJamRunSubsystem::ConfigureTutorials(const TArray<FTutorialDefinition>& NewTutorials)
{
	TutorialCatalog = NewTutorials;
}

void UJamRunSubsystem::ResetTutorialCatalogToDefault()
{
	TutorialCatalog.Reset();

	auto AddDef = [this](FName Id, const TCHAR* Title, const TCHAR* Body, const TCHAR* Inputs, ETutorialTriggerCondition Cond, const TCHAR* MediaAssetPath)
	{
		FTutorialDefinition Def;
		Def.TutorialId = Id;
		Def.DisplayTitle = FText::FromString(Title);
		Def.ExplanationText = FText::FromString(Body);
		Def.InputInstructions = FText::FromString(Inputs);
		Def.TriggerCondition = Cond;
		Def.bAllowReplay = true;
		Def.bPauseGameplayWhileDisplayed = true;
		if (MediaAssetPath && *MediaAssetPath)
		{
			Def.OptionalMediaAsset = FSoftObjectPath(MediaAssetPath);
		}
		TutorialCatalog.Add(Def);
	};

	AddDef(TEXT("Tut_BlueSupport"), TEXT("Blue: Solid Support"),
		TEXT("Aim at a symbol block and press LMB to make all linked blocks Blue so you can walk and jump across them."),
		TEXT("[2] Select Blue  |  [LMB] Transform Group"), ETutorialTriggerCondition::OnRoomEntered,
		TEXT("/Game/UI/Assets/TutorialDemos/MS_BlueSupport.MS_BlueSupport"));
	AddDef(TEXT("Tut_RedDestruct"), TEXT("Red: Break & Clear"),
		TEXT("Red blocks break on aim + [E] or when you drop onto them from above—use this to clear barriers permanently."),
		TEXT("[1] Select Red  |  [LMB] Transform  |  [E] Shatter Targeted Red Block"), ETutorialTriggerCondition::TriggerVolume,
		TEXT("/Game/UI/Assets/TutorialDemos/MS_RedDestruct.MS_RedDestruct"));
	AddDef(TEXT("Tut_GreenPushPull"), TEXT("Green: Carry, Jump & Drop"),
		TEXT("Green cubes obey gravity. Jump onto or over them freely, push them off upper ledges, or carry them up/down stairs."),
		TEXT("[3] Green  |  [E] Grab/Drop  |  [A/D] Stairs & Ledges  |  [W/S] Wall Stairs  |  [Space] Jump Over"), ETutorialTriggerCondition::TriggerVolume,
		TEXT("/Game/UI/Assets/TutorialDemos/MS_GreenPushPull.MS_GreenPushPull"));
	AddDef(TEXT("Tut_PropertyLocking"), TEXT("Locked Blocks"),
		TEXT("Gold-bordered blocks lock permanently to their marked color on first match—retarget their linked group afterward."),
		TEXT("Transform a bordered block to lock it for the current room attempt"), ETutorialTriggerCondition::TriggerVolume,
		TEXT("/Game/UI/Assets/TutorialDemos/MS_PropertyLocking.MS_PropertyLocking"));
	AddDef(TEXT("Tut_PressurePlatesAndGates"), TEXT("Plates & Gates"),
		TEXT("Hold & Timed plates weigh down under Green cubes; Latch plates stay active once pressed by you or a cube."),
		TEXT("Place Green cubes onto floor plates to power linked gates & stairwells"), ETutorialTriggerCondition::TriggerVolume,
		TEXT("/Game/UI/Assets/TutorialDemos/MS_PlatesAndGates.MS_PlatesAndGates"));
	AddDef(TEXT("Tut_OverviewMode"), TEXT("Chamber Overview & Zoom"),
		TEXT("Step back to inspect linked groups, plates, gates, and pathways across the whole chamber before spending energy."),
		TEXT("[Tab] Toggle Overview  |  [Mouse Scroll / A-D] Pan  |  [Ctrl + Scroll / Up-Down] Zoom In & Out"), ETutorialTriggerCondition::Manual,
		TEXT("/Game/UI/Assets/TutorialDemos/MS_OverviewMode.MS_OverviewMode"));
}

void UJamRunSubsystem::RegisterTutorialDefinition(const FTutorialDefinition& Definition)
{
	if (Definition.TutorialId.IsNone())
	{
		return;
	}
	for (FTutorialDefinition& Existing : TutorialCatalog)
	{
		if (Existing.TutorialId == Definition.TutorialId)
		{
			Existing = Definition;
			return;
		}
	}
	TutorialCatalog.Add(Definition);
}

void UJamRunSubsystem::SetTutorialPresentationReady(bool bIsReady)
{
	bTutorialPresentationReady = bIsReady;
}

const FTutorialDefinition* UJamRunSubsystem::FindTutorialDefinition(FName TutorialId) const
{
	if (TutorialId.IsNone())
	{
		return nullptr;
	}
	for (const FTutorialDefinition& Def : TutorialCatalog)
	{
		if (Def.TutorialId == TutorialId)
		{
			return &Def;
		}
	}
	return nullptr;
}

bool UJamRunSubsystem::TriggerTutorial(FName TutorialId, bool bForceReplay)
{
	const FTutorialDefinition* FoundDef = FindTutorialDefinition(TutorialId);
	if (!FoundDef)
	{
		return false;
	}

	if (!bForceReplay && IntroducedTutorialIds.Contains(TutorialId))
	{
		return false;
	}
	if (bForceReplay && !FoundDef->bAllowReplay)
	{
		return false;
	}

	if (bIsTutorialModalActive)
	{
		if (ActiveTutorialDefinition.TutorialId == TutorialId)
		{
			return false;
		}
		DismissActiveTutorial();
	}

	const FTutorialDefinition DefCopy = *FoundDef;
	const bool bNewlyIntroduced = !IntroducedTutorialIds.Contains(TutorialId);
	IntroducedTutorialIds.Add(TutorialId);
	if (bNewlyIntroduced)
	{
		OnTutorialReplayAvailabilityChanged.Broadcast(TutorialId);
	}

	// Presentation readiness safety gate: never freeze gameplay with an invisible modal deadlock.
	if (DefCopy.bPauseGameplayWhileDisplayed && !bTutorialPresentationReady)
	{
		const FText BannerText = FText::FromString(FString::Printf(TEXT("%s — %s (%s)"),
			*DefCopy.DisplayTitle.ToString(),
			*DefCopy.ExplanationText.ToString(),
			*DefCopy.InputInstructions.ToString()));
		RequestTutorialMessage(DefCopy.TutorialId, BannerText, 6.0f);
		OnTutorialDefinitionPresented.Broadcast(DefCopy, bForceReplay);
		return true;
	}

	if (!DefCopy.bPauseGameplayWhileDisplayed)
	{
		const FText BannerText = FText::FromString(FString::Printf(TEXT("%s — %s"),
			*DefCopy.DisplayTitle.ToString(),
			*DefCopy.ExplanationText.ToString()));
		RequestTutorialMessage(DefCopy.TutorialId, BannerText, 6.0f);
		OnTutorialDefinitionPresented.Broadcast(DefCopy, bForceReplay);
		return true;
	}

	const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr;
	const bool bAlreadyPaused = bIsPaused || (World && UGameplayStatics::IsGamePaused(World));

	ActiveTutorialDefinition = DefCopy;
	bIsTutorialModalActive = true;
	bTutorialModalWasReplay = bForceReplay;
	bPausedByTutorial = !bAlreadyPaused;

	if (bPausedByTutorial)
	{
		RequestPause();
	}

	if (World)
	{
		if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
			{
				Manip->SetManipulationLockReason(EManipulationLockReason::TutorialModal, true);
			}
		}
	}

	OnTutorialDefinitionPresented.Broadcast(ActiveTutorialDefinition, bForceReplay);
	return true;
}

bool UJamRunSubsystem::ReplayTutorial(FName TutorialId)
{
	if (!IntroducedTutorialIds.Contains(TutorialId))
	{
		return false;
	}
	return TriggerTutorial(TutorialId, true);
}

bool UJamRunSubsystem::DismissActiveTutorial()
{
	if (!bIsTutorialModalActive)
	{
		return false;
	}
	ClearActiveTutorialModalInternal(true, true);
	return true;
}

void UJamRunSubsystem::ClearActiveTutorialModalInternal(bool bRestorePauseIfOwned, bool bBroadcastDismiss)
{
	if (!bIsTutorialModalActive)
	{
		return;
	}

	const FName DismissedId = ActiveTutorialDefinition.TutorialId;
	const bool bWasReplay = bTutorialModalWasReplay;
	const bool bShouldUnpause = bRestorePauseIfOwned && bPausedByTutorial;

	bIsTutorialModalActive = false;
	bPausedByTutorial = false;
	bTutorialModalWasReplay = false;
	ActiveTutorialDefinition = FTutorialDefinition();

	if (const UWorld* World = GetGameInstance() ? GetGameInstance()->GetWorld() : nullptr)
	{
		if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
			{
				Manip->SetManipulationLockReason(EManipulationLockReason::TutorialModal, false);
			}
		}
	}

	if (bShouldUnpause)
	{
		RequestResume();
	}

	if (bBroadcastDismiss)
	{
		OnTutorialDismissed.Broadcast(DismissedId, bWasReplay);
	}
}

TArray<FTutorialDefinition> UJamRunSubsystem::GetReplayableTutorials() const
{
	TArray<FTutorialDefinition> Result;
	for (const FTutorialDefinition& Def : TutorialCatalog)
	{
		if (Def.bAllowReplay && IntroducedTutorialIds.Contains(Def.TutorialId))
		{
			Result.Add(Def);
		}
	}
	return Result;
}

void UJamRunSubsystem::SetDeferEntryTutorial(bool bInDefer)
{
	bDeferEntryTutorial = bInDefer;
	if (!bDeferEntryTutorial)
	{
		DeferredEntryTutorialId = NAME_None;
	}
}

bool UJamRunSubsystem::ActivateDeferredEntryTutorial()
{
	bDeferEntryTutorial = false;
	if (DeferredEntryTutorialId.IsNone())
	{
		return false;
	}

	const FName TutorialToShow = DeferredEntryTutorialId;
	DeferredEntryTutorialId = NAME_None;
	return TriggerTutorial(TutorialToShow, false);
}

void UJamRunSubsystem::SetLifecycleState(ERoomLifecycleState NewState)
{
	if (LifecycleState == NewState)
	{
		return;
	}
	LifecycleState = NewState;
	OnRoomLifecycleStateChanged.Broadcast(LifecycleState);
}

int32 UJamRunSubsystem::FindCampaignRoomIndexByMapName(FName MapName) const
{
	if (MapName.IsNone())
	{
		return INDEX_NONE;
	}
	for (int32 Index = 0; Index < CampaignRooms.Num(); ++Index)
	{
		if (CampaignRooms[Index].MapName == MapName)
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

#if !UE_BUILD_SHIPPING
bool UJamRunSubsystem::DebugSetGroupProperty(EPuzzleGroup Group, EPuzzleProperty NewProperty, bool bAllowNeutral)
{
	if (!bAllowNeutral && !JamPuzzleUtils::IsSelectableProperty(NewProperty))
	{
		return false;
	}

	const int32 Index = JamPuzzleUtils::GetGroupIndex(Group);
	if (Index < 0 || Index >= NumGroups)
	{
		return false;
	}

	const EPuzzleProperty OldProperty = GroupProperties[Index];
	if (OldProperty == NewProperty)
	{
		return false;
	}

	GroupProperties[Index] = NewProperty;
	OnGroupPropertyChanged.Broadcast(Group, OldProperty, NewProperty);
	return true;
}

void UJamRunSubsystem::DebugSetManipulationPoints(int32 NewPoints)
{
	const int32 OldBalance = ManipulationPoints;
	ManipulationPoints = FMath::Max(0, NewPoints);
	if (OldBalance != ManipulationPoints)
	{
		OnManipulationPointsChanged.Broadcast(OldBalance, ManipulationPoints);
	}
}
#endif
