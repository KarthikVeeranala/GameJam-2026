#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "JamMainMenuWidget.generated.h"

class UBorder;
class UButton;
class UCanvasPanel;
class UImage;
class UJamControlsScreenWidget;
class UJamCreditsWidget;
class UJamSelectChamberWidget;
class UJamSettingsWidget;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;

/**
 * Configurable Main Menu screen for L_MainMenu.
 * Title and prompts remain runtime UMG text (never baked into static art) and Play/Quit invoke
 * authoritative UJamRunSubsystem / UKismetSystemLibrary actions.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API UJamMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UJamMainMenuWidget(const FObjectInitializer& ObjectInitializer);

	// --- Optional BindWidgets (mapped in WBP_MainMenu) ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UCanvasPanel> RootCanvas;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UImage> Img_Background;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UImage> Img_LeftScrim;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UBorder> Border_BackdropTint;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UBorder> Border_MainCardOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UBorder> Border_MainCardInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UImage> Img_TitleLogo;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UImage> Img_TitleRule;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_Eyebrow;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_GameTitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_GameSubtitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_FooterHint;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UButton> Btn_Play;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_PlayLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UButton> Btn_Controls;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_ControlsLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UButton> Btn_Quit;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_QuitLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UJamControlsScreenWidget> ControlsScreenHost;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UJamSelectChamberWidget> SelectChamberHost;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UJamSettingsWidget> SettingsHost;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UJamCreditsWidget> CreditsHost;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UButton> Btn_ContinueJourney;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_ContinueJourneyLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UButton> Btn_SelectChamber;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_SelectChamberLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UButton> Btn_Settings;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_SettingsLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UButton> Btn_Credits;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_CreditsLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UBorder> Border_ConfirmNewJourney;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_ConfirmNewJourneyPrompt;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UButton> Btn_ConfirmNewJourneyYes;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_ConfirmNewJourneyYesLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UButton> Btn_ConfirmNewJourneyCancel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_ConfirmNewJourneyCancelLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|MainMenu")
	TObjectPtr<UTextBlock> Txt_Tagline;

	// --- Configurable Title & Background Content ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Title")
	FText GameTitleText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Title")
	FText GameSubtitleText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Title")
	FText FooterHintText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Background")
	TObjectPtr<UTexture2D> BackgroundTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Background")
	TObjectPtr<UTexture2D> TitleLogoTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Background")
	FLinearColor BackgroundTint = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Background")
	bool bTransparentWorldBackdrop = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Background")
	float BackdropDimAlpha = 0.25f;

	// --- Interchangeable Presentation Properties ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo TitleFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo HeadingFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo BodyFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor PrimaryTextColor = FLinearColor(0.11f, 0.13f, 0.16f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor SecondaryTextColor = FLinearColor(0.30f, 0.33f, 0.38f, 1.0f);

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
	TObjectPtr<USlateBrushAsset> QuitButtonBrushAsset;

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
	FMargin ContentPadding = FMargin(28.0f, 24.0f, 28.0f, 24.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (InlineEditConditionToggle))
	bool bUseOverridePanelBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (EditCondition = "bUseOverridePanelBrush"))
	FSlateBrush OverridePanelBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> UIClickSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> UIHoverSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Animation")
	float TransitionDuration = 0.15f;

	UFUNCTION(BlueprintCallable, Category = "UI|MainMenu")
	void ApplyPresentationDefaults();

	UFUNCTION(BlueprintCallable, Category = "UI|MainMenu")
	void ShowControlsScreen(bool bShow);

	UFUNCTION(BlueprintPure, Category = "UI|MainMenu")
	bool IsControlsScreenOpen() const;

	UFUNCTION(BlueprintCallable, Category = "UI|MainMenu")
	void ShowSelectChamberScreen(bool bShow);

	UFUNCTION(BlueprintCallable, Category = "UI|MainMenu")
	void ShowSettingsScreen(bool bShow);

	UFUNCTION(BlueprintCallable, Category = "UI|MainMenu")
	void ShowCreditsScreen(bool bShow);

	UFUNCTION(BlueprintCallable, Category = "UI|MainMenu")
	void RefreshSaveDependentActions();

	UFUNCTION(BlueprintCallable, Category = "UI|MainMenu")
	void FocusInitialButton();

	UFUNCTION(BlueprintCallable, Category = "UI|MainMenu")
	void TriggerPlayAction();

	UFUNCTION(BlueprintCallable, Category = "UI|MainMenu")
	void TriggerQuitAction();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void CloseAllSubScreens();
	bool IsAnySubScreenOpen() const;

	UFUNCTION()
	void HandlePlayClicked();

	UFUNCTION()
	void HandleContinueClicked();

	UFUNCTION()
	void HandleSelectChamberClicked();

	UFUNCTION()
	void HandleSettingsClicked();

	UFUNCTION()
	void HandleCreditsClicked();

	UFUNCTION()
	void HandleControlsClicked();

	UFUNCTION()
	void HandleQuitClicked();

	UFUNCTION()
	void HandleConfirmNewJourneyYes();

	UFUNCTION()
	void HandleConfirmNewJourneyCancel();

	UFUNCTION()
	void HandleControlsClosed();

	UFUNCTION()
	void HandleSubScreenClosed();

	UFUNCTION()
	void HandleButtonHovered();
};
