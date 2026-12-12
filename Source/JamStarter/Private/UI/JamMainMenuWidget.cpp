#include "UI/JamMainMenuWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Core/JamAudioSubsystem.h"
#include "Core/JamRunSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UI/JamControlsScreenWidget.h"
#include "UI/JamUIPresentationHelpers.h"

UJamMainMenuWidget::UJamMainMenuWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
	GameTitleText = FText::FromString(TEXT("SMALL BEGINNINGS"));
	GameSubtitleText = FText::FromString(TEXT("Architectural 2.5D Puzzle Platformer"));
	FooterHintText = FText::FromString(TEXT("Placeholder Title — Theme Prototype Build"));
}

void UJamMainMenuWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamMainMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UJamAudioSubsystem* AudioSub = UJamAudioSubsystem::Get(this))
	{
		AudioSub->StopChamberAmbient();
	}

	if (Btn_Play)
	{
		Btn_Play->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandlePlayClicked);
		Btn_Play->OnHovered.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleButtonHovered);
	}
	if (Btn_Controls)
	{
		Btn_Controls->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleControlsClicked);
		Btn_Controls->OnHovered.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleButtonHovered);
	}
	if (Btn_Quit)
	{
		Btn_Quit->OnClicked.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleQuitClicked);
		Btn_Quit->OnHovered.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleButtonHovered);
	}
	if (ControlsScreenHost)
	{
		ControlsScreenHost->OnControlsClosed.AddUniqueDynamic(this, &UJamMainMenuWidget::HandleControlsClosed);
	}

	ApplyPresentationDefaults();
	ShowControlsScreen(false);
	FocusInitialButton();
}

void UJamMainMenuWidget::NativeDestruct()
{
	if (ControlsScreenHost)
	{
		ControlsScreenHost->OnControlsClosed.RemoveDynamic(this, &UJamMainMenuWidget::HandleControlsClosed);
	}
	Super::NativeDestruct();
}

FReply UJamMainMenuWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		if (!InKeyEvent.IsRepeat() && IsControlsScreenOpen())
		{
			ShowControlsScreen(false);
		}
		// Never quit or pass Esc through from root Main Menu.
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UJamMainMenuWidget::ApplyPresentationDefaults()
{
	if (Img_Background)
	{
		if (BackgroundTexture)
		{
			Img_Background->SetBrushFromTexture(BackgroundTexture, false);
			Img_Background->SetColorAndOpacity(BackgroundTint);
			Img_Background->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_Background->SetVisibility(bTransparentWorldBackdrop ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		}
	}

	if (Border_BackdropTint)
	{
		Border_BackdropTint->SetBrushColor(FLinearColor(0.03f, 0.04f, 0.06f, FMath::Clamp(BackdropDimAlpha, 0.0f, 1.0f)));
	}

	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_MainCardOuter, Border_MainCardInner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		CustomPanelTexture, PanelNineSliceMargin, bUseOverridePanelBrush, OverridePanelBrush, PanelOpacity, ContentPadding);

	if (Img_TitleLogo)
	{
		if (TitleLogoTexture)
		{
			Img_TitleLogo->SetBrushFromTexture(TitleLogoTexture, true);
			Img_TitleLogo->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_TitleLogo->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Txt_GameTitle)
	{
		Txt_GameTitle->SetText(GameTitleText);
		JamUIPresentationHelpers::ApplyFontIfValid(Txt_GameTitle, TitleFont, PrimaryTextColor);
	}
	if (Txt_GameSubtitle)
	{
		Txt_GameSubtitle->SetText(GameSubtitleText);
		Txt_GameSubtitle->SetVisibility(GameSubtitleText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		JamUIPresentationHelpers::ApplyFontIfValid(Txt_GameSubtitle, BodyFont, SecondaryTextColor);
	}
	if (Txt_FooterHint)
	{
		Txt_FooterHint->SetText(FooterHintText);
		Txt_FooterHint->SetVisibility(FooterHintText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		JamUIPresentationHelpers::ApplyFontIfValid(Txt_FooterHint, BodyFont, SecondaryTextColor);
	}

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Play, Txt_PlayLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin, FMargin(24.0f, 11.0f, 24.0f, 11.0f));

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Controls, Txt_ControlsLabel, HeadingFont, PrimaryTextColor,
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin, FMargin(24.0f, 11.0f, 24.0f, 11.0f));

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Quit, Txt_QuitLabel, HeadingFont, PrimaryTextColor,
		QuitButtonBrushAsset ? QuitButtonBrushAsset.Get() : ButtonDefaultBrushAsset.Get(),
		ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		CustomButtonTexture, ButtonNineSliceMargin, FMargin(24.0f, 11.0f, 24.0f, 11.0f));

	if (ControlsScreenHost)
	{
		ControlsScreenHost->PanelOuterBrushAsset = PanelOuterBrushAsset;
		ControlsScreenHost->PanelInnerBrushAsset = PanelInnerBrushAsset;
		ControlsScreenHost->ButtonDefaultBrushAsset = ButtonDefaultBrushAsset;
		ControlsScreenHost->ButtonHoverBrushAsset = ButtonHoverBrushAsset;
		ControlsScreenHost->ButtonPressedBrushAsset = ButtonPressedBrushAsset;
		ControlsScreenHost->CustomBackgroundTexture = CustomPanelTexture;
		ControlsScreenHost->CustomButtonTexture = CustomButtonTexture;
		ControlsScreenHost->UIClickSound = UIClickSound;
		ControlsScreenHost->ApplyPresentationDefaults();
	}
}

void UJamMainMenuWidget::ShowControlsScreen(bool bShow)
{
	if (ControlsScreenHost)
	{
		if (bShow)
		{
			ControlsScreenHost->RefreshDynamicGameplayInfo();
			ControlsScreenHost->SetVisibility(ESlateVisibility::Visible);
			ControlsScreenHost->FocusInitialButton();
		}
		else
		{
			ControlsScreenHost->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Border_MainCardOuter)
	{
		Border_MainCardOuter->SetVisibility(bShow ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}

	if (!bShow)
	{
		FocusInitialButton();
	}
}

bool UJamMainMenuWidget::IsControlsScreenOpen() const
{
	return ControlsScreenHost && ControlsScreenHost->GetVisibility() == ESlateVisibility::Visible;
}

void UJamMainMenuWidget::FocusInitialButton()
{
	if (IsControlsScreenOpen() && ControlsScreenHost)
	{
		ControlsScreenHost->FocusInitialButton();
	}
	else if (Btn_Play && Btn_Play->GetIsEnabled())
	{
		Btn_Play->SetKeyboardFocus();
	}
}

void UJamMainMenuWidget::TriggerPlayAction()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	if (const UWorld* World = GetWorld())
	{
		if (UGameInstance* GI = World->GetGameInstance())
		{
			if (UJamRunSubsystem* RunSub = GI->GetSubsystem<UJamRunSubsystem>())
			{
				RunSub->SetMainMenuMapName(TEXT("L_MainMenu"));
				RunSub->StartNewRun(true);
			}
		}
	}
}

void UJamMainMenuWidget::TriggerQuitAction()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

void UJamMainMenuWidget::HandlePlayClicked()
{
	TriggerPlayAction();
}

void UJamMainMenuWidget::HandleControlsClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ShowControlsScreen(true);
}

void UJamMainMenuWidget::HandleQuitClicked()
{
	TriggerQuitAction();
}

void UJamMainMenuWidget::HandleControlsClosed()
{
	ShowControlsScreen(false);
}

void UJamMainMenuWidget::HandleButtonHovered()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIHoverSound);
}
