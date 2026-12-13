#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "JamEndingGameMode.generated.h"

class UJamCampaignCompleteScreenWidget;
class UJamCreditsWidget;
class UUserWidget;

/**
 * Dedicated GameMode for the sunlit ending terrace cinematic (L_EndingTerrace).
 * Keeps campaign completion stats and puzzle snapshots intact by avoiding puzzle pawn/RoomManager instantiation.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamEndingGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AJamEndingGameMode();
};

/**
 * Controller for L_EndingTerrace: starts the Ending Cinematic on BeginPlay, routes Skip input cleanly,
 * and presents WBP_CampaignCompleteScreen + Credits once the finale finishes or is skipped.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API AJamEndingPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AJamEndingPlayerController();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Ending")
	TSubclassOf<UUserWidget> CampaignCompleteWidgetClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "UI|Ending")
	TSubclassOf<UUserWidget> CreditsWidgetClass;

	/** Displays the Journey Complete summary widget cleanly over the resting terrace camera. */
	UFUNCTION(BlueprintCallable, Category = "UI|Ending")
	void ShowCampaignCompleteSummary();

	UFUNCTION(BlueprintPure, Category = "UI|Ending")
	UJamCampaignCompleteScreenWidget* GetCampaignCompleteWidget() const { return ActiveSummaryWidget; }

	UFUNCTION(BlueprintPure, Category = "UI|Ending")
	bool IsSummaryVisible() const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupInputComponent() override;

private:
	void HandleSkipPressed();
	void ConfigureEndingInputMode(UUserWidget* FocusTarget);

	UFUNCTION()
	void HandleSummaryPlayAgain();

	UFUNCTION()
	void HandleSummaryMainMenu();

	UFUNCTION()
	void HandleSummaryCredits();

	UFUNCTION()
	void HandleCreditsBack();

	UPROPERTY(Transient)
	TObjectPtr<UJamCampaignCompleteScreenWidget> ActiveSummaryWidget;

	UPROPERTY(Transient)
	TObjectPtr<UJamCreditsWidget> ActiveCreditsWidget;
};
