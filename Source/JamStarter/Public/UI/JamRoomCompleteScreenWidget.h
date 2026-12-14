#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "JamRoomCompleteScreenWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnRoomCompleteActionRequested);

/**
 * Reusable Room Completion overlay shown when ShouldRequireConfirmationToAdvance() is enabled.
 * Immediate progression remains default when confirmation mode is false.
 * Displays only authoritative metrics (room number/name, spent, remaining, actual reward if > 0).
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API UJamRoomCompleteScreenWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UJamRoomCompleteScreenWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable, Category = "UI|RoomComplete")
	FOnRoomCompleteActionRequested OnContinueRequested;

	UPROPERTY(BlueprintAssignable, Category = "UI|RoomComplete")
	FOnRoomCompleteActionRequested OnRetryRequested;

	UPROPERTY(BlueprintAssignable, Category = "UI|RoomComplete")
	FOnRoomCompleteActionRequested OnMainMenuRequested;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UBorder> Border_RoomCompleteOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UBorder> Border_RoomCompleteInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UImage> Img_CompleteIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UTextBlock> Txt_RoomCompleteHeading;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UTextBlock> Txt_CompletedRoomInfo;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UTextBlock> Txt_EntryEnergyValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UTextBlock> Txt_PointsSpentValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UTextBlock> Txt_PointsRemainingValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UTextBlock> Txt_RewardEarned;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UButton> Btn_Continue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UTextBlock> Txt_ContinueLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UButton> Btn_RetryPractice;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UTextBlock> Txt_RetryPracticeLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UButton> Btn_ReturnMainMenu;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|RoomComplete")
	TObjectPtr<UTextBlock> Txt_MainMenuLabel;

	// --- Configurable Presentation Properties ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Copy")
	FText RoomCompleteHeadingText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo HeadingFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo BodyFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor PrimaryTextColor = FLinearColor(0.11f, 0.13f, 0.16f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor SecondaryTextColor = FLinearColor(0.30f, 0.33f, 0.38f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor RewardAccentColor = FLinearColor(0.15f, 0.52f, 0.28f, 1.0f);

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
	TObjectPtr<UTexture2D> CompleteIconTexture;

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

	UFUNCTION(BlueprintCallable, Category = "UI|RoomComplete")
	void ApplyPresentationDefaults();

	UFUNCTION(BlueprintCallable, Category = "UI|RoomComplete")
	void SetRoomCompleteData(int32 RoomNumber, int32 TotalRooms, const FText& RoomName, int32 SpentInRoom, int32 RemainingPoints, int32 RewardPoints, bool bShowContinueButton, bool bCanReturnToMainMenu);

	UFUNCTION(BlueprintCallable, Category = "UI|RoomComplete")
	void FocusInitialButton();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;

private:
	UFUNCTION()
	void HandleContinueClicked();

	UFUNCTION()
	void HandleRetryClicked();

	UFUNCTION()
	void HandleMainMenuClicked();
};
