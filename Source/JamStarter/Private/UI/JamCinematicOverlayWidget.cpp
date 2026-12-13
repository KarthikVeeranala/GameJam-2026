#include "UI/JamCinematicOverlayWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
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
	EnsureRuntimeSubtitleAndLetterbox();
	ApplyPresentationDefaults();
}

void UJamCinematicOverlayWidget::EnsureRuntimeSubtitleAndLetterbox()
{
	if (bRuntimeAuxWidgetsBuilt || !WidgetTree || !WidgetTree->RootWidget)
	{
		return;
	}
	bRuntimeAuxWidgetsBuilt = true;

	UCanvasPanel* RootCanvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	UOverlay* RootOverlay = Cast<UOverlay>(WidgetTree->RootWidget);
	if (!RootCanvas && !RootOverlay)
	{
		return;
	}

	auto AddAuxBar = [this, RootCanvas, RootOverlay](const FName Name, bool bTop) -> UBorder*
	{
		UBorder* Bar = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
		if (!Bar)
		{
			return nullptr;
		}
		Bar->SetBrushColor(FLinearColor(0.03f, 0.04f, 0.05f, 0.96f));
		Bar->SetVisibility(ESlateVisibility::Collapsed);
		if (RootCanvas)
		{
			if (UCanvasPanelSlot* BarCanvasSlot = RootCanvas->AddChildToCanvas(Bar))
			{
				BarCanvasSlot->SetAnchors(bTop ? FAnchors(0.0f, 0.0f, 1.0f, 0.0f) : FAnchors(0.0f, 1.0f, 1.0f, 1.0f));
				BarCanvasSlot->SetOffsets(bTop ? FMargin(0.0f, 0.0f, 0.0f, 54.0f) : FMargin(0.0f, -54.0f, 0.0f, 54.0f));
				BarCanvasSlot->SetZOrder(2);
			}
		}
		else if (RootOverlay)
		{
			if (UOverlaySlot* BarOverlaySlot = RootOverlay->AddChildToOverlay(Bar))
			{
				BarOverlaySlot->SetHorizontalAlignment(HAlign_Fill);
				BarOverlaySlot->SetVerticalAlignment(bTop ? VAlign_Top : VAlign_Bottom);
				BarOverlaySlot->SetPadding(FMargin(0.0f));
			}
		}
		return Bar;
	};

	if (!Border_LetterboxTop)
	{
		Border_LetterboxTop = AddAuxBar(TEXT("Border_LetterboxTopRuntime"), true);
	}
	if (!Border_LetterboxBottom)
	{
		Border_LetterboxBottom = AddAuxBar(TEXT("Border_LetterboxBottomRuntime"), false);
	}

	if (!Border_Subtitle && !Txt_Subtitle)
	{
		Border_Subtitle = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Border_SubtitleRuntime"));
		Txt_Subtitle = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Txt_SubtitleRuntime"));
		if (Border_Subtitle && Txt_Subtitle)
		{
			Border_Subtitle->SetBrushColor(JamPresentationPalette::Charcoal(0.84f));
			Border_Subtitle->SetPadding(FMargin(26.0f, 11.0f, 26.0f, 11.0f));
			Border_Subtitle->SetContent(Txt_Subtitle);
			Border_Subtitle->SetVisibility(ESlateVisibility::Collapsed);

			Txt_Subtitle->SetJustification(ETextJustify::Center);
			Txt_Subtitle->SetAutoWrapText(true);

			if (RootCanvas)
			{
				if (UCanvasPanelSlot* SubCanvasSlot = RootCanvas->AddChildToCanvas(Border_Subtitle))
				{
					SubCanvasSlot->SetAnchors(FAnchors(0.5f, 1.0f, 0.5f, 1.0f));
					SubCanvasSlot->SetAlignment(FVector2D(0.5f, 1.0f));
					SubCanvasSlot->SetPosition(FVector2D(0.0f, -84.0f));
					SubCanvasSlot->SetAutoSize(true);
					SubCanvasSlot->SetZOrder(25);
				}
			}
			else if (RootOverlay)
			{
				if (UOverlaySlot* SubOverlaySlot = RootOverlay->AddChildToOverlay(Border_Subtitle))
				{
					SubOverlaySlot->SetHorizontalAlignment(HAlign_Center);
					SubOverlaySlot->SetVerticalAlignment(VAlign_Bottom);
					SubOverlaySlot->SetPadding(FMargin(40.0f, 0.0f, 40.0f, 84.0f));
				}
			}
		}
	}
}

void UJamCinematicOverlayWidget::ApplyPresentationDefaults()
{
	if (Border_Scrim)
	{
		const float Alpha = (ScrimAlphaOverride >= 0.0f) ? ScrimAlphaOverride : FMath::Clamp(ScrimAlpha, 0.0f, 0.85f);
		Border_Scrim->SetBrushColor(JamPresentationPalette::Charcoal(Alpha));
		Border_Scrim->SetRenderOpacity(1.0f);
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
	if (Txt_Subtitle)
	{
		FSlateFontInfo SubFont = BodyFont.HasValidFont() ? BodyFont : QuoteItalicFont;
		if (SubFont.HasValidFont())
		{
			SubFont.Size = FMath::Max(18, SubFont.Size);
		}
		JamUIPresentationHelpers::ApplyFontIfValid(Txt_Subtitle, SubFont, JamPresentationPalette::Ivory(0.98f), true);
	}
	if (Border_Subtitle)
	{
		Border_Subtitle->SetBrushColor(JamPresentationPalette::Charcoal(0.84f));
	}
}

void UJamCinematicOverlayWidget::ShowLiveSequence(bool bAllowSkip, bool bShowLetterbox)
{
	EnsureRuntimeSubtitleAndLetterbox();
	ActiveMode = EJamCinematicOverlayMode::LiveSequence;
	bCanSkip = bAllowSkip;
	bHasCompletedCurrent = false;
	bUseExternalTimelineControl = true;
	ElapsedTime = 0.0f;
	TargetDuration = 0.0f;

	if (Txt_IndexLabel) { Txt_IndexLabel->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_LeadLine) { Txt_LeadLine->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_SecondLine) { Txt_SecondLine->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_MainTitleSmall) { Txt_MainTitleSmall->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_MainTitleBeginnings) { Txt_MainTitleBeginnings->SetVisibility(ESlateVisibility::Collapsed); }
	if (Border_GoldRule) { Border_GoldRule->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_ChapterTitle) { Txt_ChapterTitle->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_QuoteLine) { Txt_QuoteLine->SetVisibility(ESlateVisibility::Collapsed); }
	if (Txt_Tagline) { Txt_Tagline->SetVisibility(ESlateVisibility::Collapsed); }

	if (Border_Scrim)
	{
		const float Alpha = (ScrimAlphaOverride >= 0.0f) ? ScrimAlphaOverride : 0.0f;
		Border_Scrim->SetBrushColor(JamPresentationPalette::Charcoal(Alpha));
		Border_Scrim->SetRenderOpacity(1.0f);
	}
	if (Border_LetterboxTop)
	{
		Border_LetterboxTop->SetVisibility(bShowLetterbox ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (Border_LetterboxBottom)
	{
		Border_LetterboxBottom->SetVisibility(bShowLetterbox ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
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

void UJamCinematicOverlayWidget::SetSubtitleLine(const FText& InSubtitleText)
{
	EnsureRuntimeSubtitleAndLetterbox();
	CurrentSubtitleText = InSubtitleText;
	if (CurrentSubtitleText.IsEmpty())
	{
		ClearSubtitleLine();
		return;
	}

	if (Txt_Subtitle)
	{
		Txt_Subtitle->SetText(CurrentSubtitleText);
		Txt_Subtitle->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	if (Border_Subtitle)
	{
		Border_Subtitle->SetVisibility(ESlateVisibility::HitTestInvisible);
		Border_Subtitle->SetRenderOpacity(1.0f);
	}
}

void UJamCinematicOverlayWidget::ClearSubtitleLine()
{
	CurrentSubtitleText = FText::GetEmpty();
	if (Txt_Subtitle)
	{
		Txt_Subtitle->SetText(FText::GetEmpty());
		Txt_Subtitle->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (Border_Subtitle)
	{
		Border_Subtitle->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UJamCinematicOverlayWidget::SetScrimOpacityOverride(float InAlpha)
{
	ScrimAlphaOverride = FMath::Clamp(InAlpha, 0.0f, 1.0f);
	if (Border_Scrim)
	{
		Border_Scrim->SetBrushColor(JamPresentationPalette::Charcoal(ScrimAlphaOverride));
		Border_Scrim->SetRenderOpacity(1.0f);
	}
}

void UJamCinematicOverlayWidget::ShowOpeningTitle(float AutoFinishDuration, bool bAllowSkip)
{
	EnsureRuntimeSubtitleAndLetterbox();
	ClearSubtitleLine();
	ActiveMode = EJamCinematicOverlayMode::OpeningTitle;
	bCanSkip = bAllowSkip;
	bHasCompletedCurrent = false;
	bUseExternalTimelineControl = false;
	ScrimAlphaOverride = -1.0f;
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
	EnsureRuntimeSubtitleAndLetterbox();
	ClearSubtitleLine();
	ActiveMode = EJamCinematicOverlayMode::ChapterIntro;
	bCanSkip = bAllowSkip;
	bHasCompletedCurrent = false;
	bUseExternalTimelineControl = false;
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
	if (Border_Scrim)
	{
		const float TargetScrim = (ScrimAlphaOverride >= 0.0f) ? ScrimAlphaOverride : 0.34f;
		Border_Scrim->SetBrushColor(JamPresentationPalette::Charcoal(TargetScrim));
		Border_Scrim->SetRenderOpacity(1.0f);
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
	EnsureRuntimeSubtitleAndLetterbox();
	ClearSubtitleLine();
	ActiveMode = EJamCinematicOverlayMode::EndingTitle;
	bCanSkip = bAllowSkip;
	bHasCompletedCurrent = false;
	bUseExternalTimelineControl = false;
	ScrimAlphaOverride = -1.0f;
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
	AdvanceOverlayPresentation(InDeltaTime);
}

void UJamCinematicOverlayWidget::AdvanceOverlayPresentation(float InDeltaTime)
{
	if (ActiveMode == EJamCinematicOverlayMode::Hidden || bHasCompletedCurrent || bUseExternalTimelineControl)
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
		if (Border_Scrim)
		{
			const float BaseScrim = (ScrimAlphaOverride >= 0.0f) ? ScrimAlphaOverride : FMath::Clamp(ScrimAlpha, 0.0f, 0.85f);
			Border_Scrim->SetBrushColor(JamPresentationPalette::Charcoal(BaseScrim * GlobalFadeOut));
			Border_Scrim->SetRenderOpacity(1.0f);
		}
	}
	else if (ActiveMode == EJamCinematicOverlayMode::ChapterIntro)
	{
		const float FadeIn = FadeWindow(Elapsed, 0.0f, 0.55f);
		if (Border_Scrim)
		{
			const float TargetScrim = (ScrimAlphaOverride >= 0.0f) ? ScrimAlphaOverride : 0.36f;
			Border_Scrim->SetBrushColor(JamPresentationPalette::Charcoal(TargetScrim * FadeIn * GlobalFadeOut));
			Border_Scrim->SetRenderOpacity(1.0f);
		}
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
		if (Border_Scrim)
		{
			const float BaseScrim = (ScrimAlphaOverride >= 0.0f) ? ScrimAlphaOverride : FMath::Clamp(ScrimAlpha, 0.0f, 0.85f);
			Border_Scrim->SetBrushColor(JamPresentationPalette::Charcoal(BaseScrim * GlobalFadeOut));
			Border_Scrim->SetRenderOpacity(1.0f);
		}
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
	bUseExternalTimelineControl = false;
	ScrimAlphaOverride = -1.0f;
	ClearSubtitleLine();
	if (Border_LetterboxTop) { Border_LetterboxTop->SetVisibility(ESlateVisibility::Collapsed); }
	if (Border_LetterboxBottom) { Border_LetterboxBottom->SetVisibility(ESlateVisibility::Collapsed); }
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
	bUseExternalTimelineControl = false;
	ScrimAlphaOverride = -1.0f;
	ClearSubtitleLine();
	if (Border_LetterboxTop) { Border_LetterboxTop->SetVisibility(ESlateVisibility::Collapsed); }
	if (Border_LetterboxBottom) { Border_LetterboxBottom->SetVisibility(ESlateVisibility::Collapsed); }
	SetVisibility(ESlateVisibility::Collapsed);
	OnOverlayFinished.Broadcast(bWasSkipped);
}
