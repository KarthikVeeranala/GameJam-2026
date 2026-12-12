#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/JamPuzzleTypes.h"
#include "MechanicalGateActor.generated.h"

class UBoxComponent;
class UJamMechanismReceiverComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class USoundBase;
class UStaticMeshComponent;
class UTextRenderComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnMechanicalGateStateChangedSignature, AMechanicalGateActor*, Gate, EMechanismGateState, NewGateState);

/**
 * Reusable architectural mechanical gate controlled via UJamMechanismReceiverComponent (AND/OR).
 * Closed gates block player movement, pushed Green blocks, and ECC_Visibility laser LOS.
 * Closing safely defers (ClosingBlocked) whenever the player or a living block occupies the doorway footprint.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AMechanicalGateActor : public AActor
{
	GENERATED_BODY()

public:
	AMechanicalGateActor();

	/** Gate leaf dimensions in cm (X thickness, Y depth across doorway, Z height from floor). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gate|Geometry", meta = (ClampMin = "16.0"))
	FVector GateDimensions = FVector(40.0f, 180.0f, 240.0f);

	/** Vertical lift distance (cm) when open. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gate|Geometry", meta = (ClampMin = "40.0"))
	float OpenLiftHeight = 240.0f;

	/** Slide speed (cm/s) for visual & physical leaf transition (0 = instant snap). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gate|Movement", meta = (ClampMin = "0.0"))
	float OpenCloseSpeed = 600.0f;

	/** Optional initial open bias when no mechanism inputs override it. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gate")
	bool bStartOpen = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gate|Visuals")
	TObjectPtr<UMaterialInterface> BaseMaterial;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gate|Visuals")
	FLinearColor ClosedColor = FLinearColor(0.55f, 0.22f, 0.18f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gate|Visuals")
	FLinearColor OpenColor = FLinearColor(0.20f, 0.65f, 0.45f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gate|Visuals")
	FLinearColor BlockedColor = FLinearColor(0.88f, 0.62f, 0.16f, 1.0f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gate|Audio")
	TObjectPtr<USoundBase> OpenSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Gate|Audio")
	TObjectPtr<USoundBase> CloseSound;

	UPROPERTY(BlueprintAssignable, Category = "Gate|Events")
	FOnMechanicalGateStateChangedSignature OnGateStateChanged;

	UFUNCTION(BlueprintPure, Category = "Gate")
	UJamMechanismReceiverComponent* GetMechanismReceiver() const { return MechanismReceiver; }

	UFUNCTION(BlueprintPure, Category = "Gate")
	bool IsDesiredOpen() const { return bDesiredOpen; }

	UFUNCTION(BlueprintPure, Category = "Gate")
	bool IsPhysicallyOpenOrTraversable() const { return GateState == EMechanismGateState::Open || GateState == EMechanismGateState::ClosingBlocked || GateState == EMechanismGateState::Opening; }

	UFUNCTION(BlueprintPure, Category = "Gate")
	EMechanismGateState GetGateState() const { return GateState; }

	/** True when any AJamPuzzleCharacter or living APropertyBlock currently occupies the doorway closure footprint. */
	UFUNCTION(BlueprintPure, Category = "Gate")
	bool IsClosurePathObstructed() const;

	/** Synchronously applies snapshot-restored mechanism state without obstruction traps. */
	void ResetToRestoredMechanismState();

#if WITH_AUTOMATION_TESTS
	void ConfigureGateForTest(FName InMechanismId, const FVector& InDimensions, float InOpenLiftHeight, float InSpeed = 0.0f);
#endif

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gate|Components")
	TObjectPtr<USceneComponent> RootScene;

	/** Physical collider matching the moving gate leaf (BlockAll including ECC_Visibility when closed). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gate|Components")
	TObjectPtr<UBoxComponent> GateLeafCollider;

	/** Visual gate leaf mesh. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gate|Components")
	TObjectPtr<UStaticMeshComponent> GateLeafMesh;

	/** World-space gate status label (e.g., OPEN / BLOCKED) strictly non-colliding. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gate|Components")
	TObjectPtr<UTextRenderComponent> GateStatusText;

	/** Reusable AND/OR multi-plate activation receiver. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Gate|Components")
	TObjectPtr<UJamMechanismReceiverComponent> MechanismReceiver;

private:
	UFUNCTION()
	void HandleMechanismActivationChanged(bool bIsActivated);

	void SynchronizeDimensionsAndLeaf();
	void SetGateState(EMechanismGateState NewState);
	void ApplyLeafCollisionAndVisuals();

	EMechanismGateState GateState = EMechanismGateState::Closed;
	bool bDesiredOpen = false;
	float CurrentLiftZ = 0.0f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LeafMaterial;
};
