#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "JamLoreGameMode.generated.h"

/**
 * Dedicated GameMode for the real-time Fallen Civilization Lore Prologue (/Game/Maps/L_LorePrologue).
 * Leaves campaign snapshots, RoomManagers, and gameplay pawns untouched before Chamber 00 begins.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamLoreGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AJamLoreGameMode();
};

/**
 * Controller for L_LorePrologue: triggers the 4-beat Lore Prologue sequence on BeginPlay,
 * supports skipping cleanly via Esc/Space or the overlay Skip button, and advances to L_Level00.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamLorePlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AJamLorePlayerController();

	/** Advances directly into Chamber 00 (L_Level00) once the prologue finishes or is skipped. */
	UFUNCTION(BlueprintCallable, Category = "Cinematics|Lore")
	void AdvanceToOpeningChamber();

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

private:
	void HandleSkipPressed();
};
