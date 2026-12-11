#include "World/RoomManager.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "World/PropertyBlock.h"

ARoomManager::ARoomManager()
{
	PrimaryActorTick.bCanEverTick = false;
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
}

void ARoomManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindFromSubsystem();
	RegisteredBlocks.Reset();
	Super::EndPlay(EndPlayReason);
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
