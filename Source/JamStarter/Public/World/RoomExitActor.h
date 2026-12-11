#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RoomExitActor.generated.h"

class UBoxComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class USceneComponent;
class UStaticMeshComponent;

/**
 * Reusable room completion doorway/exit trigger.
 * Guarded by UJamRunSubsystem so it triggers at most once per room attempt.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API ARoomExitActor : public AActor
{
	GENERATED_BODY()

public:
	ARoomExitActor();

	/** Optional explicit destination map name. If None, uses the next configured entry in UJamRunSubsystem::CampaignRooms (or completes the campaign). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Exit")
	FName NextMapName = NAME_None;

	/** Optional efficiency/completion bonus points awarded once upon exit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Exit", meta = (ClampMin = "0"))
	int32 CompletionBonusPoints = 0;

	/** Half-extents of the exit overlap volume in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Exit")
	FVector TriggerExtent = FVector(70.0f, 95.0f, 110.0f);

	/** When true, requires the character to be standing on ground (not glancing past mid-jump or inside a wall stairwell). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Exit")
	bool bRequireGrounded = false;

	/** Displays a subtle Shipping-safe beacon indicator pad/frame inside the doorway. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Room Exit|Visuals")
	bool bShowExitVisual = true;

	/** Programmatic trigger helper (also invoked automatically on Pawn overlap). */
	UFUNCTION(BlueprintCallable, Category = "Room Exit")
	bool TryActivateExit(AActor* EnteringActor);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleExitBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void SynchronizeComponents();
	void UpdateVisualAppearance();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Room Exit", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Room Exit", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> ExitTrigger;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Room Exit", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> ExitBeaconMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> BaseVisualMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BeaconMaterial;
};
