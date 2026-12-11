#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Core/JamPuzzleTypes.h"
#include "JamPuzzlePlayerController.generated.h"

class UInputMappingContext;
class ARoomCameraActor;

/**
 * Player controller for 2.5D puzzle gameplay: installs Enhanced Input and locks the fixed room camera.
 * Non-shipping debug keys (1/2/3, Tab, M) and HUD overlay are compiled out in Shipping builds.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamPuzzlePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AJamPuzzlePlayerController();

	/** Enhanced Input mapping context applied to the local player at startup. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	/** Map name used by the Sprint 1A M debug transition shortcut (non-shipping only). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Debug")
	FName DebugTransitionMapName = TEXT("L_PersistenceTest");

	/** Assigns the fixed room camera as the active view target if found in the level. */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void BindRoomCamera();

protected:
	virtual void BeginPlay() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void SetupInputComponent() override;
#if !UE_BUILD_SHIPPING
	virtual void PlayerTick(float DeltaTime) override;
#endif

private:
#if !UE_BUILD_SHIPPING
	EPuzzleGroup DebugActiveGroup = EPuzzleGroup::X;

	void DrawSprint1ADebugHUD() const;
	void DebugApplyProperty(EPuzzleProperty NewProperty);
	void DebugSelectRed();
	void DebugSelectBlue();
	void DebugSelectGreen();
	void DebugCycleGroup();
	void DebugSwitchMap();
#endif
};
