#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/JamPuzzleTypes.h"
#include "JamFailureScreenWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnFailureScreenActionRequested);

/**
 * Dedicated reusable Failure screen shown only on authoritative room failure events.
 * Displays actual failure reason/message and current room details, with Retry Room and Return to Main Menu.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API UJamFailureScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UJamFailureScreenWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable, Category = "UI|Failure")
	FOnFailureScreenActionRequested OnRetryRequested;

	UPROPERTY(BlueprintAssignable, Category = "UI|Failure")
	FOnFailureScreenActionRequested OnPreviousRoomRequested;

	UPROPERTY(BlueprintAssignable, Category = "UI|Failure")
	FOnFailureScreenActionRequested OnMainMenuRequested;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UBorder> Border_FailureOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UBorder> Border_FailureInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UImage> Img_FailureIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UTextBlock> Txt_FailureHeading;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UTextBlock> Txt_FailureReasonType;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UTextBlock> Txt_FailureMessage;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UTextBlock> Txt_RoomInfo;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UButton> Btn_RetryRoom;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UTextBlock> Txt_RetryLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UButton> Btn_PreviousRoom;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UTextBlock> Txt_PreviousRoomLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UButton> Btn_ReturnMainMenu;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Failure")
	TObjectPtr<UTextBlock> Txt_MainMenuLabel;

	// --- Configurable Presentation Properties ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Copy")
	FText FailureHeadingText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo HeadingFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo BodyFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor PrimaryTextColor = FLinearColor(0.11f, 0.13f, 0.16f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor SecondaryTextColor = FLinearColor(0.30f, 0.33f, 0.38f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor FailureAccentColor = FLinearColor(0.76f, 0.19f, 0.21f, 1.0f);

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
	TObjectPtr<UTexture2D> FailureIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin PanelNineSliceMargin = FMargin(0.25f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin ButtonNineSliceMargin = FMargin(0.25f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	float PanelOpacity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Layout")
	FMargin ContentPadding = FMargin(26.0f, 20.0f, 26.0f, 20.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (InlineEditConditionToggle))
	bool bUseOverridePanelBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (EditCondition = "bUseOverridePanelBrush"))
	FSlateBrush OverridePanelBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> UIClickSound;

	UFUNCTION(BlueprintCallable, Category = "UI|Failure")
	void ApplyPresentationDefaults();

	UFUNCTION(BlueprintCallable, Category = "UI|Failure")
	void SetFailureData(ERoomFailureReason Reason, const FText& FailureMessage, int32 RoomNumber, int32 TotalRooms, const FText& RoomName, bool bCanReturnToMainMenu);

	UFUNCTION(BlueprintCallable, Category = "UI|Failure")
	void FocusInitialButton();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;

private:
	UFUNCTION()
	void HandleRetryClicked();

	UFUNCTION()
	void HandlePreviousRoomClicked();

	UFUNCTION()
	void HandleMainMenuClicked();
};
