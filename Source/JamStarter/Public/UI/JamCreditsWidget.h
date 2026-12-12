#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "JamCreditsWidget.generated.h"

class UBorder;
class UButton;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCreditsClosed);

/**
 * Native UMG Credits & Asset Attribution screen preserving all required CC BY 4.0,
 * SIL OFL 1.1, and CC0 1.0 notices for Small Beginnings.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API UJamCreditsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UJamCreditsWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable, Category = "UI|Credits")
	FOnCreditsClosed OnClosed;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_Outer;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_Inner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_Heading;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_CreditsBody;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UButton> Btn_Back;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_BackLabel;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo HeadingFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo BodyFont;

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> UIClickSound;

	UFUNCTION(BlueprintCallable, Category = "UI|Credits")
	void PopulateDefaultCredits();

	UFUNCTION(BlueprintCallable, Category = "UI|Credits")
	void FocusInitialButton();

	UFUNCTION(BlueprintCallable, Category = "UI|Presentation")
	void ApplyPresentationDefaults();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UFUNCTION()
	void HandleBackClicked();
};
