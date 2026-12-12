#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Core/JamPuzzleTypes.h"
#include "MechanismReceiverComponent.generated.h"

class APuzzlePressurePlate;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMechanismActivationChangedSignature, bool, bIsActivated);

/**
 * Reusable AND/OR mechanism activation component listening to one or more APuzzlePressurePlate actors.
 * Supports direct actor references or PlateId resolution through ARoomManager for Level Builder compatibility.
 */
UCLASS(ClassGroup = (Puzzle), meta = (BlueprintSpawnableComponent))
class JAMSTARTER_API UJamMechanismReceiverComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UJamMechanismReceiverComponent();

	/** Unique stable identifier for automated level construction and validation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mechanism")
	FName MechanismId = NAME_None;

	/** Logical combination rule across all resolved input plates (AllActive = AND, AnyActive = OR). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mechanism")
	EMechanismConditionMode ConditionMode = EMechanismConditionMode::AllActive;

	/** Direct references to controlling APuzzlePressurePlate actors. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mechanism")
	TArray<TObjectPtr<APuzzlePressurePlate>> InputPlates;

	/** Optional PlateId names resolved automatically via ARoomManager on BeginPlay (useful for scripts/Level Builder). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mechanism")
	TArray<FName> InputPlateIds;

	/** Inverts evaluated activation output (activated when condition is NOT met). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mechanism")
	bool bInvertOutput = false;

	/** Default state when no input plates are configured. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mechanism")
	bool bDefaultActivatedWhenNoInputs = false;

	/** Fired only when the evaluated mechanism activation output changes. */
	UPROPERTY(BlueprintAssignable, Category = "Mechanism|Events")
	FOnMechanismActivationChangedSignature OnMechanismActivationChanged;

	UFUNCTION(BlueprintPure, Category = "Mechanism")
	FName GetMechanismId() const { return MechanismId; }

	UFUNCTION(BlueprintPure, Category = "Mechanism")
	bool IsActivated() const { return bIsActivated; }

	UFUNCTION(BlueprintPure, Category = "Mechanism")
	bool HasAnyConfiguredInputs() const { return InputPlates.Num() > 0 || InputPlateIds.Num() > 0; }

	/** Forces synchronous re-evaluation (deferred cleanly if inside an atomic ARoomManager batch). */
	void RequestEvaluateActivation();

	/** Flushes pending evaluation synchronously at the end of an atomic batch. */
	void FlushPendingEvaluation();

	/** Resolves inputs, evaluates state synchronously, and broadcasts if bAllowBroadcast is true. */
	void ResetAndEvaluateSynchronously(bool bAllowBroadcast);

#if WITH_AUTOMATION_TESTS
	void ConfigureInputsForTest(FName InMechanismId, EMechanismConditionMode InMode, const TArray<APuzzlePressurePlate*>& InPlates, bool bInInvertOutput = false);
#endif

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleInputPlateStateChanged(APuzzlePressurePlate* Plate, const FPressurePlateStateInfo& StateInfo);

	void ResolvePlateIdsIfNeeded();
	void BindInputPlates();
	void UnbindInputPlates();
	void EvaluateActivation(bool bBroadcastIfChanged);

	TArray<TWeakObjectPtr<APuzzlePressurePlate>> BoundPlates;
	bool bIsActivated = false;
	bool bPendingDeferredEval = false;
};
