#include "World/MechanicalGateActor.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Core/JamAudioSubsystem.h"
#include "Presentation/JamStonework.h"
#include "Sound/SoundBase.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/JamPuzzleCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "World/MechanismReceiverComponent.h"
#include "World/PropertyBlock.h"
#include "World/RoomCameraActor.h"
#include "World/RoomManager.h"

AMechanicalGateActor::AMechanicalGateActor()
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
	static ConstructorHelpers::FObjectFinderOptional<USoundBase> DefaultGateMoveSound(TEXT("/Game/Audio/SFX/SFX_Green_Slide.SFX_Green_Slide"));
	if (DefaultGateMoveSound.Succeeded())
	{
		OpenSound = DefaultGateMoveSound.Get();
		CloseSound = DefaultGateMoveSound.Get();
	}

	GateLeafCollider = CreateDefaultSubobject<UBoxComponent>(TEXT("GateLeafCollider"));
	GateLeafCollider->SetupAttachment(RootScene);
	GateLeafCollider->SetCollisionProfileName(TEXT("BlockAll"));
	GateLeafCollider->SetGenerateOverlapEvents(false);

	GateLeafMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GateLeafMesh"));
	GateLeafMesh->SetupAttachment(GateLeafCollider);
	GateLeafMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GateLeafMesh->SetGenerateOverlapEvents(false);
	if (CubeMeshFinder.Succeeded())
	{
		GateLeafMesh->SetStaticMesh(CubeMeshFinder.Object);
	}

	GateStatusText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("GateStatusText"));
	GateStatusText->SetupAttachment(RootScene);
	GateStatusText->SetHorizontalAlignment(EHTA_Center);
	GateStatusText->SetVerticalAlignment(EVRTA_TextCenter);
	GateStatusText->SetWorldSize(14.0f);
	GateStatusText->SetTextRenderColor(FColor::White);
	GateStatusText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GateStatusText->SetVisibility(false);

	MechanismReceiver = CreateDefaultSubobject<UJamMechanismReceiverComponent>(TEXT("MechanismReceiver"));

	SynchronizeDimensionsAndLeaf();
	ApplyLeafCollisionAndVisuals();
}

void AMechanicalGateActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	GateDimensions.X = FMath::Max(16.0f, GateDimensions.X);
	GateDimensions.Y = FMath::Max(20.0f, GateDimensions.Y);
	GateDimensions.Z = FMath::Max(40.0f, GateDimensions.Z);
	OpenLiftHeight = FMath::Max(40.0f, OpenLiftHeight);

	if (MechanismReceiver)
	{
		MechanismReceiver->bDefaultActivatedWhenNoInputs = bStartOpen;
	}

	bDesiredOpen = bStartOpen;
	CurrentLiftZ = bDesiredOpen ? OpenLiftHeight : 0.0f;
	GateState = bDesiredOpen ? EMechanismGateState::Open : EMechanismGateState::Closed;

	SynchronizeDimensionsAndLeaf();
	ApplyLeafCollisionAndVisuals();
}

void AMechanicalGateActor::BeginPlay()
{
	Super::BeginPlay();
	if (JamStone::IsCampaign(this))
	{
		JamStone::DressGate(GateLeafCollider, GateDimensions);
		if (auto* Styled = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/PuzzleBlocks/M_PuzzleBlock_Styled.M_PuzzleBlock_Styled")))
		{
			BaseMaterial = Styled;
			LeafMaterial = nullptr;
		}
	}
	if (!OpenSound || OpenSound->GetFName() == TEXT("SFX_Green_Slide"))
		OpenSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_WallStairwell.SFX_WallStairwell"));
	if (!CloseSound || CloseSound->GetFName() == TEXT("SFX_Green_Slide"))
		CloseSound = LoadObject<USoundBase>(nullptr, TEXT("/Game/Audio/SFX/SFX_Green_Release.SFX_Green_Release"));

	if (MechanismReceiver)
	{
		MechanismReceiver->bDefaultActivatedWhenNoInputs = bStartOpen;
		MechanismReceiver->OnMechanismActivationChanged.AddUniqueDynamic(this, &AMechanicalGateActor::HandleMechanismActivationChanged);
	}

	ResetToRestoredMechanismState();
}

void AMechanicalGateActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MechanismReceiver)
	{
		MechanismReceiver->OnMechanismActivationChanged.RemoveDynamic(this, &AMechanicalGateActor::HandleMechanismActivationChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void AMechanicalGateActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld());
	if (RoomMgr && RoomMgr->IsRestoringSnapshot())
	{
		return;
	}

	if (bDesiredOpen)
	{
		if (OpenCloseSpeed <= 0.0f)
		{
			CurrentLiftZ = OpenLiftHeight;
			SetGateState(EMechanismGateState::Open);
		}
		else
		{
			CurrentLiftZ = FMath::Min(OpenLiftHeight, CurrentLiftZ + OpenCloseSpeed * DeltaSeconds);
			SetGateState(CurrentLiftZ >= OpenLiftHeight - KINDA_SMALL_NUMBER ? EMechanismGateState::Open : EMechanismGateState::Opening);
		}
	}
	else
	{
		if (IsClosurePathObstructed())
		{
			// Safe obstruction-deferred closure: smoothly retract above doorway clearance without pinching actors.
			if (OpenCloseSpeed <= 0.0f)
			{
				CurrentLiftZ = OpenLiftHeight;
			}
			else
			{
				CurrentLiftZ = FMath::Min(OpenLiftHeight, CurrentLiftZ + OpenCloseSpeed * DeltaSeconds);
			}
			SetGateState(EMechanismGateState::ClosingBlocked);
		}
		else if (OpenCloseSpeed <= 0.0f)
		{
			CurrentLiftZ = 0.0f;
			SetGateState(EMechanismGateState::Closed);
		}
		else
		{
			CurrentLiftZ = FMath::Max(0.0f, CurrentLiftZ - OpenCloseSpeed * DeltaSeconds);
			SetGateState(CurrentLiftZ <= KINDA_SMALL_NUMBER ? EMechanismGateState::Closed : EMechanismGateState::Closing);
		}
	}

	SynchronizeDimensionsAndLeaf();
	ApplyLeafCollisionAndVisuals();

	const bool bDone = (GateState == EMechanismGateState::Open) || (GateState == EMechanismGateState::Closed);
	SetActorTickEnabled(!bDone);
}

bool AMechanicalGateActor::IsClosurePathObstructed() const
{
	const UWorld* World = GetWorld();
	if (!World)
	{
		return false;
	}

	// Query closed doorway footprint shrunk slightly inward so adjacent floor/lintels never produce false positives.
	const FVector QueryHalfExtents(
		FMath::Max(4.0f, GateDimensions.X * 0.5f - 2.0f),
		FMath::Max(8.0f, GateDimensions.Y * 0.5f - 2.0f),
		FMath::Max(10.0f, GateDimensions.Z * 0.5f - 4.0f));
	const FVector QueryCenter = GetActorTransform().TransformPosition(FVector(0.0f, 0.0f, GateDimensions.Z * 0.5f));
	const FQuat QueryRot = GetActorQuat();

	FCollisionQueryParams Params(SCENE_QUERY_STAT(MechanicalGateObstructionCheck), false, this);
	FCollisionObjectQueryParams ObjParams;
	ObjParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjParams.AddObjectTypesToQuery(ECC_WorldDynamic);
	ObjParams.AddObjectTypesToQuery(ECC_WorldStatic);

	TArray<FOverlapResult> Overlaps;
	World->OverlapMultiByObjectType(Overlaps, QueryCenter, QueryRot, ObjParams, FCollisionShape::MakeBox(QueryHalfExtents), Params);
	for (const FOverlapResult& Ov : Overlaps)
	{
		const AActor* HitActor = Ov.GetActor();
		if (!IsValid(HitActor) || HitActor == this)
		{
			continue;
		}
		if (const AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(HitActor))
		{
			if (!JamChar->IsTraversingWallStairwell())
			{
				return true;
			}
		}
		if (const APropertyBlock* Block = Cast<APropertyBlock>(HitActor))
		{
			if (Block->IsAlive())
			{
				return true;
			}
		}
	}

	return false;
}

void AMechanicalGateActor::ResetToRestoredMechanismState()
{
	bDesiredOpen = MechanismReceiver ? (MechanismReceiver->HasAnyConfiguredInputs() ? MechanismReceiver->IsActivated() : bStartOpen) : bStartOpen;
	if (!bDesiredOpen && IsClosurePathObstructed())
	{
		CurrentLiftZ = OpenLiftHeight;
		GateState = EMechanismGateState::ClosingBlocked;
		SetActorTickEnabled(true);
	}
	else
	{
		CurrentLiftZ = bDesiredOpen ? OpenLiftHeight : 0.0f;
		GateState = bDesiredOpen ? EMechanismGateState::Open : EMechanismGateState::Closed;
		SetActorTickEnabled(false);
	}

	SynchronizeDimensionsAndLeaf();
	ApplyLeafCollisionAndVisuals();
}

#if WITH_AUTOMATION_TESTS
void AMechanicalGateActor::ConfigureGateForTest(FName InMechanismId, const FVector& InDimensions, float InOpenLiftHeight, float InSpeed)
{
	if (MechanismReceiver)
	{
		MechanismReceiver->MechanismId = InMechanismId;
	}
	GateDimensions = FVector(FMath::Max(16.0f, InDimensions.X), FMath::Max(20.0f, InDimensions.Y), FMath::Max(40.0f, InDimensions.Z));
	OpenLiftHeight = FMath::Max(40.0f, InOpenLiftHeight);
	OpenCloseSpeed = FMath::Max(0.0f, InSpeed);
	ResetToRestoredMechanismState();
}
#endif

void AMechanicalGateActor::HandleMechanismActivationChanged(bool bIsActivated)
{
	bDesiredOpen = bIsActivated;

	if (bDesiredOpen)
	{
		if (OpenCloseSpeed <= 0.0f)
		{
			CurrentLiftZ = OpenLiftHeight;
			SetGateState(EMechanismGateState::Open);
			SetActorTickEnabled(false);
		}
		else
		{
			SetGateState(EMechanismGateState::Opening);
			SetActorTickEnabled(true);
		}

		ARoomCameraActor::TriggerMechanismFocusRevealForWorld(
			GetWorld(),
			GetActorLocation() + FVector(0.0f, 0.0f, GateDimensions.Z * 0.5f));
	}
	else
	{
		if (IsClosurePathObstructed())
		{
			CurrentLiftZ = OpenLiftHeight;
			SetGateState(EMechanismGateState::ClosingBlocked);
			SetActorTickEnabled(true);
		}
		else if (OpenCloseSpeed <= 0.0f)
		{
			CurrentLiftZ = 0.0f;
			SetGateState(EMechanismGateState::Closed);
			SetActorTickEnabled(false);
		}
		else
		{
			SetGateState(EMechanismGateState::Closing);
			SetActorTickEnabled(true);
		}
	}

	SynchronizeDimensionsAndLeaf();
	ApplyLeafCollisionAndVisuals();
}

void AMechanicalGateActor::SynchronizeDimensionsAndLeaf()
{
	const FVector HalfExtents = GateDimensions * 0.5f;

	if (GateLeafCollider)
	{
		GateLeafCollider->SetBoxExtent(HalfExtents);
		GateLeafCollider->SetRelativeLocation(FVector(0.0f, 0.0f, HalfExtents.Z + CurrentLiftZ));
	}

	if (GateLeafMesh && !HasAnyFlags(RF_ClassDefaultObject))
	{
		GateLeafMesh->SetRelativeScale3D(GateDimensions / 100.0f);
		GateLeafMesh->SetRelativeLocation(FVector::ZeroVector);
	}

	if (GateStatusText)
	{
		GateStatusText->SetRelativeLocation(FVector(0.0f, HalfExtents.Y + 6.0f, GateDimensions.Z + 16.0f));
		GateStatusText->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	}
}

void AMechanicalGateActor::SetGateState(EMechanismGateState NewState)
{
	if (GateState != NewState)
	{
		// Signal actual travel, including a previously blocked closure. A terminal
		// state following a moving state must not play the cue a second time.
		const bool bOpening = NewState == EMechanismGateState::Opening ||
			(NewState == EMechanismGateState::Open && GateState != EMechanismGateState::Opening);
		const bool bClosing = NewState == EMechanismGateState::Closing ||
			(NewState == EMechanismGateState::Closed && GateState != EMechanismGateState::Closing);
		if (bOpening || bClosing)
		{
			if (UJamAudioSubsystem* Audio = UJamAudioSubsystem::Get(this))
			{
				Audio->PlayWorldSound(this, bOpening ? OpenSound.Get() : CloseSound.Get(), GetActorLocation(),
					bOpening ? TEXT("GateOpen") : TEXT("GateClose"), 0.94f, bOpening ? 0.64f : 0.55f);
			}
		}
		GateState = NewState;
		OnGateStateChanged.Broadcast(this, GateState);
	}
}

void AMechanicalGateActor::ApplyLeafCollisionAndVisuals()
{
	if (GateLeafCollider)
	{
		const bool bDoorwayOpen = (GateState == EMechanismGateState::Open) || (GateState == EMechanismGateState::ClosingBlocked);
		GateLeafCollider->SetCollisionEnabled(bDoorwayOpen ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}

	if (GateLeafMesh && !HasAnyFlags(RF_ClassDefaultObject))
	{
		if (!LeafMaterial && BaseMaterial)
		{
			LeafMaterial = UMaterialInstanceDynamic::Create(BaseMaterial, this);
			if (LeafMaterial)
			{
				GateLeafMesh->SetMaterial(0, LeafMaterial);
			}
		}
		if (LeafMaterial)
		{
			FLinearColor Color = ClosedColor;
			if (GateState == EMechanismGateState::ClosingBlocked)
			{
				Color = BlockedColor;
			}
			else if (GateState == EMechanismGateState::Open || GateState == EMechanismGateState::Opening)
			{
				Color = OpenColor;
			}
			LeafMaterial->SetVectorParameterValue(TEXT("Color"), Color);
			LeafMaterial->SetVectorParameterValue(TEXT("HighlightColor"), Color);
			LeafMaterial->SetScalarParameterValue(TEXT("HighlightStrength"), bDesiredOpen ? 0.24f : 0.04f);
		}
	}

	if (GateStatusText && !HasAnyFlags(RF_ClassDefaultObject))
	{
		if (GateState == EMechanismGateState::ClosingBlocked)
		{
			GateStatusText->SetText(FText::FromString(TEXT("BLOCKED")));
			GateStatusText->SetTextRenderColor(FColor(255, 200, 60));
			GateStatusText->SetVisibility(true);
		}
		else if (GateState == EMechanismGateState::Open || GateState == EMechanismGateState::Opening)
		{
			GateStatusText->SetText(FText::FromString(TEXT("OPEN")));
			GateStatusText->SetTextRenderColor(FColor(140, 240, 175));
			GateStatusText->SetVisibility(true);
		}
		else
		{
			GateStatusText->SetText(FText::FromString(TEXT("CLOSED")));
			GateStatusText->SetTextRenderColor(FColor(230, 150, 140));
			GateStatusText->SetVisibility(false);
		}
	}
}
