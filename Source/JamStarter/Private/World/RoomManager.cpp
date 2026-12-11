#include "World/RoomManager.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerStart.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamCharacterMovementComponent.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "World/PropertyBlock.h"
#include "World/RoomCameraActor.h"

ARoomManager::ARoomManager()
{
	PrimaryActorTick.bCanEverTick = true;
}

ARoomManager* ARoomManager::FindForWorld(UWorld* World)
{
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<ARoomManager> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			return *It;
		}
	}
	return nullptr;
}

void ARoomManager::BeginPlay()
{
	Super::BeginPlay();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	// Diagnostic check for duplicate RoomManagers in the same world.
	int32 ManagerCount = 0;
	for (TActorIterator<ARoomManager> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			++ManagerCount;
		}
	}
	if (ManagerCount > 1)
	{
		UE_LOG(LogTemp, Error, TEXT("[RoomManager] Detected %d ARoomManager instances in world '%s'. Exactly 1 should exist per room."),
			ManagerCount, *World->GetName());
	}

	BindToSubsystem();

	// Authoritative initial scan so blocks spawned before RoomManager::BeginPlay are registered reliably.
	for (TActorIterator<APropertyBlock> It(World); It; ++It)
	{
		RegisterBlock(*It);
	}

	CapturePlayerEntryTransformIfMissing();

	if (UJamRunSubsystem* RunSubsystem = GetRunSubsystem())
	{
		const FName MapName(*UGameplayStatics::GetCurrentLevelName(World, true));
		RunSubsystem->NotifyRoomEntered(this, MapName, RoomId, RoomDisplayName, RoomObjective);
	}
}

void ARoomManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UJamRunSubsystem* RunSubsystem = GetRunSubsystem())
	{
		RunSubsystem->UnregisterActiveRoomManager(this);
	}
	UnbindFromSubsystem();
	RegisteredBlocks.Reset();
	BlockEntrySnapshots.Reset();
	bHasCapturedPlayerEntryTransform = false;
	Super::EndPlay(EndPlayReason);
}

void ARoomManager::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!bEnableKillZFailure)
	{
		return;
	}

	UJamRunSubsystem* RunSub = GetRunSubsystem();
	if (!RunSub || RunSub->GetRoomLifecycleState() != ERoomLifecycleState::Playing)
	{
		return;
	}

	if (const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
	{
		if (PlayerPawn->GetActorLocation().Z < KillZThreshold)
		{
			RunSub->TriggerRoomFailure(
				ERoomFailureReason::FellOutOfBounds,
				FText::FromString(TEXT("Fell Below Chamber Bounds — Press R to Retry")));
		}
	}
}

void ARoomManager::RegisterBlock(APropertyBlock* Block)
{
	if (!IsValid(Block))
	{
		return;
	}

	PruneStaleBlocks();

	bool bAlreadyRegistered = false;
	for (const TWeakObjectPtr<APropertyBlock>& Existing : RegisteredBlocks)
	{
		if (Existing.Get() == Block)
		{
			bAlreadyRegistered = true;
			break;
		}
	}

	if (!bAlreadyRegistered)
	{
		const FName CandidateId = Block->GetBlockId();
		if (CandidateId.IsNone())
		{
			UE_LOG(LogTemp, Error, TEXT("[RoomManager] Block '%s' has empty BlockId (None). Assign a unique BlockId."), *Block->GetName());
		}
		else
		{
			for (const TWeakObjectPtr<APropertyBlock>& Existing : RegisteredBlocks)
			{
				if (const APropertyBlock* ExistingBlock = Existing.Get())
				{
					if (ExistingBlock->GetBlockId() == CandidateId)
					{
						UE_LOG(LogTemp, Error, TEXT("[RoomManager] Duplicate BlockId '%s' detected on '%s' (already used by '%s')."),
							*CandidateId.ToString(), *Block->GetName(), *ExistingBlock->GetName());
						break;
					}
				}
			}
		}

		RegisteredBlocks.Add(Block);
	}

	const bool bHasSnapshot = BlockEntrySnapshots.ContainsByPredicate([Block](const FBlockEntrySnapshot& Entry)
	{
		return Entry.Block.Get() == Block;
	});
	if (!bHasSnapshot)
	{
		FBlockEntrySnapshot Snapshot;
		Snapshot.Block = Block;
		Snapshot.BlockId = Block->GetBlockId();
		Snapshot.InitialTransform = Block->GetActorTransform();
		BlockEntrySnapshots.Add(Snapshot);
	}

	// Ensure subsystem binding is active even if a block registers before RoomManager::BeginPlay runs.
	BindToSubsystem();

	EPuzzleProperty InheritedProperty = EPuzzleProperty::Neutral;
	if (UJamRunSubsystem* RunSubsystem = GetRunSubsystem())
	{
		InheritedProperty = RunSubsystem->GetGroupProperty(Block->GetGroup());
	}
	if (!bAlreadyRegistered || Block->GetCurrentProperty() != InheritedProperty)
	{
		Block->ApplyProperty(InheritedProperty);
	}
}

void ARoomManager::UnregisterBlock(APropertyBlock* Block)
{
	if (!Block)
	{
		return;
	}

	RegisteredBlocks.RemoveAll([Block](const TWeakObjectPtr<APropertyBlock>& Entry)
	{
		return !Entry.IsValid() || Entry.Get() == Block;
	});
}

void ARoomManager::RecordInitialPlayerTransform(const FTransform& PlayerTransform)
{
	if (!bHasCapturedPlayerEntryTransform)
	{
		EntryPlayerTransform = PlayerTransform;
		bHasCapturedPlayerEntryTransform = true;
	}
}

void ARoomManager::RestoreEntrySnapshot()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	CapturePlayerEntryTransformIfMissing();

	AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(UGameplayStatics::GetPlayerController(World, 0));
	AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0));

	if (JamChar)
	{
		JamChar->CancelWallStairwellTraversal();
		if (UManipulationComponent* Manip = JamChar->GetManipulationComponent())
		{
			Manip->ReleaseHeldBlock();
			Manip->ClearAllManipulationLocks();
		}
		if (UJamCharacterMovementComponent* JamMove = JamChar->GetJamMovementComponent())
		{
			JamMove->ClearAllIgnoredBlockBodies();
			JamMove->StopMovementImmediately();
		}
	}

	UJamRunSubsystem* RunSub = GetRunSubsystem();

	for (const FBlockEntrySnapshot& Snapshot : BlockEntrySnapshots)
	{
		if (APropertyBlock* Block = Snapshot.Block.Get())
		{
			const EPuzzleProperty RestoredProp = RunSub ? RunSub->GetGroupProperty(Block->GetGroup()) : EPuzzleProperty::Neutral;
			Block->RestoreFromEntrySnapshot(Snapshot.InitialTransform, RestoredProp);
		}
	}

	if (JamChar)
	{
		if (bHasCapturedPlayerEntryTransform)
		{
			FVector RestoredLoc = EntryPlayerTransform.GetLocation();
			RestoredLoc.Y = 0.0f;
			JamChar->SetActorLocationAndRotation(RestoredLoc, EntryPlayerTransform.GetRotation(), false, nullptr, ETeleportType::TeleportPhysics);
		}
		if (UJamCharacterMovementComponent* JamMove = JamChar->GetJamMovementComponent())
		{
			JamMove->StopMovementImmediately();
			JamMove->ApplyPlaneConstraintAndSnap();
			JamMove->SetMovementMode(MOVE_Walking);
			JamMove->bForceNextFloorCheck = true;
		}
		JamChar->RefreshWallStairwellHint();
	}

	if (PC)
	{
		if (ARoomCameraActor* Cam = PC->GetRoomCameraActor())
		{
			if (PC->IsCameraOverviewActive())
			{
				PC->ToggleCameraOverview();
			}
			else
			{
				Cam->SetOverviewMode(false);
				Cam->SetFollowTargetActor(JamChar, true);
			}
		}
		PC->RefreshGameplayInputMode();
	}
}

TArray<APropertyBlock*> ARoomManager::GetLivingBlocksForGroup(EPuzzleGroup Group) const
{
	TArray<APropertyBlock*> Result;
	for (const TWeakObjectPtr<APropertyBlock>& Entry : RegisteredBlocks)
	{
		if (APropertyBlock* Block = Entry.Get())
		{
			if (Block->IsAlive() && Block->GetGroup() == Group)
			{
				Result.Add(Block);
			}
		}
	}
	return Result;
}

int32 ARoomManager::GetRegisteredBlockCount() const
{
	int32 Count = 0;
	for (const TWeakObjectPtr<APropertyBlock>& Entry : RegisteredBlocks)
	{
		if (Entry.IsValid())
		{
			++Count;
		}
	}
	return Count;
}

void ARoomManager::HandleSubsystemGroupPropertyChanged(EPuzzleGroup Group, EPuzzleProperty OldProperty, EPuzzleProperty NewProperty)
{
	PruneStaleBlocks();

	for (const TWeakObjectPtr<APropertyBlock>& Entry : RegisteredBlocks)
	{
		if (APropertyBlock* Block = Entry.Get())
		{
			if (Block->IsAlive() && Block->GetGroup() == Group)
			{
				Block->ApplyProperty(NewProperty);
			}
		}
	}
}

UJamRunSubsystem* ARoomManager::GetRunSubsystem() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UJamRunSubsystem>() : nullptr;
}

void ARoomManager::BindToSubsystem()
{
	if (bIsBoundToSubsystem)
	{
		return;
	}

	if (UJamRunSubsystem* RunSubsystem = GetRunSubsystem())
	{
		RunSubsystem->OnGroupPropertyChanged.AddUniqueDynamic(this, &ARoomManager::HandleSubsystemGroupPropertyChanged);
		bIsBoundToSubsystem = true;
	}
}

void ARoomManager::UnbindFromSubsystem()
{
	if (!bIsBoundToSubsystem)
	{
		return;
	}

	if (UJamRunSubsystem* RunSubsystem = GetRunSubsystem())
	{
		RunSubsystem->OnGroupPropertyChanged.RemoveDynamic(this, &ARoomManager::HandleSubsystemGroupPropertyChanged);
	}
	bIsBoundToSubsystem = false;
}

void ARoomManager::PruneStaleBlocks()
{
	RegisteredBlocks.RemoveAll([](const TWeakObjectPtr<APropertyBlock>& Entry)
	{
		return !Entry.IsValid();
	});
}

void ARoomManager::CapturePlayerEntryTransformIfMissing()
{
	if (bHasCapturedPlayerEntryTransform)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (const APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(World, 0))
	{
		EntryPlayerTransform = PlayerPawn->GetActorTransform();
		bHasCapturedPlayerEntryTransform = true;
		return;
	}

	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		if (IsValid(*It))
		{
			EntryPlayerTransform = (*It)->GetActorTransform();
			bHasCapturedPlayerEntryTransform = true;
			return;
		}
	}
}
