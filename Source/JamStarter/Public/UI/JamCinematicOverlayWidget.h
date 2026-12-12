#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Fonts/SlateFontInfo.h"
#include "Presentation/JamPresentationTypes.h"
#include "JamCinematicOverlayWidget.generated.h"

class UBorder;
class UButton;
class UTextBlock;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCinematicOverlayFinished, bool, bWasSkipped);

/**
 * Reusable native UMG cinematic & chapter overlay.
 * Supports Opening Title ("Nothing begins as something great." -> SMALL BEGINNINGS),
 * Chapter Intro (CHAMBER XX / TITLE / philosophical line), and Ending Title sequence,
 * over darkened live Unreal footage with idempotent completion & skip handling.
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API UJamCinematicOverlayWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UJamCinematicOverlayWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable, Category = "UI|Cinematic")
	FOnCinematicOverlayFinished OnOverlayFinished;

	// --- Optional BindWidgets (mapped in WBP_CinematicOverlay) ---
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_Scrim;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UVerticalBox> VBox_Content;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_IndexLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_LeadLine;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_SecondLine;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_MainTitleSmall;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_MainTitleBeginnings;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_GoldRule;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_ChapterTitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_QuoteLine;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_Tagline;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UButton> Btn_Skip;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_SkipHint;

	// --- Presentation Typography & Colors ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo TitleSerifFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo QuoteItalicFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo ChapterHeadingFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo BodyFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Appearance")
	float ScrimAlpha = 0.62f;

	UFUNCTION(BlueprintCallable, Category = "UI|Cinematic")
	void ShowOpeningTitle(float AutoFinishDuration = 7.0f, bool bAllowSkip = true);

	UFUNCTION(BlueprintCallable, Category = "UI|Cinematic")
	void ShowChapterIntro(const FJamChapterPresentationEntry& Chapter, float AutoFinishDuration = 4.0f, bool bAllowSkip = true);

	UFUNCTION(BlueprintCallable, Category = "UI|Cinematic")
	void ShowEndingTitle(float AutoFinishDuration = 11.0f, bool bAllowSkip = true);

	UFUNCTION(BlueprintCallable, Category = "UI|Cinematic")
	void SkipOverlay();

	UFUNCTION(BlueprintCallable, Category = "UI|Cinematic")
	void HideOverlayImmediate();

	UFUNCTION(BlueprintPure, Category = "UI|Cinematic")
	EJamCinematicOverlayMode GetOverlayMode() const { return ActiveMode; }

	UFUNCTION(BlueprintCallable, Category = "UI|Presentation")
	void ApplyPresentationDefaults();

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void FinishOverlayInternal(bool bWasSkipped);
	void UpdateTimedReveal(float Elapsed);

	UFUNCTION()
	void HandleSkipClicked();

	EJamCinematicOverlayMode ActiveMode = EJamCinematicOverlayMode::Hidden;
	bool bCanSkip = true;
	bool bHasCompletedCurrent = false;
	float ElapsedTime = 0.0f;
	float TargetDuration = 4.0f;
};
