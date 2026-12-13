#include "World/PuzzlePressurePlate.h"
#include "Cinematics/JamCinematicSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/JamAudioSubsystem.h"
#include "Presentation/JamStonework.h"
#include "Sound/SoundBase.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/JamPuzzleCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "World/PropertyBlock.h"
#include "World/RoomCameraActor.h"
#include "World/RoomManager.h"

APuzzlePressurePlate::APuzzlePressurePlate()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (DefaultMatFinder.Succeeded())
	{
		BaseMaterial = DefaultMatFinder.Object;
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultPlateActiveSound(TEXT("/Game/Audio/SFX/SFX_InteractPrompt.SFX_InteractPrompt"));
	if (DefaultPlateActiveSound.Succeeded())
	{
		ActivationSound = DefaultPlateActiveSound.Get();
	}

	PlateBaseCollider = CreateDefaultSubobject<UBoxComponent>(TEXT("PlateBaseCollider"));
	PlateBaseCollider->SetupAttachment(RootScene);
	PlateBaseCollider->SetCollisionProfileName(TEXT("BlockAll"));
	PlateBaseCollider->CanCharacterStepUpOn = ECB_Yes;
	PlateBaseCollider->SetGenerateOverlapEvents(false);

	OccupancySensorBox = CreateDefaultSubobject<UBoxComponent>(TEXT("OccupancySensorBox"));
	OccupancySensorBox->SetupAttachment(RootScene);
	OccupancySensorBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	OccupancySensorBox->SetCollisionResponseToAllChannels(ECR_Ignore);
	OccupancySensorBox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	OccupancySensorBox->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Overlap);
	OccupancySensorBox->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Overlap);
	OccupancySensorBox->SetGenerateOverlapEvents(true);

	PlateFrameMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlateFrameMesh"));
	PlateFrameMesh->SetupAttachment(RootScene);
	PlateFrameMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlateFrameMesh->SetGenerateOverlapEvents(false);
	if (CubeMeshFinder.Succeeded())
	{
		PlateFrameMesh->SetStaticMesh(CubeMeshFinder.Object);
	}

	PlatePadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlatePadMesh"));
	PlatePadMesh->SetupAttachment(RootScene);
	PlatePadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlatePadMesh->SetGenerateOverlapEvents(false);
	if (CubeMeshFinder.Succeeded())
	{
		PlatePadMesh->SetStaticMesh(CubeMeshFinder.Object);
	}

	ModeText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("ModeText"));
	ModeText->SetupAttachment(RootScene);
	ModeText->SetHorizontalAlignment(EHTA_Center);
	ModeText->SetVerticalAlignment(EVRTA_TextCenter);
	ModeText->SetWorldSize(14.0f);
	ModeText->SetTextRenderColor(FColor::White);
	ModeText->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	SynchronizeComponents();
}

void APuzzlePressurePlate::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	PlateDimensions.X = FMath::Max(20.0f, PlateDimensions.X);
	PlateDimensions.Y = FMath::Max(20.0f, PlateDimensions.Y);
	PlateDimensions.Z = FMath::Max(8.0f, PlateDimensions.Z);
	TimedDurationSeconds = FMath::Max(0.5f, TimedDurationSeconds);

	SynchronizeComponents();
}

void APuzzlePressurePlate::BeginPlay()
{
	Super::BeginPlay();
	if (JamStone::IsCampaign(this))
	{
		JamStone::DressPlate(RootScene, PlateDimensions, PlateMode);
		if (auto* Styled = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/PuzzleBlocks/M_PuzzleBlock_Styled.M_PuzzleBlock_Styled")))
		{
			BaseMaterial = Styled;
			PadMaterial = nullptr;
			FrameMaterial = nullptr;
		}
	}
	if (!ActivationSound || ActivationSound->GetFName() == TEXT("SFX_InteractPrompt"))
		ActivationSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_Green_Grab.SFX_Green_Grab"));
	if (!DeactivationSound)
		DeactivationSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_Green_Release.SFX_Green_Release"));

	if (OccupancySensorBox)
	{
		OccupancySensorBox->OnComponentBeginOverlap.AddUniqueDynamic(this, &APuzzlePressurePlate::HandleSensorBeginOverlap);
		OccupancySensorBox->OnComponentEndOverlap.AddUniqueDynamic(this, &APuzzlePressurePlate::HandleSensorEndOverlap);
	}

	if (ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld()))
	{
		RoomMgr->RegisterPressurePlate(this);
	}

	SynchronizeComponents();
	ResetAndRecomputeForSnapshot();
}

void APuzzlePressurePlate::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (OccupancySensorBox)
	{
		OccupancySensorBox->OnComponentBeginOverlap.RemoveDynamic(this, &APuzzlePressurePlate::HandleSensorBeginOverlap);
		OccupancySensorBox->OnComponentEndOverlap.RemoveDynamic(this, &APuzzlePressurePlate::HandleSensorEndOverlap);
	}

	UntrackAllCandidates();

	if (ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld()))
	{
		RoomMgr->UnregisterPressurePlate(this);
	}

	Super::EndPlay(EndPlayReason);
}

void APuzzlePressurePlate::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld());
	if (RoomMgr && (RoomMgr->IsRestoringSnapshot() || RoomMgr->IsInAtomicGroupBatch()))
	{
		return;
	}

	// Re-evaluate exact geometric overlap while objects remain inside the sensor volume (handles smooth sliding onto/off thresholds).
	if (CandidateBlocks.Num() > 0 || CandidatePlayer.IsValid())
	{
		EvaluatePlateState(true, false);
	}

	if (PlateMode == EPressurePlateMode::Timed && bIsActive)
	{
		const UWorld* World = GetWorld();
		const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
		const UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
		const bool bPaused = UGameplayStatics::IsGamePaused(World)
			|| (RunSub && RunSub->IsPaused())
			|| UJamCinematicSubsystem::IsCinematicActiveForWorld(World)
			|| ARoomCameraActor::IsMechanismRevealActiveForWorld(World);
		const bool bPlaying = !RunSub || RunSub->GetRoomLifecycleState() == ERoomLifecycleState::Playing;

		if (!bPaused && bPlaying)
		{
			RemainingTime = FMath::Max(0.0f, RemainingTime - DeltaSeconds);
			if (RemainingTime <= 0.0f)
			{
				bIsActive = false;
				// Mark all blocks currently sitting on the plate at expiry as consumed so neither stationary nor mid-timer entrants auto-retrigger.
				for (const TWeakObjectPtr<APropertyBlock>& Occ : PhysicallyOccupyingBlocks)
				{
					if (Occ.IsValid() && !TimedConsumedBlocks.Contains(Occ))
					{
						TimedConsumedBlocks.Add(Occ);
					}
				}
				UpdateVisuals();
				BroadcastStateChanged();
				if (UJamAudioSubsystem* Audio = UJamAudioSubsystem::Get(this))
				{
					Audio->PlayWorldSound(this, DeactivationSound, GetActorLocation(), TEXT("PlateDeactivate"), 0.74f, 1.32f);
				}
				OnTimedPlateExpired.Broadcast(this);
			}
			else
			{
				UpdateVisuals();
			}
		}
	}

	UpdateTickEnabled();
}

FPressurePlateStateInfo APuzzlePressurePlate::GetPlateStateInfo() const
{
	FPressurePlateStateInfo Info;
	Info.PlateId = PlateId;
	Info.Mode = PlateMode;
	Info.bIsActive = bIsActive;
	Info.RemainingTime = GetRemainingTime();
	Info.Duration = TimedDurationSeconds;
	Info.OccupyingBlockCount = PhysicallyOccupyingBlocks.Num();
	Info.bPlayerOccupying = bPlayerPhysicallyOccupying;
	return Info;
}

void APuzzlePressurePlate::RequestEvaluatePlateState()
{
	ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld());
	if (RoomMgr && RoomMgr->IsRestoringSnapshot())
	{
		return;
	}
	if (RoomMgr && RoomMgr->IsInAtomicGroupBatch())
	{
		bPendingDeferredEval = true;
		RoomMgr->MarkPressurePlateDirty(this);
		return;
	}
	bPendingDeferredEval = false;
	EvaluatePlateState(true, false);
}

void APuzzlePressurePlate::FlushPendingEvaluation()
{
	if (!bPendingDeferredEval)
	{
		return;
	}
	bPendingDeferredEval = false;
	EvaluatePlateState(true, false);
}

void APuzzlePressurePlate::ResetAndRecomputeForSnapshot()
{
	UntrackAllCandidates();
	PhysicallyOccupyingBlocks.Reset();
	TimedConsumedBlocks.Reset();
	bPlayerPhysicallyOccupying = false;
	bIsActive = false;
	bHasLatched = false;
	bPendingDeferredEval = false;
	RemainingTime = 0.0f;

	RefreshOccupancyFromSensorOverlaps(true);
	UpdateVisuals();
	UpdateTickEnabled();
}

#if WITH_AUTOMATION_TESTS
void APuzzlePressurePlate::ConfigurePlateForTest(FName InPlateId, EPressurePlateMode InMode, float InTimedDuration, const FVector& InDimensions)
{
	PlateId = InPlateId;
	PlateMode = InMode;
	TimedDurationSeconds = FMath::Max(0.5f, InTimedDuration);
	PlateDimensions = FVector(FMath::Max(20.0f, InDimensions.X), FMath::Max(20.0f, InDimensions.Y), FMath::Max(8.0f, InDimensions.Z));
	SynchronizeComponents();
}
#endif

void APuzzlePressurePlate::HandleSensorBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (APropertyBlock* Block = Cast<APropertyBlock>(OtherActor))
	{
		TrackCandidateBlock(Block);
	}
	else if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(OtherActor))
	{
		if (OtherComp == JamChar->GetRootComponent())
		{
			CandidatePlayer = JamChar;
		}
	}
	RequestEvaluatePlateState();
}

void APuzzlePressurePlate::HandleSensorEndOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (APropertyBlock* Block = Cast<APropertyBlock>(OtherActor))
	{
		if (OccupancySensorBox && !OccupancySensorBox->IsOverlappingActor(Block))
		{
			UntrackCandidateBlock(Block);
		}
	}
	else if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(OtherActor))
	{
		if (OtherComp == JamChar->GetRootComponent())
		{
			CandidatePlayer = nullptr;
		}
	}
	RequestEvaluatePlateState();
}

void APuzzlePressurePlate::HandleCandidateBlockPropertyApplied(EPuzzleProperty AppliedProperty)
{
	RequestEvaluatePlateState();
}

void APuzzlePressurePlate::HandleCandidateBlockDestroyed(APropertyBlock* DestroyedBlock)
{
	if (DestroyedBlock)
	{
		UntrackCandidateBlock(DestroyedBlock);
	}
	RequestEvaluatePlateState();
}

void APuzzlePressurePlate::SynchronizeComponents()
{
	const FVector HalfExtents = PlateDimensions * 0.5f;

	if (PlateBaseCollider)
	{
		// Top surface sits flush at GetActorLocation().Z (Z = 0 local).
		PlateBaseCollider->SetBoxExtent(HalfExtents);
		PlateBaseCollider->SetRelativeLocation(FVector(0.0f, 0.0f, -HalfExtents.Z));
	}

	if (OccupancySensorBox)
	{
		OccupancySensorBox->SetBoxExtent(FVector(HalfExtents.X + 6.0f, HalfExtents.Y, 14.0f));
		OccupancySensorBox->SetRelativeLocation(FVector(0.0f, 0.0f, 12.0f));
	}

	if (PlateFrameMesh)
	{
		PlateFrameMesh->SetRelativeScale3D(PlateDimensions / 100.0f);
		PlateFrameMesh->SetRelativeLocation(FVector(0.0f, 0.0f, -HalfExtents.Z));
	}

	if (PlatePadMesh)
	{
		const float PadScaleX = FMath::Max(10.0f, PlateDimensions.X * 0.84f) / 100.0f;
		const float PadScaleY = FMath::Max(10.0f, PlateDimensions.Y * 0.84f) / 100.0f;
		PlatePadMesh->SetRelativeScale3D(FVector(PadScaleX, PadScaleY, 0.04f));
	}

	if (ModeText)
	{
		ModeText->SetRelativeLocation(FVector(0.0f, HalfExtents.Y + 2.5f, -FMath::Min(HalfExtents.Z, 8.0f)));
		ModeText->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	}
}

void APuzzlePressurePlate::RefreshOccupancyFromSensorOverlaps(bool bInitialSetup)
{
	if (!OccupancySensorBox)
	{
		return;
	}

	OccupancySensorBox->UpdateOverlaps();
	TArray<AActor*> OverlappingActors;
	OccupancySensorBox->GetOverlappingActors(OverlappingActors);
	for (AActor* Actor : OverlappingActors)
	{
		if (APropertyBlock* Block = Cast<APropertyBlock>(Actor))
		{
			TrackCandidateBlock(Block);
		}
		else if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(Actor))
		{
			CandidatePlayer = JamChar;
		}
	}

	EvaluatePlateState(false, bInitialSetup);
}

void APuzzlePressurePlate::EvaluatePlateState(bool bBroadcastIfChanged, bool bInitialSetup)
{
	// Prune stale candidate pointers.
	CandidateBlocks.RemoveAll([](const TWeakObjectPtr<APropertyBlock>& Entry)
	{
		return !Entry.IsValid();
	});

	TArray<TWeakObjectPtr<APropertyBlock>> NewPhysicalBlocks;
	for (const TWeakObjectPtr<APropertyBlock>& Entry : CandidateBlocks)
	{
		if (const APropertyBlock* Block = Entry.Get())
		{
			if (DoesBlockPhysicallyOccupyPlate(Block))
			{
				NewPhysicalBlocks.AddUnique(Entry);
			}
		}
	}

	// Physical departure rearms Timed activation for departed blocks.
	TimedConsumedBlocks.RemoveAll([&NewPhysicalBlocks](const TWeakObjectPtr<APropertyBlock>& Entry)
	{
		return !Entry.IsValid() || !NewPhysicalBlocks.Contains(Entry);
	});

	PhysicallyOccupyingBlocks = MoveTemp(NewPhysicalBlocks);
	if (bInitialSetup)
	{
		// Authored initial occupants on Timed plates must not auto-start a timer before player action,
		// unless they are already Green at room entry. Stationary Neutral/Blue/Red occupants still get one activation when turned Green.
		for (const TWeakObjectPtr<APropertyBlock>& Occ : PhysicallyOccupyingBlocks)
		{
			const APropertyBlock* Block = Occ.Get();
			if (Block && Block->GetCurrentProperty() == EPuzzleProperty::Green)
			{
				TimedConsumedBlocks.AddUnique(Occ);
			}
		}
	}

	bPlayerPhysicallyOccupying = CandidatePlayer.IsValid() && DoesPlayerPhysicallyOccupyPlate(CandidatePlayer.Get());

	auto HasEligibleGreenOccupant = [this]() -> bool
	{
		for (const TWeakObjectPtr<APropertyBlock>& Occ : PhysicallyOccupyingBlocks)
		{
			if (const APropertyBlock* Block = Occ.Get())
			{
				if (Block->IsAlive() && Block->GetCurrentProperty() == EPuzzleProperty::Green)
				{
					return true;
				}
			}
		}
		return false;
	};

	const bool bWasActive = bIsActive;
	bool bStartedTimerNow = false;

	switch (PlateMode)
	{
	case EPressurePlateMode::Hold:
		bIsActive = HasEligibleGreenOccupant();
		break;

	case EPressurePlateMode::Latch:
		if (!bInitialSetup && !bHasLatched && (bPlayerPhysicallyOccupying || HasEligibleGreenOccupant()))
		{
			bHasLatched = true;
		}
		bIsActive = bHasLatched;
		break;

	case EPressurePlateMode::Timed:
		if (!bInitialSetup && !bIsActive)
		{
			bool bFoundUnconsumedGreen = false;
			for (const TWeakObjectPtr<APropertyBlock>& Occ : PhysicallyOccupyingBlocks)
			{
				const APropertyBlock* Block = Occ.Get();
				if (Block && Block->IsAlive() && Block->GetCurrentProperty() == EPuzzleProperty::Green && !TimedConsumedBlocks.Contains(Occ))
				{
					bFoundUnconsumedGreen = true;
					break;
				}
			}

			if (bFoundUnconsumedGreen)
			{
				bIsActive = true;
				RemainingTime = TimedDurationSeconds;
				bStartedTimerNow = true;
				// Consume ALL currently occupying blocks so extra sitting Green blocks cannot immediately re-trigger on expiry.
				for (const TWeakObjectPtr<APropertyBlock>& Occ : PhysicallyOccupyingBlocks)
				{
					if (Occ.IsValid())
					{
						TimedConsumedBlocks.AddUnique(Occ);
					}
				}
			}
		}
		break;
	}

	UpdateVisuals();
	UpdateTickEnabled();

	if (bBroadcastIfChanged && (bWasActive != bIsActive || bStartedTimerNow))
	{
		if (bIsActive && !bWasActive && ActivationSound)
		{
			if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
			{
				AudioSub->PlayWorldSound(this, ActivationSound, GetActorLocation(), TEXT("PlateActivate"), 0.86f, 0.82f);
			}
			else if (!IsRunningCommandlet())
			{
				UGameplayStatics::PlaySoundAtLocation(this, ActivationSound, GetActorLocation());
			}
		}
		else if (!bIsActive && bWasActive && DeactivationSound)
		{
			if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
			{
				AudioSub->PlayWorldSound(this, DeactivationSound, GetActorLocation(), TEXT("PlateDeactivate"), 0.74f, 1.32f);
			}
			else if (!IsRunningCommandlet())
			{
				UGameplayStatics::PlaySoundAtLocation(this, DeactivationSound, GetActorLocation());
			}
		}
		BroadcastStateChanged();
	}
}

bool APuzzlePressurePlate::DoesBlockPhysicallyOccupyPlate(const APropertyBlock* Block) const
{
	if (!IsValid(Block) || !Block->IsAlive())
	{
		return false;
	}

	const FVector PlateCenter = GetActorLocation();
	const FVector BlockLoc = Block->GetActorLocation();
	const FVector BlockDims = Block->GetBlockDimensions();

	if (FMath::Abs(BlockLoc.Y - PlateCenter.Y) > 40.0f)
	{
		return false;
	}

	const float BlockBottomZ = BlockLoc.Z - (BlockDims.Z * 0.5f);
	if (FMath::Abs(BlockBottomZ - PlateCenter.Z) > VerticalContactTolerance)
	{
		return false;
	}

	const float PlateMinX = PlateCenter.X - (PlateDimensions.X * 0.5f);
	const float PlateMaxX = PlateCenter.X + (PlateDimensions.X * 0.5f);
	const float BlockMinX = BlockLoc.X - (BlockDims.X * 0.5f);
	const float BlockMaxX = BlockLoc.X + (BlockDims.X * 0.5f);

	const float OverlapX = FMath::Min(PlateMaxX, BlockMaxX) - FMath::Max(PlateMinX, BlockMinX);
	const float RequiredOverlapX = FMath::Min(BlockDims.X, PlateDimensions.X) * RequiredHorizontalOverlapFraction;
	return OverlapX >= RequiredOverlapX;
}

bool APuzzlePressurePlate::DoesPlayerPhysicallyOccupyPlate(const ACharacter* Char) const
{
	if (!IsValid(Char))
	{
		return false;
	}

	const UCharacterMovementComponent* MoveComp = Char->GetCharacterMovement();
	if (!MoveComp || !MoveComp->IsMovingOnGround())
	{
		return false;
	}

	const FVector PlateCenter = GetActorLocation();
	const FVector CharLoc = Char->GetActorLocation();
	if (FMath::Abs(CharLoc.Y - PlateCenter.Y) > 40.0f)
	{
		return false;
	}

	const UCapsuleComponent* Cap = Char->GetCapsuleComponent();
	const float HalfHeight = Cap ? Cap->GetScaledCapsuleHalfHeight() : 90.0f;
	const float CharRadius = Cap ? Cap->GetScaledCapsuleRadius() : 42.0f;
	const float CharFeetZ = CharLoc.Z - HalfHeight;
	if (FMath::Abs(CharFeetZ - PlateCenter.Z) > 12.0f)
	{
		return false;
	}

	const float PlateMinX = PlateCenter.X - (PlateDimensions.X * 0.5f);
	const float PlateMaxX = PlateCenter.X + (PlateDimensions.X * 0.5f);
	const float CharMinX = CharLoc.X - CharRadius;
	const float CharMaxX = CharLoc.X + CharRadius;
	const float OverlapX = FMath::Min(PlateMaxX, CharMaxX) - FMath::Max(PlateMinX, CharMinX);
	const float RequiredOverlapX = FMath::Min(CharRadius * 2.0f, PlateDimensions.X) * 0.35f;
	return OverlapX >= RequiredOverlapX;
}

void APuzzlePressurePlate::TrackCandidateBlock(APropertyBlock* Block)
{
	if (!IsValid(Block))
	{
		return;
	}

	const TWeakObjectPtr<APropertyBlock> WeakBlock(Block);
	if (CandidateBlocks.Contains(WeakBlock))
	{
		return;
	}

	CandidateBlocks.Add(WeakBlock);
	Block->OnBlockPropertyApplied.AddUniqueDynamic(this, &APuzzlePressurePlate::HandleCandidateBlockPropertyApplied);
	Block->OnBlockDestroyed.AddUniqueDynamic(this, &APuzzlePressurePlate::HandleCandidateBlockDestroyed);
}

void APuzzlePressurePlate::UntrackCandidateBlock(APropertyBlock* Block)
{
	if (!Block)
	{
		return;
	}

	Block->OnBlockPropertyApplied.RemoveDynamic(this, &APuzzlePressurePlate::HandleCandidateBlockPropertyApplied);
	Block->OnBlockDestroyed.RemoveDynamic(this, &APuzzlePressurePlate::HandleCandidateBlockDestroyed);

	const TWeakObjectPtr<APropertyBlock> WeakBlock(Block);
	CandidateBlocks.Remove(WeakBlock);
}

void APuzzlePressurePlate::UntrackAllCandidates()
{
	for (const TWeakObjectPtr<APropertyBlock>& Entry : CandidateBlocks)
	{
		if (APropertyBlock* Block = Entry.Get())
		{
			Block->OnBlockPropertyApplied.RemoveDynamic(this, &APuzzlePressurePlate::HandleCandidateBlockPropertyApplied);
			Block->OnBlockDestroyed.RemoveDynamic(this, &APuzzlePressurePlate::HandleCandidateBlockDestroyed);
		}
	}
	CandidateBlocks.Reset();
	CandidatePlayer = nullptr;
}

void APuzzlePressurePlate::UpdateVisuals()
{
	if (HasAnyFlags(RF_ClassDefaultObject))
	{
		return;
	}
	FLinearColor ActiveTint = HoldActiveColor;
	FString Label = bIsActive ? TEXT("HOLD ON") : TEXT("HOLD (GREEN)");
	if (PlateMode == EPressurePlateMode::Latch)
	{
		ActiveTint = LatchActiveColor;
		Label = bIsActive ? TEXT("LATCHED (STAYS ON)") : TEXT("LATCH");
	}
	else if (PlateMode == EPressurePlateMode::Timed)
	{
		ActiveTint = TimedActiveColor;
		const FString IdPrefix = TEXT("TIMED");
		if (bIsActive)
		{
			Label = FString::Printf(TEXT("%s %.1fs"), *IdPrefix, RemainingTime);
		}
		else if (TimedConsumedBlocks.Num() > 0)
		{
			Label = FString::Printf(TEXT("%s (CLEAR TO REARM)"), *IdPrefix);
		}
		else
		{
			Label = FString::Printf(TEXT("%s (%.0fs)"), *IdPrefix, TimedDurationSeconds);
		}
	}

	if (ModeText)
	{
		ModeText->SetWorldSize(PlateMode == EPressurePlateMode::Timed && bIsActive ? 22.0f : 18.0f);
		ModeText->SetText(FText::FromString(Label));
		ModeText->SetTextRenderColor(bIsActive ? FColor(255, 248, 150) : FColor(245, 240, 215));
	}

	if (PlatePadMesh)
	{
		// Purely visual depression without altering PlateBaseCollider flush Z=0 support height.
		PlatePadMesh->SetRelativeLocation(FVector(0.0f, 0.0f, bIsActive ? -1.5f : 0.6f));

		if (!PadMaterial && BaseMaterial)
		{
			PadMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			if (PadMaterial)
			{
				PlatePadMesh->SetMaterial(0, PadMaterial);
			}
		}
		if (PadMaterial)
		{
			const FLinearColor PadColor = bIsActive
				? ActiveTint
				: FMath::Lerp(FLinearColor(0.26f, 0.29f, 0.34f, 1.0f), ActiveTint, 0.48f);
			PadMaterial->SetVectorParameterValue(TEXT("Color"), PadColor);
			PadMaterial->SetVectorParameterValue(TEXT("HighlightColor"), ActiveTint);
			PadMaterial->SetScalarParameterValue(TEXT("HighlightStrength"), bIsActive ? 1.40f : 0.52f);
		}
	}

	if (PlateFrameMesh)
	{
		if (!FrameMaterial && BaseMaterial)
		{
			FrameMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			if (FrameMaterial)
			{
				PlateFrameMesh->SetMaterial(0, FrameMaterial);
			}
		}
		if (FrameMaterial)
		{
			const FLinearColor RimColor = bIsActive
				? ActiveTint
				: FMath::Lerp(FLinearColor(0.18f, 0.20f, 0.24f, 1.0f), ActiveTint, 0.60f);
			FrameMaterial->SetVectorParameterValue(TEXT("Color"), RimColor);
			FrameMaterial->SetVectorParameterValue(TEXT("HighlightColor"), ActiveTint);
			FrameMaterial->SetScalarParameterValue(TEXT("HighlightStrength"), bIsActive ? 1.45f : 0.72f);
		}
	}
}

void APuzzlePressurePlate::UpdateTickEnabled()
{
	const bool bNeedsTick = (CandidateBlocks.Num() > 0) || CandidatePlayer.IsValid() || (PlateMode == EPressurePlateMode::Timed && bIsActive);
	SetActorTickEnabled(bNeedsTick);
}

void APuzzlePressurePlate::BroadcastStateChanged()
{
	OnPlateStateChanged.Broadcast(this, GetPlateStateInfo());
}
