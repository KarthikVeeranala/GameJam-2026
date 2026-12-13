#include "UI/JamControlsScreenWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Player/JamPuzzleCharacter.h"
#include "Player/ManipulationComponent.h"
#include "UI/JamUIPresentationHelpers.h"

UJamControlsScreenWidget::UJamControlsScreenWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UJamControlsScreenWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
	RefreshDynamicGameplayInfo();
}

void UJamControlsScreenWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Btn_Back)
	{
		Btn_Back->OnClicked.AddUniqueDynamic(this, &UJamControlsScreenWidget::HandleBackClicked);
	}

	ApplyPresentationDefaults();
	RefreshDynamicGameplayInfo();
}

FReply UJamControlsScreenWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && !InKeyEvent.IsRepeat())
	{
		HandleBackClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UJamControlsScreenWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_ControlsOuter, Border_ControlsInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, ContentPadding);

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_ControlsHeading, HeadingFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_MovementBody, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_ManipulationBody, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_UtilityBody, BodyFont, SecondaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_RulesBody, BodyFont, SecondaryTextColor, true);

	if (Img_MousePromptIcon)
	{
		if (MousePromptTexture)
		{
			Img_MousePromptIcon->SetBrushFromTexture(MousePromptTexture, false);
			Img_MousePromptIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_MousePromptIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Back, Txt_BackLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin, FMargin(18.0f, 8.0f, 18.0f, 8.0f));
}

void UJamControlsScreenWidget::RefreshDynamicGameplayInfo()
{
	int32 ChangeCost = 1;
	float DirectRangeCm = 300.0f;
	float GrabRadiusCm = 300.0f;

	if (const UWorld* World = GetWorld())
	{
		if (const UGameInstance* GI = World->GetGameInstance())
		{
			if (const UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
			{
				ChangeCost = RunSub->GetChangeCost();
			}
		}

		if (const AJamPuzzleCharacter* Char = Cast<AJamPuzzleCharacter>(UGameplayStatics::GetPlayerCharacter(World, 0)))
		{
			if (const UManipulationComponent* LiveManip = Char->GetManipulationComponent())
			{
				DirectRangeCm = LiveManip->GetDirectManipulationRange();
				GrabRadiusCm = LiveManip->GetMaxGrabRadius();
			}
		}
		else if (const UManipulationComponent* DefaultManip = GetDefault<UManipulationComponent>())
		{
			DirectRangeCm = DefaultManip->GetDirectManipulationRange();
			GrabRadiusCm = DefaultManip->GetMaxGrabRadius();
		}
	}
	else if (const UManipulationComponent* DefaultManip = GetDefault<UManipulationComponent>())
	{
		DirectRangeCm = DefaultManip->GetDirectManipulationRange();
		GrabRadiusCm = DefaultManip->GetMaxGrabRadius();
	}

	if (Txt_MovementBody)
	{
		Txt_MovementBody->SetText(FText::FromString(TEXT(
			"[A / D]   Move horizontally\n"
			"[Space]   Jump\n"
			"[W]       Enter upward wall stairwell\n"
			"[S]       Descend wall stairwell")));
	}

	if (Txt_ManipulationBody)
	{
		const FString ManipText = FString::Printf(TEXT(
			"[Mouse]   Aim laser (Range: %.0f cm, clear line of sight)\n"
			"[1] RED — Destructible  |  [2] BLUE — Standable  |  [3] GREEN — Movable (unlocked progressively)\n"
			"[LMB]     Confirm group change (Cost: %d pt)  —  Gold-bordered blocks lock permanently\n"
			"[E]       Break targeted RED block, or grab/drop adjacent GREEN cube (within %.0f cm)\n"
			"[A / D]   Push/pull held GREEN cube across floors, ramps, ledges; [W / S] carry on wall stairs"),
			DirectRangeCm, ChangeCost, GrabRadiusCm);
		Txt_ManipulationBody->SetText(FText::FromString(ManipText));
	}

	if (Txt_UtilityBody)
	{
		Txt_UtilityBody->SetText(FText::FromString(TEXT(
			"[Tab]                 Toggle room overview camera\n"
			"[Mouse Wheel]         Pan overview horizontally\n"
			"[Ctrl + Wheel / \u2191\u2193]  Zoom overview camera in / out\n"
			"[R]                   Retry current chamber snapshot\n"
			"[Esc]                 Pause, dismiss Field Guide, or go back")));
	}

	if (Txt_RulesBody)
	{
		Txt_RulesBody->SetText(FText::FromString(TEXT(
			"• Blocks sharing a symbol (X, \u25B3, \u25CB) form one linked group whose property persists across rooms.\n"
			"• Permanently locked blocks keep their locked property while remaining valid group targets.\n"
			"• Green cubes obey gravity, can be jumped over safely, and activate Hold / Timed plates.\n"
			"• Latch plates stay ON once pressed; Hold plates require a Green cube; Timed plates reset when cleared.\n"
			"• Replay unlocked tutorials anytime via Pause -> Tutorials. Zero points alone never fails a room.")));
	}
}

void UJamControlsScreenWidget::FocusInitialButton()
{
	if (Btn_Back && Btn_Back->GetIsEnabled())
	{
		Btn_Back->SetKeyboardFocus();
	}
}

void UJamControlsScreenWidget::HandleBackClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnControlsClosed.Broadcast();
}
