#include "UI/JamRoomCompleteScreenWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Presentation/JamPresentationTypes.h"
#include "UI/JamUIPresentationHelpers.h"

UJamRoomCompleteScreenWidget::UJamRoomCompleteScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
	RoomCompleteHeadingText = FText::FromString(TEXT("CHAMBER COMPLETE"));
	PrimaryTextColor = JamPresentationPalette::Ivory();
	SecondaryTextColor = JamPresentationPalette::MutedIvory();
	RewardAccentColor = JamPresentationPalette::AntiqueGold();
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
	if (!Btn_RetryPractice && Btn_Continue)
	{
		JamUIPresentationHelpers::InsertSiblingButtonAfter(
			this,
			Btn_Continue,
			Btn_RetryPractice,
			Txt_RetryPracticeLabel,
			TEXT("Btn_RetryPractice"),
			TEXT("Txt_RetryPracticeLabel"),
			FText::FromString(TEXT("RETRY PRACTICE")),
			HeadingFont,
			PrimaryTextColor,
			ButtonDefaultBrushAsset,
			ButtonHoverBrushAsset,
			ButtonPressedBrushAsset,
			CustomButtonTexture,
			ButtonNineSliceMargin);
	}
	if (Btn_RetryPractice)
	{
		Btn_RetryPractice->OnClicked.AddUniqueDynamic(this, &UJamRoomCompleteScreenWidget::HandleRetryClicked);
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
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_RoomCompleteHeading, HeadingFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_CompletedRoomInfo, BodyFont, JamPresentationPalette::AntiqueGold(), true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_EntryEnergyValue, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PointsSpentValue, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PointsRemainingValue, BodyFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_RewardEarned, BodyFont, RewardAccentColor, true);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Continue, Txt_ContinueLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_RetryPractice, Txt_RetryPracticeLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_ReturnMainMenu, Txt_MainMenuLabel, HeadingFont, SecondaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);
}

void UJamRoomCompleteScreenWidget::SetRoomCompleteData(int32 RoomNumber, int32 TotalRooms, const FText& RoomName, int32 SpentInRoom, int32 RemainingPoints, int32 RewardPoints, bool bShowContinueButton, bool bCanReturnToMainMenu)
{
	int32 EntryEnergy = FMath::Max(0, RemainingPoints - RewardPoints + SpentInRoom);
	bool bIsReplay = false;
	FText ResolvedTitle = RoomName;

	if (const UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		const FJamRoomEnergySummary Summary = Pres->GetLastRoomEnergySummary();
		bIsReplay = Summary.bIsReplay;
		if (Summary.EntryEnergy > 0 || SpentInRoom == Summary.ConsumedEnergy)
		{
			EntryEnergy = Summary.EntryEnergy;
		}
		if (!Summary.ChapterTitle.IsEmpty() && RoomName.IsEmpty())
		{
			ResolvedTitle = Summary.ChapterTitle;
		}
	}

	if (Txt_RoomCompleteHeading)
	{
		Txt_RoomCompleteHeading->SetText(bIsReplay
			? FText::FromString(TEXT("PRACTICE CHAMBER COMPLETE"))
			: RoomCompleteHeadingText);
	}
	if (Txt_CompletedRoomInfo)
	{
		const FString NamePart = ResolvedTitle.IsEmpty() ? TEXT("") : FString::Printf(TEXT(" — %s"), *ResolvedTitle.ToString());
		Txt_CompletedRoomInfo->SetText(FText::FromString(FString::Printf(
			TEXT("Chamber %02d / %02d%s"), RoomNumber, TotalRooms, *NamePart)));
	}
	if (Txt_EntryEnergyValue)
	{
		Txt_EntryEnergyValue->SetText(FText::FromString(FString::Printf(
			TEXT("Entry Resonance Energy: %02d"), EntryEnergy)));
	}
	if (Txt_PointsSpentValue)
	{
		Txt_PointsSpentValue->SetText(FText::FromString(FString::Printf(
			TEXT("Energy Consumed: %02d"), FMath::Max(0, SpentInRoom))));
	}
	if (Txt_PointsRemainingValue)
	{
		Txt_PointsRemainingValue->SetText(FText::FromString(FString::Printf(
			TEXT("Energy Carried Forward: %02d"), FMath::Max(0, RemainingPoints))));
	}
	if (Txt_RewardEarned)
	{
		if (bIsReplay)
		{
			Txt_RewardEarned->SetText(FText::FromString(TEXT("Practice Mode — Active campaign progress preserved.")));
			Txt_RewardEarned->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else if (RewardPoints > 0)
		{
			Txt_RewardEarned->SetText(FText::FromString(FString::Printf(TEXT("Energy Recovered: +%d"), RewardPoints)));
			Txt_RewardEarned->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Txt_RewardEarned->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (Btn_Continue)
	{
		Btn_Continue->SetVisibility(bShowContinueButton && !bIsReplay ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Btn_RetryPractice)
	{
		Btn_RetryPractice->SetVisibility(bIsReplay ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Txt_ContinueLabel && bShowContinueButton && !bIsReplay)
	{
		Txt_ContinueLabel->SetText(FText::FromString(TEXT("CONTINUE JOURNEY")));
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
		return;
	}
	if (Btn_RetryPractice && Btn_RetryPractice->GetVisibility() == ESlateVisibility::Visible)
	{
		Btn_RetryPractice->SetKeyboardFocus();
		return;
	}
}

void UJamRoomCompleteScreenWidget::HandleContinueClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnContinueRequested.Broadcast();
}

void UJamRoomCompleteScreenWidget::HandleRetryClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnRetryRequested.Broadcast();
}

void UJamRoomCompleteScreenWidget::HandleMainMenuClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnMainMenuRequested.Broadcast();
}
