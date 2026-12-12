#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "JamMainMenuMode.generated.h"

class UUserWidget;

/**
 * Dedicated GameMode for L_MainMenu. Does not spawn a gameplay puzzle pawn or modify AJamPuzzleGameMode.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AJamMainMenuGameMode();
};

/**
 * Lightweight UI-only PlayerController for L_MainMenu.
 * Registers MainMenuMapName with UJamRunSubsystem and manages WBP_MainMenu lifecycle/teardown.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamMainMenuPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AJamMainMenuPlayerController();

	/** Widget Blueprint spawned for the Main Menu screen (WBP_MainMenu). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI|MainMenu")
	TSubclassOf<UUserWidget> MainMenuWidgetClass;

	/** Map name registered with UJamRunSubsystem so in-game screens can return cleanly to L_MainMenu. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "UI|MainMenu")
	FName MainMenuMapName = TEXT("L_MainMenu");

	UFUNCTION(BlueprintPure, Category = "UI|MainMenu")
	UUserWidget* GetMainMenuWidget() const { return ActiveMainMenuWidget.Get(); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void EnsureMainMenuWidget();
	void DestroyMainMenuWidget();
	void BindMenuCamera();

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ActiveMainMenuWidget;
};
