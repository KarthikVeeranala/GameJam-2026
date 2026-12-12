#include "UI/JamSelectChamberWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Presentation/JamPresentationTypes.h"
#include "UI/JamUIPresentationHelpers.h"

UJamSelectChamberWidget::UJamSelectChamberWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UJamSelectChamberWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamSelectChamberWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Chapter00) { Btn_Chapter00->OnClicked.AddUniqueDynamic(this, &UJamSelectChamberWidget::HandleChapter00); }
	if (Btn_Chapter01) { Btn_Chapter01->OnClicked.AddUniqueDynamic(this, &UJamSelectChamberWidget::HandleChapter01); }
	if (Btn_Chapter02) { Btn_Chapter02->OnClicked.AddUniqueDynamic(this, &UJamSelectChamberWidget::HandleChapter02); }
	if (Btn_Chapter03) { Btn_Chapter03->OnClicked.AddUniqueDynamic(this, &UJamSelectChamberWidget::HandleChapter03); }
	if (Btn_Chapter04) { Btn_Chapter04->OnClicked.AddUniqueDynamic(this, &UJamSelectChamberWidget::HandleChapter04); }
	if (Btn_Chapter05) { Btn_Chapter05->OnClicked.AddUniqueDynamic(this, &UJamSelectChamberWidget::HandleChapter05); }
	if (Btn_Chapter06) { Btn_Chapter06->OnClicked.AddUniqueDynamic(this, &UJamSelectChamberWidget::HandleChapter06); }
	if (Btn_Chapter07) { Btn_Chapter07->OnClicked.AddUniqueDynamic(this, &UJamSelectChamberWidget::HandleChapter07); }

	if (Btn_LaunchSelected)
	{
		Btn_LaunchSelected->OnClicked.AddUniqueDynamic(this, &UJamSelectChamberWidget::HandleLaunchClicked);
	}
	if (Btn_Back)
	{
		Btn_Back->OnClicked.AddUniqueDynamic(this, &UJamSelectChamberWidget::HandleBackClicked);
	}

	ApplyPresentationDefaults();
	RefreshChapterList();
}

void UJamSelectChamberWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_Outer, Border_Inner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		nullptr, FMargin(0.25f), false, FSlateBrush(), 0.96f, FMargin(28.0f, 22.0f, 28.0f, 22.0f));

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_Heading, HeadingFont, JamPresentationPalette::Ivory(), true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_Subtitle, BodyFont, JamPresentationPalette::MutedIvory(), true);
	if (Txt_SelectedTitle)
	{
		if (Txt_SelectedTitle->GetFont().FontObject == nullptr && HeadingFont.FontObject != nullptr)
		{
			Txt_SelectedTitle->SetFont(HeadingFont);
		}
		Txt_SelectedTitle->SetColorAndOpacity(FSlateColor(JamPresentationPalette::AntiqueGold()));
	}
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_SelectedLine, QuoteFont, JamPresentationPalette::Ivory(), true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_SelectedStatus, BodyFont, JamPresentationPalette::SlateBlue(), true);

	for (int32 i = 0; i < 8; ++i)
	{
		JamUIPresentationHelpers::ApplyButtonPresentation(
			GetChapterButton(i), GetChapterLabel(i), BodyFont, JamPresentationPalette::Ivory(),
			ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
			nullptr, FMargin(0.25f), FMargin(12.0f, 8.0f, 12.0f, 8.0f));
		if (UTextBlock* ChLbl = GetChapterLabel(i))
		{
			ChLbl->SetJustification(ETextJustify::Left);
		}
	}

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_LaunchSelected, Txt_LaunchLabel, HeadingFont, JamPresentationPalette::Ivory(),
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		nullptr, FMargin(0.25f), FMargin(20.0f, 10.0f, 20.0f, 10.0f));

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Back, Txt_BackLabel, BodyFont, JamPresentationPalette::MutedIvory(),
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		nullptr, FMargin(0.25f), FMargin(18.0f, 9.0f, 18.0f, 9.0f));
}

void UJamSelectChamberWidget::RefreshChapterList()
{
	UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this);
	if (!Pres)
	{
		return;
	}

	if (Txt_Heading)
	{
		Txt_Heading->SetText(FText::FromString(TEXT("SELECT CHAMBER")));
	}
	if (Txt_Subtitle)
	{
		Txt_Subtitle->SetText(FText::FromString(TEXT("Revisit unlocked chambers from their recorded entry state without altering campaign progression.")));
	}

	const TArray<FJamChapterPresentationEntry> Catalog = Pres->GetChapterCatalog();
	for (int32 i = 0; i < 8; ++i)
	{
		UButton* Btn = GetChapterButton(i);
		UTextBlock* Lbl = GetChapterLabel(i);
		if (!Catalog.IsValidIndex(i))
		{
			if (Btn) { Btn->SetVisibility(ESlateVisibility::Collapsed); }
			continue;
		}

		const FJamChapterPresentationEntry& Entry = Catalog[i];
		bool bUnlocked = false;
		bool bCompleted = false;
		bool bHasSnapshot = false;
		int32 BestSpend = INDEX_NONE;
		bool bMapAvailable = false;
		Pres->GetChapterProgressInfo(i, bUnlocked, bCompleted, bHasSnapshot, BestSpend, bMapAvailable);

		if (Btn)
		{
			Btn->SetVisibility(ESlateVisibility::Visible);
			Btn->SetIsEnabled(bMapAvailable);
		}
		if (Lbl)
		{
			FString StatusTag = TEXT("LOCKED");
			if (!bMapAvailable)
			{
				StatusTag = TEXT("SEALED");
			}
			else if (bCompleted)
			{
				StatusTag = (BestSpend >= 0) ? FString::Printf(TEXT("BEST %d PT"), BestSpend) : TEXT("CLEARED");
			}
			else if (bUnlocked)
			{
				StatusTag = TEXT("OPEN");
			}

			Lbl->SetText(FText::FromString(FString::Printf(TEXT("%s  —  %s   ·   %s"),
				*Entry.ChapterIndexText.ToString(),
				*Entry.ChapterTitle.ToString(),
				*StatusTag)));

			const FLinearColor TextColor = bUnlocked ? JamPresentationPalette::Ivory() : JamPresentationPalette::MutedIvory(0.92f);
			Lbl->SetColorAndOpacity(FSlateColor(TextColor));
		}
	}

	SelectChapterIndex(FMath::Clamp(SelectedChapterIndex, 0, FMath::Max(0, Catalog.Num() - 1)));
}

void UJamSelectChamberWidget::SelectChapterIndex(int32 ChapterIndex)
{
	SelectedChapterIndex = FMath::Clamp(ChapterIndex, 0, 7);
	UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this);
	if (!Pres)
	{
		return;
	}

	FJamChapterPresentationEntry Entry;
	if (!Pres->GetChapterByIndex(SelectedChapterIndex, Entry))
	{
		return;
	}

	bool bUnlocked = false;
	bool bCompleted = false;
	bool bHasSnapshot = false;
	int32 BestSpend = INDEX_NONE;
	bool bMapAvailable = false;
	Pres->GetChapterProgressInfo(SelectedChapterIndex, bUnlocked, bCompleted, bHasSnapshot, BestSpend, bMapAvailable);

	if (Txt_SelectedTitle)
	{
		Txt_SelectedTitle->SetText(FText::FromString(FString::Printf(TEXT("%s — %s"),
			*Entry.ChapterIndexText.ToString(), *Entry.ChapterTitle.ToString())));
	}
	if (Txt_SelectedLine)
	{
		Txt_SelectedLine->SetText(Entry.ChapterLine);
	}
	if (Txt_SelectedStatus)
	{
		if (!bMapAvailable)
		{
			Txt_SelectedStatus->SetText(FText::FromString(TEXT("Chamber map is not yet integrated in this build.")));
		}
		else if (!bUnlocked || !bHasSnapshot)
		{
			Txt_SelectedStatus->SetText(FText::FromString(TEXT("Locked — Reach this chamber in New Journey to record an entry snapshot.")));
		}
		else if (bCompleted && BestSpend >= 0)
		{
			Txt_SelectedStatus->SetText(FText::FromString(FString::Printf(TEXT("Completed  |  Best Verified Spend: %d Resonance Energy"), BestSpend)));
		}
		else
		{
			Txt_SelectedStatus->SetText(FText::FromString(TEXT("Available for isolated replay.")));
		}
	}
	if (Img_SelectedThumbnail)
	{
		UTexture2D* Thumb = !Entry.ThumbnailAssetPath.IsEmpty()
			? LoadObject<UTexture2D>(nullptr, *Entry.ThumbnailAssetPath)
			: nullptr;
		if (Thumb)
		{
			FSlateBrush ThumbBrush;
			ThumbBrush.SetResourceObject(Thumb);
			ThumbBrush.ImageSize = FVector2D(340.0f, 191.0f);
			ThumbBrush.DrawAs = ESlateBrushDrawType::Image;
			ThumbBrush.TintColor = FSlateColor(FLinearColor::White);
			Img_SelectedThumbnail->SetBrush(ThumbBrush);
			Img_SelectedThumbnail->SetDesiredSizeOverride(FVector2D(340.0f, 191.0f));
			Img_SelectedThumbnail->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_SelectedThumbnail->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (Btn_LaunchSelected)
	{
		const bool bCanReplay = bUnlocked && bHasSnapshot && bMapAvailable;
		Btn_LaunchSelected->SetIsEnabled(bCanReplay);
	}
	if (Txt_LaunchLabel)
	{
		Txt_LaunchLabel->SetText(FText::FromString((bUnlocked && bHasSnapshot && bMapAvailable) ? TEXT("REPLAY CHAMBER") : TEXT("LOCKED")));
	}
}

void UJamSelectChamberWidget::FocusInitialButton()
{
	if (Btn_LaunchSelected && Btn_LaunchSelected->GetIsEnabled())
	{
		Btn_LaunchSelected->SetKeyboardFocus();
	}
	else if (Btn_Back)
	{
		Btn_Back->SetKeyboardFocus();
	}
}

FReply UJamSelectChamberWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && !InKeyEvent.IsRepeat())
	{
		HandleBackClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UJamSelectChamberWidget::HandleLaunchClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		Pres->LaunchChamberReplay(SelectedChapterIndex);
	}
}

void UJamSelectChamberWidget::HandleBackClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnClosed.Broadcast();
}

UButton* UJamSelectChamberWidget::GetChapterButton(int32 Index) const
{
	switch (Index)
	{
	case 0: return Btn_Chapter00;
	case 1: return Btn_Chapter01;
	case 2: return Btn_Chapter02;
	case 3: return Btn_Chapter03;
	case 4: return Btn_Chapter04;
	case 5: return Btn_Chapter05;
	case 6: return Btn_Chapter06;
	case 7: return Btn_Chapter07;
	default: return nullptr;
	}
}

UTextBlock* UJamSelectChamberWidget::GetChapterLabel(int32 Index) const
{
	switch (Index)
	{
	case 0: return Txt_Chapter00;
	case 1: return Txt_Chapter01;
	case 2: return Txt_Chapter02;
	case 3: return Txt_Chapter03;
	case 4: return Txt_Chapter04;
	case 5: return Txt_Chapter05;
	case 6: return Txt_Chapter06;
	case 7: return Txt_Chapter07;
	default: return nullptr;
	}
}
