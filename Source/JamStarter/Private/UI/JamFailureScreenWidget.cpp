#include "UI/JamFailureScreenWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "UI/JamUIPresentationHelpers.h"

UJamFailureScreenWidget::UJamFailureScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
	FailureHeadingText = FText::FromString(TEXT("CHAMBER FAILED"));
}

void UJamFailureScreenWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamFailureScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_RetryRoom)
	{
		Btn_RetryRoom->OnClicked.AddUniqueDynamic(this, &UJamFailureScreenWidget::HandleRetryClicked);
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
		Btn_PreviousRoom->OnClicked.AddUniqueDynamic(this, &UJamFailureScreenWidget::HandlePreviousRoomClicked);
	}
	if (Btn_ReturnMainMenu)
	{
		Btn_ReturnMainMenu->OnClicked.AddUniqueDynamic(this, &UJamFailureScreenWidget::HandleMainMenuClicked);
	}

	ApplyPresentationDefaults();
}

void UJamFailureScreenWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_FailureOuter, Border_FailureInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomPanelTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, ContentPadding);

	if (Img_FailureIcon)
	{
		if (FailureIconTexture)
		{
			Img_FailureIcon->SetBrushFromTexture(FailureIconTexture, true);
			Img_FailureIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_FailureIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Txt_FailureHeading)
	{
		Txt_FailureHeading->SetText(FailureHeadingText);
	}
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_FailureHeading, HeadingFont, FailureAccentColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_FailureReasonType, BodyFont, FailureAccentColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_FailureMessage, BodyFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_RoomInfo, BodyFont, SecondaryTextColor, true);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_RetryRoom, Txt_RetryLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_PreviousRoom, Txt_PreviousRoomLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_ReturnMainMenu, Txt_MainMenuLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin);
}

void UJamFailureScreenWidget::SetFailureData(ERoomFailureReason Reason, const FText& FailureMessage, int32 RoomNumber, int32 TotalRooms, const FText& RoomName, bool bCanReturnToMainMenu)
{
	if (Txt_FailureHeading)
	{
		Txt_FailureHeading->SetText(FailureHeadingText);
	}
	if (Txt_FailureReasonType)
	{
		Txt_FailureReasonType->SetText(FText::FromString(FString::Printf(
			TEXT("Reason: %s"),
			*JamUIPresentationHelpers::GetFailureReasonDisplayLabel(Reason))));
	}
	if (Txt_FailureMessage)
	{
		const FString Msg = FailureMessage.IsEmpty()
			? TEXT("You fell out of bounds or triggered a hazard.")
			: FailureMessage.ToString();
		Txt_FailureMessage->SetText(FText::FromString(Msg));
	}
	if (Txt_RoomInfo)
	{
		const FString NamePart = RoomName.IsEmpty() ? TEXT("") : FString::Printf(TEXT(" — %s"), *RoomName.ToString());
		Txt_RoomInfo->SetText(FText::FromString(FString::Printf(
			TEXT("Chamber %02d / %02d%s  |  Retry restores chamber entry state."),
			RoomNumber, TotalRooms, *NamePart)));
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
}

void UJamFailureScreenWidget::FocusInitialButton()
{
	if (Btn_RetryRoom && Btn_RetryRoom->GetIsEnabled())
	{
		Btn_RetryRoom->SetKeyboardFocus();
	}
}

void UJamFailureScreenWidget::HandleRetryClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnRetryRequested.Broadcast();
}

void UJamFailureScreenWidget::HandlePreviousRoomClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnPreviousRoomRequested.Broadcast();
}

void UJamFailureScreenWidget::HandleMainMenuClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnMainMenuRequested.Broadcast();
}
