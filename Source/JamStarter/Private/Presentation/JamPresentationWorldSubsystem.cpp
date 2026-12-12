#include "Presentation/JamPresentationWorldSubsystem.h"
#include "Misc/App.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Particles/ParticleSystemComponent.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/ManipulationComponent.h"
#include "Presentation/JamCapsuleBotAnimInstance.h"
#include "Presentation/JamPresentationTypes.h"
#include "Sound/SoundBase.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "World/PropertyBlock.h"
#include "World/PuzzlePressurePlate.h"
#include "World/RoomExitActor.h"

AJamPresentationVFXBridge::AJamPresentationVFXBridge()
{
	PrimaryActorTick.bCanEverTick = false;
	SetActorEnableCollision(false);
}

void UJamPresentationWorldSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);

	if (!InWorld.IsGameWorld())
	{
		return;
	}

	LockConfirmSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_PropertyLock.SFX_PropertyLock"));
	PropertyUnlockSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_PropertyUnlock.SFX_PropertyUnlock"));
	PlateDeactivateSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_PlateDeactivate.SFX_PlateDeactivate"));

	BindWorldGameplayActors(InWorld);
}

void UJamPresentationWorldSubsystem::Deinitialize()
{
	for (const TWeakObjectPtr<APropertyBlock>& BlockPtr : BoundBlocks)
	{
		if (APropertyBlock* Block = BlockPtr.Get())
		{
			Block->OnBlockDestroyed.RemoveDynamic(this, &UJamPresentationWorldSubsystem::HandleBlockDestroyed);
			Block->OnPropertyLocked.RemoveDynamic(this, &UJamPresentationWorldSubsystem::HandleBlockLocked);
		}
	}
	BoundBlocks.Reset();

	if (AJamPuzzleCharacter* Char = BoundCharacter.Get())
	{
		if (UManipulationComponent* Manip = Char->GetManipulationComponent())
		{
			Manip->OnLaserBeamUpdated.RemoveDynamic(this, &UJamPresentationWorldSubsystem::HandleLaserBeamUpdated);
		}
	}
	BoundCharacter.Reset();
	if (UFXSystemComponent* Spark = ActiveLaserSparkComp.Get())
	{
		Spark->DestroyComponent();
	}
	ActiveLaserSparkComp.Reset();
	bCapsuleBotBound = false;

	Super::Deinitialize();
}

TStatId UJamPresentationWorldSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UJamPresentationWorldSubsystem, STATGROUP_Tickables);
}

UFXSystemComponent* UJamPresentationWorldSubsystem::SpawnNiagaraSystem(
	const TCHAR* AssetPath,
	AActor* OwnerActor,
	const FVector& WorldLocation,
	const FLinearColor& Color,
	const FVector& Scale,
	bool bAutoDestroy)
{
	UWorld* World = OwnerActor ? OwnerActor->GetWorld() : nullptr;
	if (!OwnerActor || !World || !World->bIsWorldInitialized || !World->Scene || !OwnerActor->GetRootComponent() || IsRunningCommandlet() || !FApp::CanEverRender())
	{
		return nullptr;
	}

	UObject* SystemAsset = StaticLoadObject(UObject::StaticClass(), nullptr, AssetPath);
	if (!SystemAsset)
	{
		return nullptr;
	}

	UClass* NiagaraCompClass = FindObject<UClass>(nullptr, TEXT("/Script/Niagara.NiagaraComponent"));
	if (!NiagaraCompClass)
	{
		NiagaraCompClass = LoadObject<UClass>(nullptr, TEXT("/Script/Niagara.NiagaraComponent"));
	}
	if (!NiagaraCompClass || !NiagaraCompClass->IsChildOf(UFXSystemComponent::StaticClass()))
	{
		return nullptr;
	}

	UFXSystemComponent* FXComp = NewObject<UFXSystemComponent>(OwnerActor, NiagaraCompClass);
	if (!FXComp)
	{
		return nullptr;
	}

	FXComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FXComp->SetGenerateOverlapEvents(false);
	FXComp->bAutoActivate = false;
	FXComp->SetupAttachment(OwnerActor->GetRootComponent());
	FXComp->SetUsingAbsoluteLocation(true);
	FXComp->SetUsingAbsoluteRotation(true);
	FXComp->SetUsingAbsoluteScale(true);
	FXComp->SetWorldLocationAndRotation(WorldLocation, FRotator::ZeroRotator);
	FXComp->SetWorldScale3D(Scale);

	if (FBoolProperty* AutoDestroyProp = FindFProperty<FBoolProperty>(NiagaraCompClass, TEXT("bAutoDestroy")))
	{
		AutoDestroyProp->SetPropertyValue_InContainer(FXComp, bAutoDestroy);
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
		FXComp->SetColorParameter(TEXT("Color"), Color);
		FXComp->SetColorParameter(TEXT("User.Color"), Color);
		FXComp->ActivateSystem(true);
	}
	return FXComp;
}

void UJamPresentationWorldSubsystem::SetupCharacterVisuals(AJamPuzzleCharacter* PuzzleChar)
{
	if (!PuzzleChar)
	{
		return;
	}

	USkeletalMesh* BotMesh = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBot.SK_CapsuleBot"));
	if (!BotMesh)
	{
		return;
	}

	USkeletalMeshComponent* SkelComp = PuzzleChar->GetMesh();
	if (!SkelComp)
	{
		return;
	}

	// Hide placeholder cylinder VisualMesh cleanly without altering capsule or physics.
	TArray<UStaticMeshComponent*> StaticComps;
	PuzzleChar->GetComponents<UStaticMeshComponent>(StaticComps);
	for (UStaticMeshComponent* SMC : StaticComps)
	{
		if (SMC && SMC->GetName() == TEXT("VisualMesh"))
		{
			SMC->SetVisibility(false, false);
			SMC->SetHiddenInGame(true, false);
		}
	}

	SkelComp->SetSkeletalMesh(BotMesh);
	SkelComp->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
	CurrentMeshYaw = 0.0f;
	SkelComp->SetRelativeRotation(FRotator(0.0f, CurrentMeshYaw, 0.0f));
	SkelComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SkelComp->SetGenerateOverlapEvents(false);
	SkelComp->SetVisibility(true, true);
	SkelComp->SetHiddenInGame(false, true);

	if (UClass* AnimBPClass = LoadClass<UAnimInstance>(nullptr, TEXT("/Game/Art/Character/SK_CapsuleBot_Unified/ABP_CapsuleBot.ABP_CapsuleBot_C")))
	{
		SkelComp->SetAnimInstanceClass(AnimBPClass);
	}
	else
	{
		SkelComp->SetAnimInstanceClass(UJamCapsuleBotAnimInstance::StaticClass());
	}

	bCapsuleBotBound = true;
}

void UJamPresentationWorldSubsystem::BindWorldGameplayActors(UWorld& World)
{
	if (UGameInstance* GI = World.GetGameInstance())
	{
		if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
		{
			RunSub->OnManipulationCommitted.AddUniqueDynamic(this, &UJamPresentationWorldSubsystem::HandleManipulationCommitted);
		}
	}

	for (TActorIterator<AJamPuzzleCharacter> It(&World); It; ++It)
	{
		BoundCharacter = *It;
		SetupCharacterVisuals(*It);
		if (UManipulationComponent* Manip = It->GetManipulationComponent())
		{
			Manip->OnLaserBeamUpdated.AddUniqueDynamic(this, &UJamPresentationWorldSubsystem::HandleLaserBeamUpdated);
		}
		break;
	}

	for (TActorIterator<APropertyBlock> It(&World); It; ++It)
	{
		APropertyBlock* Block = *It;
		Block->OnBlockDestroyed.AddUniqueDynamic(this, &UJamPresentationWorldSubsystem::HandleBlockDestroyed);
		Block->OnPropertyLocked.AddUniqueDynamic(this, &UJamPresentationWorldSubsystem::HandleBlockLocked);
		BoundBlocks.Add(Block);
	}

	for (TActorIterator<APuzzlePressurePlate> It(&World); It; ++It)
	{
		APuzzlePressurePlate* Plate = *It;
		PreviousPlateActiveStates.Add(Plate->GetPlateId(), Plate->IsPlateActive());
		Plate->OnPlateStateChanged.AddUniqueDynamic(this, &UJamPresentationWorldSubsystem::HandlePlateStateChanged);
	}

	for (TActorIterator<ARoomExitActor> It(&World); It; ++It)
	{
		ARoomExitActor* Exit = *It;
		SpawnNiagaraSystem(
			TEXT("/Game/VFX/NS_ExitShimmer.NS_ExitShimmer"),
			Exit,
			Exit->GetActorLocation() + FVector(0.0f, 0.0f, 40.0f),
			JamPresentationPalette::AntiqueGold(),
			FVector(1.0f),
			false);
	}
}

void UJamPresentationWorldSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	AJamPuzzleCharacter* Char = BoundCharacter.Get();
	if (!Char)
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<AJamPuzzleCharacter> It(World); It; ++It)
			{
				BoundCharacter = *It;
				SetupCharacterVisuals(*It);
				if (UManipulationComponent* Manip = It->GetManipulationComponent())
				{
					Manip->OnLaserBeamUpdated.AddUniqueDynamic(this, &UJamPresentationWorldSubsystem::HandleLaserBeamUpdated);
				}
				Char = *It;
				break;
			}
		}
		if (!Char)
		{
			return;
		}
	}

	if (!bCapsuleBotBound)
	{
		return;
	}

	USkeletalMeshComponent* SkelComp = Char->GetMesh();
	if (!SkelComp)
	{
		return;
	}

	float DesiredYaw = CurrentMeshYaw;
	if (const UManipulationComponent* Manip = Char->GetManipulationComponent())
	{
		if (const APropertyBlock* Held = Manip->GetHeldBlock())
		{
			const float DeltaX = Held->GetActorLocation().X - Char->GetActorLocation().X;
			if (FMath::Abs(DeltaX) > 1.0f)
			{
				DesiredYaw = (DeltaX >= 0.0f) ? 0.0f : 180.0f;
			}
		}
	}

	const float VelX = Char->GetVelocity().X;
	if (FMath::Abs(VelX) > 15.0f && (!Char->GetManipulationComponent() || !Char->GetManipulationComponent()->IsHoldingBlock()))
	{
		DesiredYaw = (VelX >= 0.0f) ? 0.0f : 180.0f;
	}

	CurrentMeshYaw = FMath::FixedTurn(CurrentMeshYaw, DesiredYaw, DeltaTime * 720.0f);
	SkelComp->SetRelativeRotation(FRotator(0.0f, CurrentMeshYaw, 0.0f));
}

FLinearColor UJamPresentationWorldSubsystem::GetLinearColorForProperty(EPuzzleProperty Prop)
{
	switch (Prop)
	{
	case EPuzzleProperty::Red: return JamPresentationPalette::PropertyRed();
	case EPuzzleProperty::Blue: return JamPresentationPalette::PropertyBlue();
	case EPuzzleProperty::Green: return JamPresentationPalette::PropertyGreen();
	case EPuzzleProperty::Neutral:
	default: return JamPresentationPalette::PropertyNeutral();
	}
}

void UJamPresentationWorldSubsystem::HandleManipulationCommitted(const FManipulationCommittedInfo& CommittedInfo)
{
	const FLinearColor Color = GetLinearColorForProperty(CommittedInfo.NewProperty);
	for (const TWeakObjectPtr<APropertyBlock>& BlockPtr : BoundBlocks)
	{
		if (APropertyBlock* Block = BlockPtr.Get())
		{
			if (Block->IsAlive() && Block->GetGroup() == CommittedInfo.Group && !Block->IsPropertyLocked())
			{
				const FVector Scale = Block->GetBlockDimensions() / 100.0f;
				SpawnNiagaraSystem(
					TEXT("/Game/VFX/NS_PropertyPulse.NS_PropertyPulse"),
					Block,
					Block->GetActorLocation(),
					Color,
					Scale,
					true);
			}
		}
	}
}

void UJamPresentationWorldSubsystem::HandleBlockDestroyed(APropertyBlock* DestroyedBlock)
{
	if (!DestroyedBlock)
	{
		return;
	}
	const FVector Scale = DestroyedBlock->GetBlockDimensions() / 100.0f;
	SpawnNiagaraSystem(
		TEXT("/Game/VFX/NS_RedShatter.NS_RedShatter"),
		DestroyedBlock,
		DestroyedBlock->GetActorLocation(),
		JamPresentationPalette::PropertyRed(),
		Scale,
		true);
}

void UJamPresentationWorldSubsystem::HandleBlockLocked(APropertyBlock* LockedBlock, EPuzzleGroup Group, EPuzzleProperty LockedProperty)
{
	if (!LockedBlock || !LockConfirmSound)
	{
		return;
	}
	if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(LockedBlock))
	{
		AudioSub->PlayWorldSound(LockedBlock, LockConfirmSound, LockedBlock->GetActorLocation(), TEXT("PropertyLock"));
	}
}

void UJamPresentationWorldSubsystem::HandleLaserBeamUpdated(FVector StartPoint, FVector EndPoint, bool bHasTarget, bool bTargetValid, EPuzzleProperty ActiveProperty)
{
	AJamPuzzleCharacter* Char = BoundCharacter.Get();
	if (!Char || IsRunningCommandlet())
	{
		return;
	}

	if (!bHasTarget)
	{
		if (UFXSystemComponent* Spark = ActiveLaserSparkComp.Get())
		{
			Spark->SetVisibility(false);
		}
		return;
	}

	const FLinearColor Color = bTargetValid ? GetLinearColorForProperty(ActiveProperty) : JamPresentationPalette::PropertyNeutral();
	UFXSystemComponent* Spark = ActiveLaserSparkComp.Get();
	if (!Spark)
	{
		Spark = SpawnNiagaraSystem(
			TEXT("/Game/VFX/NS_BeamSpark.NS_BeamSpark"),
			Char,
			EndPoint,
			Color,
			FVector(0.85f),
			false);
		ActiveLaserSparkComp = Spark;
	}
	if (Spark)
	{
		Spark->SetWorldLocation(EndPoint);
		Spark->SetColorParameter(TEXT("Color"), Color);
		Spark->SetColorParameter(TEXT("User.Color"), Color);
		Spark->SetVisibility(true);
	}
}

void UJamPresentationWorldSubsystem::HandlePlateStateChanged(APuzzlePressurePlate* Plate, const FPressurePlateStateInfo& StateInfo)
{
	if (!Plate)
	{
		return;
	}
	const bool* PrevPtr = PreviousPlateActiveStates.Find(StateInfo.PlateId);
	const bool bWasActive = PrevPtr ? *PrevPtr : false;
	PreviousPlateActiveStates.Add(StateInfo.PlateId, StateInfo.bIsActive);

	if (bWasActive && !StateInfo.bIsActive && PlateDeactivateSound)
	{
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(Plate))
		{
			AudioSub->PlayWorldSound(Plate, PlateDeactivateSound, Plate->GetActorLocation(), TEXT("PlateDeactivate"), 0.7f);
		}
	}
}
