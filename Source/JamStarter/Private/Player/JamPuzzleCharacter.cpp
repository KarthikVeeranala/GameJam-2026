#include "Player/JamPuzzleCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "Materials/MaterialInterface.h"
#include "Player/JamCharacterMovementComponent.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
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
	}
}

void AJamPuzzleCharacter::HandleMove(const FInputActionValue& Value)
{
	if (const AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
	{
		if (PC->IsCameraOverviewActive())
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
	if (const AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
	{
		if (PC->IsCameraOverviewActive())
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
	if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
	{
		PC->ToggleCameraOverview();
	}
}

void AJamPuzzleCharacter::HandlePanOverview(const FInputActionValue& Value)
{
	const float WheelDelta = Value.Get<float>();
	if (!FMath::IsNearlyZero(WheelDelta))
	{
		if (AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetController()))
		{
			PC->PanOverviewCamera(WheelDelta);
		}
	}
}

void AJamPuzzleCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
#if !UE_BUILD_SHIPPING
	if (bLogJumpMetrics)
	{
		bTrackingJump = true;
		JumpStartLocation = GetActorLocation();
		JumpPeakZ = JumpStartLocation.Z;
	}
#endif
}

void AJamPuzzleCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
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
