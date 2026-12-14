#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "JamPauseMenuWidget.generated.h"

class UBorder;
class UButton;
class UJamControlsScreenWidget;
class UJamSettingsWidget;
class UJamTutorialLibraryWidget;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPauseMenuActionRequested);

/**
 * Dedicated reusable Pause Menu screen.
 * Hosts Resume, Retry Room, reusable Controls overlay, and Return to Main Menu (with abandon confirmation).
 * Preserves controller pause authority so opening/closing Controls never resumes gameplay inadvertently.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API UJamPauseMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UJamPauseMenuWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable, Category = "UI|Pause")
	FOnPauseMenuActionRequested OnResumeRequested;

	UPROPERTY(BlueprintAssignable, Category = "UI|Pause")
	FOnPauseMenuActionRequested OnRetryRequested;

	UPROPERTY(BlueprintAssignable, Category = "UI|Pause")
	FOnPauseMenuActionRequested OnPreviousRoomRequested;

	UPROPERTY(BlueprintAssignable, Category = "UI|Pause")
	FOnPauseMenuActionRequested OnMainMenuRequested;

	DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPauseTutorialReplayRequested, FName, TutorialId);
	UPROPERTY(BlueprintAssignable, Category = "UI|Pause")
	FOnPauseTutorialReplayRequested OnTutorialReplayRequested;

	// --- Optional BindWidgets (mapped in WBP_PauseMenu) ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UBorder> Border_PauseOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UBorder> Border_PauseInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_PauseHeading;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_PauseSummary;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_Resume;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_ResumeLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_RetryRoom;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_RetryLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_PreviousRoom;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_PreviousRoomLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_Controls;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_ControlsLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_Tutorials;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_TutorialsLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_Settings;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_SettingsLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_Hint;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_HintLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_ReturnMainMenu;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_MainMenuLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UBorder> Border_ConfirmAbandon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_ConfirmAbandonPrompt;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_ConfirmAbandonYes;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_ConfirmYesLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_ConfirmAbandonCancel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_ConfirmCancelLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UJamControlsScreenWidget> ControlsScreenHost;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UJamTutorialLibraryWidget> TutorialLibraryHost;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UJamSettingsWidget> SettingsHost;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UBorder> Border_HintPanel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_HintHeading;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_HintStageBadge;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_HintBody;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_NextHint;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_NextHintLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UButton> Btn_HintClose;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Pause")
	TObjectPtr<UTextBlock> Txt_HintCloseLabel;

	// --- Configurable Presentation Properties ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo HeadingFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo BodyFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor PrimaryTextColor = FLinearColor(0.11f, 0.13f, 0.16f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor SecondaryTextColor = FLinearColor(0.30f, 0.33f, 0.38f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor DangerTextColor = FLinearColor(0.68f, 0.16f, 0.18f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> PanelOuterBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> PanelInnerBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> ButtonDefaultBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> ButtonHoverBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> ButtonPressedBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> DangerButtonBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<UTexture2D> CustomPanelTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<UTexture2D> CustomButtonTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin PanelNineSliceMargin = FMargin(0.25f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin ButtonNineSliceMargin = FMargin(0.25f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	float PanelOpacity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin ContentPadding = FMargin(24.0f, 18.0f, 24.0f, 18.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (InlineEditConditionToggle))
	bool bUseOverridePanelBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (EditCondition = "bUseOverridePanelBrush"))
	FSlateBrush OverridePanelBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> UIClickSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> UIHoverSound;

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void ApplyPresentationDefaults();

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void SetPauseData(int32 RoomNumber, int32 TotalRooms, const FText& RoomName, int32 RemainingPoints, int32 SpentPoints, bool bCanReturnToMainMenu);

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void ShowControlsSubScreen(bool bShow);

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void ShowTutorialLibraryScreen(bool bShow);

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void ShowSettingsSubScreen(bool bShow);

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void ShowHintPanel(bool bShow);

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void ShowConfirmAbandonDialog(bool bShow);

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void ResetToRootPage();

	UFUNCTION(BlueprintPure, Category = "UI|Pause")
	bool IsControlsSubScreenOpen() const;

	UFUNCTION(BlueprintPure, Category = "UI|Pause")
	bool IsTutorialLibraryOpen() const;

	UFUNCTION(BlueprintPure, Category = "UI|Pause")
	bool IsSettingsSubScreenOpen() const;

	UFUNCTION(BlueprintPure, Category = "UI|Pause")
	bool IsHintPanelOpen() const;

	UFUNCTION(BlueprintPure, Category = "UI|Pause")
	bool IsConfirmAbandonOpen() const;

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void RefreshHintPanelContent();

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void RefreshTutorialAvailability();

	UFUNCTION(BlueprintCallable, Category = "UI|Pause")
	void FocusInitialButton();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UFUNCTION()
	void HandleResumeClicked();

	UFUNCTION()
	void HandleRetryClicked();

	UFUNCTION()
	void HandlePreviousRoomClicked();

	UFUNCTION()
	void HandleControlsClicked();

	UFUNCTION()
	void HandleTutorialsClicked();

	UFUNCTION()
	void HandleSettingsClicked();

	UFUNCTION()
	void HandleHintClicked();

	UFUNCTION()
	void HandleNextHintClicked();

	UFUNCTION()
	void HandleHintCloseClicked();

	UFUNCTION()
	void HandleSettingsClosed();

	UFUNCTION()
	void HandleReturnMainMenuClicked();

	UFUNCTION()
	void HandleConfirmAbandonYesClicked();

	UFUNCTION()
	void HandleConfirmAbandonCancelClicked();

	UFUNCTION()
	void HandleControlsClosed();

	UFUNCTION()
	void HandleTutorialLibraryClosed();

	UFUNCTION()
	void HandleTutorialReplaySelected(FName TutorialId);

	UFUNCTION()
	void HandleButtonHovered();
};
