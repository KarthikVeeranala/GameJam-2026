#include "World/RoomManager.h"
#include "Core/JamAudioSubsystem.h"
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
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "World/MechanicalGateActor.h"
#include "World/MechanismReceiverComponent.h"
#include "World/PropertyBlock.h"
#include "World/PuzzlePressurePlate.h"
#include "World/RoomCameraActor.h"

ARoomManager::ARoomManager()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultAmbient(TEXT("/Game/Audio/Ambient/A_Ambient_ChamberLoop.A_Ambient_ChamberLoop"));
	if (DefaultAmbient.Succeeded())
	{
		RoomAmbientSound = DefaultAmbient.Get();
	}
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

	// Authoritative initial scan so blocks, plates, and mechanisms spawned before RoomManager::BeginPlay are registered reliably.
	for (TActorIterator<APropertyBlock> It(World); It; ++It)
	{
		RegisterBlock(*It);
	}
	for (TActorIterator<APuzzlePressurePlate> It(World); It; ++It)
	{
		RegisterPressurePlate(*It);
	}
	for (TActorIterator<AActor> It(World); It; ++It)
	{
		TArray<UJamMechanismReceiverComponent*> Comps;
		(*It)->GetComponents<UJamMechanismReceiverComponent>(Comps);
		for (UJamMechanismReceiverComponent* Comp : Comps)
		{
			RegisterMechanismReceiver(Comp);
		}
	}

	CapturePlayerEntryTransformIfMissing();

	if (UJamRunSubsystem* RunSubsystem = GetRunSubsystem())
	{
		const FName MapName(*UGameplayStatics::GetCurrentLevelName(World, true));
		RunSubsystem->NotifyRoomEntered(this, MapName, RoomId, RoomDisplayName, RoomObjective);
	}

	if (RoomAmbientSound)
	{
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
		{
			AudioSub->EnsureChamberAmbient(RoomAmbientSound, RoomAmbientVolume);
		}
	}

	// Ensure deterministic initial plate occupancy and mechanism resolution regardless of actor BeginPlay order.
	for (const TWeakObjectPtr<APuzzlePressurePlate>& Entry : RegisteredPlates)
	{
		if (APuzzlePressurePlate* Plate = Entry.Get())
		{
			Plate->ResetAndRecomputeForSnapshot();
		}
	}
	for (const TWeakObjectPtr<UJamMechanismReceiverComponent>& Entry : RegisteredMechanisms)
	{
		if (UJamMechanismReceiverComponent* Recv = Entry.Get())
		{
			Recv->ResetAndEvaluateSynchronously(true);
			if (AMechanicalGateActor* Gate = Cast<AMechanicalGateActor>(Recv->GetOwner()))
			{
				Gate->ResetToRestoredMechanismState();
			}
		}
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
	RegisteredPlates.Reset();
	RegisteredMechanisms.Reset();
	DirtyPlates.Reset();
	DirtyMechanisms.Reset();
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
		// Initial registration inherits authoritative group property without triggering permanent locks.
		Block->ApplyProperty(InheritedProperty, false);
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

void ARoomManager::RegisterPressurePlate(APuzzlePressurePlate* Plate)
{
	if (!IsValid(Plate))
	{
		return;
	}
	RegisteredPlates.AddUnique(TWeakObjectPtr<APuzzlePressurePlate>(Plate));
}

void ARoomManager::UnregisterPressurePlate(APuzzlePressurePlate* Plate)
{
	if (!Plate)
	{
		return;
	}
	RegisteredPlates.RemoveAll([Plate](const TWeakObjectPtr<APuzzlePressurePlate>& Entry)
	{
		return !Entry.IsValid() || Entry.Get() == Plate;
	});
}

APuzzlePressurePlate* ARoomManager::FindPressurePlateById(FName PlateId) const
{
	if (PlateId.IsNone())
	{
		return nullptr;
	}
	for (const TWeakObjectPtr<APuzzlePressurePlate>& Entry : RegisteredPlates)
	{
		if (APuzzlePressurePlate* Plate = Entry.Get())
		{
			if (Plate->GetPlateId() == PlateId)
			{
				return Plate;
			}
		}
	}
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<APuzzlePressurePlate> It(World); It; ++It)
		{
			if (IsValid(*It) && (*It)->GetPlateId() == PlateId)
			{
				return *It;
			}
		}
	}
	return nullptr;
}

void ARoomManager::RegisterMechanismReceiver(UJamMechanismReceiverComponent* Receiver)
{
	if (!IsValid(Receiver))
	{
		return;
	}
	RegisteredMechanisms.AddUnique(TWeakObjectPtr<UJamMechanismReceiverComponent>(Receiver));
}

void ARoomManager::UnregisterMechanismReceiver(UJamMechanismReceiverComponent* Receiver)
{
	if (!Receiver)
	{
		return;
	}
	RegisteredMechanisms.RemoveAll([Receiver](const TWeakObjectPtr<UJamMechanismReceiverComponent>& Entry)
	{
		return !Entry.IsValid() || Entry.Get() == Receiver;
	});
}

void ARoomManager::MarkPressurePlateDirty(APuzzlePressurePlate* Plate)
{
	if (IsValid(Plate))
	{
		DirtyPlates.AddUnique(TWeakObjectPtr<APuzzlePressurePlate>(Plate));
	}
}

void ARoomManager::MarkMechanismReceiverDirty(UJamMechanismReceiverComponent* Receiver)
{
	if (IsValid(Receiver))
	{
		DirtyMechanisms.AddUnique(TWeakObjectPtr<UJamMechanismReceiverComponent>(Receiver));
	}
}

void ARoomManager::BeginAtomicGroupBatch()
{
	++AtomicGroupBatchDepth;
}

void ARoomManager::EndAtomicGroupBatch()
{
	if (AtomicGroupBatchDepth <= 0)
	{
		AtomicGroupBatchDepth = 0;
		return;
	}

	--AtomicGroupBatchDepth;
	if (AtomicGroupBatchDepth == 0)
	{
		// Flush plates FIRST while receivers are still buffered via AtomicBatchDepth > 0?
		// Keep AtomicGroupBatchDepth == 1 while flushing plates so AND/OR receivers evaluate strictly once after ALL plates settle!
		AtomicGroupBatchDepth = 1;
		TArray<TWeakObjectPtr<APuzzlePressurePlate>> PlatesToFlush = MoveTemp(DirtyPlates);
		DirtyPlates.Reset();
		for (const TWeakObjectPtr<APuzzlePressurePlate>& Entry : PlatesToFlush)
		{
			if (APuzzlePressurePlate* Plate = Entry.Get())
			{
				Plate->FlushPendingEvaluation();
			}
		}

		TArray<TWeakObjectPtr<UJamMechanismReceiverComponent>> ReceiversToFlush = MoveTemp(DirtyMechanisms);
		DirtyMechanisms.Reset();
		AtomicGroupBatchDepth = 0;

		for (const TWeakObjectPtr<UJamMechanismReceiverComponent>& Entry : ReceiversToFlush)
		{
			if (UJamMechanismReceiverComponent* Recv = Entry.Get())
			{
				Recv->FlushPendingEvaluation();
			}
		}

		WakeAllGreenBlocksGravity();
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
	bIsRestoringSnapshot = true;
	DirtyPlates.Reset();
	DirtyMechanisms.Reset();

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

	// Restore blocks (unlocking & applying entry properties without player lock latch) and teleport player BEFORE recomputing plates/mechanisms.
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
	}

	// Reset plate latches/timers/TimedConsumedBlocks and recompute physical occupancy from restored transforms.
	for (const TWeakObjectPtr<APuzzlePressurePlate>& Entry : RegisteredPlates)
	{
		if (APuzzlePressurePlate* Plate = Entry.Get())
		{
			Plate->ResetAndRecomputeForSnapshot();
		}
	}

	// Resolve all mechanism receivers & physical gates/stairwells deterministically while bIsRestoringSnapshot prevents noise.
	for (const TWeakObjectPtr<UJamMechanismReceiverComponent>& Entry : RegisteredMechanisms)
	{
		if (UJamMechanismReceiverComponent* Recv = Entry.Get())
		{
			Recv->ResetAndEvaluateSynchronously(true);
			if (AMechanicalGateActor* Gate = Cast<AMechanicalGateActor>(Recv->GetOwner()))
			{
				Gate->ResetToRestoredMechanismState();
			}
		}
	}

	bIsRestoringSnapshot = false;
	WakeAllGreenBlocksGravity();

	if (JamChar)
	{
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

TArray<APropertyBlock*> ARoomManager::GetUnlockedLivingBlocksForGroup(EPuzzleGroup Group) const
{
	TArray<APropertyBlock*> Result;
	for (const TWeakObjectPtr<APropertyBlock>& Entry : RegisteredBlocks)
	{
		if (APropertyBlock* Block = Entry.Get())
		{
			if (Block->IsAlive() && Block->GetGroup() == Group && !Block->IsPropertyLocked())
			{
				Result.Add(Block);
			}
		}
	}
	return Result;
}

void ARoomManager::WakeAllGreenBlocksGravity()
{
	for (const TWeakObjectPtr<APropertyBlock>& Entry : RegisteredBlocks)
	{
		if (APropertyBlock* Block = Entry.Get())
		{
			if (Block->IsAlive() && Block->GetCurrentProperty() == EPuzzleProperty::Green)
			{
				Block->WakeGravityUpdate();
			}
		}
	}
}

void ARoomManager::EvaluateGroupImpactForProperty(EPuzzleGroup Group, EPuzzleProperty CandidateProperty, int32& OutUnlockedCount, int32& OutLockedCount, int32& OutNewlyLockingCount) const
{
	OutUnlockedCount = 0;
	OutLockedCount = 0;
	OutNewlyLockingCount = 0;

	for (const TWeakObjectPtr<APropertyBlock>& Entry : RegisteredBlocks)
	{
		if (const APropertyBlock* Block = Entry.Get())
		{
			if (!Block->IsAlive() || Block->GetGroup() != Group)
			{
				continue;
			}
			if (Block->IsPropertyLocked())
			{
				++OutLockedCount;
			}
			else
			{
				++OutUnlockedCount;
				if (Block->WouldPropertyTriggerLock(CandidateProperty))
				{
					++OutNewlyLockingCount;
				}
			}
		}
	}
}

void ARoomManager::PropagateAuthoritativeGroupChange(EPuzzleGroup Group, EPuzzleProperty NewProperty, bool bFromPlayerManipulation, int32& OutUnlockedAffected, int32& OutLockedUnaffected, TArray<FName>& OutNewlyLockedBlockIds)
{
	OutUnlockedAffected = 0;
	OutLockedUnaffected = 0;
	OutNewlyLockedBlockIds.Reset();

	PruneStaleBlocks();
	bIsPropagatingAuthoritativeGroup = true;
	BeginAtomicGroupBatch();

	for (const TWeakObjectPtr<APropertyBlock>& Entry : RegisteredBlocks)
	{
		if (APropertyBlock* Block = Entry.Get())
		{
			if (!Block->IsAlive() || Block->GetGroup() != Group)
			{
				continue;
			}
			if (Block->IsPropertyLocked())
			{
				++OutLockedUnaffected;
				continue;
			}

			++OutUnlockedAffected;
			const bool bWasLocked = Block->IsPropertyLocked();
			Block->ApplyProperty(NewProperty, bFromPlayerManipulation);
			if (!bWasLocked && Block->IsPropertyLocked())
			{
				OutNewlyLockedBlockIds.Add(Block->GetBlockId());
			}
		}
	}

	EndAtomicGroupBatch();
	bIsPropagatingAuthoritativeGroup = false;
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
	// Skip duplicate work when UJamRunSubsystem::TryChangeGroupProperty already propagated atomically.
	if (bIsPropagatingAuthoritativeGroup)
	{
		return;
	}

	int32 UnusedUnlocked = 0;
	int32 UnusedLocked = 0;
	TArray<FName> UnusedNewlyLocked;
	PropagateAuthoritativeGroupChange(Group, NewProperty, false, UnusedUnlocked, UnusedLocked, UnusedNewlyLocked);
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
