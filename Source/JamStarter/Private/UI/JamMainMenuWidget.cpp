#include "UI/JamMainMenuWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Presentation/JamPresentationTypes.h"
#include "UI/JamControlsScreenWidget.h"
#include "UI/JamCreditsWidget.h"
#include "UI/JamSelectChamberWidget.h"
#include "UI/JamSettingsWidget.h"
#include "UI/JamUIPresentationHelpers.h"

UJamMainMenuWidget::UJamMainMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
	GameTitleText = FText::FromString(TEXT("SMALL BEGINNINGS"));
	GameSubtitleText = FText::FromString(TEXT("And still, we begin."));
	FooterHintText = FText::GetEmpty();
	PrimaryTextColor = JamPresentationPalette::Ivory();
	SecondaryTextColor = JamPresentationPalette::MutedIvory();
	BackdropDimAlpha = 0.18f;
}

void UJamMainMenuWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
	{
		AudioSub->StopChamberAmbient();
	}
	if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		Pres->EndReplaySession();
		Pres->OnMusicSectionRequested.Broadcast(EJamMusicSection::MenuOpening, 1.5f);
	}

	if (Btn_Play)
	{
		Btn_Play->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandlePlayClicked);
		Btn_Play->OnHovered.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleButtonHovered);
	}
	if (Btn_ContinueJourney)
	{
		Btn_ContinueJourney->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleContinueClicked);
		Btn_ContinueJourney->OnHovered.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleButtonHovered);
	}
	if (Btn_SelectChamber)
	{
		Btn_SelectChamber->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleSelectChamberClicked);
		Btn_SelectChamber->OnHovered.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleButtonHovered);
	}
	if (Btn_Settings)
	{
		Btn_Settings->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleSettingsClicked);
		Btn_Settings->OnHovered.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleButtonHovered);
	}
	if (Btn_Credits)
	{
		Btn_Credits->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleCreditsClicked);
		Btn_Credits->OnHovered.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleButtonHovered);
	}
	if (Btn_Controls)
	{
		Btn_Controls->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleControlsClicked);
		Btn_Controls->OnHovered.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleButtonHovered);
	}
	if (Btn_Quit)
	{
		Btn_Quit->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleQuitClicked);
		Btn_Quit->OnHovered.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleButtonHovered);
	}
	if (Btn_ConfirmNewJourneyYes)
	{
		Btn_ConfirmNewJourneyYes->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleConfirmNewJourneyYes);
	}
	if (Btn_ConfirmNewJourneyCancel)
	{
		Btn_ConfirmNewJourneyCancel->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleConfirmNewJourneyCancel);
	}

	if (ControlsScreenHost)
	{
		ControlsScreenHost->OnControlsClosed.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleControlsClosed);
	}
	if (SelectChamberHost)
	{
		SelectChamberHost->OnClosed.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleSubScreenClosed);
	}
	if (SettingsHost)
	{
		SettingsHost->OnClosed.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleSubScreenClosed);
	}
	if (CreditsHost)
	{
		CreditsHost->OnClosed.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleSubScreenClosed);
	}

	ApplyPresentationDefaults();
	CloseAllSubScreens();
	RefreshSaveDependentActions();
	FocusInitialButton();
}

void UJamMainMenuWidget::NativeDestruct()
{
	if (ControlsScreenHost)
	{
		ControlsScreenHost->OnControlsClosed.RemoveDynamic(this, &UJamMainMenuWidget::HandleControlsClosed);
	}
	if (SelectChamberHost)
	{
		SelectChamberHost->OnClosed.RemoveDynamic(this, &UJamMainMenuWidget::HandleSubScreenClosed);
	}
	if (SettingsHost)
	{
		SettingsHost->OnClosed.RemoveDynamic(this, &UJamMainMenuWidget::HandleSubScreenClosed);
	}
	if (CreditsHost)
	{
		CreditsHost->OnClosed.RemoveDynamic(this, &UJamMainMenuWidget::HandleSubScreenClosed);
	}
	Super::NativeDestruct();
}

FReply UJamMainMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (!InKeyEvent.IsRepeat() && IsAnySubScreenOpen())
		{
			CloseAllSubScreens();
			FocusInitialButton();
		}
		// Never quit or pass Esc through from root Main Menu.
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UJamMainMenuWidget::ApplyPresentationDefaults()
{
	if (Img_Background)
	{
		if (BackgroundTexture)
		{
			Img_Background->SetBrushFromTexture(BackgroundTexture, false);
			Img_Background->SetColorAndOpacity(BackgroundTint);
			Img_Background->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_Background->SetVisibility(bTransparentWorldBackdrop ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		}
	}

	if (Border_BackdropTint)
	{
		Border_BackdropTint->SetBrushColor(JamPresentationPalette::Charcoal(FMath::Clamp(BackdropDimAlpha, 0.0f, 1.0f)));
	}

	if (Border_MainCardOuter)
	{
		// Keep navigation column frameless over Img_LeftScrim unless a custom panel texture or override brush is explicitly requested.
		if (Img_LeftScrim && !CustomPanelTexture && !bUseOverridePanelBrush)
		{
			Border_MainCardOuter->SetBrushColor(FLinearColor::Transparent);
			if (Border_MainCardInner)
			{
				Border_MainCardInner->SetBrushColor(FLinearColor::Transparent);
				Border_MainCardInner->SetPadding(FMargin(0.0f));
			}
		}
		else
		{
			JamUIPresentationHelpers::ApplyBorderPresentation(
				Border_MainCardOuter, Border_MainCardInner,
				PanelOuterBrushAsset, PanelInnerBrushAsset,
				CustomPanelTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, ContentPadding);
		}
	}

	if (Img_TitleLogo)
	{
		if (TitleLogoTexture)
		{
			Img_TitleLogo->SetBrushFromTexture(TitleLogoTexture, true);
			Img_TitleLogo->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_TitleLogo->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Txt_Eyebrow)
	{
		JamUIPresentationHelpers::ApplyFontIfValid(Txt_Eyebrow, HeadingFont, JamPresentationPalette::AntiqueGold(), true);
	}
	if (Txt_GameTitle)
	{
		Txt_GameTitle->SetText(GameTitleText);
		JamUIPresentationHelpers::ApplyFontIfValid(Txt_GameTitle, TitleFont, PrimaryTextColor, true);
	}
	if (Txt_GameSubtitle)
	{
		Txt_GameSubtitle->SetText(GameSubtitleText);
		Txt_GameSubtitle->SetVisibility(GameSubtitleText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		JamUIPresentationHelpers::ApplyFontIfValid(Txt_GameSubtitle, BodyFont, JamPresentationPalette::AntiqueGold(), true);
	}
	if (Txt_Tagline)
	{
		Txt_Tagline->SetText(FText::FromString(TEXT("And still, we begin.")));
		JamUIPresentationHelpers::ApplyFontIfValid(Txt_Tagline, BodyFont, JamPresentationPalette::AntiqueGold(), true);
	}
	if (Txt_FooterHint)
	{
		Txt_FooterHint->SetText(FooterHintText);
		Txt_FooterHint->SetVisibility(FooterHintText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		JamUIPresentationHelpers::ApplyFontIfValid(Txt_FooterHint, BodyFont, SecondaryTextColor, true);
	}

	const FMargin BtnPad(4.0f, 8.0f, 24.0f, 8.0f);
	for (TPair<UButton*, UTextBlock*> Pair : {
		TPair<UButton*, UTextBlock*>(Btn_Play, Txt_PlayLabel),
		TPair<UButton*, UTextBlock*>(Btn_ContinueJourney, Txt_ContinueJourneyLabel),
		TPair<UButton*, UTextBlock*>(Btn_SelectChamber, Txt_SelectChamberLabel),
		TPair<UButton*, UTextBlock*>(Btn_Controls, Txt_ControlsLabel),
		TPair<UButton*, UTextBlock*>(Btn_Settings, Txt_SettingsLabel),
		TPair<UButton*, UTextBlock*>(Btn_Credits, Txt_CreditsLabel)
	})
	{
		JamUIPresentationHelpers::ApplyButtonPresentation(
			Pair.Key, Pair.Value, HeadingFont, PrimaryTextColor,
			ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
			CustomButtonTexture, ButtonNineSliceMargin, BtnPad);
		if (Pair.Value)
		{
			Pair.Value->SetJustification(ETextJustify::Left);
		}
	}

	for (TPair<UButton*, UTextBlock*> ModalPair : {
		TPair<UButton*, UTextBlock*>(Btn_ConfirmNewJourneyYes, Txt_ConfirmNewJourneyYesLabel),
		TPair<UButton*, UTextBlock*>(Btn_ConfirmNewJourneyCancel, Txt_ConfirmNewJourneyCancelLabel)
	})
	{
		JamUIPresentationHelpers::ApplyButtonPresentation(
			ModalPair.Key, ModalPair.Value, HeadingFont, PrimaryTextColor,
			ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
			CustomButtonTexture, ButtonNineSliceMargin, FMargin(20.0f, 9.0f, 20.0f, 9.0f));
	}

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Quit, Txt_QuitLabel, HeadingFont, SecondaryTextColor,
		QuitButtonBrushAsset ? QuitButtonBrushAsset.Get() : ButtonDefaultBrushAsset.Get(),
		ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin, BtnPad);
	if (Txt_QuitLabel)
	{
		Txt_QuitLabel->SetJustification(ETextJustify::Left);
	}

	auto PropagateStyle = [&](auto* Host)
	{
		if (!Host) return;
		Host->PanelOuterBrushAsset = PanelOuterBrushAsset;
		Host->PanelInnerBrushAsset = PanelInnerBrushAsset;
		Host->ButtonDefaultBrushAsset = ButtonDefaultBrushAsset;
		Host->ButtonHoverBrushAsset = ButtonHoverBrushAsset;
		Host->ButtonPressedBrushAsset = ButtonPressedBrushAsset;
		Host->UIClickSound = UIClickSound;
		Host->ApplyPresentationDefaults();
	};

	if (ControlsScreenHost)
	{
		ControlsScreenHost->CustomBackgroundTexture = CustomPanelTexture;
		ControlsScreenHost->CustomButtonTexture = CustomButtonTexture;
		PropagateStyle(ControlsScreenHost.Get());
	}
	PropagateStyle(SelectChamberHost.Get());
	PropagateStyle(SettingsHost.Get());
	PropagateStyle(CreditsHost.Get());
}

void UJamMainMenuWidget::RefreshSaveDependentActions()
{
	bool bHasSave = false;
	if (const UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		bHasSave = Pres->HasValidCampaignSave();
	}

	if (Btn_ContinueJourney)
	{
		Btn_ContinueJourney->SetIsEnabled(bHasSave);
	}
	if (Txt_ContinueJourneyLabel)
	{
		Txt_ContinueJourneyLabel->SetColorAndOpacity(FSlateColor(bHasSave ? PrimaryTextColor : JamPresentationPalette::SlateBlue(0.80f)));
	}
}

void UJamMainMenuWidget::CloseAllSubScreens()
{
	if (ControlsScreenHost) { ControlsScreenHost->SetVisibility(ESlateVisibility::Collapsed); }
	if (SelectChamberHost) { SelectChamberHost->SetVisibility(ESlateVisibility::Collapsed); }
	if (SettingsHost) { SettingsHost->SetVisibility(ESlateVisibility::Collapsed); }
	if (CreditsHost) { CreditsHost->SetVisibility(ESlateVisibility::Collapsed); }
	if (Border_ConfirmNewJourney) { Border_ConfirmNewJourney->SetVisibility(ESlateVisibility::Collapsed); }
	if (Border_MainCardOuter) { Border_MainCardOuter->SetVisibility(ESlateVisibility::Visible); }
}

bool UJamMainMenuWidget::IsAnySubScreenOpen() const
{
	return IsControlsScreenOpen()
		|| (SelectChamberHost && SelectChamberHost->GetVisibility() == ESlateVisibility::Visible)
		|| (SettingsHost && SettingsHost->GetVisibility() == ESlateVisibility::Visible)
		|| (CreditsHost && CreditsHost->GetVisibility() == ESlateVisibility::Visible)
		|| (Border_ConfirmNewJourney && Border_ConfirmNewJourney->GetVisibility() == ESlateVisibility::Visible);
}

void UJamMainMenuWidget::ShowControlsScreen(bool bShow)
{
	CloseAllSubScreens();
	if (ControlsScreenHost && bShow)
	{
		ControlsScreenHost->RefreshDynamicGameplayInfo();
		ControlsScreenHost->SetVisibility(ESlateVisibility::Visible);
		ControlsScreenHost->FocusInitialButton();
	}
	if (Border_MainCardOuter)
	{
		Border_MainCardOuter->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	if (!bShow)
	{
		FocusInitialButton();
	}
}

void UJamMainMenuWidget::ShowSelectChamberScreen(bool bShow)
{
	CloseAllSubScreens();
	if (SelectChamberHost && bShow)
	{
		SelectChamberHost->RefreshChapterList();
		SelectChamberHost->SetVisibility(ESlateVisibility::Visible);
		SelectChamberHost->FocusInitialButton();
	}
	if (Border_MainCardOuter)
	{
		Border_MainCardOuter->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	if (!bShow)
	{
		FocusInitialButton();
	}
}

void UJamMainMenuWidget::ShowSettingsScreen(bool bShow)
{
	CloseAllSubScreens();
	if (SettingsHost && bShow)
	{
		SettingsHost->LoadFromSubsystem();
		SettingsHost->SetVisibility(ESlateVisibility::Visible);
		SettingsHost->FocusInitialButton();
	}
	if (Border_MainCardOuter)
	{
		Border_MainCardOuter->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	if (!bShow)
	{
		FocusInitialButton();
	}
}

void UJamMainMenuWidget::ShowCreditsScreen(bool bShow)
{
	CloseAllSubScreens();
	if (CreditsHost && bShow)
	{
		CreditsHost->PopulateDefaultCredits();
		CreditsHost->SetVisibility(ESlateVisibility::Visible);
		CreditsHost->FocusInitialButton();
	}
	if (Border_MainCardOuter)
	{
		Border_MainCardOuter->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
	if (!bShow)
	{
		FocusInitialButton();
	}
}

bool UJamMainMenuWidget::IsControlsScreenOpen() const
{
	return ControlsScreenHost && ControlsScreenHost->GetVisibility() == ESlateVisibility::Visible;
}

void UJamMainMenuWidget::FocusInitialButton()
{
	if (IsControlsScreenOpen() && ControlsScreenHost)
	{
		ControlsScreenHost->FocusInitialButton();
	}
	else if (Btn_ContinueJourney && Btn_ContinueJourney->GetIsEnabled() && Btn_ContinueJourney->GetVisibility() == ESlateVisibility::Visible)
	{
		Btn_ContinueJourney->SetKeyboardFocus();
	}
	else if (Btn_Play && Btn_Play->GetIsEnabled())
	{
		Btn_Play->SetKeyboardFocus();
	}
}

void UJamMainMenuWidget::TriggerPlayAction()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	if (const UWorld* World = GetWorld())
	{
		if (UGameInstance* GI = World->GetGameInstance())
		{
			if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
			{
				RunSub->SetMainMenuMapName(TEXT("L_MainMenu"));
				if (UJamPresentationSubsystem* Pres = GI->GetSubsystem<UJamPresentationSubsystem>())
				{
					// Single authoritative flow start; StartNewJourney calls StartNewRun cleanly once.
					Pres->StartNewJourney(true, true);
				}
				else
				{
					RunSub->StartNewRun(true);
				}
			}
		}
	}
}

void UJamMainMenuWidget::TriggerQuitAction()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UJamMainMenuWidget::HandlePlayClicked()
{
	if (const UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		if (Pres->HasValidCampaignSave() && Border_ConfirmNewJourney)
		{
			JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
			Border_ConfirmNewJourney->SetVisibility(ESlateVisibility::Visible);
			if (Btn_ConfirmNewJourneyCancel)
			{
				Btn_ConfirmNewJourneyCancel->SetKeyboardFocus();
			}
			return;
		}
	}
	TriggerPlayAction();
}

void UJamMainMenuWidget::HandleContinueClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		Pres->ContinueSavedJourney();
	}
}

void UJamMainMenuWidget::HandleSelectChamberClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowSelectChamberScreen(true);
}

void UJamMainMenuWidget::HandleSettingsClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowSettingsScreen(true);
}

void UJamMainMenuWidget::HandleCreditsClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowCreditsScreen(true);
}

void UJamMainMenuWidget::HandleConfirmNewJourneyYes()
{
	if (Border_ConfirmNewJourney)
	{
		Border_ConfirmNewJourney->SetVisibility(ESlateVisibility::Collapsed);
	}
	TriggerPlayAction();
}

void UJamMainMenuWidget::HandleConfirmNewJourneyCancel()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	if (Border_ConfirmNewJourney)
	{
		Border_ConfirmNewJourney->SetVisibility(ESlateVisibility::Collapsed);
	}
	FocusInitialButton();
}

void UJamMainMenuWidget::HandleControlsClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowControlsScreen(true);
}

void UJamMainMenuWidget::HandleQuitClicked()
{
	TriggerQuitAction();
}

void UJamMainMenuWidget::HandleControlsClosed()
{
	ShowControlsScreen(false);
}

void UJamMainMenuWidget::HandleSubScreenClosed()
{
	CloseAllSubScreens();
	RefreshSaveDependentActions();
	FocusInitialButton();
}

void UJamMainMenuWidget::HandleButtonHovered()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIHoverSound);
}
