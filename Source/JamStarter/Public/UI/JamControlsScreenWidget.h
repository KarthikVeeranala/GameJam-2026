#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "JamControlsScreenWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnControlsScreenClosed);

/**
 * Reusable Controls & Instructions overlay shared by both the Main Menu and Pause Menu.
 * Reads live/configurable cost, range, and grab radius values from UJamRunSubsystem / UManipulationComponent
 * and omits non-Shipping debug inputs.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API UJamControlsScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UJamControlsScreenWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable, Category = "UI|Controls")
	FOnControlsScreenClosed OnControlsClosed;

	// --- Optional BindWidgets (mapped in WBP_ControlsScreen) ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Controls")
	TObjectPtr<UBorder> Border_ControlsOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Controls")
	TObjectPtr<UBorder> Border_ControlsInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Controls")
	TObjectPtr<UTextBlock> Txt_ControlsHeading;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Controls")
	TObjectPtr<UTextBlock> Txt_MovementBody;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Controls")
	TObjectPtr<UTextBlock> Txt_ManipulationBody;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Controls")
	TObjectPtr<UTextBlock> Txt_UtilityBody;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Controls")
	TObjectPtr<UTextBlock> Txt_RulesBody;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Controls")
	TObjectPtr<UImage> Img_MousePromptIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Controls")
	TObjectPtr<UButton> Btn_Back;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Controls")
	TObjectPtr<UTextBlock> Txt_BackLabel;

	// --- Interchangeable Presentation Properties ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo HeadingFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo BodyFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor PrimaryTextColor = FLinearColor(0.11f, 0.13f, 0.16f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor SecondaryTextColor = FLinearColor(0.28f, 0.31f, 0.36f, 1.0f);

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
	TObjectPtr<UTexture2D> CustomBackgroundTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<UTexture2D> CustomButtonTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> MousePromptTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin PanelNineSliceMargin = FMargin(0.25f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin ButtonNineSliceMargin = FMargin(0.25f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	float PanelOpacity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin ContentPadding = FMargin(20.0f, 16.0f, 20.0f, 16.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (InlineEditConditionToggle))
	bool bUseOverridePanelBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (EditCondition = "bUseOverridePanelBrush"))
	FSlateBrush OverridePanelBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> UIClickSound;

	UFUNCTION(BlueprintCallable, Category = "UI|Controls")
	void ApplyPresentationDefaults();

	UFUNCTION(BlueprintCallable, Category = "UI|Controls")
	void RefreshDynamicGameplayInfo();

	UFUNCTION(BlueprintCallable, Category = "UI|Controls")
	void FocusInitialButton();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UFUNCTION()
	void HandleBackClicked();
};
