#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/JamPuzzleTypes.h"
#include "Styling/SlateBrush.h"
#include "Fonts/SlateFontInfo.h"
#include "Presentation/JamPresentationTypes.h"
#include "JamGameHUDWidget.generated.h"

class UJamCinematicSubsystem;

class AJamPuzzleCharacter;
class AJamPuzzlePlayerController;
class AMechanicalGateActor;
class APropertyBlock;
class APuzzlePressurePlate;
class UBorder;
class UButton;
class UCanvasPanel;
class UJamCampaignCompleteScreenWidget;
class UJamContextualPromptWidget;
class UJamFailureScreenWidget;
class UJamGroupStatusWidget;
class UJamPauseMenuWidget;
class UJamPropertySlotWidget;
class UJamRoomCompleteScreenWidget;
class UJamRunSubsystem;
class UJamTutorialHintWidget;
class UJamTutorialModalWidget;
class UManipulationComponent;
class USizeBox;
class USlateBrushAsset;
class USoundBase;
class UTextBlock;
class UTexture2D;

/**
 * Authoritative native UUserWidget base class for production WBP_GameHUD.
 * Subscribes purely to UJamRunSubsystem, AJamPuzzlePlayerController, AJamPuzzleCharacter,
 * and UManipulationComponent events while leaving all visual styling in UMG Widget Blueprints.
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class JAMSTARTER_API UJamGameHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// =========================================================================
	// Editable Presentation Properties (Configured on WBP_GameHUD Defaults)
	// =========================================================================

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo HeadingFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo BodyFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Fonts")
	FSlateFontInfo NumericFont;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor PrimaryTextColor = FLinearColor(0.11f, 0.13f, 0.16f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor SecondaryTextColor = FLinearColor(0.32f, 0.35f, 0.40f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor NeutralColor = FLinearColor(0.45f, 0.48f, 0.53f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor RedColor = FLinearColor(0.80f, 0.23f, 0.23f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor BlueColor = FLinearColor(0.22f, 0.49f, 0.80f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor GreenColor = FLinearColor(0.23f, 0.62f, 0.36f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor WarningColor = FLinearColor(0.84f, 0.28f, 0.22f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Colors")
	FLinearColor ConfirmationColor = FLinearColor(0.18f, 0.56f, 0.34f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> PanelOuterBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> PanelInnerBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> SelectorDefaultBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> SelectorSelectedBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> BadgePillBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> KeycapBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> DividerBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<UTexture2D> CustomBackgroundTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	FMargin PanelNineSliceMargin = FMargin(0.25f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float PanelOpacity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	FMargin ContentPadding = FMargin(11.0f, 8.0f, 11.0f, 8.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (InlineEditConditionToggle))
	bool bUseOverridePanelBrush = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes", meta = (EditCondition = "bUseOverridePanelBrush"))
	FSlateBrush OverridePanelBrush;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> GroupIcon_X;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> GroupIcon_Triangle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> GroupIcon_Circle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> PropertyIcon_Neutral;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> PropertyIcon_Red;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> PropertyIcon_Blue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> PropertyIcon_Green;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|KeyPrompts")
	TObjectPtr<UTexture2D> KeyPrompt_Tab;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|KeyPrompts")
	TObjectPtr<UTexture2D> KeyPrompt_R;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|KeyPrompts")
	TObjectPtr<UTexture2D> KeyPrompt_Esc;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|KeyPrompts")
	TObjectPtr<UTexture2D> KeyPrompt_E;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|KeyPrompts")
	TObjectPtr<UTexture2D> KeyPrompt_W;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|KeyPrompts")
	TObjectPtr<UTexture2D> KeyPrompt_S;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|KeyPrompts")
	TObjectPtr<UTexture2D> KeyPrompt_LMB;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|KeyPrompts")
	TObjectPtr<UTexture2D> KeyPrompt_1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|KeyPrompts")
	TObjectPtr<UTexture2D> KeyPrompt_2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|KeyPrompts")
	TObjectPtr<UTexture2D> KeyPrompt_3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> PropertyLockIcon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> PointsIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> PauseIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> HazardIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Icons")
	TObjectPtr<UTexture2D> AudioIconTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Animation", meta = (ClampMin = "0.0"))
	float FeedbackAnimationDuration = 2.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Animation", meta = (ClampMin = "0.0"))
	float GroupPulseDuration = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Animation", meta = (ClampMin = "0.0"))
	float PointDeductionDuration = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> UIActionSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> UIHoverSound;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_SelectProperty;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_ConfirmManipulation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_ConfirmRed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_ConfirmBlue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_ConfirmGreen;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_ActionRejected;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_InteractPrompt;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_RoomClear;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_CampaignClear;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_RoomFail;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_PropertyUnlock;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_PropertyLock;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_TutorialOpen;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Audio")
	TObjectPtr<USoundBase> SFX_TutorialDismiss;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> ButtonDefaultBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> ButtonHoverBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> ButtonPressedBrushAsset;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Brushes")
	TObjectPtr<USlateBrushAsset> DangerButtonBrushAsset;

	/** Optional fallback Main Menu map name used when entering gameplay directly in PIE without L_MainMenu startup. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|Navigation")
	FName FallbackMainMenuMapName = TEXT("L_MainMenu");

	/** Designer-only fallback metadata displayed outside active gameplay. Never overrides runtime UJamRunSubsystem data. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|DesignerPreview")
	int32 PreviewFallbackTotalRooms = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|DesignerPreview")
	FString PreviewFallbackRoomName = TEXT("CHAMBER PROTOTYPE");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation|DesignerPreview")
	FString PreviewFallbackRoomObjective = TEXT("Navigate the chamber and reach the upper exit.");

	UFUNCTION(BlueprintCallable, Category = "UI|Presentation")
	void ApplyPresentationDefaults();

	UFUNCTION(BlueprintCallable, Category = "UI|State")
	void RefreshAllFromAuthoritativeState();

	bool HasTutorialModalWidget() const { return TutorialModalWidget != nullptr; }

protected:
	virtual void NativePreConstruct() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	// =========================================================================
	// Bound UMG Hierarchy (Matches Existing WBP_GameHUD Names)
	// =========================================================================

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UCanvasPanel> RootCanvas;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<USizeBox> SizeBox_TopLeftRoom;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_RoomInfoOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_RoomInfoInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_RoomDivider;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_RoomNumber;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_RoomName;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_RoomObjective;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UJamGroupStatusWidget> Chip_GroupX;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UJamGroupStatusWidget> Chip_GroupTriangle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UJamGroupStatusWidget> Chip_GroupCircle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_ResourceOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_ResourceInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_PointsRemainingValue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_PointsRemainingLabel;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_PointDelta;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_PointsSpentRoom;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UJamTutorialHintWidget> Banner_TutorialHint;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_FeedbackOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_FeedbackInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_FeedbackBanner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_PreviewOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_PreviewInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_PreviewTarget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_PreviewTransition;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_PreviewDetails;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_OverviewOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_OverviewInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_OverviewInstructions;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_SelectorOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_SelectorInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UJamPropertySlotWidget> Slot_Red;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UJamPropertySlotWidget> Slot_Blue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UJamPropertySlotWidget> Slot_Green;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_ShortcutsOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UBorder> Border_ShortcutsInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UTextBlock> Txt_UtilityShortcuts;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets")
	TObjectPtr<UJamContextualPromptWidget> Prompt_WorldContextual;

	// Contextual Timed Pressure Plates HUD panel (visible ONLY while 1+ Timed plates count down)
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Mechanisms")
	TObjectPtr<UBorder> Border_TimedPlatesOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Mechanisms")
	TObjectPtr<UBorder> Border_TimedPlatesInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Mechanisms")
	TObjectPtr<UTextBlock> Txt_TimedPlatesTitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Mechanisms")
	TObjectPtr<UTextBlock> Txt_TimedPlatesList;

	// Provisional Modal Overlay Widgets (Pause / Failure / Completion / Campaign End / Tutorial)
	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UBorder> Border_ModalBackdrop;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UJamTutorialModalWidget> TutorialModalWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UJamPauseMenuWidget> PauseMenuWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UJamFailureScreenWidget> FailureScreenWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UJamRoomCompleteScreenWidget> RoomCompleteScreenWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UJamCampaignCompleteScreenWidget> CampaignCompleteScreenWidget;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UBorder> Border_ModalOuter;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UBorder> Border_ModalInner;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UTextBlock> Txt_ModalTitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UTextBlock> Txt_ModalSubtitle;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UButton> Btn_ModalResume;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UTextBlock> Txt_ModalResume;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UButton> Btn_ModalContinue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UTextBlock> Txt_ModalContinue;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UButton> Btn_ModalRetry;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UTextBlock> Txt_ModalRetry;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UButton> Btn_ModalReplay;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UTextBlock> Txt_ModalReplay;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UButton> Btn_ModalMainMenu;

	UPROPERTY(BlueprintReadOnly, meta = (BindWidgetOptional), Category = "Widgets|Modal")
	TObjectPtr<UTextBlock> Txt_ModalMainMenu;

private:
	void BindSubsystemAndController();
	void UnbindSubsystemAndController();
	void BindCharacter(AJamPuzzleCharacter* InCharacter);
	void UnbindCharacter();

	void RefreshRoomInfo();
	void RefreshGroupChips(bool bPulseAllChanged = false);
	void RefreshResourceDisplay();
	void RefreshPropertySelector();
	void RefreshPreviewPanel();
	void RefreshContextualPromptAndWorldPos(bool bAllowLocationUpdate = true);
	void RefreshTimedPlatesPanel();
	void RefreshModeAndModalOverlays();
	void UpdateProjectedPromptPosition();

	void BindRoomMechanisms();
	void UnbindRoomMechanisms();

	void ShowTransientFeedback(const FString& Message, const FLinearColor& TintColor, bool bIsError);
	void ClearTransientFeedback();
	void ClearPointDeltaBadge();

	UFUNCTION()
	void HandleControlledPawnReady(AJamPuzzleCharacter* InCharacter);

	UFUNCTION()
	void HandleCameraOverviewChanged(bool bInOverviewMode);

	UFUNCTION()
	void HandleGroupPropertyChanged(EPuzzleGroup Group, EPuzzleProperty OldProperty, EPuzzleProperty NewProperty);

	UFUNCTION()
	void HandleManipulationPointsChanged(int32 OldBalance, int32 NewBalance);

	UFUNCTION()
	void HandleRoomPointsSpentChanged(int32 OldSpentInRoom, int32 NewSpentInRoom);

	UFUNCTION()
	void HandleManipulationCommitted(const FManipulationCommittedInfo& CommittedInfo);

	UFUNCTION()
	void HandleAllowedPropertiesChanged(uint8 NewAllowedPropertiesMask);

	UFUNCTION()
	void HandleBlockPropertyLocked(FName BlockId, EPuzzleGroup Group, EPuzzleProperty LockedProperty);

	UFUNCTION()
	void HandleTutorialDefinitionPresented(const FTutorialDefinition& Definition, bool bIsReplay);

	UFUNCTION()
	void HandleTutorialDismissed(FName TutorialId, bool bWasReplay);

	UFUNCTION()
	void HandleTutorialReplayAvailabilityChanged(FName TutorialId);

	UFUNCTION()
	void HandleTutorialModalDismissRequested();

	UFUNCTION()
	void HandlePlateStateChanged(APuzzlePressurePlate* Plate, const FPressurePlateStateInfo& StateInfo);

	UFUNCTION()
	void HandleTimedPlateExpired(APuzzlePressurePlate* Plate);

	UFUNCTION()
	void HandleGateStateChanged(AMechanicalGateActor* Gate, EMechanismGateState NewGateState);

	UFUNCTION()
	void HandleRoomEntered(int32 RoomIndex, int32 RoomNumber, int32 TotalRooms, const FText& RoomDisplayName, int32 RemainingPoints);

	UFUNCTION()
	void HandleRoomRetried(int32 RoomIndex, int32 RoomNumber, int32 RemainingPoints);

	UFUNCTION()
	void HandleRoomLifecycleStateChanged(ERoomLifecycleState NewState);

	UFUNCTION()
	void HandlePauseStateChanged(bool bIsPaused);

	UFUNCTION()
	void HandleRoomFailureOccurred(ERoomFailureReason FailureReason, const FText& FailureMessage, int32 RoomIndex);

	UFUNCTION()
	void HandleRoomCompleted(int32 RoomIndex, int32 RoomNumber, FName NextMapName, int32 RemainingPoints);

	UFUNCTION()
	void HandleCampaignCompleted(int32 CompletedRoomCount, int32 FinalRemainingPoints);

	UFUNCTION()
	void HandleTutorialMessageRequested(FName MessageId, const FText& MessageText, float DisplayDurationSeconds);

	UFUNCTION()
	void HandleTutorialMessageCleared(FName MessageId);

	UFUNCTION()
	void HandleSelectedPropertyChanged(EPuzzleProperty NewProperty);

	UFUNCTION()
	void HandlePreviewChanged(const FManipulationPreviewState& PreviewState);

	UFUNCTION()
	void HandleManipulationFeedback(bool bSucceeded, EManipulationRejectionReason RejectionReason, const FString& FeedbackMessage);

	UFUNCTION()
	void HandleHeldBlockChanged(APropertyBlock* NewHeldBlock);

	UFUNCTION()
	void HandleManipulationLockChanged(bool bLocked);

	UFUNCTION()
	void HandleWallStairwellPromptStateChanged(const FWallStairwellPromptState& PromptState);

	UFUNCTION()
	void HandleWallStairwellTraversalChanged(bool bIsTraversing);

	UFUNCTION()
	void HandleModalResumeClicked();

	UFUNCTION()
	void HandleModalContinueClicked();

	UFUNCTION()
	void HandleModalRetryClicked();

	UFUNCTION()
	void HandleModalPreviousRoomClicked();

	UFUNCTION()
	void HandleModalReplayClicked();

	UFUNCTION()
	void HandleModalMainMenuClicked();

	UFUNCTION()
	void HandleCinematicStateChanged(bool bIsActive, EJamCinematicKind Kind, int32 ChapterIndex);

	TWeakObjectPtr<UJamRunSubsystem> BoundRunSubsystem;
	TWeakObjectPtr<UJamCinematicSubsystem> BoundCinematicSubsystem;
	TWeakObjectPtr<AJamPuzzlePlayerController> BoundController;
	TWeakObjectPtr<AJamPuzzleCharacter> BoundCharacter;
	TWeakObjectPtr<UManipulationComponent> BoundManipComponent;

	TArray<TWeakObjectPtr<APuzzlePressurePlate>> ObservedPlates;
	TArray<TWeakObjectPtr<AMechanicalGateActor>> ObservedGates;
	TMap<TWeakObjectPtr<APuzzlePressurePlate>, bool> LastPlateActiveStates;

	FManipulationPreviewState CachedPreviewState;
	FWallStairwellPromptState CachedStairwellState;
	bool bHasActiveWorldPromptAnchor = false;
	FVector ActiveWorldPromptAnchor = FVector::ZeroVector;
	float PointsPulseRemaining = 0.0f;
	uint8 LastKnownAllowedPropertiesMask = JamPuzzleUtils::AllPropertiesMask;
	bool bSuppressUnlockNotification = false;
	ERoomLifecycleState LastObservedLifecycle = ERoomLifecycleState::Playing;
	int32 LastRoomCompletionReward = 0;

	bool CanNavigateToMainMenu(const UJamRunSubsystem* RunSub) const;

	FTimerHandle FeedbackClearTimer;
	FTimerHandle PointDeltaClearTimer;
};
