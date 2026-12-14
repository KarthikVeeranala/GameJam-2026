#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/JamPuzzleTypes.h"
#include "Styling/SlateBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "JamTutorialModalWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class UMaterialInstanceDynamic;
class UMediaPlayer;
class UMediaTexture;
class USizeBox;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTutorialModalDismissRequested);

/**
 * Reusable modal tutorial card overlay supporting data-driven FTutorialDefinition entries,
 * optional animated UMG demonstration widgets, optional media/texture previews, and clean
 * fallback when final video recordings are absent.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API UJamTutorialModalWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UJamTutorialModalWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable, Category = "UI|Tutorial")
	FOnTutorialModalDismissRequested OnDismissRequested;

	// --- Optional BindWidgets (mapped in WBP_TutorialModal / WBP_GameHUD) ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_TutorialOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_TutorialInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UImage> Img_TutorialIcon;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_TutorialBadge;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_TutorialTitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_TutorialBody;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_TutorialInputs;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_MediaFrame;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UImage> Img_MediaPreview;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<USizeBox> Box_AnimatedDemo;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_MediaPlaceholder;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UButton> Btn_GotIt;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_GotItLabel;

	// --- Configurable Presentation Properties ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo HeadingFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo BodyFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor PrimaryTextColor = FLinearColor(0.11f, 0.13f, 0.16f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor SecondaryTextColor = FLinearColor(0.28f, 0.31f, 0.36f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor AccentColor = FLinearColor(0.18f, 0.45f, 0.78f, 1.0f);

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
	TObjectPtr<UTexture2D> DefaultTutorialIcon;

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> TutorialOpenSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> TutorialDismissSound;

	UFUNCTION(BlueprintCallable, Category = "UI|Tutorial")
	void ApplyPresentationDefaults();

	UFUNCTION(BlueprintCallable, Category = "UI|Tutorial")
	void ShowTutorialDefinition(const FTutorialDefinition& Definition, bool bIsReplay, bool bPlayOpenAudio = true);

	UFUNCTION(BlueprintCallable, Category = "UI|Tutorial")
	void ClearDisplayedMedia();

	UFUNCTION(BlueprintCallable, Category = "UI|Tutorial")
	void FocusInitialButton();

	/** Dismisses the tutorial card cleanly when the user clicks anywhere on the card or backdrop. */
	UFUNCTION(BlueprintCallable, Category = "UI|Tutorial")
	void DismissFromClick();

	UFUNCTION(BlueprintPure, Category = "UI|Tutorial")
	FName GetCurrentTutorialId() const { return CurrentDefinition.TutorialId; }

	UFUNCTION(BlueprintPure, Category = "UI|Tutorial")
	bool HasAnimatedDemoActive() const { return ActiveAnimatedWidget != nullptr; }

	UFUNCTION(BlueprintPure, Category = "UI|Tutorial")
	bool HasMediaPreviewActive() const { return bHasMediaPreview; }

	/** Blueprint extension hook when a soft MediaPlayer/MediaSource/custom object is configured in FTutorialDefinition. */
	UFUNCTION(BlueprintImplementableEvent, Category = "UI|Tutorial")
	void OnTutorialMediaAssetResolved(const FTutorialDefinition& Definition, UObject* LoadedMediaAsset);

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	UFUNCTION()
	void HandleGotItClicked();

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ActiveAnimatedWidget;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ActiveFlipbookMID;

	UPROPERTY(Transient)
	TObjectPtr<UMediaPlayer> TutorialMediaPlayer;

	UPROPERTY(Transient)
	TObjectPtr<UMediaTexture> TutorialMediaTexture;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ActiveVideoMID;

	FTutorialDefinition CurrentDefinition;
	bool bCurrentIsReplay = false;
	bool bHasMediaPreview = false;
	bool bIsPlayingFlipbook = false;
	bool bDismissInFlight = false;
	float FlipbookElapsedSeconds = 0.0f;
	float FlipbookFrameDuration = 0.72f;
	int32 FlipbookFrameCount = 6;
	int32 CurrentFlipbookFrame = -1;
};
