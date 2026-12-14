#include "UI/JamGameHUDWidget.h"
#include "UI/JamCampaignCompleteScreenWidget.h"
#include "UI/JamContextualPromptWidget.h"
#include "UI/JamFailureScreenWidget.h"
#include "UI/JamGroupStatusWidget.h"
#include "UI/JamPauseMenuWidget.h"
#include "UI/JamPropertySlotWidget.h"
#include "UI/JamRoomCompleteScreenWidget.h"
#include "UI/JamTutorialHintWidget.h"
#include "UI/JamTutorialModalWidget.h"
#include "UI/JamUIPresentationHelpers.h"
#include "Misc/PackageName.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Cinematics/JamCinematicSubsystem.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "Slate/SlateBrushAsset.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "World/MechanicalGateActor.h"
#include "World/PropertyBlock.h"
#include "World/PuzzlePressurePlate.h"
#include "World/RoomManager.h"

void UJamGameHUDWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();

	// Designer preview fallback only (overridden immediately at runtime by UJamRunSubsystem).
	if (IsDesignTime())
	{
		if (Txt_RoomNumber)
		{
			Txt_RoomNumber->SetText(FText::FromString(FString::Printf(TEXT("ROOM 01 / %02d"), FMath::Max(1, PreviewFallbackTotalRooms))));
		}
		if (Txt_RoomName)
		{
			Txt_RoomName->SetText(FText::FromString(PreviewFallbackRoomName));
		}
		if (Txt_RoomObjective)
		{
			Txt_RoomObjective->SetText(FText::FromString(FString::Printf(TEXT("Objective: %s"), *PreviewFallbackRoomObjective)));
		}
	}
}

void UJamGameHUDWidget::NativeConstruct()
{
	Super::NativeConstruct();
	// Native fallbacks for older widget defaults. Keep authored overrides intact.
	auto BindCue = [](TObjectPtr<USoundBase>& SoundSlot, const TCHAR* Wave)
	{
		if (!SoundSlot) SoundSlot = LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Audio/SFX/SFX_%s.SFX_%s"), Wave, Wave));
	};
	BindCue(UIActionSound, TEXT("UI_Click"));
	BindCue(UIHoverSound, TEXT("UI_Hover"));
	BindCue(SFX_SelectProperty, TEXT("SelectProperty"));
	BindCue(SFX_ConfirmBlue, TEXT("Confirm_Blue"));
	BindCue(SFX_ConfirmRed, TEXT("Confirm_Red"));
	BindCue(SFX_ConfirmGreen, TEXT("Confirm_Green"));
	BindCue(SFX_ActionRejected, TEXT("ActionRejected"));
	BindCue(SFX_RoomClear, TEXT("RoomClear"));
	BindCue(SFX_RoomFail, TEXT("RoomFail"));
	BindCue(SFX_CampaignClear, TEXT("RoomClear"));
	BindCue(SFX_PropertyUnlock, TEXT("Confirm_Green"));
	BindCue(SFX_TutorialOpen, TEXT("InteractPrompt"));
	BindCue(SFX_TutorialDismiss, TEXT("UI_Click"));
	SetIsFocusable(true);

	ApplyPresentationDefaults();

	if (Btn_ModalResume)
	{
		Btn_ModalResume->OnClicked.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalResumeClicked);
	}
	if (Btn_ModalContinue)
	{
		Btn_ModalContinue->OnClicked.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalContinueClicked);
	}
	if (Btn_ModalRetry)
	{
		Btn_ModalRetry->OnClicked.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalRetryClicked);
	}
	if (Btn_ModalReplay)
	{
		Btn_ModalReplay->OnClicked.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalReplayClicked);
	}
	if (Btn_ModalMainMenu)
	{
		Btn_ModalMainMenu->OnClicked.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalMainMenuClicked);
	}

	if (PauseMenuWidget)
	{
		PauseMenuWidget->OnResumeRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalResumeClicked);
		PauseMenuWidget->OnRetryRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalRetryClicked);
		PauseMenuWidget->OnPreviousRoomRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalPreviousRoomClicked);
		PauseMenuWidget->OnMainMenuRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalMainMenuClicked);
	}
	if (TutorialModalWidget)
	{
		TutorialModalWidget->OnDismissRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleTutorialModalDismissRequested);
	}
	if (FailureScreenWidget)
	{
		FailureScreenWidget->OnRetryRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalRetryClicked);
		FailureScreenWidget->OnPreviousRoomRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalPreviousRoomClicked);
		FailureScreenWidget->OnMainMenuRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalMainMenuClicked);
	}
	if (RoomCompleteScreenWidget)
	{
		RoomCompleteScreenWidget->OnContinueRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalContinueClicked);
		RoomCompleteScreenWidget->OnRetryRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalRetryClicked);
		RoomCompleteScreenWidget->OnMainMenuRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalMainMenuClicked);
	}
	if (CampaignCompleteScreenWidget)
	{
		CampaignCompleteScreenWidget->OnReplayRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalReplayClicked);
		CampaignCompleteScreenWidget->OnMainMenuRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleModalMainMenuClicked);
	}

	BindSubsystemAndController();
	BindRoomMechanisms();

	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		LastKnownAllowedPropertiesMask = RunSub->GetCurrentAllowedPropertiesMask();
		RunSub->SetTutorialPresentationReady(TutorialModalWidget != nullptr);
	}

	if (AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(GetOwningPlayerPawn()))
	{
		BindCharacter(JamChar);
	}

	RefreshAllFromAuthoritativeState();
}

void UJamGameHUDWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FeedbackClearTimer);
		World->GetTimerManager().ClearTimer(PointDeltaClearTimer);
	}

	if (Btn_ModalResume)
	{
		Btn_ModalResume->OnClicked.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalResumeClicked);
	}
	if (Btn_ModalContinue)
	{
		Btn_ModalContinue->OnClicked.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalContinueClicked);
	}
	if (Btn_ModalRetry)
	{
		Btn_ModalRetry->OnClicked.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalRetryClicked);
	}
	if (Btn_ModalReplay)
	{
		Btn_ModalReplay->OnClicked.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalReplayClicked);
	}
	if (Btn_ModalMainMenu)
	{
		Btn_ModalMainMenu->OnClicked.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalMainMenuClicked);
	}

	if (PauseMenuWidget)
	{
		PauseMenuWidget->OnResumeRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalResumeClicked);
		PauseMenuWidget->OnRetryRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalRetryClicked);
		PauseMenuWidget->OnPreviousRoomRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalPreviousRoomClicked);
		PauseMenuWidget->OnMainMenuRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalMainMenuClicked);
	}
	if (TutorialModalWidget)
	{
		TutorialModalWidget->OnDismissRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleTutorialModalDismissRequested);
	}
	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		const UWorld* MyWorld = GetWorld();
		const UGameInstance* GI = RunSub->GetGameInstance();
		const UWorld* ActiveGIWorld = GI ? GI->GetWorld() : nullptr;
		if (!ActiveGIWorld || ActiveGIWorld == MyWorld)
		{
			bool bAnotherHudActive = false;
			if (MyWorld)
			{
				TArray<UUserWidget*> Huds;
				UWidgetBlueprintLibrary::GetAllWidgetsOfClass(const_cast<UWorld*>(MyWorld), Huds, UJamGameHUDWidget::StaticClass(), false);
				for (const UUserWidget* W : Huds)
				{
					if (const UJamGameHUDWidget* OtherHud = Cast<UJamGameHUDWidget>(W))
					{
						if (OtherHud != this && OtherHud->HasTutorialModalWidget())
						{
							bAnotherHudActive = true;
							break;
						}
					}
				}
			}
			if (!bAnotherHudActive)
			{
				RunSub->SetTutorialPresentationReady(false);
			}
		}
	}
	UnbindRoomMechanisms();
	if (FailureScreenWidget)
	{
		FailureScreenWidget->OnRetryRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalRetryClicked);
		FailureScreenWidget->OnPreviousRoomRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalPreviousRoomClicked);
		FailureScreenWidget->OnMainMenuRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalMainMenuClicked);
	}
	if (RoomCompleteScreenWidget)
	{
		RoomCompleteScreenWidget->OnContinueRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalContinueClicked);
		RoomCompleteScreenWidget->OnRetryRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalRetryClicked);
		RoomCompleteScreenWidget->OnMainMenuRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalMainMenuClicked);
	}
	if (CampaignCompleteScreenWidget)
	{
		CampaignCompleteScreenWidget->OnReplayRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalReplayClicked);
		CampaignCompleteScreenWidget->OnMainMenuRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleModalMainMenuClicked);
	}

	UnbindCharacter();
	UnbindSubsystemAndController();

	Super::NativeDestruct();
}

void UJamGameHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (PointsPulseRemaining > 0.0f && Txt_PointsRemainingValue)
	{
		PointsPulseRemaining = FMath::Max(0.0f, PointsPulseRemaining - InDeltaTime);
		const float Duration = FMath::Max(0.01f, FMath::Min(0.45f, PointDeductionDuration));
		const float Alpha = 1.0f - (PointsPulseRemaining / Duration);
		const float Scale = 1.0f + 0.16f * FMath::Sin(Alpha * PI);
		Txt_PointsRemainingValue->SetRenderScale(FVector2D(Scale, Scale));
		if (PointsPulseRemaining <= 0.0f)
		{
			Txt_PointsRemainingValue->SetRenderScale(FVector2D(1.0f, 1.0f));
		}
	}

	if (bHasActiveWorldPromptAnchor && Prompt_WorldContextual && Prompt_WorldContextual->GetVisibility() != ESlateVisibility::Collapsed)
	{
		UpdateProjectedPromptPosition();
	}

	if (Border_TimedPlatesOuter && Border_TimedPlatesOuter->GetVisibility() != ESlateVisibility::Collapsed)
	{
		RefreshTimedPlatesPanel();
	}
}

FReply UJamGameHUDWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && !InKeyEvent.IsRepeat())
	{
		if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
		{
			if (RunSub->IsTutorialModalActive())
			{
				HandleTutorialModalDismissRequested();
				return FReply::Handled();
			}
		}

		if (PauseMenuWidget && PauseMenuWidget->GetVisibility() == ESlateVisibility::Visible)
		{
			if (PauseMenuWidget->IsControlsSubScreenOpen())
			{
				PauseMenuWidget->ShowControlsSubScreen(false);
				return FReply::Handled();
			}
			if (PauseMenuWidget->IsTutorialLibraryOpen())
			{
				PauseMenuWidget->ShowTutorialLibraryScreen(false);
				return FReply::Handled();
			}
			if (PauseMenuWidget->IsSettingsSubScreenOpen())
			{
				PauseMenuWidget->ShowSettingsSubScreen(false);
				return FReply::Handled();
			}
			if (PauseMenuWidget->IsHintPanelOpen())
			{
				PauseMenuWidget->ShowHintPanel(false);
				return FReply::Handled();
			}
			if (PauseMenuWidget->IsConfirmAbandonOpen())
			{
				PauseMenuWidget->ShowConfirmAbandonDialog(false);
				return FReply::Handled();
			}
			HandleModalResumeClicked();
			return FReply::Handled();
		}
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UJamGameHUDWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (Border_ModalBackdrop && Border_ModalBackdrop->GetVisibility() == ESlateVisibility::Visible)
	{
		if (TutorialModalWidget && TutorialModalWidget->GetVisibility() == ESlateVisibility::Visible)
		{
			const FKey ClickedButton = InMouseEvent.GetEffectingButton();
			if (ClickedButton == EKeys::LeftMouseButton || ClickedButton == EKeys::RightMouseButton)
			{
				TutorialModalWidget->DismissFromClick();
			}
			else
			{
				TutorialModalWidget->FocusInitialButton();
			}
		}
		else if (PauseMenuWidget && PauseMenuWidget->GetVisibility() == ESlateVisibility::Visible)
		{
			PauseMenuWidget->FocusInitialButton();
		}
		else if (FailureScreenWidget && FailureScreenWidget->GetVisibility() == ESlateVisibility::Visible)
		{
			FailureScreenWidget->FocusInitialButton();
		}
		else if (RoomCompleteScreenWidget && RoomCompleteScreenWidget->GetVisibility() == ESlateVisibility::Visible)
		{
			RoomCompleteScreenWidget->FocusInitialButton();
		}
		else if (CampaignCompleteScreenWidget && CampaignCompleteScreenWidget->GetVisibility() == ESlateVisibility::Visible)
		{
			CampaignCompleteScreenWidget->FocusInitialButton();
		}
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UJamGameHUDWidget::ApplyPresentationDefaults()
{
	// Enforce click-through hit-testing on root overlay so mouse laser aiming & LMB never get swallowed.
	if (RootCanvas)
	{
		RootCanvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}

	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_RoomInfoOuter, Border_RoomInfoInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, ContentPadding);

	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_ResourceOuter, Border_ResourceInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, FMargin(12.0f, 7.0f, 12.0f, 7.0f));

	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_FeedbackOuter, Border_FeedbackInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, FMargin(10.0f, 4.0f, 10.0f, 4.0f));

	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_PreviewOuter, Border_PreviewInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, FMargin(12.0f, 5.0f, 12.0f, 5.0f));

	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_OverviewOuter, Border_OverviewInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, FMargin(16.0f, 7.0f, 16.0f, 7.0f));

	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_SelectorOuter, Border_SelectorInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, FMargin(6.0f, 4.0f, 6.0f, 4.0f));

	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_ShortcutsOuter, Border_ShortcutsInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, FMargin(9.0f, 4.0f, 9.0f, 4.0f));

	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_TimedPlatesOuter, Border_TimedPlatesInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, FMargin(11.0f, 6.0f, 11.0f, 6.0f));

	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_ModalOuter, Border_ModalInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, FMargin(24.0f, 18.0f, 24.0f, 18.0f));

	if (Border_RoomDivider && DividerBrushAsset)
	{
		Border_RoomDivider->SetBrush(DividerBrushAsset->Brush);
	}

	const UJamGameHUDWidget* CDO = GetClass() ? GetClass()->GetDefaultObject<UJamGameHUDWidget>() : nullptr;
	const bool bHeadingOverridden = CDO && (HeadingFont.FontObject != CDO->HeadingFont.FontObject || !FMath::IsNearlyEqual(HeadingFont.Size, CDO->HeadingFont.Size));
	if (bHeadingOverridden)
	{
		JamUIPresentationHelpers::ApplyFontIfValid(Txt_RoomNumber, HeadingFont, FLinearColor(0.76f, 0.67f, 0.49f, 1.0f), false);
		JamUIPresentationHelpers::ApplyFontIfValid(Txt_RoomName, HeadingFont, PrimaryTextColor, true);
	}
	else
	{
		if (Txt_RoomNumber)
		{
			Txt_RoomNumber->SetColorAndOpacity(FSlateColor(FLinearColor(0.76f, 0.67f, 0.49f, 1.0f)));
		}
		if (Txt_RoomName)
		{
			Txt_RoomName->SetColorAndOpacity(FSlateColor(PrimaryTextColor));
		}
	}
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_RoomObjective, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PointsRemainingValue, NumericFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PointsRemainingLabel, HeadingFont, FLinearColor(0.76f, 0.67f, 0.49f, 1.0f), true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PointsSpentRoom, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_TimedPlatesTitle, HeadingFont, WarningColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_TimedPlatesList, BodyFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PreviewTarget, HeadingFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PreviewDetails, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_FeedbackBanner, BodyFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_OverviewInstructions, BodyFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_UtilityShortcuts, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_ModalTitle, HeadingFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_ModalSubtitle, BodyFont, SecondaryTextColor, true);

	if (Txt_PointDelta)
	{
		Txt_PointDelta->SetColorAndOpacity(FSlateColor(WarningColor));
	}
	if (Txt_OverviewInstructions)
	{
		Txt_OverviewInstructions->SetText(FText::FromString(TEXT("OVERVIEW MODE — [Scroll] Pan Horizontally  |  [Ctrl + Scroll / \u2191\u2193] Zoom In/Out  |  [Tab] Return to Play")));
	}
	if (Txt_UtilityShortcuts)
	{
		Txt_UtilityShortcuts->SetText(FText::FromString(TEXT("[TAB] Overview   [R] Retry   [ESC] Pause")));
	}

	auto SyncChipDefaults = [this](UJamGroupStatusWidget* Chip, EPuzzleGroup Group, UTexture2D* Icon)
	{
		if (!Chip)
		{
			return;
		}
		Chip->NeutralColor = NeutralColor;
		Chip->RedColor = RedColor;
		Chip->BlueColor = BlueColor;
		Chip->GreenColor = GreenColor;
		Chip->PrimaryTextColor = PrimaryTextColor;
		Chip->SecondaryTextColor = FLinearColor(0.96f, 0.94f, 0.90f, 1.0f);
		Chip->PulseAnimationDuration = GroupPulseDuration;
		if (BadgePillBrushAsset)
		{
			Chip->PanelOuterBrushAsset = BadgePillBrushAsset;
			Chip->PanelInnerBrushAsset = BadgePillBrushAsset;
		}
		Chip->SetGroupIdentity(Group, Icon);
		Chip->ApplyPresentationDefaults();
	};
	SyncChipDefaults(Chip_GroupX, EPuzzleGroup::X, GroupIcon_X);
	SyncChipDefaults(Chip_GroupTriangle, EPuzzleGroup::Triangle, GroupIcon_Triangle);
	SyncChipDefaults(Chip_GroupCircle, EPuzzleGroup::Circle, GroupIcon_Circle);

	auto SyncSlotDefaults = [this](UJamPropertySlotWidget* SlotW, const FString& Key, const FString& Name, const FString& Meaning, const FLinearColor& Accent, UTexture2D* PropIcon, UTexture2D* KeyIcon)
	{
		if (!SlotW)
		{
			return;
		}
		SlotW->PrimaryTextColor = PrimaryTextColor;
		SlotW->SecondaryTextColor = SecondaryTextColor;
		if (SelectorDefaultBrushAsset)
		{
			SlotW->DefaultFrameBrushAsset = SelectorDefaultBrushAsset;
		}
		if (SelectorSelectedBrushAsset)
		{
			SlotW->SelectedFrameBrushAsset = SelectorSelectedBrushAsset;
		}
		if (KeycapBrushAsset)
		{
			SlotW->KeycapBrushAsset = KeycapBrushAsset;
		}
		if (PropertyLockIcon)
		{
			SlotW->LockIconTexture = PropertyLockIcon;
		}
		SlotW->SelectionConfirmSound = SFX_SelectProperty;
		SlotW->ConfigureSlot(Key, Name, Meaning, Accent, PropIcon, KeyIcon);
		SlotW->ApplyPresentationDefaults();
	};
	SyncSlotDefaults(Slot_Red, TEXT("1"), TEXT("RED"), TEXT("DESTRUCTIBLE"), RedColor, PropertyIcon_Red, KeyPrompt_1);
	SyncSlotDefaults(Slot_Blue, TEXT("2"), TEXT("BLUE"), TEXT("STANDABLE"), BlueColor, PropertyIcon_Blue, KeyPrompt_2);
	SyncSlotDefaults(Slot_Green, TEXT("3"), TEXT("GREEN"), TEXT("MOVABLE"), GreenColor, PropertyIcon_Green, KeyPrompt_3);

	if (Prompt_WorldContextual)
	{
		Prompt_WorldContextual->HeadingFont = HeadingFont;
		Prompt_WorldContextual->BodyFont = BodyFont;
		Prompt_WorldContextual->PrimaryTextColor = PrimaryTextColor;
		Prompt_WorldContextual->SecondaryTextColor = SecondaryTextColor;
		Prompt_WorldContextual->PanelOuterBrushAsset = PanelOuterBrushAsset;
		Prompt_WorldContextual->PanelInnerBrushAsset = PanelInnerBrushAsset;
		Prompt_WorldContextual->KeycapBrushAsset = KeycapBrushAsset;
		Prompt_WorldContextual->ContentPadding = FMargin(14.0f, 8.0f, 16.0f, 8.0f);
		Prompt_WorldContextual->ApplyPresentationDefaults();
	}

	if (Banner_TutorialHint)
	{
		Banner_TutorialHint->PrimaryTextColor = PrimaryTextColor;
		Banner_TutorialHint->SecondaryTextColor = SecondaryTextColor;
		Banner_TutorialHint->PanelOuterBrushAsset = PanelOuterBrushAsset;
		Banner_TutorialHint->PanelInnerBrushAsset = PanelInnerBrushAsset;
		Banner_TutorialHint->ApplyPresentationDefaults();
	}

	auto SyncModalPresentation = [this](auto* ModalWidget)
	{
		if (!ModalWidget)
		{
			return;
		}
		ModalWidget->PanelOuterBrushAsset = PanelOuterBrushAsset;
		ModalWidget->PanelInnerBrushAsset = PanelInnerBrushAsset;
		ModalWidget->ButtonDefaultBrushAsset = ButtonDefaultBrushAsset;
		ModalWidget->ButtonHoverBrushAsset = ButtonHoverBrushAsset;
		ModalWidget->ButtonPressedBrushAsset = ButtonPressedBrushAsset;
		ModalWidget->CustomPanelTexture = CustomBackgroundTexture;
		ModalWidget->HeadingFont = HeadingFont;
		ModalWidget->BodyFont = BodyFont;
		ModalWidget->PrimaryTextColor = PrimaryTextColor;
		ModalWidget->SecondaryTextColor = SecondaryTextColor;
		ModalWidget->PanelOpacity = PanelOpacity;
		ModalWidget->UIClickSound = UIActionSound;
		ModalWidget->ApplyPresentationDefaults();
	};
	if (PauseMenuWidget)
	{
		PauseMenuWidget->DangerButtonBrushAsset = DangerButtonBrushAsset;
		PauseMenuWidget->UIHoverSound = UIHoverSound;
		SyncModalPresentation(PauseMenuWidget.Get());
	}
	if (TutorialModalWidget)
	{
		TutorialModalWidget->TutorialOpenSound = SFX_TutorialOpen;
		TutorialModalWidget->TutorialDismissSound = SFX_TutorialDismiss;
		if (!TutorialModalWidget->DefaultTutorialIcon && PropertyLockIcon)
		{
			TutorialModalWidget->DefaultTutorialIcon = AudioIconTexture ? AudioIconTexture.Get() : PointsIconTexture.Get();
		}
		SyncModalPresentation(TutorialModalWidget.Get());
	}
	SyncModalPresentation(FailureScreenWidget.Get());
	SyncModalPresentation(RoomCompleteScreenWidget.Get());
	SyncModalPresentation(CampaignCompleteScreenWidget.Get());
}

void UJamGameHUDWidget::RefreshAllFromAuthoritativeState()
{
	RefreshRoomInfo();
	RefreshGroupChips(false);
	RefreshResourceDisplay();
	RefreshPropertySelector();
	RefreshPreviewPanel();
	RefreshContextualPromptAndWorldPos();
	RefreshTimedPlatesPanel();
	RefreshModeAndModalOverlays();

	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		if (Banner_TutorialHint)
		{
			if (RunSub->HasActiveTutorialMessage())
			{
				Banner_TutorialHint->ShowTutorial(RunSub->GetActiveTutorialMessageId(), RunSub->GetActiveTutorialMessageText(), 0.0f);
			}
			else
			{
				Banner_TutorialHint->ClearTutorial(NAME_None);
			}
		}
	}
}

void UJamGameHUDWidget::BindSubsystemAndController()
{
	const UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	UJamRunSubsystem* RunSub = GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
	if (RunSub && BoundRunSubsystem.Get() != RunSub)
	{
		RunSub->OnGroupPropertyChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleGroupPropertyChanged);
		RunSub->OnManipulationPointsChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleManipulationPointsChanged);
		RunSub->OnRoomPointsSpentChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleRoomPointsSpentChanged);
		RunSub->OnManipulationCommitted.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleManipulationCommitted);
		RunSub->OnRoomEntered.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleRoomEntered);
		RunSub->OnRoomRetried.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleRoomRetried);
		RunSub->OnRoomLifecycleStateChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleRoomLifecycleStateChanged);
		RunSub->OnPauseStateChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandlePauseStateChanged);
		RunSub->OnRoomFailureOccurred.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleRoomFailureOccurred);
		RunSub->OnRoomCompleted.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleRoomCompleted);
		RunSub->OnCampaignCompleted.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleCampaignCompleted);
		RunSub->OnTutorialMessageRequested.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleTutorialMessageRequested);
		RunSub->OnTutorialMessageCleared.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleTutorialMessageCleared);
		RunSub->OnAllowedPropertiesChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleAllowedPropertiesChanged);
		RunSub->OnBlockPropertyLocked.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleBlockPropertyLocked);
		RunSub->OnTutorialDefinitionPresented.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleTutorialDefinitionPresented);
		RunSub->OnTutorialDismissed.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleTutorialDismissed);
		RunSub->OnTutorialReplayAvailabilityChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleTutorialReplayAvailabilityChanged);
		BoundRunSubsystem = RunSub;
	}

	AJamPuzzlePlayerController* PC = Cast<AJamPuzzlePlayerController>(GetOwningPlayer());
	if (PC && BoundController.Get() != PC)
	{
		PC->OnControlledPawnReady.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleControlledPawnReady);
		PC->OnCameraOverviewChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleCameraOverviewChanged);
		PC->OnPauseStateChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandlePauseStateChanged);
		BoundController = PC;
	}

	UJamCinematicSubsystem* CineSub = GI ? GI->GetSubsystem<UJamCinematicSubsystem>() : nullptr;
	if (CineSub && BoundCinematicSubsystem.Get() != CineSub)
	{
		CineSub->OnCinematicStateChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleCinematicStateChanged);
		BoundCinematicSubsystem = CineSub;
	}
}

void UJamGameHUDWidget::UnbindSubsystemAndController()
{
	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		RunSub->OnGroupPropertyChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleGroupPropertyChanged);
		RunSub->OnManipulationPointsChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleManipulationPointsChanged);
		RunSub->OnRoomPointsSpentChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleRoomPointsSpentChanged);
		RunSub->OnManipulationCommitted.RemoveDynamic(this, &UJamGameHUDWidget::HandleManipulationCommitted);
		RunSub->OnRoomEntered.RemoveDynamic(this, &UJamGameHUDWidget::HandleRoomEntered);
		RunSub->OnRoomRetried.RemoveDynamic(this, &UJamGameHUDWidget::HandleRoomRetried);
		RunSub->OnRoomLifecycleStateChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleRoomLifecycleStateChanged);
		RunSub->OnPauseStateChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandlePauseStateChanged);
		RunSub->OnRoomFailureOccurred.RemoveDynamic(this, &UJamGameHUDWidget::HandleRoomFailureOccurred);
		RunSub->OnRoomCompleted.RemoveDynamic(this, &UJamGameHUDWidget::HandleRoomCompleted);
		RunSub->OnCampaignCompleted.RemoveDynamic(this, &UJamGameHUDWidget::HandleCampaignCompleted);
		RunSub->OnTutorialMessageRequested.RemoveDynamic(this, &UJamGameHUDWidget::HandleTutorialMessageRequested);
		RunSub->OnTutorialMessageCleared.RemoveDynamic(this, &UJamGameHUDWidget::HandleTutorialMessageCleared);
		RunSub->OnAllowedPropertiesChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleAllowedPropertiesChanged);
		RunSub->OnBlockPropertyLocked.RemoveDynamic(this, &UJamGameHUDWidget::HandleBlockPropertyLocked);
		RunSub->OnTutorialDefinitionPresented.RemoveDynamic(this, &UJamGameHUDWidget::HandleTutorialDefinitionPresented);
		RunSub->OnTutorialDismissed.RemoveDynamic(this, &UJamGameHUDWidget::HandleTutorialDismissed);
		RunSub->OnTutorialReplayAvailabilityChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleTutorialReplayAvailabilityChanged);
	}
	BoundRunSubsystem = nullptr;

	if (AJamPuzzlePlayerController* PC = BoundController.Get())
	{
		PC->OnControlledPawnReady.RemoveDynamic(this, &UJamGameHUDWidget::HandleControlledPawnReady);
		PC->OnCameraOverviewChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleCameraOverviewChanged);
		PC->OnPauseStateChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandlePauseStateChanged);
	}
	BoundController = nullptr;

	if (UJamCinematicSubsystem* CineSub = BoundCinematicSubsystem.Get())
	{
		CineSub->OnCinematicStateChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleCinematicStateChanged);
	}
	BoundCinematicSubsystem = nullptr;
}

void UJamGameHUDWidget::BindCharacter(AJamPuzzleCharacter* InCharacter)
{
	if (!InCharacter || BoundCharacter.Get() == InCharacter)
	{
		return;
	}

	UnbindCharacter();

	BoundCharacter = InCharacter;
	InCharacter->OnWallStairwellPromptStateChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleWallStairwellPromptStateChanged);
	InCharacter->OnWallStairwellTraversalChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleWallStairwellTraversalChanged);
	CachedStairwellState = InCharacter->GetWallStairwellPromptState();

	if (UManipulationComponent* Manip = InCharacter->GetManipulationComponent())
	{
		BoundManipComponent = Manip;
		Manip->OnSelectedPropertyChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleSelectedPropertyChanged);
		Manip->OnPreviewChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandlePreviewChanged);
		Manip->OnManipulationFeedback.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleManipulationFeedback);
		Manip->OnHeldBlockChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleHeldBlockChanged);
		Manip->OnManipulationLockChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleManipulationLockChanged);
		CachedPreviewState = Manip->GetCurrentPreviewState();
	}
}

void UJamGameHUDWidget::UnbindCharacter()
{
	if (UManipulationComponent* Manip = BoundManipComponent.Get())
	{
		Manip->OnSelectedPropertyChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleSelectedPropertyChanged);
		Manip->OnPreviewChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandlePreviewChanged);
		Manip->OnManipulationFeedback.RemoveDynamic(this, &UJamGameHUDWidget::HandleManipulationFeedback);
		Manip->OnHeldBlockChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleHeldBlockChanged);
		Manip->OnManipulationLockChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleManipulationLockChanged);
	}
	BoundManipComponent = nullptr;

	if (AJamPuzzleCharacter* Char = BoundCharacter.Get())
	{
		Char->OnWallStairwellPromptStateChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleWallStairwellPromptStateChanged);
		Char->OnWallStairwellTraversalChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleWallStairwellTraversalChanged);
	}
	BoundCharacter = nullptr;
	CachedStairwellState = FWallStairwellPromptState();
	CachedPreviewState = FManipulationPreviewState();
}

void UJamGameHUDWidget::RefreshRoomInfo()
{
	const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	if (!RunSub)
	{
		return;
	}

	if (Txt_RoomNumber)
	{
		Txt_RoomNumber->SetText(FText::FromString(FString::Printf(
			TEXT("ROOM %02d / %02d"),
			RunSub->GetCurrentRoomNumber(),
			RunSub->GetTotalRoomCount())));
	}

	if (Txt_RoomName)
	{
		FString RoomTitle = RunSub->GetCurrentRoomDisplayName().ToString();
		if (RoomTitle.IsEmpty())
		{
			const FName RoomId = RunSub->GetCurrentRoomId();
			RoomTitle = RoomId.IsNone() ? TEXT("CHAMBER") : RoomId.ToString();
		}
		Txt_RoomName->SetText(FText::FromString(RoomTitle.ToUpper()));
	}

	if (Txt_RoomObjective)
	{
		const FText ObjText = RunSub->GetCurrentRoomObjective();
		if (ObjText.IsEmpty())
		{
			Txt_RoomObjective->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Txt_RoomObjective->SetText(FText::FromString(FString::Printf(TEXT("Objective: %s"), *ObjText.ToString())));
			Txt_RoomObjective->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}
}

void UJamGameHUDWidget::RefreshGroupChips(bool bPulseAllChanged)
{
	const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	if (!RunSub)
	{
		return;
	}

	if (Chip_GroupX)
	{
		Chip_GroupX->SetGroupProperty(RunSub->GetGroupProperty(EPuzzleGroup::X), bPulseAllChanged);
	}
	if (Chip_GroupTriangle)
	{
		Chip_GroupTriangle->SetGroupProperty(RunSub->GetGroupProperty(EPuzzleGroup::Triangle), bPulseAllChanged);
	}
	if (Chip_GroupCircle)
	{
		Chip_GroupCircle->SetGroupProperty(RunSub->GetGroupProperty(EPuzzleGroup::Circle), bPulseAllChanged);
	}
}

void UJamGameHUDWidget::RefreshResourceDisplay()
{
	const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	if (!RunSub)
	{
		return;
	}

	const int32 Remaining = RunSub->GetManipulationPoints();
	const int32 Spent = RunSub->GetPointsSpentInCurrentRoom();

	if (Txt_PointsRemainingValue)
	{
		Txt_PointsRemainingValue->SetText(FText::FromString(FString::Printf(TEXT("%02d"), Remaining)));
		// Zero points alone receives subtle warning tint without implying room failure.
		const FLinearColor BalanceColor = (Remaining <= 0) ? WarningColor : PrimaryTextColor;
		Txt_PointsRemainingValue->SetColorAndOpacity(FSlateColor(BalanceColor));
	}

	if (Txt_PointsSpentRoom)
	{
		Txt_PointsSpentRoom->SetText(Remaining <= 0
			? FText::FromString(FString::Printf(TEXT("%02d SPENT  ·  OUT OF ENERGY ([R] RETRY)"), Spent))
			: FText::FromString(FString::Printf(TEXT("%02d SPENT THIS ROOM"), Spent)));
	}
}

void UJamGameHUDWidget::RefreshPropertySelector()
{
	const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	const UManipulationComponent* Manip = BoundManipComponent.Get();
	const uint8 AllowedMask = RunSub
		? RunSub->GetCurrentAllowedPropertiesMask()
		: (Manip ? Manip->GetAllowedPropertiesMask() : JamPuzzleUtils::AllPropertiesMask);
	const EPuzzleProperty Selected = Manip
		? Manip->GetSelectedProperty()
		: JamPuzzleUtils::GetFirstAllowedProperty(AllowedMask);

	const bool bRedUnlocked = JamPuzzleUtils::IsPropertyInMask(AllowedMask, EPuzzleProperty::Red);
	const bool bBlueUnlocked = JamPuzzleUtils::IsPropertyInMask(AllowedMask, EPuzzleProperty::Blue);
	const bool bGreenUnlocked = JamPuzzleUtils::IsPropertyInMask(AllowedMask, EPuzzleProperty::Green);

	if (Slot_Red)
	{
		Slot_Red->SetPropertyAvailable(bRedUnlocked);
		Slot_Red->SetSlotSelected(bRedUnlocked && Selected == EPuzzleProperty::Red, false);
	}
	if (Slot_Blue)
	{
		Slot_Blue->SetPropertyAvailable(bBlueUnlocked);
		Slot_Blue->SetSlotSelected(bBlueUnlocked && Selected == EPuzzleProperty::Blue, false);
	}
	if (Slot_Green)
	{
		Slot_Green->SetPropertyAvailable(bGreenUnlocked);
		Slot_Green->SetSlotSelected(bGreenUnlocked && Selected == EPuzzleProperty::Green, false);
	}
}

void UJamGameHUDWidget::RefreshPreviewPanel()
{
	if (!Border_PreviewOuter)
	{
		return;
	}

	const AJamPuzzlePlayerController* PC = BoundController.Get();
	const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	const UManipulationComponent* Manip = BoundManipComponent.Get();
	const bool bOverview = PC && PC->IsCameraOverviewActive();
	const bool bPlaying = !RunSub || RunSub->GetRoomLifecycleState() == ERoomLifecycleState::Playing;
	const bool bLocked = Manip && Manip->IsManipulationLocked();

	if (!Manip || !bPlaying || bOverview || bLocked)
	{
		Border_PreviewOuter->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	// Held Green indicator inside compact preview card if actively holding a block
	if (Manip->IsHoldingBlock())
	{
		const APropertyBlock* Held = Manip->GetHeldBlock();
		Border_PreviewOuter->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		if (Txt_PreviewTarget)
		{
			Txt_PreviewTarget->SetText(FText::FromString(FString::Printf(
				TEXT("HOLDING: %s%s"),
				Held ? *JamUIPresentationHelpers::GetGroupLabel(Held->GetGroup()) : TEXT("GREEN CUBE"),
				(Held && Held->IsPropertyLocked()) ? TEXT(" [LOCKED]") : TEXT(""))));
		}
		if (Txt_PreviewTransition)
		{
			Txt_PreviewTransition->SetText(FText::FromString(TEXT("MOVABLE")));
			Txt_PreviewTransition->SetColorAndOpacity(FSlateColor(GreenColor));
		}
		if (Txt_PreviewDetails)
		{
			Txt_PreviewDetails->SetText(FText::FromString(TEXT("[A/D] Stairs & Ledges  |  [W/S] Wall Stairs  |  [E] Drop")));
		}
		return;
	}

	if (!CachedPreviewState.bHasDirectTarget)
	{
		Border_PreviewOuter->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	Border_PreviewOuter->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (Txt_PreviewTarget)
	{
		if (CachedPreviewState.bIsTargetLocked)
		{
			Txt_PreviewTarget->SetText(FText::FromString(FString::Printf(
				TEXT("TARGET: %s  [BLOCK LOCKED: %s]"),
				*JamUIPresentationHelpers::GetGroupLabel(CachedPreviewState.TargetGroup),
				*JamUIPresentationHelpers::GetPropertyUpperName(CachedPreviewState.TargetEffectiveProperty))));
		}
		else
		{
			Txt_PreviewTarget->SetText(FText::FromString(FString::Printf(
				TEXT("TARGET: %s"),
				*JamUIPresentationHelpers::GetGroupLabel(CachedPreviewState.TargetGroup))));
		}
	}

	if (CachedPreviewState.bIsValidChange)
	{
		if (Txt_PreviewTransition)
		{
			FString TransitionStr = FString::Printf(
				TEXT("%s -> %s"),
				*JamUIPresentationHelpers::GetPropertyUpperName(CachedPreviewState.GroupProperty),
				*JamUIPresentationHelpers::GetPropertyUpperName(CachedPreviewState.PreviewProperty));
			if (CachedPreviewState.bIsTargetLocked && CachedPreviewState.TargetEffectiveProperty != CachedPreviewState.GroupProperty)
			{
				TransitionStr = FString::Printf(
					TEXT("GROUP %s -> %s  (Target Locked: %s)"),
					*JamUIPresentationHelpers::GetPropertyUpperName(CachedPreviewState.GroupProperty),
					*JamUIPresentationHelpers::GetPropertyUpperName(CachedPreviewState.PreviewProperty),
					*JamUIPresentationHelpers::GetPropertyUpperName(CachedPreviewState.TargetEffectiveProperty));
			}
			Txt_PreviewTransition->SetText(FText::FromString(TransitionStr));
			Txt_PreviewTransition->SetColorAndOpacity(FSlateColor(JamUIPresentationHelpers::ResolvePropertyColor(
				CachedPreviewState.PreviewProperty, NeutralColor, RedColor, BlueColor, GreenColor)));
		}

		if (Txt_PreviewDetails)
		{
			const int32 UnlockedCount = CachedPreviewState.UnlockedAffectedBlockCount;
			const int32 LockedCount = CachedPreviewState.LockedUnaffectedBlockCount;
			const int32 WillLockCount = CachedPreviewState.NewlyLockingBlockCount;

			TArray<FString> Parts;
			if (UnlockedCount == 0)
			{
				Parts.Add(TEXT("0 UNLOCKED BLOCKS AFFECTED (GROUP UPDATED)"));
			}
			else
			{
				Parts.Add(FString::Printf(TEXT("%d %s AFFECTED"), UnlockedCount, UnlockedCount == 1 ? TEXT("BLOCK") : TEXT("BLOCKS")));
			}

			if (LockedCount > 0)
			{
				Parts.Add(FString::Printf(TEXT("%d LOCKED UNAFFECTED"), LockedCount));
			}
			if (WillLockCount > 0)
			{
				Parts.Add(FString::Printf(TEXT("%d WILL LOCK"), WillLockCount));
			}

			const FString CostWord = (CachedPreviewState.PointCost == 1) ? TEXT("POINT") : TEXT("POINTS");
			if (RunSub)
			{
				const int32 AfterBalance = FMath::Max(0, RunSub->GetManipulationPoints() - CachedPreviewState.PointCost);
				Parts.Add(FString::Printf(TEXT("COST: %d %s  (After: %02d)  |  [LMB] Confirm"), CachedPreviewState.PointCost, *CostWord, AfterBalance));
			}
			else
			{
				Parts.Add(FString::Printf(TEXT("COST: %d %s  |  [LMB] Confirm"), CachedPreviewState.PointCost, *CostWord));
			}

			Txt_PreviewDetails->SetText(FText::FromString(FString::Join(Parts, TEXT("  |  "))));
		}
	}
	else
	{
		if (Txt_PreviewTransition)
		{
			FString StatusTag;
			if (CachedPreviewState.RejectionReason == EManipulationRejectionReason::SameProperty)
			{
				StatusTag = (CachedPreviewState.bIsTargetLocked && CachedPreviewState.TargetEffectiveProperty != CachedPreviewState.GroupProperty)
					? FString::Printf(TEXT("GROUP: %s  (TARGET LOCKED: %s)"),
						*JamUIPresentationHelpers::GetPropertyUpperName(CachedPreviewState.GroupProperty),
						*JamUIPresentationHelpers::GetPropertyUpperName(CachedPreviewState.TargetEffectiveProperty))
					: JamUIPresentationHelpers::GetPropertyUpperName(CachedPreviewState.GroupProperty);
			}
			else
			{
				StatusTag = TEXT("UNAVAILABLE");
			}
			Txt_PreviewTransition->SetText(FText::FromString(StatusTag));
			Txt_PreviewTransition->SetColorAndOpacity(FSlateColor(WarningColor));
		}

		if (Txt_PreviewDetails)
		{
			Txt_PreviewDetails->SetText(FText::FromString(
				JamUIPresentationHelpers::GetFriendlyRejectionMessage(
					CachedPreviewState.RejectionReason,
					RunSub ? RunSub->GetManipulationPoints() : -1)));
		}
	}
}

void UJamGameHUDWidget::RefreshContextualPromptAndWorldPos(bool bAllowLocationUpdate)
{
	if (!Prompt_WorldContextual)
	{
		return;
	}

	const AJamPuzzlePlayerController* PC = BoundController.Get();
	const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	const UManipulationComponent* Manip = BoundManipComponent.Get();
	const bool bOverview = PC && PC->IsCameraOverviewActive();
	const bool bPlaying = !RunSub || RunSub->GetRoomLifecycleState() == ERoomLifecycleState::Playing;

	if (!bPlaying || bOverview)
	{
		bHasActiveWorldPromptAnchor = false;
		Prompt_WorldContextual->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	// Priority 1: Wall Stairwell prompt / traversal state (available or locked)
	if (CachedStairwellState.bHasPrompt || CachedStairwellState.bIsTraversing)
	{
		FString KeyText;
		FString ActionText = CachedStairwellState.HintText;
		UTexture2D* KeyIcon = nullptr;
		const bool bHolding = Manip && Manip->IsHoldingBlock();

		if (CachedStairwellState.bIsTraversing)
		{
			KeyText = TEXT("");
			ActionText = bHolding ? TEXT("Carrying Cube Through Stairs...") : TEXT("Walking Wall Stairs...");
		}
		else if (!CachedStairwellState.bIsAvailable)
		{
			KeyText = TEXT("LOCK");
			ActionText = CachedStairwellState.HintText.IsEmpty() ? TEXT("Wall Stairs Locked (Requires Mechanism)") : CachedStairwellState.HintText;
			KeyIcon = PropertyLockIcon;
		}
		else if (ActionText.StartsWith(TEXT("[W]")))
		{
			KeyText = TEXT("W");
			ActionText = ActionText.Mid(3).TrimStart();
			if (bHolding)
			{
				ActionText += TEXT(" (+ Cube)");
			}
			KeyIcon = KeyPrompt_W;
		}
		else if (ActionText.StartsWith(TEXT("[S]")))
		{
			KeyText = TEXT("S");
			ActionText = ActionText.Mid(3).TrimStart();
			if (bHolding)
			{
				ActionText += TEXT(" (+ Cube)");
			}
			KeyIcon = KeyPrompt_S;
		}

		Prompt_WorldContextual->SetPromptContent(KeyText, ActionText, KeyIcon);
		bHasActiveWorldPromptAnchor = !CachedStairwellState.DoorwayWorldLocation.IsZero();
		ActiveWorldPromptAnchor = CachedStairwellState.DoorwayWorldLocation + FVector(0.0f, 0.0f, 95.0f);
		Prompt_WorldContextual->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		if (bAllowLocationUpdate)
		{
			UpdateProjectedPromptPosition();
		}
		return;
	}

	if (!Manip)
	{
		bHasActiveWorldPromptAnchor = false;
		Prompt_WorldContextual->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	// Priority 2: Holding a Green block
	if (APropertyBlock* Held = Manip->GetHeldBlock())
	{
		Prompt_WorldContextual->SetPromptContent(TEXT("E"), TEXT("Drop  |  [A/D] Stairs & Ledges"), KeyPrompt_E);
		bHasActiveWorldPromptAnchor = true;
		ActiveWorldPromptAnchor = Held->GetActorLocation() + FVector(0.0f, 0.0f, Held->GetBlockDimensions().Z * 0.5f + 50.0f);
		Prompt_WorldContextual->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		if (bAllowLocationUpdate)
		{
			UpdateProjectedPromptPosition();
		}
		return;
	}

	// Priority 3: Adjacent Green block (contact grab <= 25 cm) or laser-targeted Red block (destroy)
	if (!Manip->IsManipulationLocked())
	{
		if (const APropertyBlock* AdjGreen = Manip->GetAdjacentGrabbableBlock())
		{
			Prompt_WorldContextual->SetPromptContent(TEXT("E"), TEXT("Grab Cube"), KeyPrompt_E);
			bHasActiveWorldPromptAnchor = true;
			ActiveWorldPromptAnchor = AdjGreen->GetActorLocation() + FVector(0.0f, 0.0f, AdjGreen->GetBlockDimensions().Z * 0.5f + 50.0f);
			Prompt_WorldContextual->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			if (bAllowLocationUpdate)
			{
				UpdateProjectedPromptPosition();
			}
			return;
		}

		if (Manip->HasValidDirectTarget())
		{
			if (const APropertyBlock* Target = Manip->GetTargetBlock())
			{
				if (Target->GetCurrentProperty() == EPuzzleProperty::Red)
				{
					Prompt_WorldContextual->SetPromptContent(TEXT("E"), TEXT("Destroy"), KeyPrompt_E);
					bHasActiveWorldPromptAnchor = true;
					ActiveWorldPromptAnchor = Target->GetActorLocation() + FVector(0.0f, 0.0f, Target->GetBlockDimensions().Z * 0.5f + 50.0f);
					Prompt_WorldContextual->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
					if (bAllowLocationUpdate)
					{
						UpdateProjectedPromptPosition();
					}
					return;
				}
			}
		}
	}

	bHasActiveWorldPromptAnchor = false;
	Prompt_WorldContextual->SetVisibility(ESlateVisibility::Collapsed);
}

void UJamGameHUDWidget::RefreshTimedPlatesPanel()
{
	if (!Border_TimedPlatesOuter)
	{
		return;
	}

	const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	const ERoomLifecycleState Lifecycle = RunSub ? RunSub->GetRoomLifecycleState() : ERoomLifecycleState::Playing;
	if (Lifecycle != ERoomLifecycleState::Playing && Lifecycle != ERoomLifecycleState::Paused)
	{
		Border_TimedPlatesOuter->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	TArray<FString> ActiveTimerLines;
	for (const TWeakObjectPtr<APuzzlePressurePlate>& PlatePtr : ObservedPlates)
	{
		const APuzzlePressurePlate* Plate = PlatePtr.Get();
		if (!IsValid(Plate))
		{
			continue;
		}
		const FPressurePlateStateInfo Info = Plate->GetPlateStateInfo();
		if (Info.Mode == EPressurePlateMode::Timed && Info.bIsActive)
		{
			const FString PlateLabel = JamUIPresentationHelpers::GetFriendlyPlateLabel(Info.PlateId, Info.Mode);
			ActiveTimerLines.Add(FString::Printf(TEXT("%s: %.1fs / %.0fs"), *PlateLabel, Info.RemainingTime, Info.Duration));
		}
	}

	if (ActiveTimerLines.Num() == 0)
	{
		Border_TimedPlatesOuter->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	Border_TimedPlatesOuter->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (Txt_TimedPlatesTitle)
	{
		Txt_TimedPlatesTitle->SetText(FText::FromString(ActiveTimerLines.Num() > 1 ? TEXT("ACTIVE TIMERS") : TEXT("ACTIVE TIMER")));
	}
	if (Txt_TimedPlatesList)
	{
		Txt_TimedPlatesList->SetText(FText::FromString(FString::Join(ActiveTimerLines, TEXT("\n"))));
	}
}

void UJamGameHUDWidget::BindRoomMechanisms()
{
	UnbindRoomMechanisms();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<APuzzlePressurePlate> It(World); It; ++It)
	{
		APuzzlePressurePlate* Plate = *It;
		if (IsValid(Plate))
		{
			Plate->OnPlateStateChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandlePlateStateChanged);
			Plate->OnTimedPlateExpired.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleTimedPlateExpired);
			ObservedPlates.Add(Plate);
			LastPlateActiveStates.Add(Plate, Plate->IsPlateActive());
		}
	}

	for (TActorIterator<AMechanicalGateActor> It(World); It; ++It)
	{
		AMechanicalGateActor* Gate = *It;
		if (IsValid(Gate))
		{
			Gate->OnGateStateChanged.AddUniqueDynamic(this, &UJamGameHUDWidget::HandleGateStateChanged);
			ObservedGates.Add(Gate);
		}
	}
}

void UJamGameHUDWidget::UnbindRoomMechanisms()
{
	for (const TWeakObjectPtr<APuzzlePressurePlate>& PlatePtr : ObservedPlates)
	{
		if (APuzzlePressurePlate* Plate = PlatePtr.Get())
		{
			Plate->OnPlateStateChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandlePlateStateChanged);
			Plate->OnTimedPlateExpired.RemoveDynamic(this, &UJamGameHUDWidget::HandleTimedPlateExpired);
		}
	}
	ObservedPlates.Reset();
	LastPlateActiveStates.Reset();

	for (const TWeakObjectPtr<AMechanicalGateActor>& GatePtr : ObservedGates)
	{
		if (AMechanicalGateActor* Gate = GatePtr.Get())
		{
			Gate->OnGateStateChanged.RemoveDynamic(this, &UJamGameHUDWidget::HandleGateStateChanged);
		}
	}
	ObservedGates.Reset();
}

void UJamGameHUDWidget::UpdateProjectedPromptPosition()
{
	if (!Prompt_WorldContextual || !bHasActiveWorldPromptAnchor)
	{
		return;
	}

	APlayerController* PC = BoundController.Get() ? BoundController.Get() : GetOwningPlayer();
	if (!PC)
	{
		return;
	}

	FVector2D WidgetPos = FVector2D::ZeroVector;
	if (UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(PC, ActiveWorldPromptAnchor, WidgetPos, false))
	{
		const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(this);
		const float DPIScale = FMath::Max(0.1f, UWidgetLayoutLibrary::GetViewportScale(this));
		const FVector2D LogicalSize = ViewportSize / DPIScale;

		WidgetPos.X = FMath::Clamp(WidgetPos.X, 165.0f, FMath::Max(165.0f, LogicalSize.X - 165.0f));
		WidgetPos.Y = FMath::Clamp(WidgetPos.Y, 64.0f, FMath::Max(64.0f, LogicalSize.Y - 120.0f));

		if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Prompt_WorldContextual->Slot))
		{
			CanvasSlot->SetPosition(WidgetPos);
		}
	}
}

void UJamGameHUDWidget::RefreshModeAndModalOverlays()
{
	const bool bCinematicActive = UJamCinematicSubsystem::IsCinematicActiveForWorld(this);
	if (RootCanvas)
	{
		RootCanvas->SetVisibility(bCinematicActive ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
	if (bCinematicActive)
	{
		if (Border_ModalBackdrop) Border_ModalBackdrop->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const AJamPuzzlePlayerController* PC = BoundController.Get();
	const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	const bool bOverview = PC && PC->IsCameraOverviewActive();
	const ERoomLifecycleState Lifecycle = RunSub ? RunSub->GetRoomLifecycleState() : ERoomLifecycleState::Playing;
	const bool bPlaying = (Lifecycle == ERoomLifecycleState::Playing);
	const bool bTutorialActive = RunSub && RunSub->IsTutorialModalActive() && (TutorialModalWidget != nullptr);

	if (Border_OverviewOuter)
	{
		Border_OverviewOuter->SetVisibility((bPlaying && !bTutorialActive && bOverview) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (Border_SelectorOuter)
	{
		Border_SelectorOuter->SetVisibility((bPlaying && !bTutorialActive && !bOverview) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (Border_ShortcutsOuter)
	{
		Border_ShortcutsOuter->SetVisibility((bPlaying && !bTutorialActive) ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (!Border_ModalBackdrop)
	{
		return;
	}

	if (bTutorialActive)
	{
		if (TutorialModalWidget)
		{
			const FTutorialDefinition ActiveDef = RunSub->GetActiveTutorialDefinition();
			if (TutorialModalWidget->GetCurrentTutorialId() != ActiveDef.TutorialId && !ActiveDef.TutorialId.IsNone())
			{
				TutorialModalWidget->ShowTutorialDefinition(ActiveDef, false, false);
			}
			TutorialModalWidget->SetVisibility(ESlateVisibility::Visible);
		}
		Border_ModalBackdrop->SetVisibility(ESlateVisibility::Visible);
		if (PauseMenuWidget) PauseMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
		if (FailureScreenWidget) FailureScreenWidget->SetVisibility(ESlateVisibility::Collapsed);
		if (RoomCompleteScreenWidget) RoomCompleteScreenWidget->SetVisibility(ESlateVisibility::Collapsed);
		if (CampaignCompleteScreenWidget) CampaignCompleteScreenWidget->SetVisibility(ESlateVisibility::Collapsed);
		if (Border_ModalOuter) Border_ModalOuter->SetVisibility(ESlateVisibility::Collapsed);
		LastObservedLifecycle = Lifecycle;
		return;
	}

	if (TutorialModalWidget)
	{
		TutorialModalWidget->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (bPlaying || !RunSub)
	{
		Border_ModalBackdrop->SetVisibility(ESlateVisibility::Collapsed);
		if (PauseMenuWidget)
		{
			PauseMenuWidget->ResetToRootPage();
			PauseMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
		if (FailureScreenWidget) FailureScreenWidget->SetVisibility(ESlateVisibility::Collapsed);
		if (RoomCompleteScreenWidget) RoomCompleteScreenWidget->SetVisibility(ESlateVisibility::Collapsed);
		if (CampaignCompleteScreenWidget) CampaignCompleteScreenWidget->SetVisibility(ESlateVisibility::Collapsed);
		if (Border_ModalOuter) Border_ModalOuter->SetVisibility(ESlateVisibility::Collapsed);
		LastObservedLifecycle = Lifecycle;
		return;
	}

	// Preserve immediate room progression default without flashing a modal backdrop during synchronous OpenLevel.
	if (Lifecycle == ERoomLifecycleState::Completed && !RunSub->ShouldRequireConfirmationToAdvance())
	{
		Border_ModalBackdrop->SetVisibility(ESlateVisibility::Collapsed);
		LastObservedLifecycle = Lifecycle;
		return;
	}

	Border_ModalBackdrop->SetVisibility(ESlateVisibility::Visible);
	const bool bCanMainMenu = CanNavigateToMainMenu(RunSub);
	const bool bLifecycleChanged = (LastObservedLifecycle != Lifecycle);
	LastObservedLifecycle = Lifecycle;

	const bool bHasDedicatedScreens =
		(Lifecycle == ERoomLifecycleState::Paused && PauseMenuWidget != nullptr) ||
		(Lifecycle == ERoomLifecycleState::Failed && FailureScreenWidget != nullptr) ||
		(Lifecycle == ERoomLifecycleState::Completed && RoomCompleteScreenWidget != nullptr) ||
		(Lifecycle == ERoomLifecycleState::CampaignCompleted && CampaignCompleteScreenWidget != nullptr);

	if (bHasDedicatedScreens)
	{
		if (Border_ModalOuter) Border_ModalOuter->SetVisibility(ESlateVisibility::Collapsed);
		if (PauseMenuWidget) PauseMenuWidget->SetVisibility(Lifecycle == ERoomLifecycleState::Paused ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (FailureScreenWidget) FailureScreenWidget->SetVisibility(Lifecycle == ERoomLifecycleState::Failed ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (RoomCompleteScreenWidget) RoomCompleteScreenWidget->SetVisibility(Lifecycle == ERoomLifecycleState::Completed ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (CampaignCompleteScreenWidget) CampaignCompleteScreenWidget->SetVisibility(Lifecycle == ERoomLifecycleState::CampaignCompleted ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

		switch (Lifecycle)
		{
		case ERoomLifecycleState::Paused:
			if (bLifecycleChanged)
			{
				PauseMenuWidget->ResetToRootPage();
			}
			PauseMenuWidget->SetPauseData(
				RunSub->GetCurrentRoomNumber(),
				RunSub->GetTotalRoomCount(),
				RunSub->GetCurrentRoomDisplayName(),
				RunSub->GetManipulationPoints(),
				RunSub->GetPointsSpentInCurrentRoom(),
				bCanMainMenu);
			if (bLifecycleChanged)
			{
				PauseMenuWidget->FocusInitialButton();
			}
			break;
		case ERoomLifecycleState::Failed:
			FailureScreenWidget->SetFailureData(
				RunSub->GetLastFailureReason(),
				RunSub->GetLastFailureMessage(),
				RunSub->GetCurrentRoomNumber(),
				RunSub->GetTotalRoomCount(),
				RunSub->GetCurrentRoomDisplayName(),
				bCanMainMenu);
			if (bLifecycleChanged)
			{
				FailureScreenWidget->FocusInitialButton();
			}
			break;
		case ERoomLifecycleState::Completed:
		{
			int32 RewardPts = LastRoomCompletionReward;
			const TArray<FRoomCampaignEntry> Rooms = RunSub->GetCampaignRooms();
			const int32 RmIdx = RunSub->GetCurrentRoomIndex();
			if (RewardPts <= 0 && Rooms.IsValidIndex(RmIdx))
			{
				RewardPts = Rooms[RmIdx].CompletionRewardPoints;
			}
			RoomCompleteScreenWidget->SetRoomCompleteData(
				RunSub->GetCurrentRoomNumber(),
				RunSub->GetTotalRoomCount(),
				RunSub->GetCurrentRoomDisplayName(),
				RunSub->GetPointsSpentInCurrentRoom(),
				RunSub->GetManipulationPoints(),
				RewardPts,
				RunSub->ShouldRequireConfirmationToAdvance(),
				bCanMainMenu);
			if (bLifecycleChanged)
			{
				RoomCompleteScreenWidget->FocusInitialButton();
			}
			break;
		}
		case ERoomLifecycleState::CampaignCompleted:
			CampaignCompleteScreenWidget->SetCampaignCompleteData(
				RunSub->GetTotalRoomCount(),
				RunSub->GetManipulationPoints(),
				bCanMainMenu);
			if (bLifecycleChanged)
			{
				CampaignCompleteScreenWidget->FocusInitialButton();
			}
			break;
		default:
			break;
		}
		return;
	}

	if (Border_ModalOuter) Border_ModalOuter->SetVisibility(ESlateVisibility::Visible);
	if (PauseMenuWidget) PauseMenuWidget->SetVisibility(ESlateVisibility::Collapsed);
	if (FailureScreenWidget) FailureScreenWidget->SetVisibility(ESlateVisibility::Collapsed);
	if (RoomCompleteScreenWidget) RoomCompleteScreenWidget->SetVisibility(ESlateVisibility::Collapsed);
	if (CampaignCompleteScreenWidget) CampaignCompleteScreenWidget->SetVisibility(ESlateVisibility::Collapsed);

	if (Txt_ModalTitle)
	{
		switch (Lifecycle)
		{
		case ERoomLifecycleState::Paused:
			Txt_ModalTitle->SetText(FText::FromString(TEXT("PAUSED")));
			break;
		case ERoomLifecycleState::Failed:
			Txt_ModalTitle->SetText(FText::FromString(TEXT("CHAMBER FAILED")));
			break;
		case ERoomLifecycleState::Completed:
			Txt_ModalTitle->SetText(FText::FromString(TEXT("CHAMBER COMPLETE")));
			break;
		case ERoomLifecycleState::CampaignCompleted:
			Txt_ModalTitle->SetText(FText::FromString(TEXT("CAMPAIGN COMPLETE")));
			break;
		default:
			break;
		}
	}

	if (Txt_ModalSubtitle)
	{
		switch (Lifecycle)
		{
		case ERoomLifecycleState::Paused:
			Txt_ModalSubtitle->SetText(FText::FromString(FString::Printf(
				TEXT("Room %02d / %02d  —  %02d Points Remaining  (%02d Spent This Room)"),
				RunSub->GetCurrentRoomNumber(), RunSub->GetTotalRoomCount(),
				RunSub->GetManipulationPoints(), RunSub->GetPointsSpentInCurrentRoom())));
			break;
		case ERoomLifecycleState::Failed:
			Txt_ModalSubtitle->SetText(RunSub->GetLastFailureMessage());
			break;
		case ERoomLifecycleState::Completed:
			Txt_ModalSubtitle->SetText(FText::FromString(FString::Printf(
				TEXT("Remaining Points: %02d"),
				RunSub->GetManipulationPoints())));
			break;
		case ERoomLifecycleState::CampaignCompleted:
			Txt_ModalSubtitle->SetText(FText::FromString(FString::Printf(
				TEXT("Cleared all %d rooms with %02d manipulation points remaining."),
				RunSub->GetTotalRoomCount(), RunSub->GetManipulationPoints())));
			break;
		default:
			break;
		}
	}

	if (Btn_ModalResume)
	{
		Btn_ModalResume->SetVisibility(RunSub->IsPaused() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Btn_ModalContinue)
	{
		const bool bShowContinue = (Lifecycle == ERoomLifecycleState::Completed) && RunSub->ShouldRequireConfirmationToAdvance();
		Btn_ModalContinue->SetVisibility(bShowContinue ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Btn_ModalRetry)
	{
		const bool bShowRetry = (Lifecycle == ERoomLifecycleState::Paused || Lifecycle == ERoomLifecycleState::Failed || Lifecycle == ERoomLifecycleState::CampaignCompleted);
		Btn_ModalRetry->SetVisibility(bShowRetry ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Btn_ModalReplay)
	{
		Btn_ModalReplay->SetVisibility((Lifecycle == ERoomLifecycleState::CampaignCompleted) ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Btn_ModalMainMenu)
	{
		Btn_ModalMainMenu->SetVisibility(RunSub->HasMainMenuMap() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UJamGameHUDWidget::ShowTransientFeedback(const FString& Message, const FLinearColor& TintColor, bool bIsError)
{
	if (!Border_FeedbackOuter || !Txt_FeedbackBanner || Message.IsEmpty())
	{
		return;
	}

	Txt_FeedbackBanner->SetText(FText::FromString(Message));
	Txt_FeedbackBanner->SetColorAndOpacity(FSlateColor(TintColor));
	Border_FeedbackOuter->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (bIsError && SFX_ActionRejected)
	{
		JamUIPresentationHelpers::PlayWidgetUISound(this, SFX_ActionRejected, TEXT("ActionRejected"));
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FeedbackClearTimer);
		if (FeedbackAnimationDuration > 0.0f)
		{
			World->GetTimerManager().SetTimer(
				FeedbackClearTimer,
				this,
				&UJamGameHUDWidget::ClearTransientFeedback,
				FeedbackAnimationDuration,
				false);
		}
	}
}

void UJamGameHUDWidget::ClearTransientFeedback()
{
	if (Border_FeedbackOuter)
	{
		Border_FeedbackOuter->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UJamGameHUDWidget::ClearPointDeltaBadge()
{
	if (Txt_PointDelta)
	{
		Txt_PointDelta->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UJamGameHUDWidget::HandleControlledPawnReady(AJamPuzzleCharacter* InCharacter)
{
	BindCharacter(InCharacter);
	RefreshAllFromAuthoritativeState();
}

void UJamGameHUDWidget::HandleCameraOverviewChanged(bool bInOverviewMode)
{
	RefreshModeAndModalOverlays();
	RefreshPreviewPanel();
	RefreshContextualPromptAndWorldPos();

	if (!bInOverviewMode)
	{
		RefreshAllFromAuthoritativeState();
	}
}

void UJamGameHUDWidget::HandleGroupPropertyChanged(EPuzzleGroup Group, EPuzzleProperty OldProperty, EPuzzleProperty NewProperty)
{
	const bool bPlayPulse = (OldProperty != NewProperty);
	switch (Group)
	{
	case EPuzzleGroup::X:
		if (Chip_GroupX) Chip_GroupX->SetGroupProperty(NewProperty, bPlayPulse);
		break;
	case EPuzzleGroup::Triangle:
		if (Chip_GroupTriangle) Chip_GroupTriangle->SetGroupProperty(NewProperty, bPlayPulse);
		break;
	case EPuzzleGroup::Circle:
		if (Chip_GroupCircle) Chip_GroupCircle->SetGroupProperty(NewProperty, bPlayPulse);
		break;
	}
}

void UJamGameHUDWidget::HandleManipulationPointsChanged(int32 OldBalance, int32 NewBalance)
{
	if (NewBalance > OldBalance)
	{
		LastRoomCompletionReward = NewBalance - OldBalance;
	}
	RefreshResourceDisplay();
}

void UJamGameHUDWidget::HandleRoomPointsSpentChanged(int32 OldSpentInRoom, int32 NewSpentInRoom)
{
	RefreshResourceDisplay();
}

void UJamGameHUDWidget::HandleManipulationCommitted(const FManipulationCommittedInfo& CommittedInfo)
{
	RefreshResourceDisplay();

	// Spending deduction feedback ONLY on actual committed transactions (never retry/entry/rewards)
	if (CommittedInfo.PointsSpent > 0 && Txt_PointDelta)
	{
		Txt_PointDelta->SetText(FText::FromString(FString::Printf(TEXT("-%d"), CommittedInfo.PointsSpent)));
		Txt_PointDelta->SetColorAndOpacity(FSlateColor(WarningColor));
		Txt_PointDelta->SetVisibility(ESlateVisibility::HitTestInvisible);
		PointsPulseRemaining = FMath::Min(0.45f, PointDeductionDuration);

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(PointDeltaClearTimer);
			if (PointDeductionDuration > 0.0f)
			{
				World->GetTimerManager().SetTimer(
					PointDeltaClearTimer,
					this,
					&UJamGameHUDWidget::ClearPointDeltaBadge,
					PointDeductionDuration,
					false);
			}
		}
	}

	TArray<FString> SummaryParts;
	if (CommittedInfo.UnlockedAffectedBlockCount == 0)
	{
		SummaryParts.Add(FString::Printf(
			TEXT("%s -> %s  |  0 unlocked blocks changed (group updated)."),
			*JamUIPresentationHelpers::GetGroupLabel(CommittedInfo.Group),
			*JamUIPresentationHelpers::GetPropertyUpperName(CommittedInfo.NewProperty)));
	}
	else
	{
		const FString BlockWord = (CommittedInfo.UnlockedAffectedBlockCount == 1) ? TEXT("block") : TEXT("blocks");
		SummaryParts.Add(FString::Printf(
			TEXT("%s -> %s  |  %d %s changed."),
			*JamUIPresentationHelpers::GetGroupLabel(CommittedInfo.Group),
			*JamUIPresentationHelpers::GetPropertyUpperName(CommittedInfo.NewProperty),
			CommittedInfo.UnlockedAffectedBlockCount,
			*BlockWord));
	}

	if (CommittedInfo.LockedUnaffectedBlockCount > 0)
	{
		SummaryParts.Add(FString::Printf(TEXT("%d locked unaffected."), CommittedInfo.LockedUnaffectedBlockCount));
	}
	if (CommittedInfo.NewlyLockedBlockCount > 0)
	{
		SummaryParts.Add(FString::Printf(TEXT("%d PERMANENTLY LOCKED!"), CommittedInfo.NewlyLockedBlockCount));
	}

	ShowTransientFeedback(FString::Join(SummaryParts, TEXT("  ")), ConfirmationColor, false);

	USoundBase* ChosenConfirmSfx = SFX_ConfirmManipulation.Get();
	switch (CommittedInfo.NewProperty)
	{
	case EPuzzleProperty::Red:
		if (SFX_ConfirmRed) ChosenConfirmSfx = SFX_ConfirmRed.Get();
		break;
	case EPuzzleProperty::Blue:
		if (SFX_ConfirmBlue) ChosenConfirmSfx = SFX_ConfirmBlue.Get();
		break;
	case EPuzzleProperty::Green:
		if (SFX_ConfirmGreen) ChosenConfirmSfx = SFX_ConfirmGreen.Get();
		break;
	default:
		break;
	}

	if (ChosenConfirmSfx)
	{
		JamUIPresentationHelpers::PlayWidgetUISound(this, ChosenConfirmSfx, TEXT("ConfirmManipulation"));
	}
}

void UJamGameHUDWidget::HandleAllowedPropertiesChanged(uint8 NewAllowedPropertiesMask)
{
	const uint8 NewlyUnlockedBits = NewAllowedPropertiesMask & ~LastKnownAllowedPropertiesMask;
	LastKnownAllowedPropertiesMask = NewAllowedPropertiesMask;

	RefreshPropertySelector();

	const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	const bool bCanNotify = !bSuppressUnlockNotification && RunSub && RunSub->GetRoomLifecycleState() == ERoomLifecycleState::Playing;
	if (bCanNotify && NewlyUnlockedBits != 0)
	{
		TArray<FString> UnlockedNames;
		if ((NewlyUnlockedBits & static_cast<uint8>(EPuzzlePropertyMask::Red)) != 0) UnlockedNames.Add(TEXT("[1] RED (Destructible)"));
		if ((NewlyUnlockedBits & static_cast<uint8>(EPuzzlePropertyMask::Blue)) != 0) UnlockedNames.Add(TEXT("[2] BLUE (Standable)"));
		if ((NewlyUnlockedBits & static_cast<uint8>(EPuzzlePropertyMask::Green)) != 0) UnlockedNames.Add(TEXT("[3] GREEN (Movable)"));

		if (UnlockedNames.Num() > 0)
		{
			ShowTransientFeedback(FString::Printf(TEXT("PROPERTY UNLOCKED: %s"), *FString::Join(UnlockedNames, TEXT(", "))), ConfirmationColor, false);
			if (SFX_PropertyUnlock)
			{
				JamUIPresentationHelpers::PlayWidgetUISound(this, SFX_PropertyUnlock, TEXT("PropertyUnlock"));
			}
		}
	}
}

void UJamGameHUDWidget::HandleBlockPropertyLocked(FName BlockId, EPuzzleGroup Group, EPuzzleProperty LockedProperty)
{
	RefreshPreviewPanel();
	// The locking instance owns the world chime. Do not echo it from the HUD.
}

void UJamGameHUDWidget::HandleTutorialDefinitionPresented(const FTutorialDefinition& Definition, bool bIsReplay)
{
	if (TutorialModalWidget && BoundRunSubsystem.IsValid() && BoundRunSubsystem->IsTutorialModalActive())
	{
		TutorialModalWidget->ShowTutorialDefinition(Definition, bIsReplay, true);
		RefreshModeAndModalOverlays();
		RefreshPreviewPanel();
		RefreshContextualPromptAndWorldPos();
	}
}

void UJamGameHUDWidget::HandleTutorialDismissed(FName TutorialId, bool bWasReplay)
{
	if (TutorialModalWidget)
	{
		TutorialModalWidget->ClearDisplayedMedia();
	}
	RefreshModeAndModalOverlays();
	RefreshPreviewPanel();
	RefreshContextualPromptAndWorldPos();

	if (bWasReplay && PauseMenuWidget && BoundRunSubsystem.IsValid() && BoundRunSubsystem->IsPaused())
	{
		PauseMenuWidget->ShowTutorialLibraryScreen(true);
	}
}

void UJamGameHUDWidget::HandleTutorialReplayAvailabilityChanged(FName TutorialId)
{
	if (PauseMenuWidget)
	{
		PauseMenuWidget->RefreshTutorialAvailability();
	}
}

void UJamGameHUDWidget::HandleTutorialModalDismissRequested()
{
	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		RunSub->DismissActiveTutorial();
	}
}

void UJamGameHUDWidget::HandlePlateStateChanged(APuzzlePressurePlate* Plate, const FPressurePlateStateInfo& StateInfo)
{
	if (!IsValid(Plate))
	{
		return;
	}

	const ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld());
	const bool bIsRestoring = RoomMgr && RoomMgr->IsRestoringSnapshot();
	const bool bWasActive = LastPlateActiveStates.FindRef(Plate);
	LastPlateActiveStates.Add(Plate, StateInfo.bIsActive);

	if (!bIsRestoring && !bSuppressUnlockNotification)
	{
		if (StateInfo.Mode == EPressurePlateMode::Latch && StateInfo.bIsActive && !bWasActive)
		{
			ShowTransientFeedback(TEXT("LATCH PLATE ACTIVATED — Remains ON after leaving plate."), ConfirmationColor, false);
		}
	}

	RefreshTimedPlatesPanel();
}

void UJamGameHUDWidget::HandleTimedPlateExpired(APuzzlePressurePlate* Plate)
{
	const ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld());
	if (!RoomMgr || !RoomMgr->IsRestoringSnapshot())
	{
		ShowTransientFeedback(TEXT("TIMED PLATE EXPIRED — Remove block to rearm."), WarningColor, false);
	}
	RefreshTimedPlatesPanel();
}

void UJamGameHUDWidget::HandleGateStateChanged(AMechanicalGateActor* Gate, EMechanismGateState NewGateState)
{
	const ARoomManager* RoomMgr = ARoomManager::FindForWorld(GetWorld());
	if (RoomMgr && RoomMgr->IsRestoringSnapshot())
	{
		return;
	}

	if (NewGateState == EMechanismGateState::ClosingBlocked)
	{
		ShowTransientFeedback(TEXT("GATE BLOCKED — Clear doorway so gate can close."), WarningColor, false);
	}
}

void UJamGameHUDWidget::HandleRoomEntered(int32 RoomIndex, int32 RoomNumber, int32 TotalRooms, const FText& RoomDisplayName, int32 RemainingPoints)
{
	LastRoomCompletionReward = 0;
	bSuppressUnlockNotification = true;
	if (const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		LastKnownAllowedPropertiesMask = RunSub->GetCurrentAllowedPropertiesMask();
	}
	ClearTransientFeedback();
	ClearPointDeltaBadge();
	PointsPulseRemaining = 0.0f;
	BindRoomMechanisms();
	RefreshAllFromAuthoritativeState();
	bSuppressUnlockNotification = false;
}

void UJamGameHUDWidget::HandleRoomRetried(int32 RoomIndex, int32 RoomNumber, int32 RemainingPoints)
{
	LastRoomCompletionReward = 0;
	bSuppressUnlockNotification = true;
	if (const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		LastKnownAllowedPropertiesMask = RunSub->GetCurrentAllowedPropertiesMask();
	}
	// In-place retry restores snapshot state cleanly without firing spending animations or audio.
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FeedbackClearTimer);
		World->GetTimerManager().ClearTimer(PointDeltaClearTimer);
	}
	ClearTransientFeedback();
	ClearPointDeltaBadge();
	PointsPulseRemaining = 0.0f;
	BindRoomMechanisms();

	if (AJamPuzzleCharacter* Char = BoundCharacter.Get())
	{
		CachedStairwellState = Char->GetWallStairwellPromptState();
	}
	if (UManipulationComponent* Manip = BoundManipComponent.Get())
	{
		CachedPreviewState = Manip->GetCurrentPreviewState();
	}

	RefreshAllFromAuthoritativeState();
	bSuppressUnlockNotification = false;
}

void UJamGameHUDWidget::HandleRoomLifecycleStateChanged(ERoomLifecycleState NewState)
{
	if (NewState != ERoomLifecycleState::Playing)
	{
		ClearTransientFeedback();
	}
	RefreshModeAndModalOverlays();
	RefreshPreviewPanel();
	RefreshContextualPromptAndWorldPos();
	RefreshTimedPlatesPanel();
}

void UJamGameHUDWidget::HandlePauseStateChanged(bool bIsPaused)
{
	RefreshModeAndModalOverlays();
	RefreshPreviewPanel();
	RefreshContextualPromptAndWorldPos();
	RefreshTimedPlatesPanel();
}

void UJamGameHUDWidget::HandleRoomFailureOccurred(ERoomFailureReason FailureReason, const FText& FailureMessage, int32 RoomIndex)
{
	ClearTransientFeedback();
	RefreshModeAndModalOverlays();

	if (SFX_RoomFail)
	{
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
		{
			AudioSub->Play2DSound(this, SFX_RoomFail, TEXT("RoomFail"), 1.0f, 1.0f, false);
		}
		else
		{
			JamUIPresentationHelpers::PlayWidgetUISound(this, SFX_RoomFail, TEXT("RoomFail"));
		}
	}
}

void UJamGameHUDWidget::HandleRoomCompleted(int32 RoomIndex, int32 RoomNumber, FName NextMapName, int32 RemainingPoints)
{
	ClearTransientFeedback();
	RefreshModeAndModalOverlays();

	// Final room immediately emits OnCampaignCompleted right after OnRoomCompleted; avoid duplicate fanfare.
	if (!NextMapName.IsNone() && SFX_RoomClear)
	{
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
		{
			AudioSub->Play2DSound(this, SFX_RoomClear, TEXT("RoomClear"), 1.0f, 1.0f, true);
		}
		else
		{
			JamUIPresentationHelpers::PlayWidgetUISound(this, SFX_RoomClear, TEXT("RoomClear"));
		}
	}
}

void UJamGameHUDWidget::HandleCampaignCompleted(int32 CompletedRoomCount, int32 FinalRemainingPoints)
{
	ClearTransientFeedback();
	RefreshModeAndModalOverlays();

	if (USoundBase* CampaignSfx = SFX_CampaignClear ? SFX_CampaignClear.Get() : SFX_RoomClear.Get())
	{
		if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
		{
			AudioSub->Play2DSound(this, CampaignSfx, TEXT("CampaignClear"), 1.0f, 1.0f, false);
		}
		else
		{
			JamUIPresentationHelpers::PlayWidgetUISound(this, CampaignSfx, TEXT("CampaignClear"));
		}
	}
}

void UJamGameHUDWidget::HandleTutorialMessageRequested(FName MessageId, const FText& MessageText, float DisplayDurationSeconds)
{
	if (Banner_TutorialHint)
	{
		Banner_TutorialHint->ShowTutorial(MessageId, MessageText, DisplayDurationSeconds);
	}
}

void UJamGameHUDWidget::HandleTutorialMessageCleared(FName MessageId)
{
	if (Banner_TutorialHint)
	{
		Banner_TutorialHint->ClearTutorial(MessageId);
	}
}

void UJamGameHUDWidget::HandleSelectedPropertyChanged(EPuzzleProperty NewProperty)
{
	const UJamRunSubsystem* RunSub = BoundRunSubsystem.Get();
	const UManipulationComponent* Manip = BoundManipComponent.Get();
	const uint8 AllowedMask = RunSub
		? RunSub->GetCurrentAllowedPropertiesMask()
		: (Manip ? Manip->GetAllowedPropertiesMask() : JamPuzzleUtils::AllPropertiesMask);

	if (Slot_Red)
	{
		const bool bAllowed = JamPuzzleUtils::IsPropertyInMask(AllowedMask, EPuzzleProperty::Red);
		Slot_Red->SetPropertyAvailable(bAllowed);
		Slot_Red->SetSlotSelected(bAllowed && NewProperty == EPuzzleProperty::Red, bAllowed && NewProperty == EPuzzleProperty::Red);
	}
	if (Slot_Blue)
	{
		const bool bAllowed = JamPuzzleUtils::IsPropertyInMask(AllowedMask, EPuzzleProperty::Blue);
		Slot_Blue->SetPropertyAvailable(bAllowed);
		Slot_Blue->SetSlotSelected(bAllowed && NewProperty == EPuzzleProperty::Blue, bAllowed && NewProperty == EPuzzleProperty::Blue);
	}
	if (Slot_Green)
	{
		const bool bAllowed = JamPuzzleUtils::IsPropertyInMask(AllowedMask, EPuzzleProperty::Green);
		Slot_Green->SetPropertyAvailable(bAllowed);
		Slot_Green->SetSlotSelected(bAllowed && NewProperty == EPuzzleProperty::Green, bAllowed && NewProperty == EPuzzleProperty::Green);
	}
}

void UJamGameHUDWidget::HandlePreviewChanged(const FManipulationPreviewState& PreviewState)
{
	CachedPreviewState = PreviewState;
	RefreshPreviewPanel();
	RefreshContextualPromptAndWorldPos();
}

void UJamGameHUDWidget::HandleManipulationFeedback(bool bSucceeded, EManipulationRejectionReason RejectionReason, const FString& FeedbackMessage)
{
	// Committed group changes already show structured confirmation via HandleManipulationCommitted.
	// Dedicated 3D gameplay SFX (Grab, Release, Destroy) are emitted by gameplay actors directly,
	// so SFX_InteractPrompt is not duplicated alongside them.
	if (!bSucceeded)
	{
		const FString DisplayMsg = (RejectionReason == EManipulationRejectionReason::InvalidForAction && !FeedbackMessage.IsEmpty())
			? FeedbackMessage
			: JamUIPresentationHelpers::GetFriendlyRejectionMessage(RejectionReason);
		if (DisplayMsg.Equals(TEXT("Game Paused"), ESearchCase::IgnoreCase)
			&& ((BoundRunSubsystem.IsValid() && BoundRunSubsystem->IsTutorialModalActive())
				|| (BoundController.IsValid() && BoundController->IsGamePausedState())))
		{
			return;
		}
		if (RejectionReason == EManipulationRejectionReason::InsufficientPoints && SFX_ActionRejected)
		{
			if (UJamAudioSubsystem* Audio = UJamAudioSubsystem::Get(this))
			{
				Audio->Play2DSound(this, SFX_ActionRejected, TEXT("InsufficientEnergy"), 0.9f, 0.68f);
				ShowTransientFeedback(DisplayMsg, WarningColor, false);
				return;
			}
		}
		ShowTransientFeedback(DisplayMsg, WarningColor, true);
	}
	else if (!FeedbackMessage.IsEmpty() && !FeedbackMessage.Contains(TEXT("->")))
	{
		ShowTransientFeedback(FeedbackMessage, ConfirmationColor, false);
	}
}

void UJamGameHUDWidget::HandleHeldBlockChanged(APropertyBlock* NewHeldBlock)
{
	RefreshPreviewPanel();
	RefreshContextualPromptAndWorldPos();
}

void UJamGameHUDWidget::HandleManipulationLockChanged(bool bLocked)
{
	if (!bLocked && Txt_FeedbackBanner && Txt_FeedbackBanner->GetText().ToString().Equals(TEXT("Game Paused"), ESearchCase::IgnoreCase))
	{
		ClearTransientFeedback();
	}
	RefreshPreviewPanel();
	RefreshContextualPromptAndWorldPos();
}

void UJamGameHUDWidget::HandleWallStairwellPromptStateChanged(const FWallStairwellPromptState& PromptState)
{
	CachedStairwellState = PromptState;
	RefreshContextualPromptAndWorldPos();
}

void UJamGameHUDWidget::HandleWallStairwellTraversalChanged(bool bIsTraversing)
{
	if (AJamPuzzleCharacter* Char = BoundCharacter.Get())
	{
		CachedStairwellState = Char->GetWallStairwellPromptState();
	}
	RefreshPreviewPanel();
	RefreshContextualPromptAndWorldPos();
}

void UJamGameHUDWidget::HandleModalResumeClicked()
{
	if (AJamPuzzlePlayerController* PC = BoundController.Get())
	{
		PC->RequestResumeGame();
	}
	else if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		RunSub->RequestResume();
	}
}

void UJamGameHUDWidget::HandleModalContinueClicked()
{
	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		RunSub->AdvanceFromCompletedRoom();
	}
}

void UJamGameHUDWidget::HandleModalRetryClicked()
{
	if (AJamPuzzlePlayerController* PC = BoundController.Get())
	{
		PC->RequestRetryRoom();
	}
	else if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		RunSub->RequestRetryCurrentRoom();
	}
}

void UJamGameHUDWidget::HandleModalPreviousRoomClicked()
{
	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		RunSub->RequestReturnToPreviousRoom();
	}
}

void UJamGameHUDWidget::HandleModalReplayClicked()
{
	if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		if (Pres->StartNewJourney(false, true))
		{
			return;
		}
	}
	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		RunSub->ReplayCampaign();
	}
}

bool UJamGameHUDWidget::CanNavigateToMainMenu(const UJamRunSubsystem* RunSub) const
{
	if (!RunSub)
	{
		return false;
	}
	if (RunSub->HasMainMenuMap())
	{
		return true;
	}
	if (!FallbackMainMenuMapName.IsNone())
	{
		const FString MapPkg = FString::Printf(TEXT("/Game/Maps/%s"), *FallbackMainMenuMapName.ToString());
		return FPackageName::DoesPackageExist(MapPkg);
	}
	return false;
}

void UJamGameHUDWidget::HandleModalMainMenuClicked()
{
	if (UJamRunSubsystem* RunSub = BoundRunSubsystem.Get())
	{
		if (!RunSub->HasMainMenuMap() && !FallbackMainMenuMapName.IsNone())
		{
			const FString MapPkg = FString::Printf(TEXT("/Game/Maps/%s"), *FallbackMainMenuMapName.ToString());
			if (FPackageName::DoesPackageExist(MapPkg))
			{
				RunSub->SetMainMenuMapName(FallbackMainMenuMapName);
			}
		}
		RunSub->ReturnToMainMenu();
	}
}

void UJamGameHUDWidget::HandleCinematicStateChanged(bool bIsActive, EJamCinematicKind Kind, int32 ChapterIndex)
{
	if (bIsActive)
	{
		ClearTransientFeedback();
	}
	RefreshAllFromAuthoritativeState();
}
