#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "JamCampaignCompleteScreenWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCampaignCompleteActionRequested);

/**
 * Dedicated Campaign Completion screen displaying actual authoritative room count and final points,
 * with Play Again (fresh new run from room 1) and Return to Main Menu.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API UJamCampaignCompleteScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UJamCampaignCompleteScreenWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable, Category = "UI|CampaignComplete")
	FOnCampaignCompleteActionRequested OnReplayRequested;

	UPROPERTY(BlueprintAssignable, Category = "UI|CampaignComplete")
	FOnCampaignCompleteActionRequested OnMainMenuRequested;

	UPROPERTY(BlueprintAssignable, Category = "UI|CampaignComplete")
	FOnCampaignCompleteActionRequested OnCreditsRequested;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UBorder> Border_CampaignOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UBorder> Border_CampaignInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UImage> Img_CampaignIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UTextBlock> Txt_CampaignHeading;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UTextBlock> Txt_Tagline;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UTextBlock> Txt_RoomsCompletedValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UTextBlock> Txt_FinalPointsValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UTextBlock> Txt_DurationValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UButton> Btn_PlayAgain;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UTextBlock> Txt_PlayAgainLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UButton> Btn_Credits;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UTextBlock> Txt_CreditsLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UButton> Btn_ReturnMainMenu;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|CampaignComplete")
	TObjectPtr<UTextBlock> Txt_MainMenuLabel;

	// --- Configurable Presentation Properties ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Copy")
	FText CampaignHeadingText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo HeadingFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo BodyFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor PrimaryTextColor = FLinearColor(0.11f, 0.13f, 0.16f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor SecondaryTextColor = FLinearColor(0.30f, 0.33f, 0.38f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor AccentColor = FLinearColor(0.15f, 0.52f, 0.28f, 1.0f);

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
	TObjectPtr<UTexture2D> CustomPanelTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<UTexture2D> CustomButtonTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> CampaignIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin PanelNineSliceMargin = FMargin(0.25f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin ButtonNineSliceMargin = FMargin(0.25f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	float PanelOpacity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin ContentPadding = FMargin(28.0f, 22.0f, 28.0f, 22.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (InlineEditConditionToggle))
	bool bUseOverridePanelBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (EditCondition = "bUseOverridePanelBrush"))
	FSlateBrush OverridePanelBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> UIClickSound;

	UFUNCTION(BlueprintCallable, Category = "UI|CampaignComplete")
	void ApplyPresentationDefaults();

	UFUNCTION(BlueprintCallable, Category = "UI|CampaignComplete")
	void SetCampaignCompleteData(int32 CompletedRooms, int32 FinalRemainingPoints, bool bCanReturnToMainMenu);

	UFUNCTION(BlueprintCallable, Category = "UI|CampaignComplete")
	void FocusInitialButton();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;

private:
	UFUNCTION()
	void HandlePlayAgainClicked();

	UFUNCTION()
	void HandleMainMenuClicked();

	UFUNCTION()
	void HandleCreditsClicked();
};
