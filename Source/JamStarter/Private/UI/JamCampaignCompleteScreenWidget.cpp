#include "UI/JamCampaignCompleteScreenWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "UI/JamUIPresentationHelpers.h"

UJamCampaignCompleteScreenWidget::UJamCampaignCompleteScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
	CampaignHeadingText = FText::FromString(TEXT("CAMPAIGN COMPLETED"));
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
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_CampaignHeading, HeadingFont, AccentColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_RoomsCompletedValue, BodyFont, PrimaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_FinalPointsValue, HeadingFont, PrimaryTextColor);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_PlayAgain, Txt_PlayAgainLabel, HeadingFont, PrimaryTextColor,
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
	if (Txt_RoomsCompletedValue)
	{
		Txt_RoomsCompletedValue->SetText(FText::FromString(FString::Printf(
			TEXT("Chambers Completed: %02d"), FMath::Max(0, CompletedRooms))));
	}
	if (Txt_FinalPointsValue)
	{
		Txt_FinalPointsValue->SetText(FText::FromString(FString::Printf(
			TEXT("Final Remaining Manipulation Points: %02d"), FMath::Max(0, FinalRemainingPoints))));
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
