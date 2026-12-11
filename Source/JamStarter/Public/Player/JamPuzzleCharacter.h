#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "JamPuzzleCharacter.generated.h"

class UInputAction;
class UJamCharacterMovementComponent;
class UManipulationComponent;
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

	/** Returns the cursor-directed manipulation component. */
	UFUNCTION(BlueprintPure, Category = "Manipulation")
	UManipulationComponent* GetManipulationComponent() const { return ManipulationComponent; }

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;
	virtual void OnJumped_Implementation() override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void Tick(float DeltaSeconds) override;

	/** Optional non-colliding visual mesh for greybox testing and Blueprint customization. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Visual")
	TObjectPtr<UStaticMeshComponent> VisualMesh;

	/** Cursor-directed laser targeting, preview, confirmation, and block manipulation component. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Manipulation")
	TObjectPtr<UManipulationComponent> ManipulationComponent;

	/** Enhanced Input action for horizontal movement along world X (+X right, -X left). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	/** Enhanced Input action for jumping. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	/** Selects Red manipulation property (1). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SelectRedAction;

	/** Selects Blue manipulation property (2). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SelectBlueAction;

	/** Selects Green manipulation property (3). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> SelectGreenAction;

	/** Confirms group property change on targeted block (LMB). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ConfirmManipulationAction;

	/** Grabs/releases individual Green block or destroys individual Red block (E). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	/** Toggles pulled-back Map Overview camera mode (Tab). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ToggleOverviewAction;

	/** Pans Overview camera horizontally via mouse wheel. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> PanOverviewAction;

	/** Logs jump apex height and horizontal displacement in non-shipping builds for layout calibration. */
	UPROPERTY(EditDefaultsOnly, Category = "Debug|Metrics")
	bool bLogJumpMetrics = true;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleJumpStart();
	void HandleSelectRed();
	void HandleSelectBlue();
	void HandleSelectGreen();
	void HandleConfirmManipulation();
	void HandleInteract();
	void HandleToggleOverview();
	void HandlePanOverview(const FInputActionValue& Value);

#if !UE_BUILD_SHIPPING
	bool bTrackingJump = false;
	FVector JumpStartLocation = FVector::ZeroVector;
	float JumpPeakZ = 0.0f;
#endif
};
