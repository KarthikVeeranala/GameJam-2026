#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "JamPropertySlotWidget.generated.h"

class UBorder;
class UImage;
class USizeBox;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;

/**
 * Native UUserWidget base class for WBP_PropertySlot ([1] RED, [2] BLUE, [3] GREEN).
 * Handles selection border swap, optional icons, configurable colors/fonts, and subtle selection pulse.
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class JAMSTARTER_API UJamPropertySlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FSlateFontInfo HeadingFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FSlateFontInfo BodyFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FSlateFontInfo NumericFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FLinearColor PrimaryTextColor = FLinearColor(0.11f, 0.13f, 0.16f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FLinearColor SecondaryTextColor = FLinearColor(0.28f, 0.31f, 0.36f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	TObjectPtr<USlateBrushAsset> PanelOuterBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	TObjectPtr<USlateBrushAsset> PanelInnerBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	TObjectPtr<UTexture2D> CustomBackgroundTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FMargin PanelNineSliceMargin = FMargin(0.25f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PanelOpacity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FMargin ContentPadding = FMargin(8.0f, 5.0f, 8.0f, 5.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation", meta = (InlineEditConditionToggle))
	bool bUseOverridePanelBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation", meta = (EditCondition = "bUseOverridePanelBrush"))
	FSlateBrush OverridePanelBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	TObjectPtr<USoundBase> UIActionSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Slot")
	TObjectPtr<USlateBrushAsset> DefaultFrameBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Slot")
	TObjectPtr<USlateBrushAsset> SelectedFrameBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Slot")
	TObjectPtr<USlateBrushAsset> KeycapBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Slot")
	TObjectPtr<UTexture2D> PropertyIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Slot")
	TObjectPtr<UTexture2D> KeyPromptTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Slot")
	FLinearColor PropertyAccentColor = FLinearColor(0.80f, 0.23f, 0.23f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Animation", meta = (ClampMin = "0.0"))
	float SelectionTransitionDuration = 0.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SelectionConfirmSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Slot")
	TObjectPtr<UTexture2D> LockIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor LockedColor = FLinearColor(0.45f, 0.48f, 0.52f, 0.70f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> LockedSelectionSound;

	UFUNCTION(BlueprintCallable, Category = "UI|PropertySlot")
	void ConfigureSlot(const FString& ShortcutText, const FString& ColorNameText, const FString& MeaningText, const FLinearColor& AccentColor, UTexture2D* PropIcon = nullptr, UTexture2D* KeyIcon = nullptr);

	UFUNCTION(BlueprintCallable, Category = "UI|PropertySlot")
	void SetSlotSelected(bool bInSelected, bool bPlayTransition = false);

	UFUNCTION(BlueprintCallable, Category = "UI|PropertySlot")
	void SetPropertyAvailable(bool bInAvailable);

	UFUNCTION(BlueprintPure, Category = "UI|PropertySlot")
	bool IsPropertyAvailable() const { return bIsAvailable; }

	UFUNCTION(BlueprintCallable, Category = "UI|Presentation")
	void ApplyPresentationDefaults();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<USizeBox> SizeBox_Slot;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_SlotFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_Keycap;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_Shortcut;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_ColorName;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_Swatch;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UImage> Img_PropertyIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UImage> Img_LockIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_PropertyMeaning;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_LockTag;

private:
	void UpdateAvailabilityVisuals();

	FString BaseMeaningText;
	bool bIsAvailable = true;
	bool bIsSelected = false;
	float SelectionAnimRemaining = 0.0f;
};
