#include "UI/JamCampaignCompleteScreenWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Presentation/JamPresentationTypes.h"
#include "UI/JamUIPresentationHelpers.h"

UJamCampaignCompleteScreenWidget::UJamCampaignCompleteScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
	CampaignHeadingText = FText::FromString(TEXT("JOURNEY COMPLETE"));
	PrimaryTextColor = JamPresentationPalette::Ivory();
	SecondaryTextColor = JamPresentationPalette::MutedIvory();
	AccentColor = JamPresentationPalette::AntiqueGold();
}

void UJamCampaignCompleteScreenWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamCampaignCompleteScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_PlayAgain)
	{
		Btn_PlayAgain->OnClicked.AddUniqueDynamic(this, &UJamCampaignCompleteScreenWidget::HandlePlayAgainClicked);
	}
	if (Btn_ReturnMainMenu)
	{
		Btn_ReturnMainMenu->OnClicked.AddUniqueDynamic(this, &UJamCampaignCompleteScreenWidget::HandleMainMenuClicked);
	}
	if (Btn_Credits)
	{
		Btn_Credits->OnClicked.AddUniqueDynamic(this, &UJamCampaignCompleteScreenWidget::HandleCreditsClicked);
	}

	ApplyPresentationDefaults();
}

void UJamCampaignCompleteScreenWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_CampaignOuter, Border_CampaignInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomPanelTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, ContentPadding);

	if (Img_CampaignIcon)
	{
		if (CampaignIconTexture)
		{
			Img_CampaignIcon->SetBrushFromTexture(CampaignIconTexture, true);
			Img_CampaignIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_CampaignIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Txt_CampaignHeading)
	{
		Txt_CampaignHeading->SetText(CampaignHeadingText);
	}
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_CampaignHeading, HeadingFont, AccentColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_Tagline, BodyFont, JamPresentationPalette::AntiqueGold(), true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_RoomsCompletedValue, BodyFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_FinalPointsValue, HeadingFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_DurationValue, BodyFont, SecondaryTextColor, true);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_PlayAgain, Txt_PlayAgainLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Credits, Txt_CreditsLabel, HeadingFont, SecondaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_ReturnMainMenu, Txt_MainMenuLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);
}

void UJamCampaignCompleteScreenWidget::SetCampaignCompleteData(int32 CompletedRooms, int32 FinalRemainingPoints, bool bCanReturnToMainMenu)
{
	if (Txt_CampaignHeading)
	{
		Txt_CampaignHeading->SetText(CampaignHeadingText);
	}
	if (Txt_Tagline)
	{
		Txt_Tagline->SetText(FText::FromString(TEXT("And still, we begin.")));
	}
	if (Txt_RoomsCompletedValue)
	{
		Txt_RoomsCompletedValue->SetText(FText::FromString(FString::Printf(
			TEXT("Chambers Completed: %02d"), FMath::Max(0, CompletedRooms))));
	}
	if (Txt_FinalPointsValue)
	{
		Txt_FinalPointsValue->SetText(FText::FromString(FString::Printf(
			TEXT("Remaining Resonance Energy: %02d"), FMath::Max(0, FinalRemainingPoints))));
	}
	if (Txt_DurationValue)
	{
		bool bShowDur = false;
		if (const UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
		{
			const FJamCampaignSummaryData Summary = Pres->GetCampaignSummaryData();
			if (Summary.bHasReliableDuration && Summary.ElapsedSeconds > 0.5f)
			{
				const int32 TotalSec = FMath::RoundToInt(Summary.ElapsedSeconds);
				const int32 Mins = TotalSec / 60;
				const int32 Secs = TotalSec % 60;
				Txt_DurationValue->SetText(FText::FromString(FString::Printf(TEXT("Journey Duration: %02d:%02d"), Mins, Secs)));
				Txt_DurationValue->SetVisibility(ESlateVisibility::HitTestInvisible);
				bShowDur = true;
			}
		}
		if (!bShowDur)
		{
			Txt_DurationValue->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (Btn_ReturnMainMenu)
	{
		Btn_ReturnMainMenu->SetVisibility(bCanReturnToMainMenu ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UJamCampaignCompleteScreenWidget::FocusInitialButton()
{
	if (Btn_PlayAgain && Btn_PlayAgain->GetIsEnabled())
	{
		Btn_PlayAgain->SetKeyboardFocus();
	}
}

void UJamCampaignCompleteScreenWidget::HandlePlayAgainClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnReplayRequested.Broadcast();
}

void UJamCampaignCompleteScreenWidget::HandleMainMenuClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnMainMenuRequested.Broadcast();
}

void UJamCampaignCompleteScreenWidget::HandleCreditsClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnCreditsRequested.Broadcast();
}
