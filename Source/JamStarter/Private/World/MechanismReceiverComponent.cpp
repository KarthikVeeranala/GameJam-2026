#include "World/MechanismReceiverComponent.h"
#include "Engine/World.h"
#include "World/PuzzlePressurePlate.h"
#include "World/RoomManager.h"

UJamMechanismReceiverComponent::UJamMechanismReceiverComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UJamMechanismReceiverComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld()))
	{
		RoomMgr->RegisterMechanismReceiver(this);
	}

	ResolvePlateIdsIfNeeded();
	BindInputPlates();
	EvaluateActivation(false);
}

void UJamMechanismReceiverComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindInputPlates();

	if (ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld()))
	{
		RoomMgr->UnregisterMechanismReceiver(this);
	}

	Super::EndPlay(EndPlayReason);
}

void UJamMechanismReceiverComponent::RequestEvaluateActivation()
{
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld());
	if (RoomMgr && RoomMgr->IsRestoringSnapshot())
	{
		return;
	}
	if (RoomMgr && RoomMgr->IsInAtomicGroupBatch())
	{
		bPendingDeferredEval = true;
		RoomMgr->MarkMechanismReceiverDirty(this);
		return;
	}

	bPendingDeferredEval = false;
	EvaluateActivation(true);
}

void UJamMechanismReceiverComponent::FlushPendingEvaluation()
{
	if (!bPendingDeferredEval)
	{
		return;
	}
	bPendingDeferredEval = false;
	EvaluateActivation(true);
}

void UJamMechanismReceiverComponent::ResetAndEvaluateSynchronously(bool bAllowBroadcast)
{
	bPendingDeferredEval = false;
	ResolvePlateIdsIfNeeded();
	BindInputPlates();
	EvaluateActivation(bAllowBroadcast);
}

#if WITH_AUTOMATION_TESTS
void UJamMechanismReceiverComponent::ConfigureInputsForTest(FName InMechanismId, EMechanismConditionMode InMode, const TArray<APuzzlePressurePlate*>& InPlates, bool bInInvertOutput)
{
	UnbindInputPlates();
	MechanismId = InMechanismId;
	ConditionMode = InMode;
	bInvertOutput = bInInvertOutput;
	InputPlates.Reset();
	for (APuzzlePressurePlate* Plate : InPlates)
	{
		if (IsValid(Plate))
		{
			InputPlates.Add(Plate);
		}
	}
	BindInputPlates();
	EvaluateActivation(true);
}
#endif

void UJamMechanismReceiverComponent::HandleInputPlateStateChanged(APuzzlePressurePlate* Plate, const FPressurePlateStateInfo& StateInfo)
{
	RequestEvaluateActivation();
}

void UJamMechanismReceiverComponent::ResolvePlateIdsIfNeeded()
{
	if (InputPlateIds.Num() == 0)
	{
		return;
	}

	const ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld());
	if (!RoomMgr)
	{
		return;
	}

	for (const FName& TargetPlateId : InputPlateIds)
	{
		if (TargetPlateId.IsNone())
		{
			continue;
		}
		if (APuzzlePressurePlate* Found = RoomMgr->FindPressurePlateById(TargetPlateId))
		{
			InputPlates.AddUnique(Found);
		}
	}
}

void UJamMechanismReceiverComponent::BindInputPlates()
{
	for (const TObjectPtr<APuzzlePressurePlate>& PlatePtr : InputPlates)
	{
		APuzzlePressurePlate* Plate = PlatePtr.Get();
		if (!IsValid(Plate))
		{
			continue;
		}

		const TWeakObjectPtr<APuzzlePressurePlate> WeakPlate(Plate);
		if (!BoundPlates.Contains(WeakPlate))
		{
			BoundPlates.Add(WeakPlate);
			Plate->OnPlateStateChanged.AddUniqueDynamic(this, &UJamMechanismReceiverComponent::HandleInputPlateStateChanged);
		}
	}
}

void UJamMechanismReceiverComponent::UnbindInputPlates()
{
	for (const TWeakObjectPtr<APuzzlePressurePlate>& WeakPlate : BoundPlates)
	{
		if (APuzzlePressurePlate* Plate = WeakPlate.Get())
		{
			Plate->OnPlateStateChanged.RemoveDynamic(this, &UJamMechanismReceiverComponent::HandleInputPlateStateChanged);
		}
	}
	BoundPlates.Reset();
}

void UJamMechanismReceiverComponent::EvaluateActivation(bool bBroadcastIfChanged)
{
	TArray<APuzzlePressurePlate*> ValidInputs;
	for (const TObjectPtr<APuzzlePressurePlate>& PlatePtr : InputPlates)
	{
		if (APuzzlePressurePlate* Plate = PlatePtr.Get())
		{
			if (IsValid(Plate))
			{
				ValidInputs.Add(Plate);
			}
		}
	}

	bool RawResult = bDefaultActivatedWhenNoInputs;
	if (ValidInputs.Num() > 0)
	{
		if (ConditionMode == EMechanismConditionMode::AllActive)
		{
			RawResult = true;
			for (const APuzzlePressurePlate* Plate : ValidInputs)
			{
				if (!Plate->IsPlateActive())
				{
					RawResult = false;
					break;
				}
			}
		}
		else
		{
			RawResult = false;
			for (const APuzzlePressurePlate* Plate : ValidInputs)
			{
				if (Plate->IsPlateActive())
				{
					RawResult = true;
					break;
				}
			}
		}
	}

	const bool NewActivated = bInvertOutput ? !RawResult : RawResult;
	if (NewActivated != bIsActivated)
	{
		bIsActivated = NewActivated;
		if (bBroadcastIfChanged)
		{
			OnMechanismActivationChanged.Broadcast(bIsActivated);
		}
	}
}
