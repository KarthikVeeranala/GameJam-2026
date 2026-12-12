#include "UI/JamCinematicOverlayWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Presentation/JamPresentationTypes.h"
#include "UI/JamUIPresentationHelpers.h"

UJamCinematicOverlayWidget::UJamCinematicOverlayWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UJamCinematicOverlayWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamCinematicOverlayWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (Btn_Skip)
	{
		Btn_Skip->OnClicked.AddUniqueDynamic(this, &UJamCinematicOverlayWidget::HandleSkipClicked);
	}
	ApplyPresentationDefaults();
}

void UJamCinematicOverlayWidget::ApplyPresentationDefaults()
{
	if (Border_Scrim)
	{
		Border_Scrim->SetBrushColor(JamPresentationPalette::Charcoal(FMath::Clamp(ScrimAlpha, 0.0f, 0.85f)));
	}
	if (Border_GoldRule)
	{
		Border_GoldRule->SetBrushColor(JamPresentationPalette::AntiqueGold(0.75f));
	}

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_IndexLabel, ChapterHeadingFont, JamPresentationPalette::AntiqueGold());
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_LeadLine, QuoteItalicFont, JamPresentationPalette::Ivory(0.95f));
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_SecondLine, QuoteItalicFont, JamPresentationPalette::Ivory(0.95f));
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_MainTitleSmall, TitleSerifFont, JamPresentationPalette::AntiqueGold());
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_MainTitleBeginnings, TitleSerifFont, JamPresentationPalette::Ivory());
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_ChapterTitle, ChapterHeadingFont, JamPresentationPalette::Ivory());
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_QuoteLine, QuoteItalicFont, JamPresentationPalette::Ivory(0.90f));
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_Tagline, QuoteItalicFont, JamPresentationPalette::AntiqueGold());
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_SkipHint, BodyFont, JamPresentationPalette::SlateBlue(0.85f));
}

void UJamCinematicOverlayWidget::ShowOpeningTitle(float AutoFinishDuration, bool bAllowSkip)
{
	ActiveMode = EJamCinematicOverlayMode::OpeningTitle;
	bCanSkip = bAllowSkip;
	bHasCompletedCurrent = false;
	ElapsedTime = 0.0f;
	TargetDuration = FMath::Max(0.5f, AutoFinishDuration);

	if (Txt_IndexLabel) { Txt_IndexLabel->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_ChapterTitle) { Txt_ChapterTitle->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_QuoteLine) { Txt_QuoteLine->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_SecondLine) { Txt_SecondLine->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_Tagline) { Txt_Tagline->SetVisibility(ESlateVisibility::Collapsed); }

	if (Txt_LeadLine)
	{
		Txt_LeadLine->SetText(FText::FromString(TEXT("Nothing begins as something great.")));
		Txt_LeadLine->SetVisibility(ESlateVisibility::HitTestInvisible);
		Txt_LeadLine->SetRenderOpacity(0.0f);
	}
	if (Txt_MainTitleSmall)
	{
		Txt_MainTitleSmall->SetText(FText::FromString(TEXT("S M A L L")));
		Txt_MainTitleSmall->SetVisibility(ESlateVisibility::HitTestInvisible);
		Txt_MainTitleSmall->SetRenderOpacity(0.0f);
	}
	if (Txt_MainTitleBeginnings)
	{
		Txt_MainTitleBeginnings->SetText(FText::FromString(TEXT("BEGINNINGS")));
		Txt_MainTitleBeginnings->SetVisibility(ESlateVisibility::HitTestInvisible);
		Txt_MainTitleBeginnings->SetRenderOpacity(0.0f);
	}
	if (Border_GoldRule)
	{
		Border_GoldRule->SetVisibility(ESlateVisibility::HitTestInvisible);
		Border_GoldRule->SetRenderOpacity(0.0f);
	}
	if (Btn_Skip)
	{
		Btn_Skip->SetVisibility(bCanSkip ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Txt_SkipHint)
	{
		Txt_SkipHint->SetText(FText::FromString(TEXT("[ESC / SPACE] Skip")));
		Txt_SkipHint->SetVisibility(bCanSkip ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	SetVisibility(ESlateVisibility::Visible);
	SetRenderOpacity(1.0f);
	UpdateTimedReveal(0.0f);
}

void UJamCinematicOverlayWidget::ShowChapterIntro(const FJamChapterPresentationEntry& Chapter, float AutoFinishDuration, bool bAllowSkip)
{
	ActiveMode = EJamCinematicOverlayMode::ChapterIntro;
	bCanSkip = bAllowSkip;
	bHasCompletedCurrent = false;
	ElapsedTime = 0.0f;
	TargetDuration = FMath::Max(0.5f, AutoFinishDuration);

	if (Txt_LeadLine) { Txt_LeadLine->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_SecondLine) { Txt_SecondLine->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_MainTitleSmall) { Txt_MainTitleSmall->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_MainTitleBeginnings) { Txt_MainTitleBeginnings->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_Tagline) { Txt_Tagline->SetVisibility(ESlateVisibility::Collapsed); }

	if (Txt_IndexLabel)
	{
		Txt_IndexLabel->SetText(Chapter.ChapterIndexText);
		Txt_IndexLabel->SetVisibility(ESlateVisibility::HitTestInvisible);
		Txt_IndexLabel->SetRenderOpacity(1.0f);
	}
	if (Border_GoldRule)
	{
		Border_GoldRule->SetVisibility(ESlateVisibility::HitTestInvisible);
		Border_GoldRule->SetRenderOpacity(0.85f);
	}
	if (Txt_ChapterTitle)
	{
		Txt_ChapterTitle->SetText(Chapter.ChapterTitle);
		Txt_ChapterTitle->SetVisibility(ESlateVisibility::HitTestInvisible);
		Txt_ChapterTitle->SetRenderOpacity(1.0f);
	}
	if (Txt_QuoteLine)
	{
		Txt_QuoteLine->SetText(Chapter.ChapterLine);
		Txt_QuoteLine->SetVisibility(ESlateVisibility::HitTestInvisible);
		Txt_QuoteLine->SetRenderOpacity(1.0f);
	}
	if (Btn_Skip)
	{
		Btn_Skip->SetVisibility(bCanSkip ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Txt_SkipHint)
	{
		Txt_SkipHint->SetText(FText::FromString(TEXT("[ESC / SPACE] Skip")));
		Txt_SkipHint->SetVisibility(bCanSkip ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	SetVisibility(ESlateVisibility::Visible);
	SetRenderOpacity(1.0f);
}

void UJamCinematicOverlayWidget::ShowEndingTitle(float AutoFinishDuration, bool bAllowSkip)
{
	ActiveMode = EJamCinematicOverlayMode::EndingTitle;
	bCanSkip = bAllowSkip;
	bHasCompletedCurrent = false;
	ElapsedTime = 0.0f;
	TargetDuration = FMath::Max(1.0f, AutoFinishDuration);

	if (Txt_IndexLabel) { Txt_IndexLabel->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_ChapterTitle) { Txt_ChapterTitle->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_QuoteLine) { Txt_QuoteLine->SetVisibility(ESlateVisibility::Collapsed); }

	if (Txt_LeadLine)
	{
		Txt_LeadLine->SetText(FText::FromString(TEXT("It was never about how far you had come.")));
		Txt_LeadLine->SetVisibility(ESlateVisibility::HitTestInvisible);
		Txt_LeadLine->SetRenderOpacity(0.0f);
	}
	if (Txt_SecondLine)
	{
		Txt_SecondLine->SetText(FText::FromString(TEXT("It was about what had begun.")));
		Txt_SecondLine->SetVisibility(ESlateVisibility::HitTestInvisible);
		Txt_SecondLine->SetRenderOpacity(0.0f);
	}
	if (Txt_MainTitleSmall)
	{
		Txt_MainTitleSmall->SetText(FText::FromString(TEXT("S M A L L")));
		Txt_MainTitleSmall->SetVisibility(ESlateVisibility::HitTestInvisible);
		Txt_MainTitleSmall->SetRenderOpacity(0.0f);
	}
	if (Txt_MainTitleBeginnings)
	{
		Txt_MainTitleBeginnings->SetText(FText::FromString(TEXT("BEGINNINGS")));
		Txt_MainTitleBeginnings->SetVisibility(ESlateVisibility::HitTestInvisible);
		Txt_MainTitleBeginnings->SetRenderOpacity(0.0f);
	}
	if (Border_GoldRule)
	{
		Border_GoldRule->SetVisibility(ESlateVisibility::HitTestInvisible);
		Border_GoldRule->SetRenderOpacity(0.0f);
	}
	if (Txt_Tagline)
	{
		Txt_Tagline->SetText(FText::FromString(TEXT("And still, we begin.")));
		Txt_Tagline->SetVisibility(ESlateVisibility::HitTestInvisible);
		Txt_Tagline->SetRenderOpacity(0.0f);
	}
	if (Btn_Skip)
	{
		Btn_Skip->SetVisibility(bCanSkip ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
	if (Txt_SkipHint)
	{
		Txt_SkipHint->SetText(FText::FromString(TEXT("[ESC / SPACE] Skip")));
		Txt_SkipHint->SetVisibility(bCanSkip ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	SetVisibility(ESlateVisibility::Visible);
	SetRenderOpacity(1.0f);
	UpdateTimedReveal(0.0f);
}

void UJamCinematicOverlayWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (ActiveMode == EJamCinematicOverlayMode::Hidden || bHasCompletedCurrent)
	{
		return;
	}

	ElapsedTime += InDeltaTime;
	UpdateTimedReveal(ElapsedTime);

	if (ElapsedTime >= TargetDuration)
	{
		FinishOverlayInternal(false);
	}
}

void UJamCinematicOverlayWidget::UpdateTimedReveal(float Elapsed)
{
	auto FadeWindow = [](float T, float Start, float FadeInEnd) -> float
	{
		if (T <= Start) return 0.0f;
		if (T >= FadeInEnd) return 1.0f;
		return FMath::Clamp((T - Start) / FMath::Max(0.05f, FadeInEnd - Start), 0.0f, 1.0f);
	};

	const float GlobalFadeOut = (Elapsed > TargetDuration - 0.7f)
		? FMath::Clamp((TargetDuration - Elapsed) / 0.7f, 0.0f, 1.0f)
		: 1.0f;

	if (ActiveMode == EJamCinematicOverlayMode::OpeningTitle)
	{
		const float LeadAlpha = FadeWindow(Elapsed, 0.2f, 1.4f);
		const float TitleAlpha = FadeWindow(Elapsed, 2.2f, 3.6f);
		if (Txt_LeadLine) { Txt_LeadLine->SetRenderOpacity(LeadAlpha * GlobalFadeOut); }
		if (Border_GoldRule) { Border_GoldRule->SetRenderOpacity(TitleAlpha * 0.85f * GlobalFadeOut); }
		if (Txt_MainTitleSmall) { Txt_MainTitleSmall->SetRenderOpacity(TitleAlpha * GlobalFadeOut); }
		if (Txt_MainTitleBeginnings) { Txt_MainTitleBeginnings->SetRenderOpacity(TitleAlpha * GlobalFadeOut); }
		if (Border_Scrim) { Border_Scrim->SetRenderOpacity(GlobalFadeOut); }
	}
	else if (ActiveMode == EJamCinematicOverlayMode::ChapterIntro)
	{
		const float FadeIn = FadeWindow(Elapsed, 0.0f, 0.65f);
		SetRenderOpacity(FadeIn * GlobalFadeOut);
	}
	else if (ActiveMode == EJamCinematicOverlayMode::EndingTitle)
	{
		const float Line1Alpha = FadeWindow(Elapsed, 0.3f, 1.5f);
		const float Line2Alpha = FadeWindow(Elapsed, 2.0f, 3.2f);
		const float TitleAlpha = FadeWindow(Elapsed, 4.0f, 5.4f);
		const float TagAlpha = FadeWindow(Elapsed, 6.0f, 7.2f);

		if (Txt_LeadLine) { Txt_LeadLine->SetRenderOpacity(Line1Alpha * GlobalFadeOut); }
		if (Txt_SecondLine) { Txt_SecondLine->SetRenderOpacity(Line2Alpha * GlobalFadeOut); }
		if (Border_GoldRule) { Border_GoldRule->SetRenderOpacity(TitleAlpha * 0.85f * GlobalFadeOut); }
		if (Txt_MainTitleSmall) { Txt_MainTitleSmall->SetRenderOpacity(TitleAlpha * GlobalFadeOut); }
		if (Txt_MainTitleBeginnings) { Txt_MainTitleBeginnings->SetRenderOpacity(TitleAlpha * GlobalFadeOut); }
		if (Txt_Tagline) { Txt_Tagline->SetRenderOpacity(TagAlpha * GlobalFadeOut); }
		if (Border_Scrim) { Border_Scrim->SetRenderOpacity(GlobalFadeOut); }
	}
}

FReply UJamCinematicOverlayWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (ActiveMode != EJamCinematicOverlayMode::Hidden && bCanSkip && !InKeyEvent.IsRepeat())
	{
		const FKey Key = InKeyEvent.GetKey();
		if (Key == EKeys::Escape || Key == EKeys::SpaceBar)
		{
			SkipOverlay();
			return FReply::Handled();
		}
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UJamCinematicOverlayWidget::HandleSkipClicked()
{
	SkipOverlay();
}

void UJamCinematicOverlayWidget::SkipOverlay()
{
	if (!bCanSkip || ActiveMode == EJamCinematicOverlayMode::Hidden)
	{
		return;
	}
	FinishOverlayInternal(true);
}

void UJamCinematicOverlayWidget::HideOverlayImmediate()
{
	ActiveMode = EJamCinematicOverlayMode::Hidden;
	bHasCompletedCurrent = true;
	SetVisibility(ESlateVisibility::Collapsed);
}

void UJamCinematicOverlayWidget::FinishOverlayInternal(bool bWasSkipped)
{
	if (bHasCompletedCurrent)
	{
		return;
	}
	bHasCompletedCurrent = true;
	ActiveMode = EJamCinematicOverlayMode::Hidden;
	SetVisibility(ESlateVisibility::Collapsed);
	OnOverlayFinished.Broadcast(bWasSkipped);
}
