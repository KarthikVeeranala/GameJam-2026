#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "JamTutorialHintWidget.generated.h"

class UBorder;
class UImage;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;

/**
 * Native UUserWidget base class for WBP_TutorialHint.
 * Receives UJamRunSubsystem tutorial message events with configurable presentation and optional auto-hide timer.
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class JAMSTARTER_API UJamTutorialHintWidget : public UUserWidget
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
	FLinearColor PrimaryTextColor = FLinearColor(0.12f, 0.14f, 0.18f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FLinearColor SecondaryTextColor = FLinearColor(0.30f, 0.33f, 0.38f, 1.0f);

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
	FMargin ContentPadding = FMargin(12.0f, 7.0f, 12.0f, 7.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation", meta = (InlineEditConditionToggle))
	bool bUseOverridePanelBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation", meta = (EditCondition = "bUseOverridePanelBrush"))
	FSlateBrush OverridePanelBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	TObjectPtr<USoundBase> UIActionSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Tutorial")
	TObjectPtr<UTexture2D> TutorialIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Tutorial", meta = (ClampMin = "0.0"))
	float DefaultDisplayDuration = 6.0f;

	UFUNCTION(BlueprintCallable, Category = "UI|Tutorial")
	void ShowTutorial(FName MessageId, const FText& MessageText, float OverrideDurationSeconds = 0.0f, UTexture2D* OptionalIcon = nullptr);

	UFUNCTION(BlueprintCallable, Category = "UI|Tutorial")
	void ClearTutorial(FName MessageId = NAME_None);

	UFUNCTION(BlueprintCallable, Category = "UI|Presentation")
	void ApplyPresentationDefaults();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> OuterTutorialBorder;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> InnerTutorialBorder;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UImage> Img_TutorialInputIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_TutorialMessage;

private:
	void HandleAutoExpire();

	FName ActiveMessageId = NAME_None;
	FTimerHandle AutoExpireTimer;
};
