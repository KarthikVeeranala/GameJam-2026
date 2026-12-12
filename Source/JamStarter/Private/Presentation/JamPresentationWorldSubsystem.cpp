#include "Presentation/JamPresentationWorldSubsystem.h"
#include "Misc/App.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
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

	CachedCylinderMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	CachedSphereMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	CachedCubeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	LaserCoreMaterialAsset = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Character/Materials/M_CapsuleLaserCore.M_CapsuleLaserCore"));
	LaserHaloMaterialAsset = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Character/Materials/M_CapsuleLaserHalo.M_CapsuleLaserHalo"));
	StoneDebrisMaterialAsset = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Character/Materials/M_StoneDebris.M_StoneDebris"));
	ResonancePulseMaterialAsset = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Art/Character/Materials/M_ResonancePulse.M_ResonancePulse"));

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
	HideHandLaserVisual();
	ClearTransientVFX();
	if (AActor* Host = TransientFXHost.Get())
	{
		Host->Destroy();
	}
	TransientFXHost.Reset();

	for (const TWeakObjectPtr<UStaticMeshComponent>& CompPtr : { LaserCoreComp, LaserGlowComp, LaserMuzzleComp, LaserImpactComp })
	{
		if (UStaticMeshComponent* Comp = CompPtr.Get())
		{
			Comp->DestroyComponent();
		}
	}
	LaserCoreComp.Reset();
	LaserGlowComp.Reset();
	LaserMuzzleComp.Reset();
	LaserImpactComp.Reset();
	LaserCoreMID.Reset();
	LaserGlowMID.Reset();
	LaserMuzzleMID.Reset();
	LaserImpactMID.Reset();

	if (UFXSystemComponent* Spark = ActiveLaserSparkComp.Get())
	{
		Spark->DestroyComponent();
	}
	ActiveLaserSparkComp.Reset();
	bCapsuleBotBound = false;
	bHasCachedLaserUpdate = false;
	bHasActiveHandLaser = false;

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

	SuppressDefaultDebugLaserMesh(PuzzleChar);
	if (UManipulationComponent* Manip = PuzzleChar->GetManipulationComponent())
	{
		Manip->SetSuppressLegacyLaserBeamMesh(true);
	}

	SkelComp->SetSkeletalMesh(BotMesh);
	SkelComp->SetRelativeLocation(FVector(0.0f, 0.0f, -90.0f));
	// Local +Y is CapsuleBot's face in Interchange glTF import; -90 deg faces +X (right).
	CurrentMeshYaw = -90.0f;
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
	EnsureLaserVisualComponents(PuzzleChar);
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
			FVector(0.42f),
			false);
	}
}

void UJamPresentationWorldSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UpdateTransientVFX(DeltaTime);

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
			HideHandLaserVisual();
			return;
		}
	}

	if (!bCapsuleBotBound)
	{
		return;
	}

	SuppressDefaultDebugLaserMesh(Char);

	USkeletalMeshComponent* SkelComp = Char->GetMesh();
	if (!SkelComp)
	{
		return;
	}

	float DesiredYaw = CurrentMeshYaw;
	const UManipulationComponent* Manip = Char->GetManipulationComponent();
	const bool bHoldingBlock = Manip && Manip->IsHoldingBlock();
	if (bHoldingBlock)
	{
		if (const APropertyBlock* Held = Manip->GetHeldBlock())
		{
			const float DeltaX = Held->GetActorLocation().X - Char->GetActorLocation().X;
			if (FMath::Abs(DeltaX) > 1.0f)
			{
				DesiredYaw = (DeltaX >= 0.0f) ? -90.0f : 90.0f;
			}
		}
	}
	else if (Char->IsTraversingWallStairwell())
	{
		const float VelX = Char->GetVelocity().X;
		if (FMath::Abs(VelX) > 5.0f)
		{
			DesiredYaw = (VelX >= 0.0f) ? -90.0f : 90.0f;
		}
	}
	else
	{
		const float VelX = Char->GetVelocity().X;
		const bool bFalling = Char->GetCharacterMovement() && Char->GetCharacterMovement()->IsFalling();
		if (FMath::Abs(VelX) > 12.0f)
		{
			// Locomotion direction strictly governs facing; laser never overrides moving orientation.
			DesiredYaw = (VelX >= 0.0f) ? -90.0f : 90.0f;
		}
		else if (!bFalling && FMath::Abs(VelX) < 5.0f && Manip && !Manip->IsManipulationLocked())
		{
			// When standing completely still on ground, gently orient toward aim if cursor crosses well past body center.
			const float AimDeltaX = Manip->GetLastCursorPlanePoint().X - Char->GetActorLocation().X;
			if (FMath::Abs(AimDeltaX) > 60.0f)
			{
				DesiredYaw = (AimDeltaX >= 0.0f) ? -90.0f : 90.0f;
			}
		}
	}

	CurrentMeshYaw = FMath::FixedTurn(CurrentMeshYaw, DesiredYaw, DeltaTime * 720.0f);
	SkelComp->SetRelativeRotation(FRotator(0.0f, CurrentMeshYaw, 0.0f));

	// Keep the hand-origin beam anchored smoothly to LaserSocket_R as skeletal bones animate.
	if (Manip)
	{
		if (bHasCachedLaserUpdate)
		{
			RefreshHandLaserVisual(Char, CachedAuthoritativeEnd, bCachedHasTarget, bCachedTargetValid, CachedLaserProperty);
		}
		else
		{
			RefreshHandLaserVisual(Char, Manip->GetLastLaserEndPoint(), Manip->GetTargetBlock() != nullptr, Manip->HasValidDirectTarget(), Manip->GetSelectedProperty());
		}
	}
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
				SpawnResonancePulseRing(Block, Color);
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
	SpawnRedShatterDebris(DestroyedBlock);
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
	bHasCachedLaserUpdate = true;
	bCachedHasTarget = bHasTarget;
	bCachedTargetValid = bTargetValid;
	CachedLaserProperty = ActiveProperty;
	CachedAuthoritativeEnd = EndPoint;

	AJamPuzzleCharacter* Char = BoundCharacter.Get();
	if (!Char)
	{
		HideHandLaserVisual();
		return;
	}

	SuppressDefaultDebugLaserMesh(Char);
	RefreshHandLaserVisual(Char, EndPoint, bHasTarget, bTargetValid, ActiveProperty);
}

void UJamPresentationWorldSubsystem::SuppressDefaultDebugLaserMesh(AJamPuzzleCharacter* PuzzleChar)
{
	if (!PuzzleChar)
	{
		return;
	}

	TArray<UStaticMeshComponent*> StaticComps;
	PuzzleChar->GetComponents<UStaticMeshComponent>(StaticComps);
	for (UStaticMeshComponent* SMC : StaticComps)
	{
		if (!SMC)
		{
			continue;
		}
		const FString CompName = SMC->GetName();
		if (CompName == TEXT("VisualMesh") || CompName.Contains(TEXT("ManipulationLaserBeam")))
		{
			SMC->SetVisibility(false, false);
			SMC->SetHiddenInGame(true, false);
		}
	}
}

void UJamPresentationWorldSubsystem::EnsureLaserVisualComponents(AJamPuzzleCharacter* PuzzleChar)
{
	if (!PuzzleChar || !PuzzleChar->GetRootComponent())
	{
		return;
	}

	auto InitMeshComp = [&](TWeakObjectPtr<UStaticMeshComponent>& TargetComp, TWeakObjectPtr<UMaterialInstanceDynamic>& TargetMID, UStaticMesh* MeshAsset, UMaterialInterface* MatAsset, const TCHAR* CompName, bool bAttachToHandSocket)
	{
		if (TargetComp.IsValid() || !MeshAsset)
		{
			return;
		}
		UStaticMeshComponent* NewComp = NewObject<UStaticMeshComponent>(PuzzleChar, CompName);
		if (!NewComp)
		{
			return;
		}
		NewComp->SetStaticMesh(MeshAsset);
		NewComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		NewComp->SetGenerateOverlapEvents(false);
		NewComp->SetCastShadow(false);
		NewComp->bReceivesDecals = false;
		if (bAttachToHandSocket && PuzzleChar->GetMesh() && PuzzleChar->GetMesh()->DoesSocketExist(TEXT("LaserSocket_R")))
		{
			NewComp->SetupAttachment(PuzzleChar->GetMesh(), TEXT("LaserSocket_R"));
			NewComp->SetRelativeLocation(FVector::ZeroVector);
		}
		else
		{
			NewComp->SetupAttachment(PuzzleChar->GetRootComponent());
			NewComp->SetUsingAbsoluteLocation(true);
			NewComp->SetUsingAbsoluteRotation(true);
			NewComp->SetUsingAbsoluteScale(true);
		}
		NewComp->SetVisibility(false, false);
		NewComp->SetHiddenInGame(true, false);
		NewComp->RegisterComponent();

		if (MatAsset)
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(MatAsset, NewComp);
			NewComp->SetMaterial(0, MID);
			TargetMID = MID;
		}
		TargetComp = NewComp;
	};

	InitMeshComp(LaserCoreComp, LaserCoreMID, CachedCylinderMesh, LaserCoreMaterialAsset, TEXT("PresentationLaserCore"), false);
	InitMeshComp(LaserGlowComp, LaserGlowMID, CachedCylinderMesh, LaserHaloMaterialAsset, TEXT("PresentationLaserGlow"), false);
	InitMeshComp(LaserMuzzleComp, LaserMuzzleMID, CachedSphereMesh, LaserCoreMaterialAsset, TEXT("PresentationLaserMuzzle"), true);
	InitMeshComp(LaserImpactComp, LaserImpactMID, CachedSphereMesh, LaserCoreMaterialAsset, TEXT("PresentationLaserImpact"), false);
}

void UJamPresentationWorldSubsystem::HideHandLaserVisual()
{
	bHasActiveHandLaser = false;
	for (const TWeakObjectPtr<UStaticMeshComponent>& CompPtr : { LaserCoreComp, LaserGlowComp, LaserMuzzleComp, LaserImpactComp })
	{
		if (UStaticMeshComponent* Comp = CompPtr.Get())
		{
			Comp->SetVisibility(false, false);
			Comp->SetHiddenInGame(true, false);
		}
	}
	if (UFXSystemComponent* Spark = ActiveLaserSparkComp.Get())
	{
		Spark->SetVisibility(false);
	}
}

void UJamPresentationWorldSubsystem::RefreshHandLaserVisual(AJamPuzzleCharacter* PuzzleChar, const FVector& AuthoritativeEnd, bool bHasTarget, bool bTargetValid, EPuzzleProperty ActiveProperty)
{
	if (!PuzzleChar || !bCapsuleBotBound)
	{
		HideHandLaserVisual();
		return;
	}

	const UManipulationComponent* Manip = PuzzleChar->GetManipulationComponent();
	if (!Manip || !bHasTarget || Manip->IsManipulationLocked() || Manip->IsHoldingBlock() || PuzzleChar->IsTraversingWallStairwell())
	{
		HideHandLaserVisual();
		return;
	}

	EnsureLaserVisualComponents(PuzzleChar);
	USkeletalMeshComponent* SkelComp = PuzzleChar->GetMesh();
	if (!SkelComp)
	{
		HideHandLaserVisual();
		return;
	}

	const FVector HandMuzzle = SkelComp->DoesSocketExist(TEXT("LaserSocket_R"))
		? SkelComp->GetSocketLocation(TEXT("LaserSocket_R"))
		: (PuzzleChar->GetActorLocation() + FVector(0.0f, 0.0f, 12.0f));

	FVector VisualEnd = AuthoritativeEnd;
	const float RawLen = FVector::Dist(HandMuzzle, VisualEnd);
	if (AuthoritativeEnd.IsNearlyZero(1.0f) || RawLen < 8.0f)
	{
		HideHandLaserVisual();
		return;
	}

	// Cosmetic obstruction check from the actual hand emitter to the validated target endpoint
	// so the beam terminates honestly on an intervening edge rather than clipping through solids.
	bool bVisuallyBlocked = false;
	if (UWorld* World = PuzzleChar->GetWorld())
	{
		FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(PresentationLaserHandLOS), false, PuzzleChar);
		FHitResult Hit;
		const FVector Dir = (AuthoritativeEnd - HandMuzzle) / RawLen;
		if (World->LineTraceSingleByChannel(Hit, HandMuzzle, AuthoritativeEnd + Dir * 2.0f, ECC_Visibility, TraceParams))
		{
			AActor* HitActor = Hit.GetActor();
			const APropertyBlock* TargetBlock = Manip->GetTargetBlock();
			if (HitActor == TargetBlock)
			{
				VisualEnd = Hit.ImpactPoint;
			}
			else if (Hit.Distance < RawLen - 4.0f)
			{
				VisualEnd = Hit.ImpactPoint;
				bVisuallyBlocked = true;
			}
		}
	}

	const FVector BeamDelta = VisualEnd - HandMuzzle;
	const float VisualLen = BeamDelta.Size();
	if (VisualLen < 6.0f)
	{
		HideHandLaserVisual();
		return;
	}

	const FLinearColor PropColor = GetLinearColorForProperty(ActiveProperty);
	const bool bTargetReachableValid = bHasTarget && bTargetValid && !bVisuallyBlocked;
	const float FacingSignX = (CurrentMeshYaw < 0.0f) ? 1.0f : -1.0f;
	if (!bHasTarget && (((VisualEnd.X - HandMuzzle.X) * FacingSignX < 8.0f) || ((AuthoritativeEnd.X - HandMuzzle.X) * FacingSignX < 8.0f)))
	{
		HideHandLaserVisual();
		return;
	}
	const FLinearColor BlockedTint(0.68f, 0.48f, 0.32f, 1.0f);
	const FLinearColor IdleSlate(0.46f, 0.58f, 0.66f, 1.0f);

	FLinearColor CoreColor = IdleSlate;
	float CoreIntensity = 0.90f;
	float HaloOpacity = 0.14f;
	float CoreDiamCm = 0.95f;
	float HaloDiamCm = 2.4f;
	float MuzzleDiamCm = 2.6f;
	float ImpactDiamCm = 2.4f;

	if (bTargetReachableValid)
	{
		CoreColor = PropColor;
		CoreIntensity = 3.6f;
		HaloOpacity = 0.36f;
		CoreDiamCm = 2.15f;
		HaloDiamCm = 5.4f;
		MuzzleDiamCm = 4.6f;
		ImpactDiamCm = 5.4f;
	}
	else if (bHasTarget || bVisuallyBlocked)
	{
		const bool bOutOfRange = Manip->GetTargetRejectionReason() == EManipulationRejectionReason::OutOfRange;
		CoreColor = bOutOfRange ? FMath::Lerp(PropColor, BlockedTint, 0.58f) : BlockedTint;
		CoreIntensity = 1.65f;
		HaloOpacity = 0.20f;
		CoreDiamCm = 1.35f;
		HaloDiamCm = 3.4f;
		MuzzleDiamCm = 3.4f;
		ImpactDiamCm = 3.6f;
	}

	const FVector MidPoint = (HandMuzzle + VisualEnd) * 0.5f;
	const FRotator BeamRot = FRotationMatrix::MakeFromZ(BeamDelta / VisualLen).Rotator();

	if (UStaticMeshComponent* Core = LaserCoreComp.Get())
	{
		Core->SetWorldLocationAndRotation(MidPoint, BeamRot);
		Core->SetWorldScale3D(FVector(CoreDiamCm / 100.0f, CoreDiamCm / 100.0f, VisualLen / 100.0f));
		Core->SetVisibility(true, false);
		Core->SetHiddenInGame(false, false);
		if (UMaterialInstanceDynamic* MID = LaserCoreMID.Get())
		{
			MID->SetVectorParameterValue(TEXT("BeamColor"), CoreColor);
			MID->SetScalarParameterValue(TEXT("Intensity"), CoreIntensity);
		}
	}

	if (UStaticMeshComponent* Glow = LaserGlowComp.Get())
	{
		Glow->SetWorldLocationAndRotation(MidPoint, BeamRot);
		Glow->SetWorldScale3D(FVector(HaloDiamCm / 100.0f, HaloDiamCm / 100.0f, VisualLen / 100.0f));
		Glow->SetVisibility(true, false);
		Glow->SetHiddenInGame(false, false);
		if (UMaterialInstanceDynamic* MID = LaserGlowMID.Get())
		{
			MID->SetVectorParameterValue(TEXT("BeamColor"), CoreColor);
			MID->SetScalarParameterValue(TEXT("Opacity"), HaloOpacity);
			MID->SetScalarParameterValue(TEXT("Intensity"), CoreIntensity * 0.55f);
		}
	}

	if (UStaticMeshComponent* Muzzle = LaserMuzzleComp.Get())
	{
		Muzzle->SetWorldScale3D(FVector(MuzzleDiamCm / 100.0f));
		Muzzle->SetVisibility(true, false);
		Muzzle->SetHiddenInGame(false, false);
		if (UMaterialInstanceDynamic* MID = LaserMuzzleMID.Get())
		{
			MID->SetVectorParameterValue(TEXT("BeamColor"), CoreColor);
			MID->SetScalarParameterValue(TEXT("Intensity"), CoreIntensity * 1.15f);
		}
	}

	if (UStaticMeshComponent* Impact = LaserImpactComp.Get())
	{
		Impact->SetWorldLocation(VisualEnd);
		Impact->SetWorldScale3D(FVector(ImpactDiamCm / 100.0f));
		Impact->SetVisibility(bHasTarget || bVisuallyBlocked, false);
		Impact->SetHiddenInGame(!(bHasTarget || bVisuallyBlocked), false);
		if (UMaterialInstanceDynamic* MID = LaserImpactMID.Get())
		{
			MID->SetVectorParameterValue(TEXT("BeamColor"), CoreColor);
			MID->SetScalarParameterValue(TEXT("Intensity"), CoreIntensity);
		}
	}

	// Restrained Niagara impact resonance only on active/blocked target surface.
	if (!IsRunningCommandlet() && FApp::CanEverRender() && bTargetReachableValid)
	{
		UFXSystemComponent* Spark = ActiveLaserSparkComp.Get();
		if (!Spark)
		{
			Spark = SpawnNiagaraSystem(
				TEXT("/Game/VFX/NS_BeamSpark.NS_BeamSpark"),
				PuzzleChar,
				VisualEnd,
				CoreColor,
				FVector(0.32f),
				false);
			ActiveLaserSparkComp = Spark;
		}
		if (Spark)
		{
			Spark->SetWorldLocation(VisualEnd);
			Spark->SetWorldScale3D(FVector(0.32f));
			Spark->SetColorParameter(TEXT("Color"), CoreColor);
			Spark->SetColorParameter(TEXT("User.Color"), CoreColor);
			Spark->SetVisibility(true);
		}
	}
	else if (UFXSystemComponent* Spark = ActiveLaserSparkComp.Get())
	{
		Spark->SetVisibility(false);
	}

	bHasActiveHandLaser = true;
	LastVisualLaserStart = HandMuzzle;
	LastVisualLaserEnd = VisualEnd;
}

void UJamPresentationWorldSubsystem::SpawnRedShatterDebris(APropertyBlock* DestroyedBlock)
{
	UWorld* World = GetWorld();
	if (!DestroyedBlock || !World || !CachedCubeMesh || IsRunningCommandlet() || !FApp::CanEverRender())
	{
		return;
	}

	if (!TransientFXHost.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		TransientFXHost = World->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
		if (TransientFXHost.IsValid())
		{
			TransientFXHost->SetActorEnableCollision(false);
		}
	}
	AActor* Host = TransientFXHost.Get();
	if (!Host)
	{
		return;
	}

	const FVector Center = DestroyedBlock->GetActorLocation();
	const FVector Dim = DestroyedBlock->GetBlockDimensions();
	const float BaseScale = FMath::Clamp(FMath::Min3(Dim.X, Dim.Y, Dim.Z) / 100.0f, 0.5f, 2.2f);
	const FLinearColor ShardColors[3] = {
		FLinearColor(0.58f, 0.48f, 0.39f, 1.0f), // Warm limestone core
		FLinearColor(0.46f, 0.20f, 0.16f, 1.0f), // Muted crimson stone
		FLinearColor(0.68f, 0.62f, 0.53f, 1.0f)  // Travertine highlight
	};

	const int32 ShardCount = 10;
	for (int32 Idx = 0; Idx < ShardCount; ++Idx)
	{
		const float Angle = (static_cast<float>(Idx) / ShardCount) * TWO_PI + 0.35f;
		const FVector Offset(
			FMath::Cos(Angle) * Dim.X * 0.26f,
			FMath::Sin(Angle * 1.7f) * Dim.Y * 0.20f,
			(((Idx % 3) - 1) * Dim.Z * 0.24f));

		UStaticMeshComponent* PieceComp = NewObject<UStaticMeshComponent>(Host);
		if (!PieceComp)
		{
			continue;
		}
		PieceComp->SetStaticMesh(CachedCubeMesh);
		PieceComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		PieceComp->SetGenerateOverlapEvents(false);
		PieceComp->SetCastShadow(true);
		PieceComp->SetUsingAbsoluteLocation(true);
		PieceComp->SetUsingAbsoluteRotation(true);
		PieceComp->SetUsingAbsoluteScale(true);
		PieceComp->SetWorldLocationAndRotation(
			Center + Offset,
			FRotator(Idx * 23.0f, Idx * 47.0f, Idx * 17.0f));
		const FVector ShardScale = FVector(
			(0.18f + (Idx % 3) * 0.06f) * BaseScale,
			(0.16f + ((Idx + 1) % 3) * 0.05f) * BaseScale,
			(0.15f + ((Idx + 2) % 3) * 0.05f) * BaseScale);
		PieceComp->SetWorldScale3D(ShardScale);
		PieceComp->RegisterComponentWithWorld(World);

		UMaterialInstanceDynamic* MID = nullptr;
		if (StoneDebrisMaterialAsset)
		{
			MID = UMaterialInstanceDynamic::Create(StoneDebrisMaterialAsset, PieceComp);
			MID->SetVectorParameterValue(TEXT("TintColor"), ShardColors[Idx % 3]);
			MID->SetScalarParameterValue(TEXT("EmissiveFade"), 0.65f);
			PieceComp->SetMaterial(0, MID);
		}

		FTransientDebrisPiece Entry;
		Entry.Component = PieceComp;
		Entry.DynamicMaterial = MID;
		Entry.Velocity = FVector(
			FMath::Cos(Angle) * (95.0f + (Idx % 3) * 35.0f),
			FMath::Sin(Angle * 2.0f) * 38.0f,
			70.0f + (Idx % 4) * 42.0f);
		Entry.SpinRate = FRotator(140.0f + Idx * 35.0f, -180.0f + Idx * 40.0f, 110.0f);
		Entry.InitialScale = ShardScale;
		Entry.Lifetime = 0.44f + (Idx % 3) * 0.06f;
		ActiveDebrisPieces.Add(Entry);
	}
}

void UJamPresentationWorldSubsystem::SpawnResonancePulseRing(APropertyBlock* Block, const FLinearColor& Color)
{
	UWorld* World = GetWorld();
	if (!Block || !World || !CachedCubeMesh || !ResonancePulseMaterialAsset || IsRunningCommandlet() || !FApp::CanEverRender())
	{
		return;
	}

	if (!TransientFXHost.IsValid())
	{
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		TransientFXHost = World->SpawnActor<AActor>(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, Params);
		if (TransientFXHost.IsValid())
		{
			TransientFXHost->SetActorEnableCollision(false);
		}
	}
	AActor* Host = TransientFXHost.Get();
	if (!Host)
	{
		return;
	}

	UStaticMeshComponent* RingComp = NewObject<UStaticMeshComponent>(Host);
	if (!RingComp)
	{
		return;
	}
	RingComp->SetStaticMesh(CachedCubeMesh);
	RingComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RingComp->SetGenerateOverlapEvents(false);
	RingComp->SetCastShadow(false);
	RingComp->SetUsingAbsoluteLocation(true);
	RingComp->SetUsingAbsoluteRotation(true);
	RingComp->SetUsingAbsoluteScale(true);

	const FVector InitialScale = Block->GetBlockDimensions() / 100.0f * 1.03f;
	RingComp->SetWorldLocationAndRotation(Block->GetActorLocation(), Block->GetActorRotation());
	RingComp->SetWorldScale3D(InitialScale);
	RingComp->RegisterComponentWithWorld(World);

	UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(ResonancePulseMaterialAsset, RingComp);
	MID->SetVectorParameterValue(TEXT("PulseColor"), Color);
	MID->SetScalarParameterValue(TEXT("Opacity"), 0.36f);
	RingComp->SetMaterial(0, MID);

	FTransientPulseRing Pulse;
	Pulse.Component = RingComp;
	Pulse.DynamicMaterial = MID;
	Pulse.InitialScale = InitialScale;
	Pulse.TargetScale = InitialScale * 1.24f;
	Pulse.Lifetime = 0.34f;
	ActivePulseRings.Add(Pulse);
}

void UJamPresentationWorldSubsystem::UpdateTransientVFX(float DeltaTime)
{
	for (int32 Idx = ActiveDebrisPieces.Num() - 1; Idx >= 0; --Idx)
	{
		FTransientDebrisPiece& Piece = ActiveDebrisPieces[Idx];
		Piece.Age += DeltaTime;
		UStaticMeshComponent* Comp = Piece.Component.Get();
		if (!Comp || Piece.Age >= Piece.Lifetime)
		{
			if (Comp)
			{
				Comp->DestroyComponent();
			}
			ActiveDebrisPieces.RemoveAtSwap(Idx);
			continue;
		}

		const float Alpha = FMath::Clamp(Piece.Age / Piece.Lifetime, 0.0f, 1.0f);
		Piece.Velocity.Z -= 920.0f * DeltaTime;
		Comp->SetWorldLocation(Comp->GetComponentLocation() + Piece.Velocity * DeltaTime);
		Comp->SetWorldRotation(Comp->GetComponentRotation() + Piece.SpinRate * DeltaTime);
		Comp->SetWorldScale3D(Piece.InitialScale * (1.0f - Alpha * Alpha));
		if (UMaterialInstanceDynamic* MID = Piece.DynamicMaterial.Get())
		{
			MID->SetScalarParameterValue(TEXT("EmissiveFade"), (1.0f - Alpha) * 0.65f);
		}
	}

	for (int32 Idx = ActivePulseRings.Num() - 1; Idx >= 0; --Idx)
	{
		FTransientPulseRing& Pulse = ActivePulseRings[Idx];
		Pulse.Age += DeltaTime;
		UStaticMeshComponent* Comp = Pulse.Component.Get();
		if (!Comp || Pulse.Age >= Pulse.Lifetime)
		{
			if (Comp)
			{
				Comp->DestroyComponent();
			}
			ActivePulseRings.RemoveAtSwap(Idx);
			continue;
		}

		const float Alpha = FMath::Clamp(Pulse.Age / Pulse.Lifetime, 0.0f, 1.0f);
		const float SmoothAlpha = 1.0f - FMath::Square(1.0f - Alpha);
		Comp->SetWorldScale3D(FMath::Lerp(Pulse.InitialScale, Pulse.TargetScale, SmoothAlpha));
		if (UMaterialInstanceDynamic* MID = Pulse.DynamicMaterial.Get())
		{
			MID->SetScalarParameterValue(TEXT("Opacity"), 0.36f * (1.0f - Alpha));
		}
	}
}

void UJamPresentationWorldSubsystem::ClearTransientVFX()
{
	for (const FTransientDebrisPiece& Piece : ActiveDebrisPieces)
	{
		if (UStaticMeshComponent* Comp = Piece.Component.Get())
		{
			Comp->DestroyComponent();
		}
	}
	ActiveDebrisPieces.Reset();

	for (const FTransientPulseRing& Pulse : ActivePulseRings)
	{
		if (UStaticMeshComponent* Comp = Pulse.Component.Get())
		{
			Comp->DestroyComponent();
		}
	}
	ActivePulseRings.Reset();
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
