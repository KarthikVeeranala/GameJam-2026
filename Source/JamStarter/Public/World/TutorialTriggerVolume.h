#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TutorialTriggerVolume.generated.h"

class UBoxComponent;
class USceneComponent;

/**
 * Reusable environmental volume that introduces a mechanic tutorial once per run
 * when entered by AJamPuzzleCharacter.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API ATutorialTriggerVolume : public AActor
{
	GENERATED_BODY()

public:
	ATutorialTriggerVolume();

	/** TutorialId inside UJamRunSubsystem::TutorialCatalog triggered on overlap. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	FName TutorialId = NAME_None;

	/** Half-extents of the trigger box in cm. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	FVector TriggerExtent = FVector(80.0f, 100.0f, 120.0f);

	/** Trigger only while room lifecycle state is Playing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Tutorial")
	bool bOnlyTriggerWhilePlaying = true;

#if WITH_AUTOMATION_TESTS
	void ConfigureForTest(FName InTutorialId, const FVector& InExtent);
#endif

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void HandleTriggerBeginOverlap(UPrimitiveComponent* OverlappedComp, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	void SynchronizeVolume();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Tutorial", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> TriggerBox;
};
