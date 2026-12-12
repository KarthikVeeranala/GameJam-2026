#include "UI/JamRoomCompleteScreenWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "UI/JamUIPresentationHelpers.h"

UJamRoomCompleteScreenWidget::UJamRoomCompleteScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
	RoomCompleteHeadingText = FText::FromString(TEXT("CHAMBER CLEARED"));
}

void UJamRoomCompleteScreenWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamRoomCompleteScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Continue)
	{
		Btn_Continue->OnClicked.AddUniqueDynamic(this, &UJamRoomCompleteScreenWidget::HandleContinueClicked);
	}
	if (Btn_ReturnMainMenu)
	{
		Btn_ReturnMainMenu->OnClicked.AddUniqueDynamic(this, &UJamRoomCompleteScreenWidget::HandleMainMenuClicked);
	}

	ApplyPresentationDefaults();
}

void UJamRoomCompleteScreenWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_RoomCompleteOuter, Border_RoomCompleteInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomPanelTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, ContentPadding);

	if (Img_CompleteIcon)
	{
		if (CompleteIconTexture)
		{
			Img_CompleteIcon->SetBrushFromTexture(CompleteIconTexture, true);
			Img_CompleteIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_CompleteIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Txt_RoomCompleteHeading)
	{
		Txt_RoomCompleteHeading->SetText(RoomCompleteHeadingText);
	}
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_RoomCompleteHeading, HeadingFont, PrimaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_CompletedRoomInfo, BodyFont, PrimaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PointsSpentValue, BodyFont, SecondaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PointsRemainingValue, BodyFont, PrimaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_RewardEarned, BodyFont, RewardAccentColor);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Continue, Txt_ContinueLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_ReturnMainMenu, Txt_MainMenuLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);
}

void UJamRoomCompleteScreenWidget::SetRoomCompleteData(int32 RoomNumber, int32 TotalRooms, const FText& RoomName, int32 SpentInRoom, int32 RemainingPoints, int32 RewardPoints, bool bShowContinueButton, bool bCanReturnToMainMenu)
{
	if (Txt_RoomCompleteHeading)
	{
		Txt_RoomCompleteHeading->SetText(RoomCompleteHeadingText);
	}
	if (Txt_CompletedRoomInfo)
	{
		const FString NamePart = RoomName.IsEmpty() ? TEXT("") : FString::Printf(TEXT(" — %s"), *RoomName.ToString());
		Txt_CompletedRoomInfo->SetText(FText::FromString(FString::Printf(
			TEXT("Chamber %02d / %02d%s"), RoomNumber, TotalRooms, *NamePart)));
	}
	if (Txt_PointsSpentValue)
	{
		Txt_PointsSpentValue->SetText(FText::FromString(FString::Printf(
			TEXT("Points Spent in Chamber: %02d"), FMath::Max(0, SpentInRoom))));
	}
	if (Txt_PointsRemainingValue)
	{
		Txt_PointsRemainingValue->SetText(FText::FromString(FString::Printf(
			TEXT("Points Remaining: %02d"), FMath::Max(0, RemainingPoints))));
	}
	if (Txt_RewardEarned)
	{
		if (RewardPoints > 0)
		{
			Txt_RewardEarned->SetText(FText::FromString(FString::Printf(TEXT("Completion Reward: +%d pt"), RewardPoints)));
			Txt_RewardEarned->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Txt_RewardEarned->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (Btn_Continue)
	{
		Btn_Continue->SetVisibility(bShowContinueButton ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Btn_ReturnMainMenu)
	{
		Btn_ReturnMainMenu->SetVisibility(bCanReturnToMainMenu ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UJamRoomCompleteScreenWidget::FocusInitialButton()
{
	if (Btn_Continue && Btn_Continue->GetVisibility() == ESlateVisibility::Visible)
	{
		Btn_Continue->SetKeyboardFocus();
	}
}

void UJamRoomCompleteScreenWidget::HandleContinueClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnContinueRequested.Broadcast();
}

void UJamRoomCompleteScreenWidget::HandleMainMenuClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnMainMenuRequested.Broadcast();
}
