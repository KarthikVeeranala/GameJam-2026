#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "JamFallbackHUDWidget.generated.h"

/**
 * Lightweight Shipping-compatible fallback HUD spawned automatically when
 * AJamPuzzlePlayerController::GameplayHUDWidgetClass is unassigned.
 * Replaced completely when production WBP_GameHUD is configured on BP_JamPuzzlePlayerController.
 */
UCLASS()
class JAMSTARTER_API UJamFallbackHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	FText GetTopStatusText() const;
	FText GetControlsHintText() const;
	FText GetTargetAndPromptText() const;
	FSlateColor GetTargetAndPromptColor() const;

	EVisibility GetModalVisibility() const;
	FText GetModalTitleText() const;
	FText GetModalSubtitleText() const;
	EVisibility GetResumeButtonVisibility() const;
	EVisibility GetRetryButtonVisibility() const;
	EVisibility GetContinueButtonVisibility() const;
	EVisibility GetReplayButtonVisibility() const;
	EVisibility GetMainMenuButtonVisibility() const;
	EVisibility GetDismissTutorialButtonVisibility() const;

	FReply HandleResumeClicked();
	FReply HandleRetryClicked();
	FReply HandleContinueClicked();
	FReply HandleReplayClicked();
	FReply HandleMainMenuClicked();
	FReply HandleDismissTutorialClicked();

	class UJamRunSubsystem* GetRunSubsystem() const;
	class AJamPuzzlePlayerController* GetPuzzleController() const;
};
