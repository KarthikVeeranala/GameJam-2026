#include "UI/JamFallbackHUDWidget.h"
#include "Core/JamPuzzleTypes.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/JamPuzzlePlayerController.h"
#include "Player/ManipulationComponent.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"
#include "World/PropertyBlock.h"

TSharedRef<SWidget> UJamFallbackHUDWidget::RebuildWidget()
{
	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	const FSlateFontInfo HeaderFont = FCoreStyle::GetDefaultFontStyle("Bold", 13);
	const FSlateFontInfo BodyFont = FCoreStyle::GetDefaultFontStyle("Regular", 11);
	const FSlateFontInfo ModalTitleFont = FCoreStyle::GetDefaultFontStyle("Bold", 20);

	return SNew(SOverlay)
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		.Padding(FMargin(16.0f, 12.0f))
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(FLinearColor(0.03f, 0.04f, 0.06f, 0.72f))
			.Padding(FMargin(12.0f, 8.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetTopStatusText)))
					.Font(HeaderFont)
					.ColorAndOpacity(FSlateColor(FLinearColor(0.45f, 0.92f, 0.98f, 1.0f)))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 4.0f, 0.0f, 0.0f))
				[
					SNew(STextBlock)
					.Text(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetTargetAndPromptText)))
					.Font(BodyFont)
					.ColorAndOpacity(TAttribute<FSlateColor>::Create(TAttribute<FSlateColor>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetTargetAndPromptColor)))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(FMargin(0.0f, 4.0f, 0.0f, 0.0f))
				[
					SNew(STextBlock)
					.Text(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetControlsHintText)))
					.Font(BodyFont)
					.ColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.88f, 0.40f, 1.0f)))
				]
			]
		]

		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.Visibility(TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetModalVisibility)))
			.BorderImage(WhiteBrush)
			.BorderBackgroundColor(FLinearColor(0.04f, 0.05f, 0.08f, 0.90f))
			.Padding(FMargin(28.0f, 22.0f))
			[
				SNew(SBox)
				.MinDesiredWidth(380.0f)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetModalTitleText)))
						.Font(ModalTitleFont)
						.ColorAndOpacity(FSlateColor(FLinearColor::White))
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.0f, 8.0f, 0.0f, 16.0f))
					[
						SNew(STextBlock)
						.Text(TAttribute<FText>::Create(TAttribute<FText>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetModalSubtitleText)))
						.Font(BodyFont)
						.ColorAndOpacity(FSlateColor(FLinearColor(0.85f, 0.88f, 0.92f, 1.0f)))
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.0f, 4.0f))
					[
						SNew(SButton)
						.Visibility(TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetDismissTutorialButtonVisibility)))
						.OnClicked(FOnClicked::CreateUObject(this, &UJamFallbackHUDWidget::HandleDismissTutorialClicked))
						.ContentPadding(FMargin(20.0f, 8.0f))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("Got It (Esc)"))).Font(HeaderFont)
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.0f, 4.0f))
					[
						SNew(SButton)
						.Visibility(TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetResumeButtonVisibility)))
						.OnClicked(FOnClicked::CreateUObject(this, &UJamFallbackHUDWidget::HandleResumeClicked))
						.ContentPadding(FMargin(20.0f, 8.0f))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("Resume (Esc)"))).Font(HeaderFont)
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.0f, 4.0f))
					[
						SNew(SButton)
						.Visibility(TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetContinueButtonVisibility)))
						.OnClicked(FOnClicked::CreateUObject(this, &UJamFallbackHUDWidget::HandleContinueClicked))
						.ContentPadding(FMargin(20.0f, 8.0f))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("Continue to Next Chamber"))).Font(HeaderFont)
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.0f, 4.0f))
					[
						SNew(SButton)
						.Visibility(TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetRetryButtonVisibility)))
						.OnClicked(FOnClicked::CreateUObject(this, &UJamFallbackHUDWidget::HandleRetryClicked))
						.ContentPadding(FMargin(20.0f, 8.0f))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("Retry Room (R)"))).Font(HeaderFont)
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.0f, 4.0f))
					[
						SNew(SButton)
						.Visibility(TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetReplayButtonVisibility)))
						.OnClicked(FOnClicked::CreateUObject(this, &UJamFallbackHUDWidget::HandleReplayClicked))
						.ContentPadding(FMargin(20.0f, 8.0f))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("Play Again (New Run)"))).Font(HeaderFont)
						]
					]
					+ SVerticalBox::Slot()
					.AutoHeight()
					.HAlign(HAlign_Center)
					.Padding(FMargin(0.0f, 4.0f))
					[
						SNew(SButton)
						.Visibility(TAttribute<EVisibility>::Create(TAttribute<EVisibility>::FGetter::CreateUObject(this, &UJamFallbackHUDWidget::GetMainMenuButtonVisibility)))
						.OnClicked(FOnClicked::CreateUObject(this, &UJamFallbackHUDWidget::HandleMainMenuClicked))
						.ContentPadding(FMargin(20.0f, 8.0f))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("Return to Main Menu"))).Font(HeaderFont)
						]
					]
				]
			]
		];
}

UJamRunSubsystem* UJamFallbackHUDWidget::GetRunSubsystem() const
{
	const UWorld* World = GetWorld();
	const UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UJamRunSubsystem>() : nullptr;
}

AJamPuzzlePlayerController* UJamFallbackHUDWidget::GetPuzzleController() const
{
	return Cast<AJamPuzzlePlayerController>(GetOwningPlayer());
}

FText UJamFallbackHUDWidget::GetTopStatusText() const
{
	const UJamRunSubsystem* RunSub = GetRunSubsystem();
	if (!RunSub)
	{
		return FText::FromString(TEXT("Loading Run State..."));
	}

	const AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(GetOwningPlayerPawn());
	const UManipulationComponent* Manip = JamChar ? JamChar->GetManipulationComponent() : nullptr;
	const FString SelectedText = Manip ? JamPuzzleUtils::GetPropertyDisplayText(Manip->GetSelectedProperty()) : TEXT("N/A");

	return FText::FromString(FString::Printf(
		TEXT("Room %d/%d (%s)  |  Points: %d  |  Selected: %s  |  Groups -> X:%s  T:%s  O:%s"),
		RunSub->GetCurrentRoomNumber(),
		RunSub->GetTotalRoomCount(),
		*RunSub->GetCurrentRoomDisplayName().ToString(),
		RunSub->GetManipulationPoints(),
		*SelectedText,
		*JamPuzzleUtils::GetPropertyDisplayText(RunSub->GetGroupProperty(EPuzzleGroup::X)),
		*JamPuzzleUtils::GetPropertyDisplayText(RunSub->GetGroupProperty(EPuzzleGroup::Triangle)),
		*JamPuzzleUtils::GetPropertyDisplayText(RunSub->GetGroupProperty(EPuzzleGroup::Circle))));
}

FText UJamFallbackHUDWidget::GetTargetAndPromptText() const
{
	const AJamPuzzlePlayerController* PC = GetPuzzleController();
	const AJamPuzzleCharacter* JamChar = Cast<AJamPuzzleCharacter>(GetOwningPlayerPawn());
	const UManipulationComponent* Manip = JamChar ? JamChar->GetManipulationComponent() : nullptr;

	if (PC && PC->IsCameraOverviewActive())
	{
		return FText::FromString(TEXT("[MAP OVERVIEW] Mouse Scroll: Pan  |  Ctrl + Scroll / Up-Down: Zoom  |  [Tab]: Return to Play Camera"));
	}

	if (!Manip)
	{
		return FText::FromString(TEXT("Target: Unavailable"));
	}

	FString Line;
	const FManipulationPreviewState Preview = Manip->GetCurrentPreviewState();
	if (Preview.bHasDirectTarget)
	{
		Line = FString::Printf(
			TEXT("Target: %s (%s) -> %s  |  Cost: %d  |  Living Group: %d  |  %s"),
			*JamPuzzleUtils::GetGroupSymbolText(Preview.TargetGroup),
			*JamPuzzleUtils::GetPropertyDisplayText(Preview.CurrentProperty),
			*JamPuzzleUtils::GetPropertyDisplayText(Preview.PreviewProperty),
			Preview.PointCost,
			Preview.AffectedLivingBlockCount,
			*JamPuzzleUtils::GetRejectionDisplayText(Preview.RejectionReason));
	}
	else
	{
		Line = FString::Printf(TEXT("Target: %s"), *JamPuzzleUtils::GetRejectionDisplayText(Preview.RejectionReason));
	}

	if (JamChar)
	{
		const FString StairwellHint = JamChar->GetWallStairwellHintText();
		if (!StairwellHint.IsEmpty())
		{
			Line += FString::Printf(TEXT("  |  %s"), *StairwellHint);
		}
	}

	if (Manip->IsHoldingBlock())
	{
		const APropertyBlock* Held = Manip->GetHeldBlock();
		Line += FString::Printf(TEXT("  |  HOLDING: %s CUBE ([A/D] Slide, [E] Release)"), Held ? *JamPuzzleUtils::GetGroupSymbolText(Held->GetGroup()) : TEXT("GREEN"));
	}
	else if (!Manip->GetLastFeedbackMessage().IsEmpty())
	{
		Line += FString::Printf(TEXT("  |  [%s]"), *Manip->GetLastFeedbackMessage());
	}

	return FText::FromString(Line);
}

FSlateColor UJamFallbackHUDWidget::GetTargetAndPromptColor() const
{
	const AJamPuzzlePlayerController* PC = GetPuzzleController();
	if (PC && PC->IsCameraOverviewActive())
	{
		return FSlateColor(FLinearColor(1.0f, 0.65f, 0.20f, 1.0f));
	}
	return FSlateColor(FLinearColor::White);
}

FText UJamFallbackHUDWidget::GetControlsHintText() const
{
	return FText::FromString(TEXT("[A/D] Move/Slide  [W/S] Wall Stairs  [Space] Jump  [1/2/3] Select  [LMB] Apply  [E] Grab/Break  [Tab] Overview  [R] Retry  [Esc] Pause"));
}

EVisibility UJamFallbackHUDWidget::GetModalVisibility() const
{
	const UJamRunSubsystem* RunSub = GetRunSubsystem();
	if (!RunSub)
	{
		return EVisibility::Collapsed;
	}
	return (RunSub->IsTutorialModalActive() || RunSub->GetRoomLifecycleState() != ERoomLifecycleState::Playing)
		? EVisibility::Visible
		: EVisibility::Collapsed;
}

FText UJamFallbackHUDWidget::GetModalTitleText() const
{
	const UJamRunSubsystem* RunSub = GetRunSubsystem();
	if (!RunSub)
	{
		return FText::GetEmpty();
	}
	if (RunSub->IsTutorialModalActive())
	{
		return RunSub->GetActiveTutorialDefinition().DisplayTitle;
	}

	switch (RunSub->GetRoomLifecycleState())
	{
	case ERoomLifecycleState::Paused:
		return FText::FromString(TEXT("PAUSED"));
	case ERoomLifecycleState::Failed:
		return FText::FromString(TEXT("CHAMBER FAILED"));
	case ERoomLifecycleState::Completed:
		return FText::FromString(TEXT("CHAMBER COMPLETE"));
	case ERoomLifecycleState::CampaignCompleted:
		return FText::FromString(TEXT("CAMPAIGN COMPLETE"));
	default:
		return FText::GetEmpty();
	}
}

FText UJamFallbackHUDWidget::GetModalSubtitleText() const
{
	const UJamRunSubsystem* RunSub = GetRunSubsystem();
	if (!RunSub)
	{
		return FText::GetEmpty();
	}
	if (RunSub->IsTutorialModalActive())
	{
		const FTutorialDefinition Def = RunSub->GetActiveTutorialDefinition();
		return FText::FromString(FString::Printf(TEXT("%s\n\n%s"),
			*Def.ExplanationText.ToString(),
			*Def.InputInstructions.ToString()));
	}

	switch (RunSub->GetRoomLifecycleState())
	{
	case ERoomLifecycleState::Paused:
		return FText::FromString(FString::Printf(TEXT("Room %d/%d — %d Manipulation Points Remaining"),
			RunSub->GetCurrentRoomNumber(), RunSub->GetTotalRoomCount(), RunSub->GetManipulationPoints()));
	case ERoomLifecycleState::Failed:
		return RunSub->GetLastFailureMessage();
	case ERoomLifecycleState::Completed:
		return FText::FromString(FString::Printf(TEXT("Remaining Points: %d"), RunSub->GetManipulationPoints()));
	case ERoomLifecycleState::CampaignCompleted:
		return FText::FromString(FString::Printf(TEXT("Cleared all %d rooms with %d points remaining!"),
			RunSub->GetTotalRoomCount(), RunSub->GetManipulationPoints()));
	default:
		return FText::GetEmpty();
	}
}

EVisibility UJamFallbackHUDWidget::GetResumeButtonVisibility() const
{
	const UJamRunSubsystem* RunSub = GetRunSubsystem();
	return (RunSub && !RunSub->IsTutorialModalActive() && RunSub->IsPaused()) ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility UJamFallbackHUDWidget::GetRetryButtonVisibility() const
{
	const UJamRunSubsystem* RunSub = GetRunSubsystem();
	if (!RunSub || RunSub->IsTutorialModalActive())
	{
		return EVisibility::Collapsed;
	}
	const ERoomLifecycleState State = RunSub->GetRoomLifecycleState();
	return (State == ERoomLifecycleState::Paused || State == ERoomLifecycleState::Failed || State == ERoomLifecycleState::CampaignCompleted)
		? EVisibility::Visible
		: EVisibility::Collapsed;
}

EVisibility UJamFallbackHUDWidget::GetContinueButtonVisibility() const
{
	const UJamRunSubsystem* RunSub = GetRunSubsystem();
	return (RunSub && !RunSub->IsTutorialModalActive() && RunSub->GetRoomLifecycleState() == ERoomLifecycleState::Completed && RunSub->ShouldRequireConfirmationToAdvance())
		? EVisibility::Visible
		: EVisibility::Collapsed;
}

EVisibility UJamFallbackHUDWidget::GetReplayButtonVisibility() const
{
	const UJamRunSubsystem* RunSub = GetRunSubsystem();
	return (RunSub && !RunSub->IsTutorialModalActive() && RunSub->GetRoomLifecycleState() == ERoomLifecycleState::CampaignCompleted)
		? EVisibility::Visible
		: EVisibility::Collapsed;
}

EVisibility UJamFallbackHUDWidget::GetMainMenuButtonVisibility() const
{
	const UJamRunSubsystem* RunSub = GetRunSubsystem();
	return (RunSub && !RunSub->IsTutorialModalActive() && RunSub->HasMainMenuMap()) ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility UJamFallbackHUDWidget::GetDismissTutorialButtonVisibility() const
{
	const UJamRunSubsystem* RunSub = GetRunSubsystem();
	return (RunSub && RunSub->IsTutorialModalActive()) ? EVisibility::Visible : EVisibility::Collapsed;
}

FReply UJamFallbackHUDWidget::HandleResumeClicked()
{
	if (UJamRunSubsystem* RunSub = GetRunSubsystem())
	{
		RunSub->RequestResume();
	}
	return FReply::Handled();
}

FReply UJamFallbackHUDWidget::HandleRetryClicked()
{
	if (UJamRunSubsystem* RunSub = GetRunSubsystem())
	{
		RunSub->RequestRetryCurrentRoom();
	}
	return FReply::Handled();
}

FReply UJamFallbackHUDWidget::HandleContinueClicked()
{
	if (UJamRunSubsystem* RunSub = GetRunSubsystem())
	{
		RunSub->AdvanceFromCompletedRoom();
	}
	return FReply::Handled();
}

FReply UJamFallbackHUDWidget::HandleReplayClicked()
{
	if (UJamRunSubsystem* RunSub = GetRunSubsystem())
	{
		RunSub->ReplayCampaign();
	}
	return FReply::Handled();
}

FReply UJamFallbackHUDWidget::HandleMainMenuClicked()
{
	if (UJamRunSubsystem* RunSub = GetRunSubsystem())
	{
		RunSub->ReturnToMainMenu();
	}
	return FReply::Handled();
}

FReply UJamFallbackHUDWidget::HandleDismissTutorialClicked()
{
	if (UJamRunSubsystem* RunSub = GetRunSubsystem())
	{
		RunSub->DismissActiveTutorial();
	}
	return FReply::Handled();
}
