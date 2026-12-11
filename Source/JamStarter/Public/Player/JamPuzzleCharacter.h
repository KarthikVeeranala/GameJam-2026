#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "JamPuzzleCharacter.generated.h"

class UInputAction;
class UJamCharacterMovementComponent;
class UStaticMeshComponent;
struct FInputActionValue;

/**
 * Playable 2.5D puzzle character constrained to the X/Z gameplay plane.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamPuzzleCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	explicit AJamPuzzleCharacter(const FObjectInitializer& ObjectInitializer);

	/** Returns the custom plane-constrained movement component. */
	UFUNCTION(BlueprintPure, Category = "Movement")
	UJamCharacterMovementComponent* GetJamMovementComponent() const;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void OnJumped_Implementation() override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Optional non-colliding visual mesh for greybox testing and Blueprint customization. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> VisualMesh;

	/** Enhanced Input action for horizontal movement along world X (+X right, -X left). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	/** Enhanced Input action for jumping. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	/** Logs jump apex height and horizontal displacement in non-shipping builds for layout calibration. */
	UPROPERTY(EditDefaultsOnly, Category = "Debug|Metrics")
	bool bLogJumpMetrics = true;

private:
	void HandleMove(const FInputActionValue& Value);

#if !UE_BUILD_SHIPPING
	bool bTrackingJump = false;
	FVector JumpStartLocation = FVector::ZeroVector;
	float JumpPeakZ = 0.0f;
#endif
};
