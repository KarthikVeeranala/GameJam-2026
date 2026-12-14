#include "World/PropertyBlock.h"
#include "Components/BoxComponent.h"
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
#include "EngineUtils.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/JamCharacterMovementComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "World/RoomManager.h"

APropertyBlock::APropertyBlock()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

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
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultDestroySound(TEXT("/Game/Audio/SFX/SFX_Red_Destroy.SFX_Red_Destroy"));
	if (DefaultDestroySound.Succeeded())
	{
		DestroySound = DefaultDestroySound.Get();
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
	BodyCollider->SetNotifyRigidBodyCollision(true);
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
	if (JamStone::UseCarvedStoneVisuals(this) && BlockMesh && !Artifact)
	{
		auto* Bevel = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Art/PuzzleBlocks/Meshes/SM_PuzzleBlock_Beveled.SM_PuzzleBlock_Beveled"));
		auto* Styled = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/PuzzleBlocks/M_PuzzleBlock_Styled.M_PuzzleBlock_Styled"));
		if (Styled)
		{
			if (Bevel && Bevel->GetBoundingBox().GetCenter().IsNearlyZero(.5) && Bevel->GetBoundingBox().GetSize().GetMin() > .01)
				BlockMesh->SetStaticMesh(Bevel);
			BaseMaterial = Styled;
			DynamicMaterial = nullptr;
			LockTrimMaterial = nullptr;
			Artifact = MakeShared<JamStone::FArtifact>();
			if (!Artifact->Build(BlockMesh, BlockDimensions, Group, bCanPermanentlyLockProperty))
			{
				Artifact.Reset();
			}
			else if (SymbolText)
			{
				// Bold carved 3D geometric emblems (X / Triangle / Circle) supersede flat TextRender glyphs.
				SymbolText->SetHiddenInGame(true);
			}
		}
	}
	if (!LockConfirmSound)
		LockConfirmSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_Confirm_Blue.SFX_Confirm_Blue"));
	ImpactSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_Land.SFX_Land"));

	if (RedTopTrigger)
	{
		RedTopTrigger->OnComponentBeginOverlap.AddUniqueDynamic(this, &APropertyBlock::HandleRedTopBeginOverlap);
	}
	if (BodyCollider)
	{
		BodyCollider->OnComponentHit.AddUniqueDynamic(this, &APropertyBlock::HandleBodyHit);
	}

	bIsAlive = true;
	bIsPropertyLocked = false;
	LockedProperty = EPuzzleProperty::Neutral;
	VerticalVelocityZ = 0.0f;
	bIsFallingUnderGravity = false;
	bIsHeldByPlayer = false;
	bIsCarriedInWallStairwell = false;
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
	WakeGravityUpdate();
}

void APropertyBlock::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (RedTopTrigger)
	{
		RedTopTrigger->OnComponentBeginOverlap.RemoveDynamic(this, &APropertyBlock::HandleRedTopBeginOverlap);
	}
	if (BodyCollider)
	{
		BodyCollider->OnComponentHit.RemoveDynamic(this, &APropertyBlock::HandleBodyHit);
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

	const bool bHadTopSupport = TopSupportCollider && TopSupportCollider->IsCollisionEnabled();
	const bool bWasBlue = (CurrentProperty == EPuzzleProperty::Blue);
	const bool bPropertyChanged = (CurrentProperty != NewProperty);
	CurrentProperty = NewProperty;

	const bool bShouldLockNow = bFromPlayerManipulation && WouldPropertyTriggerLock(NewProperty);
	if (bShouldLockNow)
	{
		bIsPropertyLocked = true;
		LockedProperty = NewProperty;
	}

	if (CurrentProperty != EPuzzleProperty::Green)
	{
		VerticalVelocityZ = 0.0f;
		bIsFallingUnderGravity = false;
	}
	else if (bSimulateGravityWhenGreen && !bIsHeldByPlayer && !bIsCarriedInWallStairwell)
	{
		bIsFallingUnderGravity = !HasGravityFloorSupport();
	}

	UpdateVisualAppearance();
	UpdateCollisionState();

	const bool bHasTopSupportNow = TopSupportCollider && TopSupportCollider->IsCollisionEnabled();
	if (bHadTopSupport && !bHasTopSupportNow)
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

	if (CurrentProperty == EPuzzleProperty::Green)
	{
		WakeGravityUpdate();
	}
	else
	{
		SetActorTickEnabled(false);
	}

	if (bPropertyChanged)
	{
		OnBlockPropertyApplied.Broadcast(CurrentProperty);
	}

	if (bShouldLockNow)
	{
		if (LockConfirmSound)
		{
			if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
			{
				AudioSub->PlayWorldSound(this, LockConfirmSound, GetActorLocation(), TEXT("PropertyLock"), 0.9f, 0.73f);
			}
			else if (!IsRunningCommandlet())
			{
				UGameplayStatics::PlaySoundAtLocation(this, LockConfirmSound, GetActorLocation());
			}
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
	VerticalVelocityZ = 0.0f;
	bIsFallingUnderGravity = false;
	bIsHeldByPlayer = false;
	bIsCarriedInWallStairwell = false;
	SetActorTickEnabled(false);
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
	if (Artifact)
	{
		Artifact->SetVisible(false);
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
	if (bIsHeldByPlayer)
	{
		bIsHeldByPlayer = false;
	}
	SetActorEnableCollision(false);

	if (ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld()))
	{
		RoomMgr->WakeAllGreenBlocksGravity();
	}

	if (DestroySound && HasActorBegunPlay())
	{
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
		{
			AudioSub->PlayWorldSound(this, DestroySound, GetActorLocation(), TEXT("RedDestroy"));
		}
		else if (!IsRunningCommandlet())
		{
			UGameplayStatics::PlaySoundAtLocation(this, DestroySound, GetActorLocation());
		}
	}

	OnBlockDestroyed.Broadcast(this);
}

void APropertyBlock::RestoreFromEntrySnapshot(const FTransform& InitialTransform, EPuzzleProperty RestoredProperty)
{
	bIsAlive = true;
	bIsPropertyLocked = false;
	LockedProperty = EPuzzleProperty::Neutral;
	VerticalVelocityZ = 0.0f;
	bIsFallingUnderGravity = false;
	bIsHeldByPlayer = false;
	bIsCarriedInWallStairwell = false;
	SetActorTickEnabled(false);
	bIsPreviewHighlighted = false;
	PreviewHighlightProperty = EPuzzleProperty::Neutral;
	CurrentProperty = RestoredProperty;

	SetActorTransform(InitialTransform, false, nullptr, ETeleportType::TeleportPhysics);

	if (BlockMesh && !Artifact)
	{
		BlockMesh->SetVisibility(true, true);
	}
	if (Artifact)
	{
		Artifact->SetVisible(true);
	}
	if (SymbolText && !Artifact)
	{
		SymbolText->SetVisibility(true, true);
	}
	SetActorEnableCollision(true);

	SyncDimensionsAndSymbol();
	UpdateVisualAppearance();
	UpdateCollisionState();
	WakeGravityUpdate();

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
	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (!Character || OtherComp != Character->GetRootComponent())
	{
		return;
	}
	TryDestroyRedFromTopContact(OtherActor);
}

void APropertyBlock::HandleBodyHit(UPrimitiveComponent* HitComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, FVector NormalImpulse, const FHitResult& Hit)
{
	TryDestroyRedFromTopContact(OtherActor);
}

void APropertyBlock::TryDestroyRedFromTopContact(AActor* OtherActor)
{
	if (!bIsAlive || CurrentProperty != EPuzzleProperty::Red)
	{
		return;
	}

	ACharacter* Character = Cast<ACharacter>(OtherActor);
	if (!Character)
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
		FVector MeshSize(100.0);
		if (Artifact && BlockMesh->GetStaticMesh())
		{
			const FBox Bounds = BlockMesh->GetStaticMesh()->GetBoundingBox();
			if (Bounds.GetSize().GetMin() > 0.01 && Bounds.GetCenter().IsNearlyZero(0.5))
				MeshSize = Bounds.GetSize();
		}
		BlockMesh->SetRelativeScale3D(BlockDimensions / MeshSize);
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
		SymbolText->SetRelativeLocation(FVector(0.0f, HalfExtents.Y + 3.0f, bCanPermanentlyLockProperty ? FMath::Min(BlockDimensions.Z * 0.12f, 12.0f) : 0.0f));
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
		LockIndicatorText->SetRelativeLocation(FVector(0.0f, HalfExtents.Y + 2.5f, -FMath::Min(BlockDimensions.Z * 0.32f, 32.0f)));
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

	const bool bShowHighlight = bIsAlive && !bIsPropertyLocked && bIsPreviewHighlighted && JamPuzzleUtils::IsSelectableProperty(PreviewHighlightProperty);
	if (DynamicMaterial)
	{
		DynamicMaterial->SetVectorParameterValue(ColorParameterName, GetColorForProperty(CurrentProperty));
		DynamicMaterial->SetVectorParameterValue(HighlightColorParameterName, bShowHighlight ? GetColorForProperty(PreviewHighlightProperty) : FLinearColor::Black);
		DynamicMaterial->SetScalarParameterValue(HighlightStrengthParameterName, bShowHighlight ? PreviewHighlightStrength : 0.0f);
	}

	if (Artifact)
	{
		Artifact->SetProperty(
			CurrentProperty,
			GetColorForProperty(CurrentProperty),
			bIsPropertyLocked,
			bShowHighlight ? GetColorForProperty(PreviewHighlightProperty) : FLinearColor::Black,
			bShowHighlight ? PreviewHighlightStrength : 0.0f);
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
		// Keep bulky un-locked outer trim cube hidden when carved Artifact indicators are active.
		LockTrimMesh->SetVisibility(Artifact ? (bIsAlive && bIsPropertyLocked && !Artifact.IsValid()) : bShowLockUi, true);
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
	const bool bHadTopSupport = TopSupportCollider && TopSupportCollider->GetCollisionEnabled() != ECollisionEnabled::NoCollision;

	if (!bIsAlive || bIsCarriedInWallStairwell)
	{
		if (LaserTargetCollider) { LaserTargetCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		if (TopSupportCollider) { TopSupportCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		if (BodyCollider) { BodyCollider->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		if (RedTopTrigger) { RedTopTrigger->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
		if (bHadTopSupport)
		{
			NotifyStandingCharactersOfSupportLoss();
		}
		return;
	}

	if (LaserTargetCollider)
	{
		LaserTargetCollider->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	}

	bool bNowHasTopSupport = false;
	if (TopSupportCollider)
	{
		bNowHasTopSupport = (CurrentProperty == EPuzzleProperty::Blue) || (CurrentProperty == EPuzzleProperty::Green && !bIsFallingUnderGravity);
		TopSupportCollider->SetCollisionEnabled(bNowHasTopSupport ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
	}

	if (bHadTopSupport && !bNowHasTopSupport)
	{
		NotifyStandingCharactersOfSupportLoss();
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

bool APropertyBlock::WouldOverlapAnyCharacterAt(const FVector& CandidateCenter) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	const FVector HalfExt = BlockDimensions * 0.5f;
	const float BoxMinX = CandidateCenter.X - HalfExt.X + 0.5f;
	const float BoxMaxX = CandidateCenter.X + HalfExt.X - 0.5f;
	const float BoxMinZ = CandidateCenter.Z - HalfExt.Z + 0.5f;
	const float BoxMaxZ = CandidateCenter.Z + HalfExt.Z - 0.5f;

	for (TActorIterator<ACharacter> It(World); It; ++It)
	{
		const ACharacter* Char = *It;
		const UCapsuleComponent* Cap = Char ? Char->GetCapsuleComponent() : nullptr;
		if (!IsValid(Char) || !Cap || Cap->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			continue;
		}

		float Radius = 0.0f;
		float HalfHeight = 0.0f;
		Cap->GetScaledCapsuleSize(Radius, HalfHeight);
		const FVector CapLoc = Cap->GetComponentLocation();

		// 2.5D Y overlap check
		if (FMath::Abs(CapLoc.Y - CandidateCenter.Y) > (HalfExt.Y + Radius - 0.5f))
		{
			continue;
		}

		// Segment-AABB distance check for capsule core segment [CapZ - (HH - R), CapZ + (HH - R)]
		const float SegHalfLen = FMath::Max(0.0f, HalfHeight - Radius);
		const float SegMinZ = CapLoc.Z - SegHalfLen;
		const float SegMaxZ = CapLoc.Z + SegHalfLen;
		const float ClampedSegZ = FMath::Clamp(FMath::Clamp(CapLoc.Z, BoxMinZ, BoxMaxZ), SegMinZ, SegMaxZ);
		const float ClosestBoxX = FMath::Clamp(CapLoc.X, BoxMinX, BoxMaxX);
		const float ClosestBoxZ = FMath::Clamp(ClampedSegZ, BoxMinZ, BoxMaxZ);

		const float DX = CapLoc.X - ClosestBoxX;
		const float DZ = ClampedSegZ - ClosestBoxZ;
		if ((DX * DX + DZ * DZ) < FMath::Square(FMath::Max(1.0f, Radius - 1.0f)))
		{
			return true;
		}
	}

	return false;
}

bool APropertyBlock::HasGravityFloorSupport(FVector* OutSupportSnapLoc) const
{
	const UWorld* World = GetWorld();
	if (!World || !bIsAlive)
	{
		return false;
	}

	const FVector Loc = GetActorLocation();
	const FVector HalfExt = BlockDimensions * 0.5f;
	const float BottomZ = Loc.Z - HalfExt.Z;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(PropertyBlockGravitySupport), false, this);

	auto HasValidSupportAtLine = [&](float TestX, float MaxDownDist, float* OutImpactZ) -> bool
	{
		const FVector Start(TestX, 0.0f, BottomZ + 4.0f);
		const FVector End(TestX, 0.0f, BottomZ - MaxDownDist);
		TArray<FHitResult> LineHits;
		World->LineTraceMultiByChannel(LineHits, Start, End, ECC_WorldStatic, Params);
		for (const FHitResult& H : LineHits)
		{
			if (!H.bBlockingHit || H.ImpactNormal.Z <= 0.5f)
			{
				continue;
			}
			if (const AActor* HitActor = H.GetActor())
			{
				if (HitActor->IsA<ACharacter>())
				{
					continue;
				}
			}
			const UPrimitiveComponent* HitComp = H.GetComponent();
			if (HitComp && HitComp->ComponentHasTag(UJamCharacterMovementComponent::NonBlueBodyTag))
			{
				continue;
			}
			if (OutImpactZ)
			{
				*OutImpactZ = H.ImpactPoint.Z;
			}
			return true;
		}
		return false;
	};

	// Balanced if center-core has floor/stair support within 32 cm OR both left+right feet bridge a narrow gap.
	const float CoreHalfX = FMath::Min(10.0f, HalfExt.X * 0.25f);
	float CenterHitZ = 0.0f;
	const bool bCenterSupported =
		HasValidSupportAtLine(Loc.X, 32.0f, &CenterHitZ) ||
		HasValidSupportAtLine(Loc.X - CoreHalfX, 32.0f, &CenterHitZ) ||
		HasValidSupportAtLine(Loc.X + CoreHalfX, 32.0f, &CenterHitZ);

	const float FootInset = FMath::Min(6.0f, FMath::Max(1.0f, HalfExt.X - 2.0f));
	float LeftHitZ = 0.0f;
	float RightHitZ = 0.0f;
	const bool bLeftFoot = HasValidSupportAtLine(Loc.X - (HalfExt.X - FootInset), 12.0f, &LeftHitZ);
	const bool bRightFoot = HasValidSupportAtLine(Loc.X + (HalfExt.X - FootInset), 12.0f, &RightHitZ);

	if (!bCenterSupported && !(bLeftFoot && bRightFoot))
	{
		return false;
	}

	const FVector SweepExt(FMath::Max(4.0f, HalfExt.X - 1.5f), FMath::Max(4.0f, HalfExt.Y - 2.0f), FMath::Max(4.0f, HalfExt.Z - 0.5f));
	const FVector Start(Loc.X, 0.0f, Loc.Z);
	const FVector End(Loc.X, 0.0f, Loc.Z - 4.0f);

	TArray<FHitResult> Hits;
	World->SweepMultiByChannel(Hits, Start, End, GetActorQuat(), ECC_WorldStatic, FCollisionShape::MakeBox(SweepExt), Params);
	for (const FHitResult& Hit : Hits)
	{
		if (!Hit.bBlockingHit || Hit.ImpactNormal.Z <= 0.5f)
		{
			continue;
		}
		if (const AActor* HitActor = Hit.GetActor())
		{
			if (HitActor->IsA<ACharacter>())
			{
				continue;
			}
		}
		const UPrimitiveComponent* HitComp = Hit.GetComponent();
		if (HitComp && HitComp->ComponentHasTag(UJamCharacterMovementComponent::NonBlueBodyTag))
		{
			continue;
		}

		if (OutSupportSnapLoc)
		{
			*OutSupportSnapLoc = FVector(Loc.X, 0.0f, Hit.Location.Z + 0.5f);
		}
		return true;
	}

	return false;
}

void APropertyBlock::WakeGravityUpdate()
{
	const bool bShouldTick = bIsAlive && bSimulateGravityWhenGreen && CurrentProperty == EPuzzleProperty::Green && !bIsHeldByPlayer && !bIsCarriedInWallStairwell;
	if (!bShouldTick)
	{
		VerticalVelocityZ = 0.0f;
		bIsFallingUnderGravity = false;
		SetActorTickEnabled(false);
		UpdateCollisionState();
		return;
	}

	FVector SnapLoc;
	const bool bSupported = HasGravityFloorSupport(&SnapLoc);
	bIsFallingUnderGravity = !bSupported;
	if (bSupported)
	{
		VerticalVelocityZ = 0.0f;
		SetActorTickEnabled(false);
	}
	else
	{
		SetActorTickEnabled(true);
	}
	UpdateCollisionState();
}

void APropertyBlock::SetHeldByPlayer(bool bInHeld)
{
	if (bIsHeldByPlayer == bInHeld)
	{
		return;
	}
	bIsHeldByPlayer = bInHeld;
	if (bIsHeldByPlayer)
	{
		VerticalVelocityZ = 0.0f;
		bIsFallingUnderGravity = false;
		SetActorTickEnabled(false);
		UpdateCollisionState();
	}
	else
	{
		WakeGravityUpdate();
	}
}

void APropertyBlock::SetCarriedInWallStairwell(bool bInCarried)
{
	if (bIsCarriedInWallStairwell == bInCarried)
	{
		return;
	}
	bIsCarriedInWallStairwell = bInCarried;
	VerticalVelocityZ = 0.0f;
	bIsFallingUnderGravity = false;

	if (bIsCarriedInWallStairwell)
	{
		SetActorTickEnabled(false);
		SetActorEnableCollision(false);
		UpdateCollisionState();
	}
	else
	{
		SetActorEnableCollision(true);
		FVector Loc = GetActorLocation();
		Loc.Y = 0.0f;
		SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);
		UpdateCollisionState();
		WakeGravityUpdate();
	}
}

void APropertyBlock::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UWorld* World = GetWorld();
	if (!World || !bIsAlive || !bSimulateGravityWhenGreen || CurrentProperty != EPuzzleProperty::Green || bIsHeldByPlayer || bIsCarriedInWallStairwell)
	{
		SetActorTickEnabled(false);
		return;
	}

	const UGameInstance* GI = World->GetGameInstance();
	const UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	const ARoomManager* RoomMgr = ARoomManager::FindForWorld(World);
	if (UGameplayStatics::IsGamePaused(World) ||
		(RunSub && (RunSub->IsPaused() || RunSub->GetRoomLifecycleState() != ERoomLifecycleState::Playing)) ||
		(RoomMgr && (RoomMgr->IsRestoringSnapshot() || RoomMgr->IsInAtomicGroupBatch())))
	{
		return;
	}

	// Stop falling indefinitely if dropped far below chamber Kill-Z until retry snapshot restores it.
	const float StopFallZ = RoomMgr ? (RoomMgr->KillZThreshold - 350.0f) : -2200.0f;
	const FVector Loc = GetActorLocation();
	if (Loc.Z < StopFallZ)
	{
		VerticalVelocityZ = 0.0f;
		SetActorTickEnabled(false);
		return;
	}

	const float ClampedDt = FMath::Min(DeltaSeconds, 0.05f);
	VerticalVelocityZ = FMath::Max(-MaxFallSpeedZ, VerticalVelocityZ - GravityAccelerationZ * ClampedDt);
	const float StepZ = FMath::Min(-1.0f, VerticalVelocityZ * ClampedDt);

	const FVector HalfExt = BlockDimensions * 0.5f;
	const FVector SweepExt(FMath::Max(4.0f, HalfExt.X - 1.5f), FMath::Max(4.0f, HalfExt.Y - 2.0f), FMath::Max(4.0f, HalfExt.Z - 0.5f));
	const FVector Start(Loc.X, 0.0f, Loc.Z);
	const FVector End(Loc.X, 0.0f, Loc.Z + StepZ);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(PropertyBlockGravityFall), false, this);
	TArray<FHitResult> Hits;
	World->SweepMultiByChannel(Hits, Start, End, GetActorQuat(), ECC_WorldStatic, FCollisionShape::MakeBox(SweepExt), Params);

	float BestTime = 2.0f;
	FHitResult BestHit;
	for (const FHitResult& Hit : Hits)
	{
		if (!Hit.bBlockingHit || Hit.ImpactNormal.Z <= 0.5f)
		{
			continue;
		}
		if (const AActor* HitActor = Hit.GetActor())
		{
			if (HitActor->IsA<ACharacter>())
			{
				continue;
			}
		}
		const UPrimitiveComponent* HitComp = Hit.GetComponent();
		if (HitComp && HitComp->ComponentHasTag(UJamCharacterMovementComponent::NonBlueBodyTag))
		{
			continue;
		}
		if (Hit.Time < BestTime)
		{
			BestTime = Hit.Time;
			BestHit = Hit;
		}
	}

	if (BestTime <= 1.0f)
	{
		const float LandZ = FMath::Max(BestHit.Location.Z + 0.5f, Loc.Z + StepZ);
		const bool bWasFalling = bIsFallingUnderGravity;

		const FVector CandidateLandLoc(Loc.X, 0.0f, LandZ);
		if (WouldOverlapAnyCharacterAt(CandidateLandLoc))
		{
			// Do not embed falling/settling block inside a player capsule; pause above cleanly until player steps clear.
			VerticalVelocityZ = 0.0f;
			bIsFallingUnderGravity = true;
			if (!bWasFalling)
			{
				UpdateCollisionState();
			}
			return;
		}

		// Check whether landed surface actually supports center/both-feet balance; if still overhanging past edge, tip cleanly outward!
		FVector CheckSnap;
		const FVector SavedLoc = Loc;
		SetActorLocation(CandidateLandLoc, false, nullptr, ETeleportType::TeleportPhysics);
		const bool bBalancedHere = HasGravityFloorSupport(&CheckSnap);

		if (bBalancedHere)
		{
			if (bWasFalling && VerticalVelocityZ < -100.0f && ImpactSound)
			{
				if (UJamAudioSubsystem* Audio = UJamAudioSubsystem::Get(this))
				{
					Audio->PlayWorldSound(this, ImpactSound, CandidateLandLoc, TEXT("BlockImpact"),
						FMath::Clamp(-VerticalVelocityZ / 540.0f, 0.38f, 1.0f), 0.62f);
				}
			}
			VerticalVelocityZ = 0.0f;
			bIsFallingUnderGravity = false;
			if (bWasFalling)
			{
				UpdateCollisionState();
			}
			SetActorTickEnabled(false);
		}
		else
		{
			// Overbalanced past a ledge lip: smoothly tip outward toward the void side until back edge clears platform!
			const float TipDirX = (SavedLoc.X >= BestHit.ImpactPoint.X) ? 1.0f : -1.0f;
			const float TipStepX = TipDirX * 280.0f * ClampedDt;
			FCollisionShape SideBox = FCollisionShape::MakeBox(FVector(HalfExt.X, FMath::Max(4.0f, HalfExt.Y - 2.0f), FMath::Max(4.0f, HalfExt.Z - 2.5f)));
			FCollisionQueryParams SideParams(SCENE_QUERY_STAT(PropertyBlockEdgeTip), false, this);
			const FVector SideStart(SavedLoc.X, 0.0f, LandZ);
			const FVector SideEnd(SavedLoc.X + TipStepX, 0.0f, LandZ);
			TArray<FHitResult> SideHits;
			World->SweepMultiByChannel(SideHits, SideStart, SideEnd, GetActorQuat(), ECC_WorldStatic, SideBox, SideParams);
			float SideFrac = 1.0f;
			for (const FHitResult& SH : SideHits)
			{
				const UPrimitiveComponent* SHComp = SH.GetComponent();
				if (SHComp && SHComp->ComponentHasTag(UJamCharacterMovementComponent::NonBlueBodyTag))
				{
					continue;
				}
				if (SH.bBlockingHit && (!SH.GetActor() || !SH.GetActor()->IsA<ACharacter>()))
				{
					SideFrac = FMath::Min(SideFrac, FMath::Max(0.0f, SH.Time - 0.02f));
				}
			}

			const FVector CandidateTipLoc(SavedLoc.X + TipStepX * SideFrac, 0.0f, LandZ);
			if (SideFrac > 0.02f && !WouldOverlapAnyCharacterAt(CandidateTipLoc))
			{
				SetActorLocation(CandidateTipLoc, false, nullptr, ETeleportType::TeleportPhysics);
				VerticalVelocityZ = -80.0f;
				bIsFallingUnderGravity = true;
				if (!bWasFalling)
				{
					UpdateCollisionState();
				}
			}
			else
			{
				VerticalVelocityZ = 0.0f;
				bIsFallingUnderGravity = false;
				UpdateCollisionState();
				SetActorTickEnabled(false);
			}
		}
	}
	else
	{
		const bool bWasFalling = bIsFallingUnderGravity;
		if (WouldOverlapAnyCharacterAt(End))
		{
			// Binary search the lowest unobstructed Z right above the character's head so we never overlap/launch them.
			float SafeT = 0.0f;
			float HighT = 1.0f;
			for (int32 Iter = 0; Iter < 6; ++Iter)
			{
				const float MidT = 0.5f * (SafeT + HighT);
				const FVector MidPos = FMath::Lerp(Start, End, MidT);
				if (!WouldOverlapAnyCharacterAt(MidPos))
				{
					SafeT = MidT;
				}
				else
				{
					HighT = MidT;
				}
			}
			if (SafeT > 0.01f)
			{
				SetActorLocation(FMath::Lerp(Start, End, SafeT), false, nullptr, ETeleportType::TeleportPhysics);
			}
			VerticalVelocityZ = 0.0f;
			bIsFallingUnderGravity = true;
			if (!bWasFalling)
			{
				UpdateCollisionState();
			}
			return;
		}
		bIsFallingUnderGravity = true;
		SetActorLocation(End, false, nullptr, ETeleportType::TeleportPhysics);
		if (!bWasFalling)
		{
			UpdateCollisionState();
		}
	}
}
