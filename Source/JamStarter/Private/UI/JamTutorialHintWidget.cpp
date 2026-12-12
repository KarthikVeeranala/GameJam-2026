#include "UI/JamTutorialHintWidget.h"
#include "UI/JamUIPresentationHelpers.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UJamTutorialHintWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamTutorialHintWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ApplyPresentationDefaults();
}

void UJamTutorialHintWidget::NativeDestruct()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoExpireTimer);
	}
	Super::NativeDestruct();
}

void UJamTutorialHintWidget::ShowTutorial(FName MessageId, const FText& MessageText, float OverrideDurationSeconds, UTexture2D* OptionalIcon)
{
	ActiveMessageId = MessageId;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoExpireTimer);
		const float EffectiveDuration = OverrideDurationSeconds > 0.0f ? OverrideDurationSeconds : DefaultDisplayDuration;
		if (EffectiveDuration > 0.0f)
		{
			World->GetTimerManager().SetTimer(
				AutoExpireTimer,
				this,
				&UJamTutorialHintWidget::HandleAutoExpire,
				EffectiveDuration,
				false);
		}
	}

	if (Txt_TutorialMessage)
	{
		Txt_TutorialMessage->SetText(MessageText);
	}

	UTexture2D* IconToUse = OptionalIcon ? OptionalIcon : TutorialIconTexture.Get();
	if (Img_TutorialInputIcon)
	{
		if (IconToUse)
		{
			Img_TutorialInputIcon->SetBrushFromTexture(IconToUse, true);
			Img_TutorialInputIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_TutorialInputIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	if (UIActionSound)
	{
		PlaySound(UIActionSound);
	}
}

void UJamTutorialHintWidget::ClearTutorial(FName MessageId)
{
	if (!MessageId.IsNone() && ActiveMessageId != MessageId)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(AutoExpireTimer);
	}
	ActiveMessageId = NAME_None;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UJamTutorialHintWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		OuterTutorialBorder,
		InnerTutorialBorder,
		PanelOuterBrushAsset,
		PanelInnerBrushAsset,
		CustomBackgroundTexture,
		PanelNineSliceMargin,
		bUseOverridePanelBrush,
		OverridePanelBrush,
		PanelOpacity,
		ContentPadding);

	if (Img_TutorialInputIcon)
	{
		if (TutorialIconTexture)
		{
			Img_TutorialInputIcon->SetBrushFromTexture(TutorialIconTexture, true);
			Img_TutorialInputIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_TutorialInputIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_TutorialMessage, HeadingFont, PrimaryTextColor);
}

void UJamTutorialHintWidget::HandleAutoExpire()
{
	ClearTutorial(NAME_None);
}
