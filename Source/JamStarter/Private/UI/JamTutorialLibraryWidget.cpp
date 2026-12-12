#include "UI/JamTutorialLibraryWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "UI/JamUIPresentationHelpers.h"

void UJamTutorialEntryButtonProxy::HandleClicked()
{
	if (UJamTutorialLibraryWidget* Owner = OwnerWidget.Get())
	{
		Owner->NotifyEntrySelected(TutorialId);
	}
}

UJamTutorialLibraryWidget::UJamTutorialLibraryWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UJamTutorialLibraryWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamTutorialLibraryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Back)
	{
		Btn_Back->OnClicked.AddUniqueDynamic(this, &UJamTutorialLibraryWidget::HandleBackClicked);
	}

	ApplyPresentationDefaults();
	RefreshTutorialEntries();
}

void UJamTutorialLibraryWidget::NativeDestruct()
{
	if (Btn_Back)
	{
		Btn_Back->OnClicked.RemoveDynamic(this, &UJamTutorialLibraryWidget::HandleBackClicked);
	}
	EntryProxies.Reset();
	EntryButtons.Reset();
	Super::NativeDestruct();
}

FReply UJamTutorialLibraryWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && !InKeyEvent.IsRepeat())
	{
		HandleBackClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UJamTutorialLibraryWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_LibraryOuter, Border_LibraryInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, ContentPadding);

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_LibraryHeading, HeadingFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_LibrarySubtitle, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_EmptyLibraryNotice, BodyFont, SecondaryTextColor, true);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Back, Txt_BackLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin, FMargin(18.0f, 8.0f, 18.0f, 8.0f));
}

void UJamTutorialLibraryWidget::RefreshTutorialEntries()
{
	EntryProxies.Reset();
	EntryButtons.Reset();

	if (Box_TutorialEntries)
	{
		Box_TutorialEntries->ClearChildren();
	}

	TArray<FTutorialDefinition> Replayable;
	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GI = World->GetGameInstance())
		{
			if (const UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
			{
				Replayable = RunSub->GetReplayableTutorials();
			}
		}
	}

	const bool bHasEntries = Replayable.Num() > 0;
	if (Txt_EmptyLibraryNotice)
	{
		Txt_EmptyLibraryNotice->SetText(FText::FromString(TEXT("No mechanics introduced yet in this run. Explore further to unlock Field Guide entries.")));
		Txt_EmptyLibraryNotice->SetVisibility(bHasEntries ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	if (!Box_TutorialEntries || !WidgetTree)
	{
		return;
	}

	for (const FTutorialDefinition& Def : Replayable)
	{
		UButton* EntryBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		UTextBlock* EntryLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		if (!EntryBtn || !EntryLabel)
		{
			continue;
		}

		const FString DisplayTitle = Def.DisplayTitle.IsEmpty() ? Def.TutorialId.ToString() : Def.DisplayTitle.ToString();
		EntryLabel->SetText(FText::FromString(FString::Printf(TEXT("Replay: %s"), *DisplayTitle)));
		EntryBtn->AddChild(EntryLabel);

		JamUIPresentationHelpers::ApplyButtonPresentation(
			EntryBtn, EntryLabel, BodyFont, PrimaryTextColor,
			ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
			CustomButtonTexture, ButtonNineSliceMargin, FMargin(14.0f, 7.0f, 14.0f, 7.0f));

		UJamTutorialEntryButtonProxy* Proxy = NewObject<UJamTutorialEntryButtonProxy>(this);
		Proxy->TutorialId = Def.TutorialId;
		Proxy->OwnerWidget = this;
		EntryBtn->OnClicked.AddUniqueDynamic(Proxy, &UJamTutorialEntryButtonProxy::HandleClicked);

		EntryProxies.Add(Proxy);
		EntryButtons.Add(EntryBtn);

		if (UVerticalBoxSlot* BoxSlot = Box_TutorialEntries->AddChildToVerticalBox(EntryBtn))
		{
			BoxSlot->SetPadding(FMargin(0.0f, 3.0f, 0.0f, 3.0f));
			BoxSlot->SetHorizontalAlignment(HAlign_Fill);
		}
	}
}

void UJamTutorialLibraryWidget::FocusInitialButton()
{
	if (EntryButtons.Num() > 0 && IsValid(EntryButtons[0]) && EntryButtons[0]->GetIsEnabled())
	{
		EntryButtons[0]->SetKeyboardFocus();
		return;
	}
	if (Btn_Back && Btn_Back->GetIsEnabled())
	{
		Btn_Back->SetKeyboardFocus();
	}
}

void UJamTutorialLibraryWidget::NotifyEntrySelected(FName TutorialId)
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnTutorialReplayRequested.Broadcast(TutorialId);
}

void UJamTutorialLibraryWidget::HandleBackClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnLibraryClosed.Broadcast();
}
