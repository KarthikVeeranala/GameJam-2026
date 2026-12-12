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
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		// Only handle Back in non-paused menu contexts where IA_Pause is not active, or notify host cleanly.
		const UWorld* World = GetWorld();
		if (World && !UGameplayStatics::IsGamePaused(World))
		{
			HandleBackClicked();
			return FReply::Handled();
		}
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UJamControlsScreenWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_ControlsOuter, Border_ControlsInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomBackgroundTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, ContentPadding);

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_ControlsHeading, HeadingFont, PrimaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_MovementBody, BodyFont, SecondaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_ManipulationBody, BodyFont, SecondaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_UtilityBody, BodyFont, SecondaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_RulesBody, BodyFont, SecondaryTextColor);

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
			"[1]       Select RED — Destructible\n"
			"[2]       Select BLUE — Standable\n"
			"[3]       Select GREEN — Movable\n"
			"[LMB]     Confirm property change (Cost: %d pt per group change)\n"
			"[E]       Destroy targeted RED block or attach/release GREEN block (within %.0f cm)\n"
			"[A / D]   Push or pull attached GREEN block along its platform"),
			DirectRangeCm, ChangeCost, GrabRadiusCm);
		Txt_ManipulationBody->SetText(FText::FromString(ManipText));
	}

	if (Txt_UtilityBody)
	{
		Txt_UtilityBody->SetText(FText::FromString(TEXT(
			"[Tab]         Toggle room overview camera\n"
			"[Mouse Wheel] Pan overview horizontally\n"
			"[R]           Retry current chamber\n"
			"[Esc]         Pause or resume")));
	}

	if (Txt_RulesBody)
	{
		Txt_RulesBody->SetText(FText::FromString(TEXT(
			"• Blocks sharing a symbol (X, \u25B3, \u25CB) belong to the same linked group.\n"
			"• Changing one group updates all of its living blocks simultaneously.\n"
			"• Destruction (Red) and repositioning (Green) affect individual instances only.\n"
			"• Linked group properties and remaining points persist across chambers.\n"
			"• Retry restores only the current chamber's entry snapshot.")));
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
