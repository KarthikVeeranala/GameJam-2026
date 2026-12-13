#include "UI/JamPauseMenuWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "UI/JamControlsScreenWidget.h"
#include "UI/JamTutorialLibraryWidget.h"
#include "UI/JamUIPresentationHelpers.h"

UJamPauseMenuWidget::UJamPauseMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UJamPauseMenuWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamPauseMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Resume)
	{
		Btn_Resume->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleResumeClicked);
		Btn_Resume->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
	}
	if (Btn_RetryRoom)
	{
		Btn_RetryRoom->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleRetryClicked);
		Btn_RetryRoom->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
	}
	if (!Btn_PreviousRoom && Btn_RetryRoom)
	{
		JamUIPresentationHelpers::InsertSiblingButtonAfter(
			this,
			Btn_RetryRoom,
			Btn_PreviousRoom,
			Txt_PreviousRoomLabel,
			TEXT("Btn_PreviousRoom"),
			TEXT("Txt_PreviousRoomLabel"),
			FText::FromString(TEXT("PLAY PREVIOUS CHAMBER")),
			HeadingFont,
			PrimaryTextColor,
			ButtonDefaultBrushAsset,
			ButtonHoverBrushAsset,
			ButtonPressedBrushAsset,
			CustomButtonTexture,
			ButtonNineSliceMargin);
	}
	if (Btn_PreviousRoom)
	{
		Btn_PreviousRoom->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandlePreviousRoomClicked);
		Btn_PreviousRoom->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
	}
	if (Btn_Controls)
	{
		Btn_Controls->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleControlsClicked);
		Btn_Controls->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
	}
	if (Btn_Tutorials)
	{
		Btn_Tutorials->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleTutorialsClicked);
		Btn_Tutorials->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
	}
	if (Btn_ReturnMainMenu)
	{
		Btn_ReturnMainMenu->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleReturnMainMenuClicked);
		Btn_ReturnMainMenu->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
	}
	if (Btn_ConfirmAbandonYes)
	{
		Btn_ConfirmAbandonYes->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleConfirmAbandonYesClicked);
		Btn_ConfirmAbandonYes->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
	}
	if (Btn_ConfirmAbandonCancel)
	{
		Btn_ConfirmAbandonCancel->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleConfirmAbandonCancelClicked);
		Btn_ConfirmAbandonCancel->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
	}
	if (ControlsScreenHost)
	{
		ControlsScreenHost->OnControlsClosed.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleControlsClosed);
	}
	if (TutorialLibraryHost)
	{
		TutorialLibraryHost->OnLibraryClosed.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleTutorialLibraryClosed);
		TutorialLibraryHost->OnTutorialReplayRequested.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleTutorialReplaySelected);
	}

	ApplyPresentationDefaults();
	ResetToRootPage();
}

void UJamPauseMenuWidget::NativeDestruct()
{
	if (ControlsScreenHost)
	{
		ControlsScreenHost->OnControlsClosed.RemoveDynamic(this, &UJamPauseMenuWidget::HandleControlsClosed);
	}
	if (TutorialLibraryHost)
	{
		TutorialLibraryHost->OnLibraryClosed.RemoveDynamic(this, &UJamPauseMenuWidget::HandleTutorialLibraryClosed);
		TutorialLibraryHost->OnTutorialReplayRequested.RemoveDynamic(this, &UJamPauseMenuWidget::HandleTutorialReplaySelected);
	}
	Super::NativeDestruct();
}

FReply UJamPauseMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && !InKeyEvent.IsRepeat())
	{
		if (IsControlsSubScreenOpen())
		{
			ShowControlsSubScreen(false);
			return FReply::Handled();
		}
		if (IsTutorialLibraryOpen())
		{
			ShowTutorialLibraryScreen(false);
			return FReply::Handled();
		}
		if (IsConfirmAbandonOpen())
		{
			ShowConfirmAbandonDialog(false);
			return FReply::Handled();
		}
		HandleResumeClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UJamPauseMenuWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_PauseOuter, Border_PauseInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomPanelTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, ContentPadding);

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PauseHeading, HeadingFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PauseSummary, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_ConfirmAbandonPrompt, BodyFont, DangerTextColor, true);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Resume, Txt_ResumeLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_RetryRoom, Txt_RetryLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_PreviousRoom, Txt_PreviousRoomLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Controls, Txt_ControlsLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Tutorials, Txt_TutorialsLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_ReturnMainMenu, Txt_MainMenuLabel, HeadingFont, PrimaryTextColor,
		DangerButtonBrushAsset ? DangerButtonBrushAsset.Get() : ButtonDefaultBrushAsset.Get(),
		ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_ConfirmAbandonYes, Txt_ConfirmYesLabel, HeadingFont, DangerTextColor,
		DangerButtonBrushAsset ? DangerButtonBrushAsset.Get() : ButtonDefaultBrushAsset.Get(),
		ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_ConfirmAbandonCancel, Txt_ConfirmCancelLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	if (ControlsScreenHost)
	{
		ControlsScreenHost->PanelOuterBrushAsset = PanelOuterBrushAsset;
		ControlsScreenHost->PanelInnerBrushAsset = PanelInnerBrushAsset;
		ControlsScreenHost->ButtonDefaultBrushAsset = ButtonDefaultBrushAsset;
		ControlsScreenHost->ButtonHoverBrushAsset = ButtonHoverBrushAsset;
		ControlsScreenHost->ButtonPressedBrushAsset = ButtonPressedBrushAsset;
		ControlsScreenHost->CustomBackgroundTexture = CustomPanelTexture;
		ControlsScreenHost->CustomButtonTexture = CustomButtonTexture;
		ControlsScreenHost->UIClickSound = UIClickSound;
		ControlsScreenHost->ApplyPresentationDefaults();
	}

	if (TutorialLibraryHost)
	{
		TutorialLibraryHost->PanelOuterBrushAsset = PanelOuterBrushAsset;
		TutorialLibraryHost->PanelInnerBrushAsset = PanelInnerBrushAsset;
		TutorialLibraryHost->ButtonDefaultBrushAsset = ButtonDefaultBrushAsset;
		TutorialLibraryHost->ButtonHoverBrushAsset = ButtonHoverBrushAsset;
		TutorialLibraryHost->ButtonPressedBrushAsset = ButtonPressedBrushAsset;
		TutorialLibraryHost->CustomBackgroundTexture = CustomPanelTexture;
		TutorialLibraryHost->CustomButtonTexture = CustomButtonTexture;
		TutorialLibraryHost->HeadingFont = HeadingFont;
		TutorialLibraryHost->BodyFont = BodyFont;
		TutorialLibraryHost->PrimaryTextColor = PrimaryTextColor;
		TutorialLibraryHost->SecondaryTextColor = SecondaryTextColor;
		TutorialLibraryHost->UIClickSound = UIClickSound;
		TutorialLibraryHost->ApplyPresentationDefaults();
	}
}

void UJamPauseMenuWidget::SetPauseData(int32 RoomNumber, int32 TotalRooms, const FText& RoomName, int32 RemainingPoints, int32 SpentPoints, bool bCanReturnToMainMenu)
{
	if (Txt_PauseHeading)
	{
		Txt_PauseHeading->SetText(FText::FromString(TEXT("PAUSED")));
	}
	if (Txt_PauseSummary)
	{
		const FString NamePart = RoomName.IsEmpty() ? TEXT("") : FString::Printf(TEXT(" — %s"), *RoomName.ToString());
		Txt_PauseSummary->SetText(FText::FromString(FString::Printf(
			TEXT("Room %02d / %02d%s\n%02d Points Remaining  |  %02d Spent This Room"),
			RoomNumber, TotalRooms, *NamePart, RemainingPoints, SpentPoints)));
	}
	if (Btn_PreviousRoom)
	{
		bool bCanPrev = false;
		if (const UWorld* World = GetWorld())
		{
			if (const UGameInstance* GI = World->GetGameInstance())
			{
				if (const UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
				{
					bCanPrev = RunSub->CanReturnToPreviousRoom();
				}
			}
		}
		Btn_PreviousRoom->SetVisibility(bCanPrev ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Btn_ReturnMainMenu)
	{
		Btn_ReturnMainMenu->SetVisibility(bCanReturnToMainMenu ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	RefreshTutorialAvailability();
}

void UJamPauseMenuWidget::RefreshTutorialAvailability()
{
	int32 ReplayableCount = 0;
	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GI = World->GetGameInstance())
		{
			if (const UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
			{
				ReplayableCount = RunSub->GetReplayableTutorials().Num();
			}
		}
	}

	if (Txt_TutorialsLabel)
	{
		Txt_TutorialsLabel->SetText(ReplayableCount > 0
			? FText::FromString(FString::Printf(TEXT("Tutorials (%d)"), ReplayableCount))
			: FText::FromString(TEXT("Tutorials")));
	}
	if (TutorialLibraryHost && IsTutorialLibraryOpen())
	{
		TutorialLibraryHost->RefreshTutorialEntries();
	}
}

void UJamPauseMenuWidget::ShowControlsSubScreen(bool bShow)
{
	if (bShow && TutorialLibraryHost)
	{
		TutorialLibraryHost->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (ControlsScreenHost)
	{
		if (bShow)
		{
			ControlsScreenHost->RefreshDynamicGameplayInfo();
			ControlsScreenHost->SetVisibility(ESlateVisibility::Visible);
			ControlsScreenHost->FocusInitialButton();
		}
		else
		{
			ControlsScreenHost->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Border_PauseOuter)
	{
		Border_PauseOuter->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}

	if (!bShow)
	{
		FocusInitialButton();
	}
}

void UJamPauseMenuWidget::ShowTutorialLibraryScreen(bool bShow)
{
	if (bShow && ControlsScreenHost)
	{
		ControlsScreenHost->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (TutorialLibraryHost)
	{
		if (bShow)
		{
			TutorialLibraryHost->RefreshTutorialEntries();
			TutorialLibraryHost->SetVisibility(ESlateVisibility::Visible);
			TutorialLibraryHost->FocusInitialButton();
		}
		else
		{
			TutorialLibraryHost->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Border_PauseOuter)
	{
		Border_PauseOuter->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}

	if (!bShow)
	{
		FocusInitialButton();
	}
}

void UJamPauseMenuWidget::ShowConfirmAbandonDialog(bool bShow)
{
	if (Border_ConfirmAbandon)
	{
		Border_ConfirmAbandon->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Btn_ReturnMainMenu)
	{
		Btn_ReturnMainMenu->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	if (bShow && Btn_ConfirmAbandonCancel)
	{
		Btn_ConfirmAbandonCancel->SetKeyboardFocus();
	}
	else if (!bShow && Btn_Resume)
	{
		Btn_Resume->SetKeyboardFocus();
	}
}

void UJamPauseMenuWidget::ResetToRootPage()
{
	if (ControlsScreenHost)
	{
		ControlsScreenHost->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (TutorialLibraryHost)
	{
		TutorialLibraryHost->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Border_PauseOuter)
	{
		Border_PauseOuter->SetVisibility(ESlateVisibility::Visible);
	}
	if (Border_ConfirmAbandon)
	{
		Border_ConfirmAbandon->SetVisibility(ESlateVisibility::Collapsed);
	}
}

bool UJamPauseMenuWidget::IsControlsSubScreenOpen() const
{
	return ControlsScreenHost && ControlsScreenHost->GetVisibility() == ESlateVisibility::Visible;
}

bool UJamPauseMenuWidget::IsTutorialLibraryOpen() const
{
	return TutorialLibraryHost && TutorialLibraryHost->GetVisibility() == ESlateVisibility::Visible;
}

bool UJamPauseMenuWidget::IsConfirmAbandonOpen() const
{
	return Border_ConfirmAbandon && Border_ConfirmAbandon->GetVisibility() == ESlateVisibility::Visible;
}

void UJamPauseMenuWidget::FocusInitialButton()
{
	if (IsControlsSubScreenOpen() && ControlsScreenHost)
	{
		ControlsScreenHost->FocusInitialButton();
	}
	else if (IsTutorialLibraryOpen() && TutorialLibraryHost)
	{
		TutorialLibraryHost->FocusInitialButton();
	}
	else if (IsConfirmAbandonOpen() && Btn_ConfirmAbandonCancel)
	{
		Btn_ConfirmAbandonCancel->SetKeyboardFocus();
	}
	else if (Btn_Resume && Btn_Resume->GetIsEnabled())
	{
		Btn_Resume->SetKeyboardFocus();
	}
}

void UJamPauseMenuWidget::HandleResumeClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnResumeRequested.Broadcast();
}

void UJamPauseMenuWidget::HandleRetryClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnRetryRequested.Broadcast();
}

void UJamPauseMenuWidget::HandlePreviousRoomClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnPreviousRoomRequested.Broadcast();
}

void UJamPauseMenuWidget::HandleControlsClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowControlsSubScreen(true);
}

void UJamPauseMenuWidget::HandleTutorialsClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowTutorialLibraryScreen(true);
}

void UJamPauseMenuWidget::HandleReturnMainMenuClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowConfirmAbandonDialog(true);
}

void UJamPauseMenuWidget::HandleConfirmAbandonYesClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnMainMenuRequested.Broadcast();
}

void UJamPauseMenuWidget::HandleConfirmAbandonCancelClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowConfirmAbandonDialog(false);
}

void UJamPauseMenuWidget::HandleControlsClosed()
{
	// Deliberately keep game paused when returning from Controls to Pause menu.
	ShowControlsSubScreen(false);
}

void UJamPauseMenuWidget::HandleTutorialLibraryClosed()
{
	// Deliberately keep game paused when returning from Tutorial Library to Pause menu.
	ShowTutorialLibraryScreen(false);
}

void UJamPauseMenuWidget::HandleTutorialReplaySelected(FName TutorialId)
{
	OnTutorialReplayRequested.Broadcast(TutorialId);
	if (UWorld* World = GetWorld())
	{
		if (UGameInstance* GI = World->GetGameInstance())
		{
			if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
			{
				RunSub->ReplayTutorial(TutorialId);
			}
		}
	}
}

void UJamPauseMenuWidget::HandleButtonHovered()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIHoverSound, TEXT("UI_Hover"));
}
