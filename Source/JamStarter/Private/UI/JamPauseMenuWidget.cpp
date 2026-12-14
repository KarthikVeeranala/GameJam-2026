#include "UI/JamPauseMenuWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Presentation/JamPresentationTypes.h"
#include "UI/JamControlsScreenWidget.h"
#include "UI/JamSettingsWidget.h"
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
	if (!Btn_Hint && Btn_Tutorials)
	{
		JamUIPresentationHelpers::InsertSiblingButtonAfter(
			this,
			Btn_Tutorials,
			Btn_Hint,
			Txt_HintLabel,
			TEXT("Btn_Hint"),
			TEXT("Txt_HintLabel"),
			FText::FromString(TEXT("HINT (0/3)")),
			HeadingFont,
			PrimaryTextColor,
			ButtonDefaultBrushAsset,
			ButtonHoverBrushAsset,
			ButtonPressedBrushAsset,
			CustomButtonTexture,
			ButtonNineSliceMargin);
	}
	if (Btn_Hint)
	{
		Btn_Hint->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleHintClicked);
		Btn_Hint->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
	}
	if (!Btn_Settings && (Btn_Hint || Btn_Tutorials))
	{
		UButton* AnchorBtn = Btn_Hint ? Btn_Hint.Get() : Btn_Tutorials.Get();
		JamUIPresentationHelpers::InsertSiblingButtonAfter(
			this,
			AnchorBtn,
			Btn_Settings,
			Txt_SettingsLabel,
			TEXT("Btn_Settings"),
			TEXT("Txt_SettingsLabel"),
			FText::FromString(TEXT("SETTINGS")),
			HeadingFont,
			PrimaryTextColor,
			ButtonDefaultBrushAsset,
			ButtonHoverBrushAsset,
			ButtonPressedBrushAsset,
			CustomButtonTexture,
			ButtonNineSliceMargin);
	}
	if (Btn_Settings)
	{
		Btn_Settings->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleSettingsClicked);
		Btn_Settings->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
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
	if (SettingsHost)
	{
		SettingsHost->OnClosed.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleSettingsClosed);
	}
	if (Btn_NextHint)
	{
		Btn_NextHint->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleNextHintClicked);
		Btn_NextHint->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
	}
	if (Btn_HintClose)
	{
		Btn_HintClose->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleHintCloseClicked);
		Btn_HintClose->OnHovered.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleButtonHovered);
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
	if (SettingsHost)
	{
		SettingsHost->OnClosed.RemoveDynamic(this, &UJamPauseMenuWidget::HandleSettingsClosed);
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
		if (IsSettingsSubScreenOpen())
		{
			ShowSettingsSubScreen(false);
			return FReply::Handled();
		}
		if (IsHintPanelOpen())
		{
			ShowHintPanel(false);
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
		Btn_Hint, Txt_HintLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Settings, Txt_SettingsLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_HintHeading, HeadingFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_HintStageBadge, BodyFont, JamPresentationPalette::AntiqueGold(), true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_HintBody, BodyFont, SecondaryTextColor, true);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_NextHint, Txt_NextHintLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_HintClose, Txt_HintCloseLabel, HeadingFont, PrimaryTextColor,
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

	if (SettingsHost)
	{
		SettingsHost->PanelOuterBrushAsset = PanelOuterBrushAsset;
		SettingsHost->PanelInnerBrushAsset = PanelInnerBrushAsset;
		SettingsHost->ButtonDefaultBrushAsset = ButtonDefaultBrushAsset;
		SettingsHost->ButtonHoverBrushAsset = ButtonHoverBrushAsset;
		SettingsHost->ButtonPressedBrushAsset = ButtonPressedBrushAsset;
		SettingsHost->UIClickSound = UIClickSound;
		SettingsHost->ApplyPresentationDefaults();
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

	if (Txt_HintLabel)
	{
		int32 Revealed = 0;
		int32 Total = 3;
		if (const UWorld* World = GetWorld())
		{
			if (const UGameInstance* GI = World->GetGameInstance())
			{
				if (const UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
				{
					Revealed = RunSub->GetRevealedHintCountForCurrentRoom();
					Total = RunSub->GetTotalHintCountForCurrentRoom();
				}
			}
		}
		Txt_HintLabel->SetText(FText::FromString(FString::Printf(TEXT("Hint (%d/%d)"), Revealed, Total)));
	}

	if (IsHintPanelOpen())
	{
		RefreshHintPanelContent();
	}
}

void UJamPauseMenuWidget::ShowControlsSubScreen(bool bShow)
{
	if (bShow && TutorialLibraryHost)
	{
		TutorialLibraryHost->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (bShow && SettingsHost)
	{
		SettingsHost->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (bShow && Border_HintPanel)
	{
		Border_HintPanel->SetVisibility(ESlateVisibility::Collapsed);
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
	if (bShow && SettingsHost)
	{
		SettingsHost->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (bShow && Border_HintPanel)
	{
		Border_HintPanel->SetVisibility(ESlateVisibility::Collapsed);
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

void UJamPauseMenuWidget::ShowSettingsSubScreen(bool bShow)
{
	if (bShow)
	{
		if (ControlsScreenHost) { ControlsScreenHost->SetVisibility(ESlateVisibility::Collapsed); }
		if (TutorialLibraryHost) { TutorialLibraryHost->SetVisibility(ESlateVisibility::Collapsed); }
		if (Border_HintPanel) { Border_HintPanel->SetVisibility(ESlateVisibility::Collapsed); }

		if (!SettingsHost)
		{
			if (UOverlay* RootOverlay = Border_PauseOuter ? Cast<UOverlay>(Border_PauseOuter->GetParent()) : nullptr)
			{
				UClass* SettingsCls = LoadClass<UJamSettingsWidget>(nullptr, TEXT("/Game/UI/Widgets/Menus/WBP_Settings.WBP_Settings_C"));
				if (!SettingsCls)
				{
					SettingsCls = UJamSettingsWidget::StaticClass();
				}
				if (UJamSettingsWidget* CreatedSettings = WidgetTree ? WidgetTree->ConstructWidget<UJamSettingsWidget>(SettingsCls, TEXT("SettingsHost")) : CreateWidget<UJamSettingsWidget>(GetOwningPlayer(), SettingsCls))
				{
					CreatedSettings->OnClosed.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleSettingsClosed);
					CreatedSettings->PanelOuterBrushAsset = PanelOuterBrushAsset;
					CreatedSettings->PanelInnerBrushAsset = PanelInnerBrushAsset;
					CreatedSettings->ButtonDefaultBrushAsset = ButtonDefaultBrushAsset;
					CreatedSettings->ButtonHoverBrushAsset = ButtonHoverBrushAsset;
					CreatedSettings->ButtonPressedBrushAsset = ButtonPressedBrushAsset;
					CreatedSettings->UIClickSound = UIClickSound;
					if (UOverlaySlot* OverlaySlot = RootOverlay->AddChildToOverlay(CreatedSettings))
					{
						OverlaySlot->SetHorizontalAlignment(HAlign_Center);
						OverlaySlot->SetVerticalAlignment(VAlign_Center);
					}
					SettingsHost = CreatedSettings;
				}
			}
		}
	}

	if (SettingsHost)
	{
		if (bShow)
		{
			SettingsHost->LoadFromSubsystem();
			SettingsHost->ApplyPresentationDefaults();
			SettingsHost->SetVisibility(ESlateVisibility::Visible);
			SettingsHost->FocusInitialButton();
		}
		else
		{
			SettingsHost->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Border_PauseOuter)
	{
		Border_PauseOuter->SetVisibility((bShow && SettingsHost != nullptr) ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}

	if (!bShow)
	{
		FocusInitialButton();
	}
}

void UJamPauseMenuWidget::ShowHintPanel(bool bShow)
{
	if (bShow)
	{
		if (ControlsScreenHost) { ControlsScreenHost->SetVisibility(ESlateVisibility::Collapsed); }
		if (TutorialLibraryHost) { TutorialLibraryHost->SetVisibility(ESlateVisibility::Collapsed); }
		if (SettingsHost) { SettingsHost->SetVisibility(ESlateVisibility::Collapsed); }

		if (!Border_HintPanel)
		{
			if (UOverlay* RootOverlay = Border_PauseOuter ? Cast<UOverlay>(Border_PauseOuter->GetParent()) : nullptr)
			{
				UWidgetTree* Tree = WidgetTree;
				if (Tree)
				{
					UBorder* Panel = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_HintPanel"));
					Panel->SetPadding(FMargin(28.0f, 22.0f, 28.0f, 22.0f));
					UVerticalBox* VBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("VBox_HintPanel"));
					Panel->SetContent(VBox);

					UTextBlock* Heading = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_HintHeading"));
					Heading->SetText(FText::FromString(TEXT("CHAMBER HINT")));
					VBox->AddChildToVerticalBox(Heading);

					UTextBlock* Badge = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_HintStageBadge"));
					VBox->AddChildToVerticalBox(Badge);

					UTextBlock* Body = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_HintBody"));
					Body->SetAutoWrapText(true);
					if (UVerticalBoxSlot* BodySlot = VBox->AddChildToVerticalBox(Body))
					{
						BodySlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 14.0f));
					}

					UButton* NextBtn = Tree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_NextHint"));
					UTextBlock* NextLbl = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_NextHintLabel"));
					NextLbl->SetText(FText::FromString(TEXT("REVEAL HINT")));
					NextBtn->AddChild(NextLbl);
					NextBtn->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleNextHintClicked);
					VBox->AddChildToVerticalBox(NextBtn);

					UButton* CloseBtn = Tree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("Btn_HintClose"));
					UTextBlock* CloseLbl = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_HintCloseLabel"));
					CloseLbl->SetText(FText::FromString(TEXT("RETURN (ESC)")));
					CloseBtn->AddChild(CloseLbl);
					CloseBtn->OnClicked.AddUniqueDynamic(this, &UJamPauseMenuWidget::HandleHintCloseClicked);
					VBox->AddChildToVerticalBox(CloseBtn);

					if (UOverlaySlot* OverlaySlot = RootOverlay->AddChildToOverlay(Panel))
					{
						OverlaySlot->SetHorizontalAlignment(HAlign_Center);
						OverlaySlot->SetVerticalAlignment(VAlign_Center);
					}

					Border_HintPanel = Panel;
					Txt_HintHeading = Heading;
					Txt_HintStageBadge = Badge;
					Txt_HintBody = Body;
					Btn_NextHint = NextBtn;
					Txt_NextHintLabel = NextLbl;
					Btn_HintClose = CloseBtn;
					Txt_HintCloseLabel = CloseLbl;
					ApplyPresentationDefaults();
				}
			}
		}
		if (Border_HintPanel)
		{
			RefreshHintPanelContent();
			Border_HintPanel->SetVisibility(ESlateVisibility::Visible);
			if (Btn_NextHint && Btn_NextHint->GetIsEnabled())
			{
				Btn_NextHint->SetKeyboardFocus();
			}
			else if (Btn_HintClose)
			{
				Btn_HintClose->SetKeyboardFocus();
			}
		}
	}
	else if (Border_HintPanel)
	{
		Border_HintPanel->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (Border_PauseOuter)
	{
		Border_PauseOuter->SetVisibility((bShow && Border_HintPanel != nullptr) ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}

	if (!bShow)
	{
		RefreshTutorialAvailability();
		FocusInitialButton();
	}
}

void UJamPauseMenuWidget::RefreshHintPanelContent()
{
	UJamRunSubsystem* RunSub = nullptr;
	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GI = World->GetGameInstance())
		{
			RunSub = GI->GetSubsystem<UJamRunSubsystem>();
		}
	}

	const TArray<FText> Hints = RunSub ? RunSub->GetCurrentRoomHints() : TArray<FText>();
	const int32 Total = Hints.Num();
	const int32 Revealed = RunSub ? FMath::Clamp(RunSub->GetRevealedHintCountForCurrentRoom(), 0, Total) : 0;

	if (Txt_HintHeading)
	{
		Txt_HintHeading->SetText(FText::FromString(TEXT("PROGRESSIVE CHAMBER HINT")));
	}
	if (Txt_HintStageBadge)
	{
		Txt_HintStageBadge->SetText(FText::FromString(FString::Printf(
			TEXT("REVEALED: %d / %d  (0 ENERGY COST)"), Revealed, Total)));
	}
	if (Txt_HintBody)
	{
		if (Revealed <= 0)
		{
			Txt_HintBody->SetText(FText::FromString(TEXT("Stuck? Reveal a gentle nudge first—or reveal deeper clues one step at a time without spending Resonance Energy.")));
		}
		else
		{
			TArray<FString> Lines;
			for (int32 i = 0; i < Revealed && i < Total; ++i)
			{
				Lines.Add(FString::Printf(TEXT("%d. %s"), i + 1, *Hints[i].ToString()));
			}
			Txt_HintBody->SetText(FText::FromString(FString::Join(Lines, TEXT("\n\n"))));
		}
	}
	const bool bMoreAvailable = (Revealed < Total);
	if (Btn_NextHint)
	{
		Btn_NextHint->SetIsEnabled(bMoreAvailable);
	}
	if (Txt_NextHintLabel)
	{
		Txt_NextHintLabel->SetText(FText::FromString(
			bMoreAvailable
				? FString::Printf(TEXT("REVEAL HINT (%d/%d)"), Revealed + 1, Total)
				: TEXT("ALL HINTS REVEALED")));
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
	if (SettingsHost)
	{
		SettingsHost->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Border_HintPanel)
	{
		Border_HintPanel->SetVisibility(ESlateVisibility::Collapsed);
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

bool UJamPauseMenuWidget::IsSettingsSubScreenOpen() const
{
	return SettingsHost && SettingsHost->GetVisibility() == ESlateVisibility::Visible;
}

bool UJamPauseMenuWidget::IsHintPanelOpen() const
{
	return Border_HintPanel && Border_HintPanel->GetVisibility() == ESlateVisibility::Visible;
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
	else if (IsSettingsSubScreenOpen() && SettingsHost)
	{
		SettingsHost->FocusInitialButton();
	}
	else if (IsHintPanelOpen() && Btn_HintClose)
	{
		Btn_HintClose->SetKeyboardFocus();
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

void UJamPauseMenuWidget::HandleSettingsClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowSettingsSubScreen(true);
}

void UJamPauseMenuWidget::HandleHintClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowHintPanel(true);
}

void UJamPauseMenuWidget::HandleNextHintClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GI = World->GetGameInstance())
		{
			if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
			{
				RunSub->RevealNextHintForCurrentRoom();
			}
		}
	}
	RefreshHintPanelContent();
	RefreshTutorialAvailability();
}

void UJamPauseMenuWidget::HandleHintCloseClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowHintPanel(false);
}

void UJamPauseMenuWidget::HandleSettingsClosed()
{
	// Deliberately preserve Pause state when closing Settings inside Pause Menu.
	ShowSettingsSubScreen(false);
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
