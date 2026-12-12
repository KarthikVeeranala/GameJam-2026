#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/JamPuzzleTypes.h"
#include "Styling/SlateBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "JamTutorialLibraryWidget.generated.h"

class UBorder;
class UButton;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;
class UVerticalBox;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTutorialReplayEntryClicked, FName, TutorialId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnTutorialLibraryClosed);

/** Small helper routing per-entry replay clicks cleanly without dynamic closure boilerplate. */
UCLASS()
class JAMSTARTER_API UJamTutorialEntryButtonProxy : public UObject
{
	GENERATED_BODY()

public:
	FName TutorialId = NAME_None;

	UPROPERTY()
	TWeakObjectPtr<class UJamTutorialLibraryWidget> OwnerWidget;

	UFUNCTION()
	void HandleClicked();
};

/**
 * Pause Menu Tutorial Library listing ONLY tutorials already introduced during the active run.
 * Preserves campaign pacing (unintroduced mechanics remain hidden until encountered).
 */
UCLASS(Blueprintable, BlueprintType)
class JAMSTARTER_API UJamTutorialLibraryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UJamTutorialLibraryWidget(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(BlueprintAssignable, Category = "UI|Tutorials")
	FOnTutorialReplayEntryClicked OnTutorialReplayRequested;

	UPROPERTY(BlueprintAssignable, Category = "UI|Tutorials")
	FOnTutorialLibraryClosed OnLibraryClosed;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Tutorials")
	TObjectPtr<UBorder> Border_LibraryOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Tutorials")
	TObjectPtr<UBorder> Border_LibraryInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Tutorials")
	TObjectPtr<UTextBlock> Txt_LibraryHeading;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Tutorials")
	TObjectPtr<UTextBlock> Txt_LibrarySubtitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Tutorials")
	TObjectPtr<UVerticalBox> Box_TutorialEntries;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Tutorials")
	TObjectPtr<UTextBlock> Txt_EmptyLibraryNotice;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Tutorials")
	TObjectPtr<UButton> Btn_Back;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "UI|Tutorials")
	TObjectPtr<UTextBlock> Txt_BackLabel;

	// --- Configurable Presentation Properties ---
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

	UFUNCTION(BlueprintCallable, Category = "UI|Tutorials")
	void ApplyPresentationDefaults();

	UFUNCTION(BlueprintCallable, Category = "UI|Tutorials")
	void RefreshTutorialEntries();

	UFUNCTION(BlueprintCallable, Category = "UI|Tutorials")
	void FocusInitialButton();

	void NotifyEntrySelected(FName TutorialId);

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	UFUNCTION()
	void HandleBackClicked();

	UPROPERTY(Transient)
	TArray<TObjectPtr<UJamTutorialEntryButtonProxy>> EntryProxies;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UButton>> EntryButtons;
};
