#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/JamPuzzleTypes.h"
#include "Styling/SlateBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "JamGroupStatusWidget.generated.h"

class UBorder;
class UImage;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;

/**
 * Native UUserWidget base class for WBP_GroupStatusChip.
 * Displays permanent group symbol/icon, authoritative property pill, and single-chip change pulse.
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class JAMSTARTER_API UJamGroupStatusWidget : public UUserWidget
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
	FLinearColor SecondaryTextColor = FLinearColor(1.0f, 1.0f, 1.0f, 1.0f);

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
	FMargin ContentPadding = FMargin(6.0f, 3.0f, 6.0f, 3.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation", meta = (InlineEditConditionToggle))
	bool bUseOverridePanelBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation", meta = (EditCondition = "bUseOverridePanelBrush"))
	FSlateBrush OverridePanelBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	TObjectPtr<USoundBase> UIActionSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Group")
	FLinearColor NeutralColor = FLinearColor(0.45f, 0.48f, 0.53f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Group")
	FLinearColor RedColor = FLinearColor(0.80f, 0.23f, 0.23f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Group")
	FLinearColor BlueColor = FLinearColor(0.22f, 0.49f, 0.80f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Group")
	FLinearColor GreenColor = FLinearColor(0.23f, 0.62f, 0.36f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Group")
	TObjectPtr<UTexture2D> GroupIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Animation", meta = (ClampMin = "0.0"))
	float PulseAnimationDuration = 0.35f;

	UFUNCTION(BlueprintCallable, Category = "UI|Group")
	void SetGroupIdentity(EPuzzleGroup InGroup, UTexture2D* InGroupIcon = nullptr);

	UFUNCTION(BlueprintCallable, Category = "UI|Group")
	void SetGroupProperty(EPuzzleProperty InProperty, bool bPlayPulseAnimation = false);

	UFUNCTION(BlueprintCallable, Category = "UI|Presentation")
	void ApplyPresentationDefaults();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> OuterChipBorder;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UImage> Img_GroupIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_GroupSymbol;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_PropertyPill;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_PropertyName;

private:
	EPuzzleGroup CurrentGroup = EPuzzleGroup::X;
	EPuzzleProperty CurrentProperty = EPuzzleProperty::Neutral;
	float PulseTimeRemaining = 0.0f;
};
