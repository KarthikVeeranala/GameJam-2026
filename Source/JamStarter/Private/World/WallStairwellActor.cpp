#include "World/WallStairwellActor.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/JamPuzzleCharacter.h"
#include "UObject/ConstructorHelpers.h"
#include "World/MechanismReceiverComponent.h"
#include "World/RoomCameraActor.h"
#include "World/RoomManager.h"

AWallStairwellActor::AWallStairwellActor()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	CachedCubeMesh = CubeMeshFinder.Succeeded() ? CubeMeshFinder.Object : nullptr;
	CachedBaseMaterial = DefaultMatFinder.Succeeded() ? DefaultMatFinder.Object : nullptr;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	BottomTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("BottomTrigger"));
	BottomTrigger->SetupAttachment(RootScene);
	BottomTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	BottomTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	BottomTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	BottomTrigger->SetGenerateOverlapEvents(true);

	TopTrigger = CreateDefaultSubobject<UBoxComponent>(TEXT("TopTrigger"));
	TopTrigger->SetupAttachment(RootScene);
	TopTrigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	TopTrigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	TopTrigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	TopTrigger->SetGenerateOverlapEvents(true);

	MechanismReceiver = CreateDefaultSubobject<UJamMechanismReceiverComponent>(TEXT("MechanismReceiver"));

	static const TCHAR* SegmentNames[8] = {
		TEXT("LockFrame_Bot_L"), TEXT("LockFrame_Bot_R"), TEXT("LockFrame_Bot_Top"), TEXT("LockFrame_Bot_Sill"),
		TEXT("LockFrame_Top_L"), TEXT("LockFrame_Top_R"), TEXT("LockFrame_Top_Top"), TEXT("LockFrame_Top_Sill")
	};
	LockFrameSegments.Reserve(8);
	for (int32 Index = 0; Index < 8; ++Index)
	{
		UStaticMeshComponent* Seg = CreateDefaultSubobject<UStaticMeshComponent>(SegmentNames[Index]);
		Seg->SetupAttachment(RootScene);
		Seg->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Seg->SetGenerateOverlapEvents(false);
		Seg->SetCastShadow(false);
		if (CachedCubeMesh)
		{
			Seg->SetStaticMesh(CachedCubeMesh);
		}
		LockFrameSegments.Add(Seg);
	}

	SynchronizeTriggers();
	SynchronizeLockFrameVisuals();
}

void AWallStairwellActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	SynchronizeTriggers();
	LockVisualGreenBlend = IsStairwellAvailable() ? 1.0f : 0.0f;
	StartLockGreenBlend = LockVisualGreenBlend;
	TargetLockGreenBlend = LockVisualGreenBlend;
	SynchronizeLockFrameVisuals();
}

void AWallStairwellActor::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* PuzzleBaseMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Core/Materials/M_PuzzleBlock_Base.M_PuzzleBlock_Base")))
	{
		CachedBaseMaterial = PuzzleBaseMat;
	}
	if (MechanismReceiver)
	{
		MechanismReceiver->OnMechanismActivationChanged.AddUniqueDynamic(this, &AWallStairwellActor::HandleMechanismActivationChanged);
	}
	SynchronizeTriggers();
	LockVisualGreenBlend = IsStairwellAvailable() ? 1.0f : 0.0f;
	StartLockGreenBlend = LockVisualGreenBlend;
	TargetLockGreenBlend = LockVisualGreenBlend;
	bVisualRevealDelayActive = false;
	SetActorTickEnabled(false);
	SynchronizeLockFrameVisuals();
}

void AWallStairwellActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (MechanismReceiver)
	{
		MechanismReceiver->OnMechanismActivationChanged.RemoveDynamic(this, &AWallStairwellActor::HandleMechanismActivationChanged);
	}
	Super::EndPlay(EndPlayReason);
}

void AWallStairwellActor::HandleMechanismActivationChanged(bool bIsActivated)
{
	if (UWorld* World = GetWorld())
	{
		if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			JamChar->RefreshWallStairwellHint();
		}
	}

	const ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld());
	const bool bRestoring = RoomMgr && RoomMgr->IsRestoringSnapshot();
	const float DesiredGreen = bIsActivated ? 1.0f : 0.0f;

	if (bRestoring)
	{
		LockVisualGreenBlend = DesiredGreen;
		StartLockGreenBlend = DesiredGreen;
		TargetLockGreenBlend = DesiredGreen;
		VisualBlendElapsed = 0.0f;
		bVisualRevealDelayActive = false;
		SetActorTickEnabled(false);
		ApplyLockFrameMaterialParams();
		return;
	}

	StartLockGreenBlend = LockVisualGreenBlend;
	TargetLockGreenBlend = DesiredGreen;
	VisualBlendElapsed = 0.0f;
	bVisualRevealDelayActive = bIsActivated && bRequireMechanismActivation;
	SetActorTickEnabled(true);
	ApplyLockFrameMaterialParams();

	if (bIsActivated && bRequireMechanismActivation)
	{
		ARoomCameraActor::TriggerMechanismFocusRevealForWorld(
			GetWorld(),
			GetBottomThresholdWorld() + FVector(0.0f, 0.0f, DoorwayFrameHeight * 0.5f));
	}
}

void AWallStairwellActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	VisualBlendElapsed += DeltaSeconds;
	const float Delay = bVisualRevealDelayActive ? 0.32f : 0.0f;
	const float BlendDuration = bVisualRevealDelayActive ? 0.52f : 0.25f;

	if (VisualBlendElapsed < Delay)
	{
		return;
	}

	const float Alpha = FMath::Clamp((VisualBlendElapsed - Delay) / FMath::Max(0.05f, BlendDuration), 0.0f, 1.0f);
	LockVisualGreenBlend = FMath::Lerp(StartLockGreenBlend, TargetLockGreenBlend, Alpha);
	ApplyLockFrameMaterialParams();

	if (Alpha >= 1.0f - KINDA_SMALL_NUMBER)
	{
		LockVisualGreenBlend = TargetLockGreenBlend;
		ApplyLockFrameMaterialParams();
		SetActorTickEnabled(false);
	}
}

bool AWallStairwellActor::IsStairwellAvailable() const
{
	if (!bRequireMechanismActivation)
	{
		return true;
	}
	return MechanismReceiver && MechanismReceiver->IsActivated();
}

void AWallStairwellActor::SynchronizeTriggers()
{
	if (BottomTrigger)
	{
		BottomTrigger->SetBoxExtent(EntryTriggerExtent);
		BottomTrigger->SetRelativeLocation(FVector(0.0f, 0.0f, EntryTriggerExtent.Z));
	}
	if (TopTrigger)
	{
		TopTrigger->SetBoxExtent(EntryTriggerExtent);
		TopTrigger->SetRelativeLocation(TopExitLocalOffset + FVector(0.0f, 0.0f, EntryTriggerExtent.Z));
		const ECollisionEnabled::Type TopCol = bAllowDescendFromTop ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision;
		TopTrigger->SetCollisionEnabled(TopCol);
	}
}

void AWallStairwellActor::SynchronizeLockFrameVisuals()
{
	const bool bShowBottom = bShowLockHighlightFrames && bRequireMechanismActivation;
	const bool bShowTop = bShowBottom && bAllowDescendFromTop;

	const float HalfW = FMath::Max(20.0f, DoorwayFrameHalfWidth);
	const float Height = FMath::Max(80.0f, DoorwayFrameHeight);
	const float BarThick = 10.0f;
	const float BarDepth = 12.0f;
	const float FrameY = DoorwayFrameOffsetY;

	auto ConfigureDoorwaySegments = [&](int32 BaseIdx, const FVector& ThresholdOrigin, bool bVisible)
	{
		if (LockFrameSegments.Num() < BaseIdx + 4)
		{
			return;
		}
		UStaticMeshComponent* Left = LockFrameSegments[BaseIdx + 0];
		UStaticMeshComponent* Right = LockFrameSegments[BaseIdx + 1];
		UStaticMeshComponent* Top = LockFrameSegments[BaseIdx + 2];
		UStaticMeshComponent* Sill = LockFrameSegments[BaseIdx + 3];

		if (Left)
		{
			Left->SetRelativeLocation(ThresholdOrigin + FVector(-HalfW, FrameY, Height * 0.5f));
			Left->SetRelativeScale3D(FVector(BarThick * 0.01f, BarDepth * 0.01f, Height * 0.01f));
			Left->SetVisibility(bVisible);
		}
		if (Right)
		{
			Right->SetRelativeLocation(ThresholdOrigin + FVector(HalfW, FrameY, Height * 0.5f));
			Right->SetRelativeScale3D(FVector(BarThick * 0.01f, BarDepth * 0.01f, Height * 0.01f));
			Right->SetVisibility(bVisible);
		}
		if (Top)
		{
			Top->SetRelativeLocation(ThresholdOrigin + FVector(0.0f, FrameY, Height + BarThick * 0.5f));
			Top->SetRelativeScale3D(FVector((HalfW * 2.0f + BarThick) * 0.01f, BarDepth * 0.01f, BarThick * 0.01f));
			Top->SetVisibility(bVisible);
		}
		if (Sill)
		{
			Sill->SetRelativeLocation(ThresholdOrigin + FVector(0.0f, FrameY, 4.0f));
			Sill->SetRelativeScale3D(FVector((HalfW * 2.0f - BarThick) * 0.01f, BarDepth * 0.01f, 0.08f));
			Sill->SetVisibility(bVisible);
		}
	};

	ConfigureDoorwaySegments(0, FVector::ZeroVector, bShowBottom);
	ConfigureDoorwaySegments(4, TopExitLocalOffset, bShowTop);
	ApplyLockFrameMaterialParams();
}

void AWallStairwellActor::ApplyLockFrameMaterialParams()
{
	if (!LockFrameMID && CachedBaseMaterial)
	{
		LockFrameMID = UMaterialInstanceDynamic::Create(CachedBaseMaterial, this);
		for (UStaticMeshComponent* Seg : LockFrameSegments)
		{
			if (Seg)
			{
				Seg->SetMaterial(0, LockFrameMID);
			}
		}
	}

	if (!LockFrameMID)
	{
		return;
	}

	const FLinearColor RedCore(0.95f, 0.14f, 0.12f, 1.0f);
	const FLinearColor RedHighlight(1.0f, 0.28f, 0.18f, 1.0f);
	const FLinearColor GreenCore(0.14f, 0.90f, 0.36f, 1.0f);
	const FLinearColor GreenHighlight(0.28f, 1.0f, 0.48f, 1.0f);

	const float T = FMath::Clamp(LockVisualGreenBlend, 0.0f, 1.0f);
	const FLinearColor BaseColor = FMath::Lerp(RedCore, GreenCore, T);
	const FLinearColor GlowColor = FMath::Lerp(RedHighlight, GreenHighlight, T);

	LockFrameMID->SetVectorParameterValue(TEXT("Color"), BaseColor);
	LockFrameMID->SetVectorParameterValue(TEXT("HighlightColor"), GlowColor);
	LockFrameMID->SetScalarParameterValue(TEXT("HighlightStrength"), FMath::Lerp(1.65f, 1.45f, T));
}

bool AWallStairwellActor::IsActorAtBottomEntry(const AActor* TestActor) const
{
	return IsStairwellAvailable() && IsValid(TestActor) && BottomTrigger && BottomTrigger->IsOverlappingActor(TestActor);
}

bool AWallStairwellActor::IsActorAtTopEntry(const AActor* TestActor) const
{
	return IsStairwellAvailable() && bAllowDescendFromTop && IsValid(TestActor) && TopTrigger && TopTrigger->IsOverlappingActor(TestActor);
}

bool AWallStairwellActor::IsActorAtLockedDoorway(const AActor* TestActor, FVector& OutDoorwayLocation) const
{
	if (IsStairwellAvailable() || !IsValid(TestActor))
	{
		return false;
	}
	if (BottomTrigger && BottomTrigger->IsOverlappingActor(TestActor))
	{
		OutDoorwayLocation = GetBottomThresholdWorld();
		return true;
	}
	if (bAllowDescendFromTop && TopTrigger && TopTrigger->IsOverlappingActor(TestActor))
	{
		OutDoorwayLocation = GetTopThresholdWorld();
		return true;
	}
	return false;
}

void AWallStairwellActor::BuildTraversalPath(bool bAscending, float CapsuleHalfHeight, TArray<FVector>& OutWaypoints) const
{
	OutWaypoints.Reset();
	const FVector BottomFloor = GetBottomThresholdWorld();
	const FVector TopFloor = GetTopThresholdWorld();
	const float CharZOffset = CapsuleHalfHeight + 2.0f;

	const FVector BottomPlay(BottomFloor.X, 0.0f, BottomFloor.Z + CharZOffset);
	const FVector BottomInside(BottomFloor.X, InteriorDepthY, BottomFloor.Z + CharZOffset);
	const FVector TopInside(TopFloor.X, InteriorDepthY, TopFloor.Z + CharZOffset);
	const FVector TopPlay(TopFloor.X, 0.0f, TopFloor.Z + CharZOffset);

	if (bAscending)
	{
		OutWaypoints.Add(BottomPlay);
		OutWaypoints.Add(BottomInside);
		OutWaypoints.Add(TopInside);
		OutWaypoints.Add(TopPlay);
	}
	else
	{
		OutWaypoints.Add(TopPlay);
		OutWaypoints.Add(TopInside);
		OutWaypoints.Add(BottomInside);
		OutWaypoints.Add(BottomPlay);
	}
}
