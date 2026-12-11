#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/JamPuzzleTypes.h"
#include "RoomHazardVolume.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Reusable hazard/pit failure volume.
 * Entering triggers explicit failure via UJamRunSubsystem::TriggerRoomFailure (never caused by 0 points).
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API ARoomHazardVolume : public AActor
{
	GENERATED_BODY()

public:
	ARoomHazardVolume();

	/** Half-extents of the hazard trigger volume in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard")
	FVector HazardExtent = FVector(300.0f, 140.0f, 60.0f);

	/** Reported failure classification when triggered. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard")
	ERoomFailureReason FailureReason = ERoomFailureReason::FellOutOfBounds;

	/** Human-readable failure message displayed by the HUD/failure overlay. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard")
	FText FailureMessage;

	/** Optional subtle surface marker when used as a visible hazard floor strip rather than an invisible pit volume. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hazard|Visuals")
	bool bShowHazardVisual = false;

	/** Programmatic trigger helper (also invoked automatically on Pawn overlap). */
	UFUNCTION(BlueprintCallable, Category = "Hazard")
	bool TryTriggerHazard(AActor* EnteringActor);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleHazardBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void SynchronizeComponents();
	void UpdateVisualAppearance();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> HazardBox;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Hazard", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> HazardVisualMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> BaseVisualMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> HazardMaterial;
};
