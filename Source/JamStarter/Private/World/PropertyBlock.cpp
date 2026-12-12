#include "World/PropertyBlock.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/JamCharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "World/RoomManager.h"

APropertyBlock::APropertyBlock()
{
	PrimaryActorTick.bCanEverTick = false;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	BlockMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlockMesh"));
	BlockMesh->SetupAttachment(RootScene);
	BlockMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BlockMesh->SetGenerateOverlapEvents(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		BlockMesh->SetStaticMesh(CubeMeshFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (DefaultMatFinder.Succeeded())
	{
		BaseMaterial = DefaultMatFinder.Object;
	}

	SymbolText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("SymbolText"));
	SymbolText->SetupAttachment(RootScene);
	SymbolText->SetHorizontalAlignment(EHTA_Center);
	SymbolText->SetVerticalAlignment(EVRTA_TextCenter);
	SymbolText->SetWorldSize(42.0f);
	SymbolText->SetTextRenderColor(FColor::White);
	SymbolText->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	LockTrimMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LockTrimMesh"));
	LockTrimMesh->SetupAttachment(RootScene);
	LockTrimMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LockTrimMesh->SetGenerateOverlapEvents(false);
	LockTrimMesh->SetVisibility(false);
	if (CubeMeshFinder.Succeeded())
	{
		LockTrimMesh->SetStaticMesh(CubeMeshFinder.Object);
	}

	LockIndicatorText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("LockIndicatorText"));
	LockIndicatorText->SetupAttachment(RootScene);
	LockIndicatorText->SetHorizontalAlignment(EHTA_Center);
	LockIndicatorText->SetVerticalAlignment(EVRTA_TextCenter);
	LockIndicatorText->SetWorldSize(14.0f);
	LockIndicatorText->SetTextRenderColor(FColor(255, 224, 120));
	LockIndicatorText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LockIndicatorText->SetVisibility(false);

	LaserTargetCollider = CreateDefaultSubobject<UBoxComponent>(TEXT("LaserTargetCollider"));
	LaserTargetCollider->SetupAttachment(RootScene);
	LaserTargetCollider->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	LaserTargetCollider->SetCollisionResponseToAllChannels(ECR_Ignore);
	LaserTargetCollider->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	LaserTargetCollider->SetGenerateOverlapEvents(false);

	TopSupportCollider = CreateDefaultSubobject<UBoxComponent>(TEXT("TopSupportCollider"));
	TopSupportCollider->SetupAttachment(RootScene);
	TopSupportCollider->SetCollisionProfileName(TEXT("BlockAll"));
	TopSupportCollider->CanCharacterStepUpOn = ECB_Yes;
	TopSupportCollider->SetGenerateOverlapEvents(false);

	BodyCollider = CreateDefaultSubobject<UBoxComponent>(TEXT("BodyCollider"));
	BodyCollider->SetupAttachment(RootScene);
	BodyCollider->SetCollisionProfileName(TEXT("BlockAll"));
	BodyCollider->CanCharacterStepUpOn = ECB_No;
	BodyCollider->SetWalkableSlopeOverride(FWalkableSlopeOverride(WalkableSlope_Unwalkable, 0.0f));
	BodyCollider->ComponentTags.Add(UJamCharacterMovementComponent::NonBlueBodyTag);
	BodyCollider->SetGenerateOverlapEvents(true);

	RedTopTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("RedTopTrigger"));
	RedTopTrigger->SetupAttachment(RootScene);
	RedTopTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RedTopTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	RedTopTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	RedTopTrigger->SetGenerateOverlapEvents(true);

	SyncDimensionsAndSymbol();
	UpdateCollisionState();
}

void APropertyBlock::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	BlockDimensions.X = FMath::Max(20.0f, BlockDimensions.X);
	BlockDimensions.Y = FMath::Max(20.0f, BlockDimensions.Y);
	BlockDimensions.Z = FMath::Max(20.0f, BlockDimensions.Z);

	SyncDimensionsAndSymbol();
	UpdateVisualAppearance();
	UpdateCollisionState();
}

void APropertyBlock::BeginPlay()
{
	Super::BeginPlay();

	if (RedTopTrigger)
	{
		RedTopTrigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &APropertyBlock::HandleRedTopBeginOverlap);
	}

	bIsAlive = true;
	bIsPropertyLocked = false;
	LockedProperty = EPuzzleProperty::Neutral;
	SyncDimensionsAndSymbol();

	if (ARoomManager* RoomManager = ARoomManager::FindForWorld(GetWorld()))
	{
		RoomManager->RegisterBlock(this);
	}
	else
	{
		CurrentProperty = EPuzzleProperty::Neutral;
		UpdateVisualAppearance();
		UpdateCollisionState();
		UE_LOG(LogTemp, Error, TEXT("[PropertyBlock] '%s' could not find ARoomManager in world '%s'. Block remains Neutral."),
			*GetName(), *GetNameSafe(GetWorld()));
	}
}

void APropertyBlock::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (RedTopTrigger)
	{
		RedTopTrigger->OnComponentBeginOverlap.RemoveDynamic(this, &APropertyBlock::HandleRedTopBeginOverlap);
	}

	if (ARoomManager* RoomManager = ARoomManager::FindForWorld(GetWorld()))
	{
		RoomManager->UnregisterBlock(this);
	}

	Super::EndPlay(EndPlayReason);
}

bool APropertyBlock::WouldPropertyTriggerLock(EPuzzleProperty CandidateProperty) const
{
	return bIsAlive &&
		!bIsPropertyLocked &&
		bCanPermanentlyLockProperty &&
		JamPuzzleUtils::IsSelectableProperty(CandidateProperty) &&
		JamPuzzleUtils::IsPropertyInMask(AllowedLockProperties, CandidateProperty);
}

bool APropertyBlock::ApplyProperty(EPuzzleProperty NewProperty, bool bFromPlayerManipulation)
{
	if (!bIsAlive || bIsPropertyLocked)
	{
		return false;
	}

	const bool bWasBlue = (CurrentProperty == EPuzzleProperty::Blue);
	const bool bPropertyChanged = (CurrentProperty != NewProperty);
	CurrentProperty = NewProperty;

	const bool bShouldLockNow = bFromPlayerManipulation && WouldPropertyTriggerLock(NewProperty);
	if (bShouldLockNow)
	{
		bIsPropertyLocked = true;
		LockedProperty = NewProperty;
	}

	UpdateVisualAppearance();
	UpdateCollisionState();

	if (bWasBlue && CurrentProperty != EPuzzleProperty::Blue)
	{
		NotifyStandingCharactersOfSupportLoss();
	}
	else if (!bWasBlue && CurrentProperty == EPuzzleProperty::Blue)
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<ACharacter> It(World); It; ++It)
			{
				if (ACharacter* Char = *It)
				{
					if (UJamCharacterMovementComponent* JamMove = Cast<UJamCharacterMovementComponent>(Char->GetCharacterMovement()))
					{
						JamMove->NotifyBlockBecameBlue(BodyCollider, TopSupportCollider);
					}
				}
			}
		}
	}

	if (bPropertyChanged)
	{
		OnBlockPropertyApplied.Broadcast(CurrentProperty);
	}

	if (bShouldLockNow)
	{
		if (LockConfirmSound)
		{
			UGameplayStatics::PlaySound2D(this, LockConfirmSound);
		}
		OnPropertyLocked.Broadcast(this, Group, LockedProperty);
	}

	return bPropertyChanged || bShouldLockNow;
}

void APropertyBlock::DestroyInstance()
{
	if (!bIsAlive)
	{
		return;
	}

	bIsAlive = false;
	bIsPreviewHighlighted = false;
	PreviewHighlightProperty = EPuzzleProperty::Neutral;
	NotifyStandingCharactersOfSupportLoss();
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<ACharacter> It(World); It; ++It)
		{
			if (ACharacter* Char = *It)
			{
				if (UJamCharacterMovementComponent* JamMove = Cast<UJamCharacterMovementComponent>(Char->GetCharacterMovement()))
				{
					JamMove->NotifyBlockDestroyed(BodyCollider, TopSupportCollider);
				}
			}
		}
	}
	UpdateCollisionState();

	if (BlockMesh)
	{
		BlockMesh->SetVisibility(false, true);
	}
	if (SymbolText)
	{
		SymbolText->SetVisibility(false, true);
	}
	if (LockTrimMesh)
	{
		LockTrimMesh->SetVisibility(false, true);
	}
	if (LockIndicatorText)
	{
		LockIndicatorText->SetVisibility(false, true);
	}
	SetActorEnableCollision(false);

	OnBlockDestroyed.Broadcast(this);
}

void APropertyBlock::RestoreFromEntrySnapshot(const FTransform& InitialTransform, EPuzzleProperty RestoredProperty)
{
	bIsAlive = true;
	bIsPropertyLocked = false;
	LockedProperty = EPuzzleProperty::Neutral;
	bIsPreviewHighlighted = false;
	PreviewHighlightProperty = EPuzzleProperty::Neutral;
	CurrentProperty = RestoredProperty;

	SetActorTransform(InitialTransform, false, nullptr, ETeleportType::TeleportPhysics);

	if (BlockMesh)
	{
		BlockMesh->SetVisibility(true, true);
	}
	if (SymbolText)
	{
		SymbolText->SetVisibility(true, true);
	}
	SetActorEnableCollision(true);

	SyncDimensionsAndSymbol();
	UpdateVisualAppearance();
	UpdateCollisionState();

	OnBlockPropertyApplied.Broadcast(CurrentProperty);
}

#if WITH_AUTOMATION_TESTS
void APropertyBlock::ConfigureForTest(EPuzzleGroup InGroup, FName InBlockId, const FVector& InDimensions)
{
	Group = InGroup;
	BlockId = InBlockId;
	BlockDimensions = FVector(FMath::Max(20.0f, InDimensions.X), FMath::Max(20.0f, InDimensions.Y), FMath::Max(20.0f, InDimensions.Z));
	SyncDimensionsAndSymbol();
}

void APropertyBlock::ConfigureLockingForTest(bool bInCanLock, uint8 InAllowedLockPropertiesMask)
{
	bCanPermanentlyLockProperty = bInCanLock;
	AllowedLockProperties = InAllowedLockPropertiesMask;
	SyncDimensionsAndSymbol();
	UpdateVisualAppearance();
}
#endif

void APropertyBlock::HandleRedTopBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (!bIsAlive || CurrentProperty != EPuzzleProperty::Red)
	{
		return;
	}

	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (!Character || OtherComp != Character->GetRootComponent())
	{
		return;
	}

	// Only trigger destruction when the character contacts from above (prevents accidental side-brush destruction).
	const float TopZ = GetActorLocation().Z + (BlockDimensions.Z * 0.5f);
	const float CharFeetZ = Character->GetActorLocation().Z - Character->GetSimpleCollisionHalfHeight();
	const float VelZ = Character->GetVelocity().Z;

	if (CharFeetZ >= TopZ - 12.0f && VelZ <= 20.0f)
	{
		DestroyInstance();
	}
}

void APropertyBlock::SyncDimensionsAndSymbol()
{
	const FVector HalfExtents = BlockDimensions * 0.5f;
	const float CapThickness = FMath::Min(BlueTopCapThickness, HalfExtents.Z);
	const float BodyHeight = FMath::Max(2.0f, BlockDimensions.Z - CapThickness);
	const float BodyHalfZ = BodyHeight * 0.5f;
	const float CapHalfZ = CapThickness * 0.5f;

	if (BlockMesh)
	{
		// Engine BasicShapes/Cube is 100x100x100 cm.
		BlockMesh->SetRelativeScale3D(BlockDimensions / 100.0f);
		BlockMesh->SetRelativeLocation(FVector::ZeroVector);
	}

	if (LaserTargetCollider)
	{
		LaserTargetCollider->SetBoxExtent(HalfExtents);
		LaserTargetCollider->SetRelativeLocation(FVector::ZeroVector);
	}

	if (TopSupportCollider)
	{
		TopSupportCollider->SetBoxExtent(FVector(HalfExtents.X, HalfExtents.Y, CapHalfZ));
		TopSupportCollider->SetRelativeLocation(FVector(0.0f, 0.0f, HalfExtents.Z - CapHalfZ));
	}

	if (BodyCollider)
	{
		BodyCollider->SetBoxExtent(FVector(HalfExtents.X, HalfExtents.Y, BodyHalfZ));
		BodyCollider->SetRelativeLocation(FVector(0.0f, 0.0f, -CapHalfZ));
	}

	if (RedTopTrigger)
	{
		RedTopTrigger->SetBoxExtent(FVector(FMath::Max(5.0f, HalfExtents.X - 2.0f), HalfExtents.Y, 3.0f));
		RedTopTrigger->SetRelativeLocation(FVector(0.0f, 0.0f, HalfExtents.Z + 1.0f));
	}

	if (SymbolText)
	{
		SymbolText->SetText(FText::FromString(JamPuzzleUtils::GetGroupSymbolText(Group)));
		// Place on +Y face facing camera (+Y -> -Y, so text faces +Y via Yaw = 90).
		SymbolText->SetRelativeLocation(FVector(0.0f, HalfExtents.Y + 1.5f, bCanPermanentlyLockProperty ? FMath::Min(BlockDimensions.Z * 0.12f, 12.0f) : 0.0f));
		SymbolText->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
		const float MinFaceDim = FMath::Min(BlockDimensions.X, BlockDimensions.Z);
		SymbolText->SetWorldSize(FMath::Clamp(MinFaceDim * 0.42f, 18.0f, 58.0f));
	}

	if (LockTrimMesh)
	{
		// Slightly oversized outer Y/X bezel frame around block edge when lockable/locked.
		LockTrimMesh->SetRelativeScale3D(FVector((BlockDimensions.X + 4.0f) / 100.0f, (BlockDimensions.Y - 6.0f) / 100.0f, (BlockDimensions.Z + 4.0f) / 100.0f));
		LockTrimMesh->SetRelativeLocation(FVector::ZeroVector);
	}

	if (LockIndicatorText)
	{
		LockIndicatorText->SetRelativeLocation(FVector(0.0f, HalfExtents.Y + 2.0f, -FMath::Min(BlockDimensions.Z * 0.28f, 26.0f)));
		LockIndicatorText->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
		const float MinFaceDim = FMath::Min(BlockDimensions.X, BlockDimensions.Z);
		LockIndicatorText->SetWorldSize(FMath::Clamp(MinFaceDim * 0.16f, 9.0f, 18.0f));
	}
}

void APropertyBlock::UpdateVisualAppearance()
{
	if (!BlockMesh)
	{
		return;
	}

	if (!DynamicMaterial && BaseMaterial)
	{
		DynamicMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
		if (DynamicMaterial)
		{
			BlockMesh->SetMaterial(0, DynamicMaterial);
		}
	}

	if (DynamicMaterial)
	{
		DynamicMaterial->SetVectorParameterValue(ColorParameterName, GetColorForProperty(CurrentProperty));
		const bool bShowHighlight = bIsAlive && !bIsPropertyLocked && bIsPreviewHighlighted && JamPuzzleUtils::IsSelectableProperty(PreviewHighlightProperty);
		DynamicMaterial->SetVectorParameterValue(HighlightColorParameterName, bShowHighlight ? GetColorForProperty(PreviewHighlightProperty) : FLinearColor::Black);
		DynamicMaterial->SetScalarParameterValue(HighlightStrengthParameterName, bShowHighlight ? PreviewHighlightStrength : 0.0f);
	}

	const bool bShowLockUi = bIsAlive && (bCanPermanentlyLockProperty || bIsPropertyLocked);
	if (LockTrimMesh)
	{
		if (!LockTrimMaterial && BaseMaterial)
		{
			LockTrimMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			if (LockTrimMaterial)
			{
				LockTrimMesh->SetMaterial(0, LockTrimMaterial);
			}
		}
		if (LockTrimMaterial)
		{
			const FLinearColor TrimColor = bIsPropertyLocked
				? FLinearColor(0.95f, 0.80f, 0.18f, 1.0f)
				: FLinearColor(0.85f, 0.85f, 0.88f, 1.0f);
			LockTrimMaterial->SetVectorParameterValue(ColorParameterName, TrimColor);
			LockTrimMaterial->SetVectorParameterValue(HighlightColorParameterName, TrimColor);
			LockTrimMaterial->SetScalarParameterValue(HighlightStrengthParameterName, bIsPropertyLocked ? 0.55f : 0.15f);
		}
		LockTrimMesh->SetVisibility(bShowLockUi, true);
	}

	if (LockIndicatorText)
	{
		if (bShowLockUi)
		{
			if (bIsPropertyLocked)
			{
				LockIndicatorText->SetText(FText::FromString(FString::Printf(TEXT("[LOCKED: %s]"),
					*JamPuzzleUtils::GetPropertyDisplayText(LockedProperty).ToUpper())));
				LockIndicatorText->SetTextRenderColor(FColor(255, 224, 96));
			}
			else
			{
				FString AllowedStr;
				if (JamPuzzleUtils::IsPropertyInMask(AllowedLockProperties, EPuzzleProperty::Red)) { AllowedStr += TEXT("R"); }
				if (JamPuzzleUtils::IsPropertyInMask(AllowedLockProperties, EPuzzleProperty::Blue)) { AllowedStr += TEXT("B"); }
				if (JamPuzzleUtils::IsPropertyInMask(AllowedLockProperties, EPuzzleProperty::Green)) { AllowedStr += TEXT("G"); }
				LockIndicatorText->SetText(FText::FromString(FString::Printf(TEXT("OPEN LOCK (%s)"), AllowedStr.IsEmpty() ? TEXT("-") : *AllowedStr)));
				LockIndicatorText->SetTextRenderColor(FColor(225, 225, 235));
			}
		}
		LockIndicatorText->SetVisibility(bShowLockUi, true);
	}
}

void APropertyBlock::SetPreviewHighlight(bool bHighlighted, EPuzzleProperty InPreviewProperty)
{
	const bool bNewHighlight = bIsAlive && bHighlighted && JamPuzzleUtils::IsSelectableProperty(InPreviewProperty);
	const EPuzzleProperty NewProp = bNewHighlight ? InPreviewProperty : EPuzzleProperty::Neutral;

	if (bIsPreviewHighlighted == bNewHighlight && PreviewHighlightProperty == NewProp)
	{
		return;
	}

	bIsPreviewHighlighted = bNewHighlight;
	PreviewHighlightProperty = NewProp;
	UpdateVisualAppearance();
}

void APropertyBlock::UpdateCollisionState()
{
	if (!bIsAlive)
	{
		if (LaserTargetCollider) { LaserTargetCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		if (TopSupportCollider) { TopSupportCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		if (BodyCollider) { BodyCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		if (RedTopTrigger) { RedTopTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		return;
	}

	if (LaserTargetCollider)
	{
		LaserTargetCollider->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}

	if (TopSupportCollider)
	{
		TopSupportCollider->SetCollisionEnabled(CurrentProperty == EPuzzleProperty::Blue ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	}

	if (BodyCollider)
	{
		BodyCollider->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}

	if (RedTopTrigger)
	{
		RedTopTrigger->SetCollisionEnabled(CurrentProperty == EPuzzleProperty::Red ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	}
}

void APropertyBlock::NotifyStandingCharactersOfSupportLoss()
{
	UWorld* World = GetWorld();
	if (!World || !TopSupportCollider)
	{
		return;
	}

	for (TActorIterator<ACharacter> It(World); It; ++It)
	{
		if (ACharacter* Char = *It)
		{
			if (UJamCharacterMovementComponent* JamMove = Cast<UJamCharacterMovementComponent>(Char->GetCharacterMovement()))
			{
				JamMove->NotifyBlockSupportRemoved(TopSupportCollider, BodyCollider);
			}
		}
	}
}

FLinearColor APropertyBlock::GetColorForProperty(EPuzzleProperty Property) const
{
	switch (Property)
	{
	case EPuzzleProperty::Red:
		return RedColor;
	case EPuzzleProperty::Blue:
		return BlueColor;
	case EPuzzleProperty::Green:
		return GreenColor;
	case EPuzzleProperty::Neutral:
	default:
		return NeutralColor;
	}
}
