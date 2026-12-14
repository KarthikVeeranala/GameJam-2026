#include "Player/JamPuzzleCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Materials/MaterialInterface.h"
#include "Player/JamCharacterMovementComponent.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "Sound/SoundBase.h"
#include "World/PropertyBlock.h"
#include "World/WallStairwellActor.h"
#include "UObject/ConstructorHelpers.h"

AJamPuzzleCharacter::AJamPuzzleCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UJamCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	PrimaryActorTick.bCanEverTick = true;

	// GDD provisional character dimensions: ~84 cm diameter, 180 cm height.
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 90.0f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	VisualMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VisualMesh"));
	VisualMesh->SetupAttachment(GetCapsuleComponent());
	VisualMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	VisualMesh->SetGenerateOverlapEvents(false);
	VisualMesh->SetRelativeScale3D(FVector(0.84f, 0.84f, 1.80f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderFinder.Succeeded())
	{
		VisualMesh->SetStaticMesh(CylinderFinder.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (MatFinder.Succeeded())
	{
		VisualMesh->SetMaterial(0, MatFinder.Object);
	}

	ManipulationComponent = CreateDefaultSubobject<UManipulationComponent>(TEXT("ManipulationComponent"));

	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultJumpSound(TEXT("/Game/Audio/SFX/SFX_Jump.SFX_Jump"));
	if (DefaultJumpSound.Succeeded())
	{
		JumpSound = DefaultJumpSound.Get();
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultLandSound(TEXT("/Game/Audio/SFX/SFX_Land.SFX_Land"));
	if (DefaultLandSound.Succeeded())
	{
		LandSound = DefaultLandSound.Get();
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultStairwellSound(TEXT("/Game/Audio/SFX/SFX_WallStairwell.SFX_WallStairwell"));
	if (DefaultStairwellSound.Succeeded())
	{
		WallStairwellSound = DefaultStairwellSound.Get();
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultLockedStairSound(TEXT("/Game/Audio/SFX/SFX_ActionRejected.SFX_ActionRejected"));
	if (DefaultLockedStairSound.Succeeded())
	{
		LockedStairwellSound = DefaultLockedStairSound.Get();
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultFootstep1(TEXT("/Game/Audio/SFX/SFX_Footstep_Stone_01.SFX_Footstep_Stone_01"));
	if (DefaultFootstep1.Succeeded())
	{
		FootstepSounds.Add(DefaultFootstep1.Get());
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultFootstep2(TEXT("/Game/Audio/SFX/SFX_Footstep_Stone_02.SFX_Footstep_Stone_02"));
	if (DefaultFootstep2.Succeeded())
	{
		FootstepSounds.Add(DefaultFootstep2.Get());
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultFootstepServo(TEXT("/Game/Audio/SFX/SFX_SelectProperty.SFX_SelectProperty"));
	if (DefaultFootstepServo.Succeeded())
	{
		FootstepServoSound = DefaultFootstepServo.Get();
		ChatterPrimarySound = DefaultFootstepServo.Get();
	}
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultChatterCurious(TEXT("/Game/Audio/SFX/SFX_InteractPrompt.SFX_InteractPrompt"));
	if (DefaultChatterCurious.Succeeded())
	{
		ChatterCuriousSound = DefaultChatterCurious.Get();
	}
}

UJamCharacterMovementComponent* AJamPuzzleCharacter::GetJamMovementComponent() const
{
	return Cast<UJamCharacterMovementComponent>(GetCharacterMovement());
}

void AJamPuzzleCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (UJamCharacterMovementComponent* JamMovement = GetJamMovementComponent())
	{
		JamMovement->ApplyPlaneConstraintAndSnap();
	}
	LastFootstepActorX = GetActorLocation().X;
	bHasFootstepSampleX = true;
	FootstepDistanceAccum = 0.0f;
	PendingChatterNotes.Reset();
	IdleChatterCountdown = 3.2f;
	LastChatterCooldownRemaining = 0.0f;
	if (ManipulationComponent)
	{
		ManipulationComponent->OnManipulationFeedback.AddUniqueDynamic(this, &AJamPuzzleCharacter::HandleManipulationFeedbackForChatter);
		ManipulationComponent->OnHeldBlockChanged.AddUniqueDynamic(this, &AJamPuzzleCharacter::HandleHeldBlockChangedForChatter);
	}
	RefreshWallStairwellHint();
}

void AJamPuzzleCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	PendingChatterNotes.Reset();
	if (ManipulationComponent)
	{
		ManipulationComponent->OnManipulationFeedback.RemoveDynamic(this, &AJamPuzzleCharacter::HandleManipulationFeedbackForChatter);
		ManipulationComponent->OnHeldBlockChanged.RemoveDynamic(this, &AJamPuzzleCharacter::HandleHeldBlockChangedForChatter);
	}
	if (bIsTraversingWallStairwell)
	{
		if (APropertyBlock* Carried = CarriedStairwellBlock.Get())
		{
			Carried->SetCarriedInWallStairwell(false);
		}
		CarriedStairwellBlock.Reset();
		bIsTraversingWallStairwell = false;
		ActiveWallStairwell.Reset();
		WallStairwellWaypoints.Reset();
		SetActorEnableCollision(true);
		OnWallStairwellTraversalChanged.Broadcast(false);
	}
	if (!CachedWallStairwellHint.IsEmpty() || CachedWallStairwellPromptState.bHasPrompt || CachedWallStairwellPromptState.bIsTraversing)
	{
		CachedWallStairwellHint.Reset();
		CachedWallStairwellPromptState = FWallStairwellPromptState();
		OnWallStairwellHintChanged.Broadcast(FString());
		OnWallStairwellPromptStateChanged.Broadcast(CachedWallStairwellPromptState);
	}
	Super::EndPlay(EndPlayReason);
}

void AJamPuzzleCharacter::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	if (IsValid(OtherActor) && OtherActor->IsA<AWallStairwellActor>())
	{
		RefreshWallStairwellHint();
	}
}

void AJamPuzzleCharacter::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);
	if (IsValid(OtherActor) && OtherActor->IsA<AWallStairwellActor>())
	{
		RefreshWallStairwellHint();
	}
}

void AJamPuzzleCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AJamPuzzleCharacter::HandleMove);
		}
		if (JumpAction)
		{
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &AJamPuzzleCharacter::HandleJumpStart);
			EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		}
		if (SelectRedAction)
		{
			EnhancedInput->BindAction(SelectRedAction, ETriggerEvent::Started, this, &AJamPuzzleCharacter::HandleSelectRed);
		}
		if (SelectBlueAction)
		{
			EnhancedInput->BindAction(SelectBlueAction, ETriggerEvent::Started, this, &AJamPuzzleCharacter::HandleSelectBlue);
		}
		if (SelectGreenAction)
		{
			EnhancedInput->BindAction(SelectGreenAction, ETriggerEvent::Started, this, &AJamPuzzleCharacter::HandleSelectGreen);
		}
		if (ConfirmManipulationAction)
		{
			EnhancedInput->BindAction(ConfirmManipulationAction, ETriggerEvent::Started, this, &AJamPuzzleCharacter::HandleConfirmManipulation);
		}
		if (InteractAction)
		{
			EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &AJamPuzzleCharacter::HandleInteract);
		}
		if (ToggleOverviewAction)
		{
			EnhancedInput->BindAction(ToggleOverviewAction, ETriggerEvent::Started, this, &AJamPuzzleCharacter::HandleToggleOverview);
		}
		if (PanOverviewAction)
		{
			EnhancedInput->BindAction(PanOverviewAction, ETriggerEvent::Triggered, this, &AJamPuzzleCharacter::HandlePanOverview);
		}
		if (WallStairwellUpAction)
		{
			EnhancedInput->BindAction(WallStairwellUpAction, ETriggerEvent::Started, this, &AJamPuzzleCharacter::HandleWallStairwellUp);
		}
		if (WallStairwellDownAction)
		{
			EnhancedInput->BindAction(WallStairwellDownAction, ETriggerEvent::Started, this, &AJamPuzzleCharacter::HandleWallStairwellDown);
		}
	}
}

void AJamPuzzleCharacter::HandleMove(const FInputActionValue& Value)
{
	if (bIsTraversingWallStairwell)
	{
		return;
	}
	if (const AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
	{
		if (PC->IsCameraOverviewActive() || PC->IsGameplayInputBlocked())
		{
			return;
		}
	}

	const float AxisValue = Value.Get<float>();
	if (FMath::IsNearlyZero(AxisValue))
	{
		return;
	}

	if (ManipulationComponent && ManipulationComponent->IsHoldingBlock())
	{
		const float DeltaTime = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.0f;
		ManipulationComponent->MoveAttachedBlockAndPlayerHorizontally(AxisValue, DeltaTime);
		return;
	}

	AddMovementInput(FVector(1.0f, 0.0f, 0.0f), AxisValue);
}

void AJamPuzzleCharacter::HandleJumpStart()
{
	if (bIsTraversingWallStairwell)
	{
		return;
	}
	if (const AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
	{
		if (PC->IsCameraOverviewActive() || PC->IsGameplayInputBlocked())
		{
			return;
		}
	}

	if (ManipulationComponent && ManipulationComponent->IsHoldingBlock())
	{
		return;
	}

	Jump();
}

void AJamPuzzleCharacter::HandleSelectRed()
{
	if (ManipulationComponent)
	{
		ManipulationComponent->SelectProperty(EPuzzleProperty::Red);
	}
}

void AJamPuzzleCharacter::HandleSelectBlue()
{
	if (ManipulationComponent)
	{
		ManipulationComponent->SelectProperty(EPuzzleProperty::Blue);
	}
}

void AJamPuzzleCharacter::HandleSelectGreen()
{
	if (ManipulationComponent)
	{
		ManipulationComponent->SelectProperty(EPuzzleProperty::Green);
	}
}

void AJamPuzzleCharacter::HandleConfirmManipulation()
{
	if (ManipulationComponent)
	{
		ManipulationComponent->ConfirmManipulation();
	}
}

void AJamPuzzleCharacter::HandleInteract()
{
	if (ManipulationComponent)
	{
		ManipulationComponent->Interact();
	}
}

void AJamPuzzleCharacter::HandleToggleOverview()
{
	if (bIsTraversingWallStairwell)
	{
		return;
	}
	if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
	{
		if (!PC->IsGameplayInputBlocked())
		{
			PC->ToggleCameraOverview();
		}
	}
}

void AJamPuzzleCharacter::HandlePanOverview(const FInputActionValue& Value)
{
	const float WheelDelta = Value.Get<float>();
	if (!FMath::IsNearlyZero(WheelDelta))
	{
		if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
		{
			if (!PC->IsGameplayInputBlocked())
			{
				PC->PanOverviewCamera(WheelDelta);
			}
		}
	}
}

void AJamPuzzleCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	FootstepDistanceAccum = 0.0f;
	if (JumpSound && HasActorBegunPlay())
	{
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
		{
			AudioSub->PlayWorldSound(this, JumpSound, GetActorLocation(), TEXT("PlayerJump"));
		}
	}
#if !UE_BUILD_SHIPPING
	if (bLogJumpMetrics)
	{
		bTrackingJump = true;
		JumpStartLocation = GetActorLocation();
		JumpPeakZ = JumpStartLocation.Z;
	}
#endif
}

void AJamPuzzleCharacter::HandleWallStairwellUp()
{
	TryEnterWallStairwell(true);
}

void AJamPuzzleCharacter::HandleWallStairwellDown()
{
	TryEnterWallStairwell(false);
}

bool AJamPuzzleCharacter::TryEnterWallStairwell(bool bAscending)
{
	if (bIsTraversingWallStairwell)
	{
		return false;
	}

	if (const AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
	{
		if (PC->IsCameraOverviewActive() || PC->IsGameplayInputBlocked())
		{
			return false;
		}
	}

	UJamCharacterMovementComponent* JamMove = GetJamMovementComponent();
	if (!JamMove || !JamMove->IsMovingOnGround())
	{
		return false;
	}

	TArray<AActor*> OverlappingStairwells;
	GetOverlappingActors(OverlappingStairwells, AWallStairwellActor::StaticClass());

	AWallStairwellActor* MatchedStairwell = nullptr;
	for (AActor* OverActor : OverlappingStairwells)
	{
		AWallStairwellActor* Candidate = Cast<AWallStairwellActor>(OverActor);
		if (!IsValid(Candidate))
		{
			continue;
		}
		if (bAscending ? Candidate->IsActorAtBottomEntry(this) : Candidate->IsActorAtTopEntry(this))
		{
			MatchedStairwell = Candidate;
			break;
		}
	}

	if (!MatchedStairwell)
	{
		for (AActor* OverActor : OverlappingStairwells)
		{
			if (const AWallStairwellActor* Candidate = Cast<AWallStairwellActor>(OverActor))
			{
				FVector DummyDoorway = FVector::ZeroVector;
				if (Candidate->IsActorAtLockedDoorway(this, DummyDoorway))
				{
					if (LockedStairwellSound && HasActorBegunPlay())
					{
						if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
						{
							AudioSub->Play2DSound(this, LockedStairwellSound, TEXT("StairwellLocked"));
						}
					}
					break;
				}
			}
		}
		return false;
	}

	const float HalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
	MatchedStairwell->BuildTraversalPath(bAscending, HalfHeight, WallStairwellWaypoints);
	if (WallStairwellWaypoints.Num() < 2)
	{
		return false;
	}

	// Carry any currently held Green block cleanly through the wall stairwell instead of dropping it at the doorway!
	CarriedStairwellBlock.Reset();
	CarriedBlockOffsetX = 0.0f;
	CarriedBlockOffsetZ = 0.0f;
	if (ManipulationComponent)
	{
		if (APropertyBlock* Held = ManipulationComponent->GetHeldBlock())
		{
			if (IsValid(Held) && Held->IsAlive() && Held->CanGrab())
			{
				const float TestOffsetX = FMath::Clamp(Held->GetActorLocation().X - GetActorLocation().X, -150.0f, 150.0f);
				const float TestOffsetZ = (Held->GetBlockDimensions().Z * 0.5f) - HalfHeight;
				FVector SafeExitLoc = FVector::ZeroVector;
				if (!FindSafeStairwellCarriedPlacement(MatchedStairwell, Held, WallStairwellWaypoints.Last(), TestOffsetX, TestOffsetZ, SafeExitLoc))
				{
					WallStairwellWaypoints.Reset();
					ManipulationComponent->NotifyExternalFeedback(false, EManipulationRejectionReason::InvalidForAction,
						TEXT("Destination Blocked — No room for held Green block at stairwell exit (Press E to drop)"));
					if (LockedStairwellSound && HasActorBegunPlay())
					{
						if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
						{
							AudioSub->Play2DSound(this, LockedStairwellSound, TEXT("StairwellBlocked"));
						}
					}
					return false;
				}

				CarriedStairwellBlock = Held;
				CarriedBlockOffsetX = TestOffsetX;
				CarriedBlockOffsetZ = TestOffsetZ;
				Held->SetCarriedInWallStairwell(true);
				ManipulationComponent->SetHoldingInWallStairwell(true);
			}
			else
			{
				ManipulationComponent->ReleaseHeldBlock();
			}
		}
		ManipulationComponent->SetManipulationLockReason(EManipulationLockReason::WallStairwell, true);
	}

	// Start cleanly from the player's current X so there is no snap before entering the doorway.
	WallStairwellWaypoints[0] = GetActorLocation();
	ActiveWallStairwell = MatchedStairwell;
	CurrentStairwellWaypointIndex = 1;
	bIsTraversingWallStairwell = true;

	JamMove->StopMovementImmediately();
	JamMove->SetMovementMode(MOVE_None);
	SetActorEnableCollision(false);

	OnWallStairwellTraversalChanged.Broadcast(true);
	if (WallStairwellSound && HasActorBegunPlay())
	{
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
		{
			AudioSub->PlayWorldSound(this, WallStairwellSound, GetActorLocation(), TEXT("WallStairwell"), 0.96f, 0.94f);
		}
	}
	RefreshWallStairwellHint();
	return true;
}

FString AJamPuzzleCharacter::GetWallStairwellHintText() const
{
	return GetWallStairwellPromptState().HintText;
}

FWallStairwellPromptState AJamPuzzleCharacter::GetWallStairwellPromptState() const
{
	FWallStairwellPromptState State;
	if (bIsTraversingWallStairwell)
	{
		State.bHasPrompt = true;
		State.bIsTraversing = true;
		State.HintText = TEXT("Walking Wall Stairs...");
		State.DoorwayWorldLocation = GetActorLocation();
		return State;
	}

	if (const AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
	{
		if (PC->IsGameplayInputBlocked() || PC->IsCameraOverviewActive())
		{
			return State;
		}
	}

	TArray<AActor*> OverlappingStairwells;
	GetOverlappingActors(OverlappingStairwells, AWallStairwellActor::StaticClass());
	for (AActor* OverActor : OverlappingStairwells)
	{
		if (const AWallStairwellActor* Stairwell = Cast<AWallStairwellActor>(OverActor))
		{
			if (Stairwell->IsActorAtBottomEntry(this))
			{
				State.bHasPrompt = true;
				State.bIsAvailable = true;
				State.HintText = TEXT("[W] Enter Wall Stairs");
				State.DoorwayWorldLocation = Stairwell->GetBottomThresholdWorld();
				return State;
			}
			if (Stairwell->IsActorAtTopEntry(this))
			{
				State.bHasPrompt = true;
				State.bIsAvailable = true;
				State.HintText = TEXT("[S] Descend Wall Stairs");
				State.DoorwayWorldLocation = Stairwell->GetTopThresholdWorld();
				return State;
			}
			FVector LockedDoorLoc = FVector::ZeroVector;
			if (Stairwell->IsActorAtLockedDoorway(this, LockedDoorLoc))
			{
				State.bHasPrompt = true;
				State.bIsAvailable = false;
				State.HintText = TEXT("Wall Stairs Locked (Requires Mechanism)");
				State.DoorwayWorldLocation = LockedDoorLoc;
				return State;
			}
		}
	}
	return State;
}

FVector AJamPuzzleCharacter::GetWallStairwellPromptWorldLocation() const
{
	return GetWallStairwellPromptState().DoorwayWorldLocation;
}

void AJamPuzzleCharacter::RefreshWallStairwellHint()
{
	const FWallStairwellPromptState NewState = GetWallStairwellPromptState();
	if (!NewState.HintText.Equals(CachedWallStairwellHint, ESearchCase::CaseSensitive))
	{
		CachedWallStairwellHint = NewState.HintText;
		OnWallStairwellHintChanged.Broadcast(CachedWallStairwellHint);
	}

	const bool bStateChanged =
		NewState.bHasPrompt != CachedWallStairwellPromptState.bHasPrompt ||
		NewState.bIsTraversing != CachedWallStairwellPromptState.bIsTraversing ||
		NewState.bIsAvailable != CachedWallStairwellPromptState.bIsAvailable ||
		!NewState.HintText.Equals(CachedWallStairwellPromptState.HintText, ESearchCase::CaseSensitive) ||
		!NewState.DoorwayWorldLocation.Equals(CachedWallStairwellPromptState.DoorwayWorldLocation, 1.0f);

	if (bStateChanged)
	{
		CachedWallStairwellPromptState = NewState;
		OnWallStairwellPromptStateChanged.Broadcast(CachedWallStairwellPromptState);
	}
}

void AJamPuzzleCharacter::CancelWallStairwellTraversal()
{
	if (!bIsTraversingWallStairwell)
	{
		RefreshWallStairwellHint();
		return;
	}
	FinishWallStairwellTraversal();
}

void AJamPuzzleCharacter::UpdateWallStairwellTraversal(float DeltaSeconds)
{
	AWallStairwellActor* Stairwell = ActiveWallStairwell.Get();
	if (!bIsTraversingWallStairwell || !IsValid(Stairwell) || !WallStairwellWaypoints.IsValidIndex(CurrentStairwellWaypointIndex))
	{
		FinishWallStairwellTraversal();
		return;
	}

	const float Speed = FMath::Max(50.0f, Stairwell->TraversalSpeed);
	float RemainingMove = Speed * DeltaSeconds;
	FVector CurrentPos = GetActorLocation();

	while (RemainingMove > 0.0f && WallStairwellWaypoints.IsValidIndex(CurrentStairwellWaypointIndex))
	{
		const FVector TargetPos = WallStairwellWaypoints[CurrentStairwellWaypointIndex];
		const float Dist = FVector::Dist(CurrentPos, TargetPos);
		if (Dist <= RemainingMove)
		{
			CurrentPos = TargetPos;
			RemainingMove -= Dist;
			++CurrentStairwellWaypointIndex;
		}
		else
		{
			CurrentPos += (TargetPos - CurrentPos).GetSafeNormal() * RemainingMove;
			RemainingMove = 0.0f;
		}
	}

	SetActorLocation(CurrentPos, false, nullptr, ETeleportType::TeleportPhysics);
	if (APropertyBlock* Carried = CarriedStairwellBlock.Get())
	{
		Carried->SetActorLocation(CurrentPos + FVector(CarriedBlockOffsetX, 0.0f, CarriedBlockOffsetZ), false, nullptr, ETeleportType::TeleportPhysics);
	}

	if (!WallStairwellWaypoints.IsValidIndex(CurrentStairwellWaypointIndex))
	{
		FinishWallStairwellTraversal();
	}
}

bool AJamPuzzleCharacter::FindSafeStairwellCarriedPlacement(const AWallStairwellActor* Stairwell, const APropertyBlock* Carried, const FVector& DestPlayerPos, float BlockOffsetX, float BlockOffsetZ, FVector& OutChosenLoc) const
{
	UWorld* World = GetWorld();
	if (!World || !IsValid(Carried))
	{
		return false;
	}

	const float CapRadius = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleRadius() : 42.0f;
	const FVector BlockHalf = Carried->GetBlockDimensions() * 0.5f;
	const FVector TestExt(FMath::Max(4.0f, BlockHalf.X - 2.0f), FMath::Max(4.0f, BlockHalf.Y - 2.0f), FMath::Max(4.0f, BlockHalf.Z - 2.5f));
	const float Sign = (BlockOffsetX >= 0.0f) ? 1.0f : -1.0f;
	const float MinSepOffset = CapRadius + BlockHalf.X + 4.0f;

	const TArray<float> CandidateOffsetsX = {
		BlockOffsetX,
		-BlockOffsetX,
		Sign * MinSepOffset,
		-Sign * MinSepOffset
	};

	FCollisionQueryParams Params(SCENE_QUERY_STAT(StairwellExitBlockPlace), false, this);
	Params.AddIgnoredActor(Carried);
	if (IsValid(Stairwell))
	{
		Params.AddIgnoredActor(Stairwell);
	}

	for (const float CandX : CandidateOffsetsX)
	{
		// Keep clear of destination capsule footprint.
		if (FMath::Abs(CandX) + 0.5f < CapRadius + BlockHalf.X)
		{
			continue;
		}

		FVector CandLoc(DestPlayerPos.X + CandX, 0.0f, DestPlayerPos.Z + BlockOffsetZ);
		const FCollisionShape BlockShape = FCollisionShape::MakeBox(TestExt);
		if (World->OverlapBlockingTestByChannel(CandLoc, Carried->GetActorQuat(), ECC_WorldStatic, BlockShape, Params) ||
			World->OverlapBlockingTestByChannel(CandLoc, Carried->GetActorQuat(), ECC_WorldDynamic, BlockShape, Params))
		{
			continue;
		}

		// Require floor support beneath candidate destination so blocks are never placed floating over void or unsupported pits.
		const FVector FloorSweepExt(FMath::Max(4.0f, BlockHalf.X - 4.0f), FMath::Max(4.0f, BlockHalf.Y - 4.0f), FMath::Max(2.0f, BlockHalf.Z - 1.0f));
		FHitResult FloorHit;
		bool bHasFloor = World->SweepSingleByChannel(FloorHit, CandLoc + FVector(0.0f, 0.0f, 4.0f), CandLoc - FVector(0.0f, 0.0f, 24.0f),
			Carried->GetActorQuat(), ECC_WorldStatic, FCollisionShape::MakeBox(FloorSweepExt), Params);
		if (!bHasFloor || !FloorHit.bBlockingHit || FloorHit.ImpactNormal.Z <= 0.5f)
		{
			bHasFloor = World->SweepSingleByChannel(FloorHit, CandLoc + FVector(0.0f, 0.0f, 4.0f), CandLoc - FVector(0.0f, 0.0f, 24.0f),
				Carried->GetActorQuat(), ECC_WorldDynamic, FCollisionShape::MakeBox(FloorSweepExt), Params);
		}
		if (bHasFloor && FloorHit.bBlockingHit && FloorHit.ImpactNormal.Z > 0.5f)
		{
			CandLoc.Z = FloorHit.Location.Z + 0.5f;
			OutChosenLoc = CandLoc;
			return true;
		}
	}

	return false;
}

void AJamPuzzleCharacter::FinishWallStairwellTraversal()
{
	const AWallStairwellActor* CompletedStairwell = ActiveWallStairwell.Get();
	const bool bWasTraversing = bIsTraversingWallStairwell;
	bIsTraversingWallStairwell = false;
	ActiveWallStairwell.Reset();
	WallStairwellWaypoints.Reset();
	CurrentStairwellWaypointIndex = 0;

	SetActorEnableCollision(true);

	if (UJamCharacterMovementComponent* JamMove = GetJamMovementComponent())
	{
		JamMove->ApplyPlaneConstraintAndSnap();
		JamMove->SetMovementMode(MOVE_Walking);
		JamMove->bForceNextFloorCheck = true;
	}

	bool bDropHeldAfterExit = false;
	if (APropertyBlock* Carried = CarriedStairwellBlock.Get())
	{
		FVector ChosenLoc = Carried->GetActorLocation();
		if (FindSafeStairwellCarriedPlacement(CompletedStairwell, Carried, GetActorLocation(), CarriedBlockOffsetX, CarriedBlockOffsetZ, ChosenLoc))
		{
			Carried->SetActorLocation(ChosenLoc, false, nullptr, ETeleportType::TeleportPhysics);
			Carried->SetCarriedInWallStairwell(false);
		}
		else
		{
			// Exit became blocked mid-climb: never embed inside walls/gates/player; release grip cleanly at safe location.
			Carried->SetCarriedInWallStairwell(false);
			bDropHeldAfterExit = true;
		}
	}
	CarriedStairwellBlock.Reset();
	CarriedBlockOffsetX = 0.0f;
	CarriedBlockOffsetZ = 0.0f;

	if (ManipulationComponent)
	{
		ManipulationComponent->SetHoldingInWallStairwell(false);
		if (bDropHeldAfterExit)
		{
			ManipulationComponent->ReleaseHeldBlock();
		}
		ManipulationComponent->SetManipulationLockReason(EManipulationLockReason::WallStairwell, false);
	}

	if (bWasTraversing)
	{
		OnWallStairwellTraversalChanged.Broadcast(false);
		if (LandSound && HasActorBegunPlay())
		{
			if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
			{
				AudioSub->PlayWorldSound(this, LandSound, GetActorLocation(), TEXT("WallStairwellExit"), 0.85f, 0.92f);
			}
		}
		TriggerRobotChatter(1, false);
	}
	RefreshWallStairwellHint();
}

void AJamPuzzleCharacter::QueueRobotSyllable(float DelaySeconds, float PitchMultiplier, float VolumeMultiplier, bool bUseCuriousVoice)
{
	FRobotChatterNote Note;
	Note.DelayRemaining = FMath::Max(0.0f, DelaySeconds);
	Note.Pitch = FMath::Clamp(PitchMultiplier, 0.55f, 2.0f);
	Note.Volume = FMath::Clamp(VolumeMultiplier, 0.05f, 0.85f);
	Note.bUseCuriousVoice = bUseCuriousVoice;
	PendingChatterNotes.Add(Note);
}

void AJamPuzzleCharacter::TriggerRobotChatter(int32 PhraseVariant, bool bBypassCooldown)
{
	if (!bEnableRobotChatter || !HasActorBegunPlay() || (!ChatterPrimarySound && !ChatterCuriousSound))
	{
		return;
	}
	if (!bBypassCooldown && LastChatterCooldownRemaining > 0.0f)
	{
		return;
	}
	if (const AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
	{
		if (PC->IsGameplayInputBlocked() || PC->IsCameraOverviewActive())
		{
			return;
		}
	}
	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GI = World->GetGameInstance())
		{
			if (const UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
			{
				if (RunSub->IsPaused() || RunSub->IsTutorialModalActive() || RunSub->GetRoomLifecycleState() != ERoomLifecycleState::Playing)
				{
					return;
				}
			}
		}
	}

	PendingChatterNotes.Reset();
	LastChatterCooldownRemaining = 3.2f;

	switch (PhraseVariant)
	{
	case 1: // Excited / cheerful action chirp ("boop-bwee!")
		QueueRobotSyllable(0.00f, 1.32f, 0.34f, false);
		QueueRobotSyllable(0.09f, 1.58f, 0.32f, true);
		break;
	case 2: // Confused / denied mumble ("bu-uh?")
		QueueRobotSyllable(0.00f, 1.04f, 0.30f, false);
		QueueRobotSyllable(0.11f, 0.80f, 0.28f, false);
		break;
	case 3: // Holding / effort chirp ("hmm-bip!")
		QueueRobotSyllable(0.00f, 1.18f, 0.30f, false);
		QueueRobotSyllable(0.08f, 1.44f, 0.30f, false);
		break;
	case 0:
	default: // Expressive idle / curious mumble ("bip-boop-bwee?")
	{
		const int32 Variant = ChatterPatternCursor % 3;
		++ChatterPatternCursor;
		if (Variant == 0)
		{
			QueueRobotSyllable(0.00f, 1.34f, 0.30f, false);
			QueueRobotSyllable(0.09f, 1.16f, 0.28f, false);
			QueueRobotSyllable(0.18f, 1.54f, 0.32f, true);
		}
		else if (Variant == 1)
		{
			QueueRobotSyllable(0.00f, 1.48f, 0.28f, false);
			QueueRobotSyllable(0.08f, 1.62f, 0.30f, false);
			QueueRobotSyllable(0.17f, 1.24f, 0.28f, false);
			QueueRobotSyllable(0.27f, 1.40f, 0.26f, true);
		}
		else
		{
			QueueRobotSyllable(0.00f, 1.18f, 0.30f, false);
			QueueRobotSyllable(0.10f, 1.42f, 0.32f, true);
		}
		break;
	}
	}
}

void AJamPuzzleCharacter::UpdateRobotChatter(float DeltaSeconds)
{
	if (LastChatterCooldownRemaining > 0.0f)
	{
		LastChatterCooldownRemaining = FMath::Max(0.0f, LastChatterCooldownRemaining - DeltaSeconds);
	}

	bool bCanChatterNow = bEnableRobotChatter && HasActorBegunPlay() && !bIsTraversingWallStairwell;
	if (const AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
	{
		if (PC->IsGameplayInputBlocked() || PC->IsCameraOverviewActive())
		{
			bCanChatterNow = false;
		}
	}
	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GI = World->GetGameInstance())
		{
			if (const UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
			{
				if (RunSub->IsPaused() || RunSub->IsTutorialModalActive() || RunSub->GetRoomLifecycleState() != ERoomLifecycleState::Playing)
				{
					bCanChatterNow = false;
				}
			}
		}
	}

	if (!bCanChatterNow)
	{
		return;
	}

	for (int32 i = PendingChatterNotes.Num() - 1; i >= 0; --i)
	{
		PendingChatterNotes[i].DelayRemaining -= DeltaSeconds;
		if (PendingChatterNotes[i].DelayRemaining <= 0.0f)
		{
			const FRobotChatterNote Note = PendingChatterNotes[i];
			PendingChatterNotes.RemoveAtSwap(i);
			USoundBase* VoiceSound = (Note.bUseCuriousVoice && ChatterCuriousSound) ? ChatterCuriousSound.Get() : ChatterPrimarySound.Get();
			if (VoiceSound)
			{
				if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
				{
					AudioSub->PlayWorldSound(this, VoiceSound, GetActorLocation() + FVector(0.0f, 0.0f, 45.0f), TEXT("RobotChatter"), Note.Volume, Note.Pitch);
				}
			}
		}
	}

	IdleChatterCountdown -= DeltaSeconds;
	if (IdleChatterCountdown <= 0.0f)
	{
		IdleChatterCountdown = FMath::FRandRange(12.5f, 18.5f);
		TriggerRobotChatter(0, false);
	}
}

void AJamPuzzleCharacter::HandleManipulationFeedbackForChatter(bool bSucceeded, EManipulationRejectionReason RejectionReason, const FString&)
{
	if (!bSucceeded && RejectionReason != EManipulationRejectionReason::NoTarget && RejectionReason != EManipulationRejectionReason::SameProperty)
	{
		TriggerRobotChatter(2, false);
	}
}

void AJamPuzzleCharacter::HandleHeldBlockChangedForChatter(APropertyBlock* NewHeldBlock)
{
	if (NewHeldBlock)
	{
		TriggerRobotChatter(3, false);
	}
}

void AJamPuzzleCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (bIsTraversingWallStairwell)
	{
		UpdateWallStairwellTraversal(DeltaSeconds);
		FootstepDistanceAccum = 0.0f;
		LastFootstepActorX = GetActorLocation().X;
	}
	else
	{
		const UJamCharacterMovementComponent* JamMove = GetJamMovementComponent();
		const bool bHoldingCube = ManipulationComponent && ManipulationComponent->IsHoldingBlock();
		const float CurrentX = GetActorLocation().X;
		if (JamMove && JamMove->IsMovingOnGround())
		{
			if (!bHasFootstepSampleX)
			{
				LastFootstepActorX = CurrentX;
				bHasFootstepSampleX = true;
			}
			const float StepAbsX = bHoldingCube
				? FMath::Abs(ManipulationComponent->GetGrabTravelSpeed()) * DeltaSeconds
				: FMath::Abs(CurrentX - LastFootstepActorX);
			LastFootstepActorX = CurrentX;
			if (StepAbsX > 0.05f && StepAbsX <= JamMove->MaxWalkSpeed * DeltaSeconds + 2.0f && (bHoldingCube || FMath::Abs(GetVelocity().X) > 40.0f) && FootstepSounds.Num() > 0)
			{
				FootstepDistanceAccum += StepAbsX;
				if (FootstepDistanceAccum >= FMath::Max(40.0f, FootstepStrideDistance * (bHoldingCube ? 0.62f : 1.0f)))
				{
					FootstepDistanceAccum = 0.0f;
					const int32 CurrentStepParity = FootstepSoundIndex % 2;
					USoundBase* StepSound = FootstepSounds[FootstepSoundIndex % FootstepSounds.Num()].Get();
					FootstepSoundIndex = (FootstepSoundIndex + 1) % FootstepSounds.Num();
					if (StepSound && HasActorBegunPlay())
					{
						if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
						{
							const float HalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
							const FVector FootLocation = GetActorLocation() - FVector(0.0f, 0.0f, HalfHeight);
							const float HoldScale = bHoldingCube ? 0.85f : 1.0f;
							AudioSub->PlayWorldSound(this, StepSound, FootLocation, TEXT("Footstep"), FootstepVolume * 0.85f * HoldScale, 1.18f);
							if (FootstepServoSound)
							{
								const float ServoPitch = (CurrentStepParity == 0) ? 1.48f : 1.64f;
								AudioSub->PlayWorldSound(this, FootstepServoSound, FootLocation, TEXT("FootstepServo"), FootstepVolume * 0.45f * HoldScale, ServoPitch);
							}
						}
					}
				}
			}
		}
		else
		{
			FootstepDistanceAccum = 0.0f;
			LastFootstepActorX = CurrentX;
		}
	}
	RefreshWallStairwellHint();
	UpdateRobotChatter(DeltaSeconds);
#if !UE_BUILD_SHIPPING
	if (bTrackingJump)
	{
		JumpPeakZ = FMath::Max(JumpPeakZ, GetActorLocation().Z);
	}
#endif
}

void AJamPuzzleCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	FootstepDistanceAccum = 0.0f;
	LastFootstepActorX = GetActorLocation().X;
	if (LandSound && HasActorBegunPlay() && !bIsTraversingWallStairwell)
	{
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
		{
			const float HalfHeight = GetCapsuleComponent() ? GetCapsuleComponent()->GetScaledCapsuleHalfHeight() : 90.0f;
			AudioSub->PlayWorldSound(this, LandSound, GetActorLocation() - FVector(0.0f, 0.0f, HalfHeight), TEXT("PlayerLand"), 0.85f);
		}
	}
#if !UE_BUILD_SHIPPING
	if (bTrackingJump && bLogJumpMetrics)
	{
		const FVector EndLoc = GetActorLocation();
		const float HeightGained = JumpPeakZ - JumpStartLocation.Z;
		const float HorizontalSpan = FMath::Abs(EndLoc.X - JumpStartLocation.X);
		UE_LOG(LogTemp, Log, TEXT("[JumpMetrics] Height=%.1f cm | Horizontal=%.1f cm | StartZ=%.1f -> EndZ=%.1f"),
			HeightGained, HorizontalSpan, JumpStartLocation.Z, EndLoc.Z);
		bTrackingJump = false;
	}
#endif
}
