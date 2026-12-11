#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "World/RoomExitActor.h"
#include "World/RoomManager.h"

void UJamRunSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ResetCampaignRoomsToDefault();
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

bool UJamRunSubsystem::CanChangeGroupProperty(EPuzzleGroup Group, EPuzzleProperty NewProperty, EManipulationRejectionReason& OutReason, int32& OutCost) const
{
	if (!JamPuzzleUtils::IsSelectableProperty(NewProperty))
	{
		OutReason = EManipulationRejectionReason::NonSelectableProperty;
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

	const ARoomManager* RoomMgr = GetActiveRoomManager();
	const int32 AffectedLivingCount = RoomMgr ? RoomMgr->GetLivingBlocksForGroup(Group).Num() : 0;

	OnManipulationPointsChanged.Broadcast(OldBalance, ManipulationPoints);
	OnRoomPointsSpentChanged.Broadcast(OldSpentInRoom, PointsSpentInCurrentRoom);
	OnGroupPropertyChanged.Broadcast(Group, OldProperty, NewProperty);

	FManipulationCommittedInfo CommittedInfo;
	CommittedInfo.Group = Group;
	CommittedInfo.OldProperty = OldProperty;
	CommittedInfo.NewProperty = NewProperty;
	CommittedInfo.AffectedLivingBlockCount = AffectedLivingCount;
	CommittedInfo.PointsSpent = Cost;
	OnManipulationCommitted.Broadcast(CommittedInfo);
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
	}
	else if (CurrentRoomIndex >= CampaignRooms.Num())
	{
		CurrentRoomIndex = FMath::Max(0, CampaignRooms.Num() - 1);
	}
}

void UJamRunSubsystem::ResetCampaignRoomsToDefault()
{
	CampaignRooms.Reset();

	FRoomCampaignEntry Room1;
	Room1.MapName = TEXT("L_ArchitecturePrototype");
	Room1.RoomId = TEXT("Room_01_Chamber");
	Room1.RoomDisplayName = FText::FromString(TEXT("Chamber 1: Architectural Slice"));
	Room1.RoomObjective = FText::FromString(TEXT("Manipulate linked blocks and reach the upper exit doorway."));
	Room1.CompletionRewardPoints = 0;
	CampaignRooms.Add(Room1);

	FRoomCampaignEntry Room2;
	Room2.MapName = TEXT("L_PersistenceTest");
	Room2.RoomId = TEXT("Room_02_Persistence");
	Room2.RoomDisplayName = FText::FromString(TEXT("Chamber 2: Persistence Verification"));
	Room2.RoomObjective = FText::FromString(TEXT("Use persisted group states and reach the final chamber exit."));
	Room2.CompletionRewardPoints = 0;
	CampaignRooms.Add(Room2);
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

void UJamRunSubsystem::ResetRunState()
{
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
	}
	else
	{
		CurrentRoomId = NAME_None;
		CurrentRoomDisplayName = FText::GetEmpty();
		CurrentRoomObjective = FText::FromString(TEXT("Reach the chamber exit."));
	}

	ClearTutorialMessage(NAME_None);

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
	ManipulationPoints = RoomEntryManipulationPoints;
	PointsSpentInCurrentRoom = 0;
	PendingNextMapName = NAME_None;
	bRoomCompletedThisEntry = false;
	bRoomFailedThisEntry = false;
	LastFailureReason = ERoomFailureReason::None;
	LastFailureMessage = FText::GetEmpty();
	bIsPaused = false;

	ClearTutorialMessage(NAME_None);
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

	const int32 MatchedIndex = FindCampaignRoomIndexByMapName(MapName);
	if (MatchedIndex != INDEX_NONE)
	{
		CurrentRoomIndex = MatchedIndex;
		const FRoomCampaignEntry& Entry = CampaignRooms[MatchedIndex];
		CurrentRoomId = !AuthoredRoomId.IsNone() ? AuthoredRoomId : Entry.RoomId;
		CurrentRoomDisplayName = !AuthoredDisplayName.IsEmpty() ? AuthoredDisplayName : Entry.RoomDisplayName;
		CurrentRoomObjective = !AuthoredObjective.IsEmpty()
			? AuthoredObjective
			: (!Entry.RoomObjective.IsEmpty() ? Entry.RoomObjective : FText::FromString(TEXT("Reach the chamber exit.")));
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

	if (OldSpentInRoom != PointsSpentInCurrentRoom)
	{
		OnRoomPointsSpentChanged.Broadcast(OldSpentInRoom, PointsSpentInCurrentRoom);
	}

	for (int32 Index = 0; Index < NumGroups; ++Index)
	{
		RoomEntryGroupProperties[Index] = GroupProperties[Index];
	}
	RoomEntryManipulationPoints = ManipulationPoints;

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
			}
		}
	}

	SetLifecycleState(ERoomLifecycleState::Playing);
	OnRoomEntered.Broadcast(CurrentRoomIndex, GetCurrentRoomNumber(), GetTotalRoomCount(), CurrentRoomDisplayName, ManipulationPoints);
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
