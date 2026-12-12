#include "UI/JamPauseMenuWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "UI/JamControlsScreenWidget.h"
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
	}
	if (Btn_RetryRoom)
	{
		Btn_RetryRoom->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleRetryClicked);
	}
	if (Btn_Controls)
	{
		Btn_Controls->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleControlsClicked);
	}
	if (Btn_ReturnMainMenu)
	{
		Btn_ReturnMainMenu->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleReturnMainMenuClicked);
	}
	if (Btn_ConfirmAbandonYes)
	{
		Btn_ConfirmAbandonYes->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleConfirmAbandonYesClicked);
	}
	if (Btn_ConfirmAbandonCancel)
	{
		Btn_ConfirmAbandonCancel->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleConfirmAbandonCancelClicked);
	}
	if (ControlsScreenHost)
	{
		ControlsScreenHost->OnControlsClosed.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleControlsClosed);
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

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PauseHeading, HeadingFont, PrimaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PauseSummary, BodyFont, SecondaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_ConfirmAbandonPrompt, BodyFont, DangerTextColor);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Resume, Txt_ResumeLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_RetryRoom, Txt_RetryLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Controls, Txt_ControlsLabel, HeadingFont, PrimaryTextColor,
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
	if (Btn_ReturnMainMenu)
	{
		Btn_ReturnMainMenu->SetVisibility(bCanReturnToMainMenu ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UJamPauseMenuWidget::ShowControlsSubScreen(bool bShow)
{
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

void UJamPauseMenuWidget::HandleControlsClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowControlsSubScreen(true);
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
