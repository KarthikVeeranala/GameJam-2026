#include "UI/JamSettingsWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Presentation/JamPresentationSubsystem.h"
#include "Presentation/JamPresentationTypes.h"
#include "UI/JamUIPresentationHelpers.h"

namespace
{
	static const FIntPoint GSupportedResolutions[] = {
		FIntPoint(1280, 720),
		FIntPoint(1600, 900),
		FIntPoint(1920, 1080),
		FIntPoint(2560, 1440)
	};

	static const int32 GSupportedMaxFPS[] = { 60, 30, 120, 0 };
}

UJamSettingsWidget::UJamSettingsWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UJamSettingsWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamSettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (Slider_Music) { Slider_Music->OnValueChanged.AddUniqueDynamic(this, &UJamSettingsWidget::HandleMusicChanged); }
	if (Slider_SFX) { Slider_SFX->OnValueChanged.AddUniqueDynamic(this, &UJamSettingsWidget::HandleSFXChanged); }
	if (Slider_Ambience) { Slider_Ambience->OnValueChanged.AddUniqueDynamic(this, &UJamSettingsWidget::HandleAmbienceChanged); }
	if (Slider_UI) { Slider_UI->OnValueChanged.AddUniqueDynamic(this, &UJamSettingsWidget::HandleUIChanged); }

	if (Btn_DisplayMode) { Btn_DisplayMode->OnClicked.AddUniqueDynamic(this, &UJamSettingsWidget::HandleCycleDisplayMode); }
	if (Btn_Resolution) { Btn_Resolution->OnClicked.AddUniqueDynamic(this, &UJamSettingsWidget::HandleCycleResolution); }
	if (Btn_Quality) { Btn_Quality->OnClicked.AddUniqueDynamic(this, &UJamSettingsWidget::HandleCycleQuality); }
	if (!Btn_MaxFPS && Btn_Quality)
	{
		JamUIPresentationHelpers::InsertSiblingButtonAfter(
			this,
			Btn_Quality,
			Btn_MaxFPS,
			Txt_MaxFPSLabel,
			TEXT("Btn_MaxFPS"),
			TEXT("Txt_MaxFPSLabel"),
			FText::FromString(TEXT("Frame Rate Limit: 60 FPS")),
			BodyFont,
			JamPresentationPalette::Ivory(),
			ButtonDefaultBrushAsset,
			ButtonHoverBrushAsset,
			ButtonPressedBrushAsset,
			nullptr,
			FMargin(0.25f),
			FMargin(16.0f, 9.0f, 16.0f, 9.0f));
	}
	if (Btn_MaxFPS) { Btn_MaxFPS->OnClicked.AddUniqueDynamic(this, &UJamSettingsWidget::HandleCycleMaxFPS); }
	if (Btn_Tutorials) { Btn_Tutorials->OnClicked.AddUniqueDynamic(this, &UJamSettingsWidget::HandleToggleTutorials); }
	if (Btn_ReducedEffects) { Btn_ReducedEffects->OnClicked.AddUniqueDynamic(this, &UJamSettingsWidget::HandleToggleReducedEffects); }
	if (!Btn_Cutscenes && Btn_ReducedEffects)
	{
		JamUIPresentationHelpers::InsertSiblingButtonAfter(
			this,
			Btn_ReducedEffects,
			Btn_Cutscenes,
			Txt_CutscenesLabel,
			TEXT("Btn_Cutscenes"),
			TEXT("Txt_CutscenesLabel"),
			FText::FromString(TEXT("Play Cutscenes: On")),
			BodyFont,
			JamPresentationPalette::Ivory(),
			ButtonDefaultBrushAsset,
			ButtonHoverBrushAsset,
			ButtonPressedBrushAsset,
			nullptr,
			FMargin(0.25f),
			FMargin(16.0f, 9.0f, 16.0f, 9.0f));
	}
	if (Btn_Cutscenes) { Btn_Cutscenes->OnClicked.AddUniqueDynamic(this, &UJamSettingsWidget::HandleToggleCutscenes); }
	if (Btn_ResetDefaults) { Btn_ResetDefaults->OnClicked.AddUniqueDynamic(this, &UJamSettingsWidget::HandleResetDefaults); }
	if (Btn_Back) { Btn_Back->OnClicked.AddUniqueDynamic(this, &UJamSettingsWidget::HandleBackClicked); }

	ApplyPresentationDefaults();
	LoadFromSubsystem();
}

void UJamSettingsWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_Outer, Border_Inner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		nullptr, FMargin(0.25f), false, FSlateBrush(), 0.96f, FMargin(28.0f, 22.0f, 28.0f, 22.0f));

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_Heading, HeadingFont, JamPresentationPalette::Ivory(), true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_MusicValue, BodyFont, JamPresentationPalette::AntiqueGold(), true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_SFXValue, BodyFont, JamPresentationPalette::AntiqueGold(), true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_AmbienceValue, BodyFont, JamPresentationPalette::AntiqueGold(), true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_UIValue, BodyFont, JamPresentationPalette::AntiqueGold(), true);

	for (TPair<UButton*, UTextBlock*> Pair : {
		TPair<UButton*, UTextBlock*>(Btn_DisplayMode, Txt_DisplayModeLabel),
		TPair<UButton*, UTextBlock*>(Btn_Resolution, Txt_ResolutionLabel),
		TPair<UButton*, UTextBlock*>(Btn_Quality, Txt_QualityLabel),
		TPair<UButton*, UTextBlock*>(Btn_MaxFPS, Txt_MaxFPSLabel),
		TPair<UButton*, UTextBlock*>(Btn_Tutorials, Txt_TutorialsLabel),
		TPair<UButton*, UTextBlock*>(Btn_ReducedEffects, Txt_ReducedEffectsLabel),
		TPair<UButton*, UTextBlock*>(Btn_Cutscenes, Txt_CutscenesLabel),
		TPair<UButton*, UTextBlock*>(Btn_ResetDefaults, Txt_ResetLabel),
		TPair<UButton*, UTextBlock*>(Btn_Back, Txt_BackLabel)
	})
	{
		JamUIPresentationHelpers::ApplyButtonPresentation(
			Pair.Key, Pair.Value, BodyFont, JamPresentationPalette::Ivory(),
			ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
			nullptr, FMargin(0.25f), FMargin(16.0f, 9.0f, 16.0f, 9.0f));
	}
}

void UJamSettingsWidget::LoadFromSubsystem()
{
	if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		if (const UJamSettingsSaveGame* S = Pres->GetSettingsSave())
		{
			MusicVolume = S->MusicVolume;
			SFXVolume = S->SFXVolume;
			AmbienceVolume = S->AmbienceVolume;
			UIVolume = S->UIVolume;
			bTutorialsEnabled = S->bTutorialsEnabled;
			bCutscenesEnabled = S->bCutscenesEnabled;
			bReducedEffects = S->bReducedCameraEffects;
			WindowModeIndex = S->WindowModeIndex;
			QualityPreset = S->QualityPreset;
			MaxFPSLimit = S->MaxFPS;

			ResolutionIndex = 2;
			for (int32 i = 0; i < UE_ARRAY_COUNT(GSupportedResolutions); ++i)
			{
				if (GSupportedResolutions[i].X == S->ResolutionX && GSupportedResolutions[i].Y == S->ResolutionY)
				{
					ResolutionIndex = i;
					break;
				}
			}
		}
	}

	if (Slider_Music) { Slider_Music->SetValue(MusicVolume); }
	if (Slider_SFX) { Slider_SFX->SetValue(SFXVolume); }
	if (Slider_Ambience) { Slider_Ambience->SetValue(AmbienceVolume); }
	if (Slider_UI) { Slider_UI->SetValue(UIVolume); }

	RefreshLabels();
}

void UJamSettingsWidget::RefreshLabels()
{
	if (Txt_Heading) { Txt_Heading->SetText(FText::FromString(TEXT("SETTINGS"))); }
	if (Txt_MusicValue) { Txt_MusicValue->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(MusicVolume * 100.0f)))); }
	if (Txt_SFXValue) { Txt_SFXValue->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(SFXVolume * 100.0f)))); }
	if (Txt_AmbienceValue) { Txt_AmbienceValue->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(AmbienceVolume * 100.0f)))); }
	if (Txt_UIValue) { Txt_UIValue->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(UIVolume * 100.0f)))); }

	if (Txt_DisplayModeLabel)
	{
		const TCHAR* ModeStr = (WindowModeIndex == 0) ? TEXT("Fullscreen") : (WindowModeIndex == 1 ? TEXT("Borderless") : TEXT("Windowed"));
		Txt_DisplayModeLabel->SetText(FText::FromString(FString::Printf(TEXT("Display Mode: %s"), ModeStr)));
	}
	if (Txt_ResolutionLabel)
	{
		const FIntPoint Res = GSupportedResolutions[FMath::Clamp(ResolutionIndex, 0, UE_ARRAY_COUNT(GSupportedResolutions) - 1)];
		Txt_ResolutionLabel->SetText(FText::FromString(FString::Printf(TEXT("Resolution: %dx%d"), Res.X, Res.Y)));
	}
	if (Txt_QualityLabel)
	{
		static const TCHAR* QualNames[] = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic") };
		Txt_QualityLabel->SetText(FText::FromString(FString::Printf(TEXT("Graphics Quality: %s"), QualNames[FMath::Clamp(QualityPreset, 0, 3)])));
	}
	if (Txt_MaxFPSLabel)
	{
		const FString FpsText = (MaxFPSLimit > 0) ? FString::Printf(TEXT("%d FPS"), MaxFPSLimit) : TEXT("Unlimited");
		Txt_MaxFPSLabel->SetText(FText::FromString(FString::Printf(TEXT("Frame Rate Limit: %s"), *FpsText)));
	}
	if (Txt_TutorialsLabel)
	{
		Txt_TutorialsLabel->SetText(FText::FromString(FString::Printf(TEXT("Tutorial Guides: %s"), bTutorialsEnabled ? TEXT("On") : TEXT("Off"))));
	}
	if (Txt_ReducedEffectsLabel)
	{
		Txt_ReducedEffectsLabel->SetText(FText::FromString(FString::Printf(TEXT("Reduced Camera Effects: %s"), bReducedEffects ? TEXT("On") : TEXT("Off"))));
	}
	if (Txt_CutscenesLabel)
	{
		Txt_CutscenesLabel->SetText(FText::FromString(FString::Printf(TEXT("Play Cutscenes: %s"), bCutscenesEnabled ? TEXT("On") : TEXT("Off"))));
	}
}

void UJamSettingsWidget::CommitCurrentValues(bool bApplyDisplay)
{
	RefreshLabels();
	if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		const FIntPoint Res = GSupportedResolutions[FMath::Clamp(ResolutionIndex, 0, UE_ARRAY_COUNT(GSupportedResolutions) - 1)];
		Pres->ApplyAndSaveSettings(
			MusicVolume, SFXVolume, AmbienceVolume, UIVolume,
			bTutorialsEnabled, bReducedEffects,
			WindowModeIndex, Res.X, Res.Y, QualityPreset, bApplyDisplay, bCutscenesEnabled);
	}
}

void UJamSettingsWidget::HandleMusicChanged(float Value) { MusicVolume = Value; CommitCurrentValues(false); }
void UJamSettingsWidget::HandleSFXChanged(float Value) { SFXVolume = Value; CommitCurrentValues(false); }
void UJamSettingsWidget::HandleAmbienceChanged(float Value) { AmbienceVolume = Value; CommitCurrentValues(false); }
void UJamSettingsWidget::HandleUIChanged(float Value) { UIVolume = Value; CommitCurrentValues(false); }

void UJamSettingsWidget::HandleCycleDisplayMode()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	WindowModeIndex = (WindowModeIndex + 1) % 3;
	CommitCurrentValues(true);
}

void UJamSettingsWidget::HandleCycleResolution()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	ResolutionIndex = (ResolutionIndex + 1) % UE_ARRAY_COUNT(GSupportedResolutions);
	CommitCurrentValues(true);
}

void UJamSettingsWidget::HandleCycleQuality()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	QualityPreset = (QualityPreset + 1) % 4;
	CommitCurrentValues(true);
}

void UJamSettingsWidget::HandleCycleMaxFPS()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	int32 FoundIdx = 0;
	for (int32 i = 0; i < UE_ARRAY_COUNT(GSupportedMaxFPS); ++i)
	{
		if (GSupportedMaxFPS[i] == MaxFPSLimit)
		{
			FoundIdx = i;
			break;
		}
	}
	MaxFPSLimit = GSupportedMaxFPS[(FoundIdx + 1) % UE_ARRAY_COUNT(GSupportedMaxFPS)];
	RefreshLabels();
	if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		Pres->SetMaxFPSLimit(MaxFPSLimit, true);
	}
}

void UJamSettingsWidget::HandleToggleTutorials()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	bTutorialsEnabled = !bTutorialsEnabled;
	CommitCurrentValues(false);
}

void UJamSettingsWidget::HandleToggleReducedEffects()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	bReducedEffects = !bReducedEffects;
	CommitCurrentValues(false);
}

void UJamSettingsWidget::HandleToggleCutscenes()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	bCutscenesEnabled = !bCutscenesEnabled;
	CommitCurrentValues(false);
}

void UJamSettingsWidget::HandleResetDefaults()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	if (UJamPresentationSubsystem* Pres = UJamPresentationSubsystem::Get(this))
	{
		Pres->ResetSettingsToDefaults(true);
		LoadFromSubsystem();
	}
}

void UJamSettingsWidget::HandleBackClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnClosed.Broadcast();
}

void UJamSettingsWidget::FocusInitialButton()
{
	if (Btn_Back)
	{
		Btn_Back->SetKeyboardFocus();
	}
}

FReply UJamSettingsWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && !InKeyEvent.IsRepeat())
	{
		HandleBackClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}
