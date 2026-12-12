#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Subsystems/WorldSubsystem.h"
#include "Core/JamPuzzleTypes.h"
#include "JamPresentationWorldSubsystem.generated.h"

class AJamPuzzleCharacter;
class APropertyBlock;
class APuzzlePressurePlate;
class ARoomExitActor;
class UFXSystemComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class USoundBase;
class UAnimInstance;
class USkeletalMesh;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * Presentation-owned Blueprint bridge actor spawned once per gameplay world
 * to trigger Niagara effects cleanly without introducing a Niagara C++ dependency in Build.cs.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamPresentationVFXBridge : public AActor
{
	GENERATED_BODY()

public:
	AJamPresentationVFXBridge();

	UFUNCTION(BlueprintImplementableEvent, Category = "Presentation|VFX")
	void PlayPropertyTransformFX(FVector Location, FLinearColor Color, FVector BlockDimensions);

	UFUNCTION(BlueprintImplementableEvent, Category = "Presentation|VFX")
	void PlayRedShatterFX(FVector Location, FVector BlockDimensions);

	UFUNCTION(BlueprintImplementableEvent, Category = "Presentation|VFX")
	void UpdateLaserBeamSparkFX(FVector StartPoint, FVector EndPoint, bool bHasTarget, bool bTargetValid, FLinearColor PropertyColor);

	UFUNCTION(BlueprintImplementableEvent, Category = "Presentation|VFX")
	void AttachExitShimmerFX(AActor* ExitActor);
};

/**
 * World-scoped cosmetic coordinator for P2 Character & Game Feel:
 * - Binds SK_CapsuleBot + ABP_CapsuleBot to AJamPuzzleCharacter's non-colliding SkeletalMeshComponent
 *   and hides the placeholder cylinder without altering capsule dimensions, physics, or movement.
 * - Updates cosmetic mesh facing yaw smoothly toward movement / held Green blocks.
 * - Dispatches cosmetic Niagara VFX and deduplicated property/lock/plate audio cues.
 */
UCLASS()
class JAMSTARTER_API UJamPresentationWorldSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	UFUNCTION(BlueprintPure, Category = "Presentation|World")
	bool IsCapsuleBotVisualActive() const { return bCapsuleBotBound; }

	UFUNCTION(BlueprintPure, Category = "Presentation|World")
	bool HasActiveHandLaser() const { return bHasActiveHandLaser; }

	UFUNCTION(BlueprintPure, Category = "Presentation|World")
	FVector GetLastVisualLaserStart() const { return LastVisualLaserStart; }

	UFUNCTION(BlueprintPure, Category = "Presentation|World")
	FVector GetLastVisualLaserEnd() const { return LastVisualLaserEnd; }

private:
	struct FTransientDebrisPiece
	{
		TWeakObjectPtr<UStaticMeshComponent> Component;
		TWeakObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;
		FVector Velocity = FVector::ZeroVector;
		FRotator SpinRate = FRotator::ZeroRotator;
		FVector InitialScale = FVector(0.2f);
		float Age = 0.0f;
		float Lifetime = 0.48f;
	};

	struct FTransientPulseRing
	{
		TWeakObjectPtr<UStaticMeshComponent> Component;
		TWeakObjectPtr<UMaterialInstanceDynamic> DynamicMaterial;
		FVector InitialScale = FVector(1.0f);
		FVector TargetScale = FVector(1.28f);
		float Age = 0.0f;
		float Lifetime = 0.36f;
	};

	void SetupCharacterVisuals(AJamPuzzleCharacter* PuzzleChar);
	void BindWorldGameplayActors(UWorld& World);
	void EnsureLaserVisualComponents(AJamPuzzleCharacter* PuzzleChar);
	void SuppressDefaultDebugLaserMesh(AJamPuzzleCharacter* PuzzleChar);
	void RefreshHandLaserVisual(AJamPuzzleCharacter* PuzzleChar, const FVector& AuthoritativeEnd, bool bHasTarget, bool bTargetValid, EPuzzleProperty ActiveProperty);
	void HideHandLaserVisual();
	void SpawnRedShatterDebris(APropertyBlock* DestroyedBlock);
	void SpawnResonancePulseRing(APropertyBlock* Block, const FLinearColor& Color);
	void UpdateTransientVFX(float DeltaTime);
	void ClearTransientVFX();
	UFXSystemComponent* SpawnNiagaraSystem(const TCHAR* AssetPath, AActor* OwnerActor, const FVector& WorldLocation, const FLinearColor& Color, const FVector& Scale, bool bAutoDestroy);

	UFUNCTION()
	void HandleBlockDestroyed(APropertyBlock* DestroyedBlock);

	UFUNCTION()
	void HandleBlockLocked(APropertyBlock* LockedBlock, EPuzzleGroup Group, EPuzzleProperty LockedProperty);

	UFUNCTION()
	void HandleLaserBeamUpdated(FVector StartPoint, FVector EndPoint, bool bHasTarget, bool bTargetValid, EPuzzleProperty ActiveProperty);

	UFUNCTION()
	void HandleManipulationCommitted(const FManipulationCommittedInfo& CommittedInfo);

	UFUNCTION()
	void HandlePlateStateChanged(APuzzlePressurePlate* Plate, const FPressurePlateStateInfo& StateInfo);

	static FLinearColor GetLinearColorForProperty(EPuzzleProperty Prop);

	TWeakObjectPtr<AJamPuzzleCharacter> BoundCharacter;
	TWeakObjectPtr<AActor> TransientFXHost;
	TWeakObjectPtr<UFXSystemComponent> ActiveLaserSparkComp;
	TWeakObjectPtr<UStaticMeshComponent> LaserCoreComp;
	TWeakObjectPtr<UStaticMeshComponent> LaserGlowComp;
	TWeakObjectPtr<UStaticMeshComponent> LaserMuzzleComp;
	TWeakObjectPtr<UStaticMeshComponent> LaserImpactComp;
	TWeakObjectPtr<UMaterialInstanceDynamic> LaserCoreMID;
	TWeakObjectPtr<UMaterialInstanceDynamic> LaserGlowMID;
	TWeakObjectPtr<UMaterialInstanceDynamic> LaserMuzzleMID;
	TWeakObjectPtr<UMaterialInstanceDynamic> LaserImpactMID;
	TArray<TWeakObjectPtr<APropertyBlock>> BoundBlocks;
	TArray<FTransientDebrisPiece> ActiveDebrisPieces;
	TArray<FTransientPulseRing> ActivePulseRings;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CachedCylinderMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CachedSphereMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CachedCubeMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LaserCoreMaterialAsset;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> LaserHaloMaterialAsset;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> StoneDebrisMaterialAsset;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> ResonancePulseMaterialAsset;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> LockConfirmSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> PropertyUnlockSound;

	UPROPERTY(Transient)
	TObjectPtr<USoundBase> PlateDeactivateSound;

	bool bCapsuleBotBound = false;
	float CurrentMeshYaw = -90.0f;
	bool bHasCachedLaserUpdate = false;
	bool bCachedHasTarget = false;
	bool bCachedTargetValid = false;
	EPuzzleProperty CachedLaserProperty = EPuzzleProperty::Neutral;
	FVector CachedAuthoritativeEnd = FVector::ZeroVector;
	bool bHasActiveHandLaser = false;
	FVector LastVisualLaserStart = FVector::ZeroVector;
	FVector LastVisualLaserEnd = FVector::ZeroVector;
	uint64 LastGroupPulseFrame = 0;
	TMap<FName, bool> PreviousPlateActiveStates;
};
