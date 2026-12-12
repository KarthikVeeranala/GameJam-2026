#include "UI/JamPropertySlotWidget.h"
#include "UI/JamUIPresentationHelpers.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Slate/SlateBrushAsset.h"

void UJamPropertySlotWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
	SetSlotSelected(bIsSelected, false);
}

void UJamPropertySlotWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ApplyPresentationDefaults();
	SetSlotSelected(bIsSelected, false);
}

void UJamPropertySlotWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (SelectionAnimRemaining > 0.0f)
	{
		SelectionAnimRemaining = FMath::Max(0.0f, SelectionAnimRemaining - InDeltaTime);
		const float Duration = FMath::Max(0.01f, SelectionTransitionDuration);
		const float Alpha = 1.0f - (SelectionAnimRemaining / Duration);
		const float Scale = 1.0f + 0.06f * FMath::Sin(Alpha * PI);
		SetRenderScale(FVector2D(Scale, Scale));

		if (SelectionAnimRemaining <= 0.0f)
		{
			SetRenderScale(FVector2D(1.0f, 1.0f));
		}
	}
}

void UJamPropertySlotWidget::ConfigureSlot(
	const FString& ShortcutText,
	const FString& ColorNameText,
	const FString& MeaningText,
	const FLinearColor& AccentColor,
	UTexture2D* PropIcon,
	UTexture2D* KeyIcon)
{
	PropertyAccentColor = AccentColor;
	BaseMeaningText = MeaningText;
	if (PropIcon)
	{
		PropertyIconTexture = PropIcon;
	}
	if (KeyIcon)
	{
		KeyPromptTexture = KeyIcon;
	}

	if (Txt_Shortcut)
	{
		Txt_Shortcut->SetText(FText::FromString(ShortcutText));
		Txt_Shortcut->SetVisibility(KeyPromptTexture ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (Txt_ColorName)
	{
		Txt_ColorName->SetText(FText::FromString(ColorNameText));
	}
	if (Txt_PropertyMeaning)
	{
		Txt_PropertyMeaning->SetText(FText::FromString(MeaningText));
	}
	if (Border_Swatch)
	{
		Border_Swatch->SetBrushColor(PropertyIconTexture
			? FLinearColor(PropertyAccentColor.R, PropertyAccentColor.G, PropertyAccentColor.B, 0.16f)
			: PropertyAccentColor);
	}
	JamUIPresentationHelpers::ApplyCompactIconBrush(
		Img_PropertyIcon,
		PropertyIconTexture,
		FVector2D(20.0f, 20.0f),
		bIsAvailable ? PropertyAccentColor : LockedColor);
	if (Border_Keycap)
	{
		if (KeyPromptTexture)
		{
			FSlateBrush KeyBrush;
			KeyBrush.SetResourceObject(KeyPromptTexture);
			KeyBrush.ImageSize = FVector2D(24.0f, 24.0f);
			KeyBrush.DrawAs = ESlateBrushDrawType::Image;
			KeyBrush.TintColor = FSlateColor(FLinearColor(0.91f, 0.87f, 0.79f, 0.96f));
			Border_Keycap->SetBrush(KeyBrush);
			Border_Keycap->SetPadding(FMargin(0.0f));
			Border_Keycap->SetBrushColor(FLinearColor::White);
		}
		else if (KeycapBrushAsset)
		{
			Border_Keycap->SetBrush(KeycapBrushAsset->Brush);
		}
	}
	UpdateAvailabilityVisuals();
}

void UJamPropertySlotWidget::SetSlotSelected(bool bInSelected, bool bPlayTransition)
{
	const bool bEffectiveSelected = bIsAvailable && bInSelected;
	const bool bChanged = (bIsSelected != bEffectiveSelected);
	bIsSelected = bEffectiveSelected;

	if (Border_SlotFrame)
	{
		if (bIsSelected)
		{
			if (SelectedFrameBrushAsset)
			{
				Border_SlotFrame->SetBrush(SelectedFrameBrushAsset->Brush);
			}
			else if (PanelInnerBrushAsset)
			{
				Border_SlotFrame->SetBrush(PanelInnerBrushAsset->Brush);
			}
		}
		else
		{
			if (bUseOverridePanelBrush && OverridePanelBrush.DrawAs != ESlateBrushDrawType::NoDrawType)
			{
				Border_SlotFrame->SetBrush(OverridePanelBrush);
			}
			else if (CustomBackgroundTexture)
			{
				FSlateBrush TexBrush;
				if (DefaultFrameBrushAsset)
				{
					TexBrush = DefaultFrameBrushAsset->Brush;
				}
				TexBrush.SetResourceObject(CustomBackgroundTexture);
				TexBrush.DrawAs = ESlateBrushDrawType::Box;
				TexBrush.Margin = PanelNineSliceMargin;
				TexBrush.TintColor = FSlateColor(FLinearColor::White);
				Border_SlotFrame->SetBrush(TexBrush);
			}
			else if (DefaultFrameBrushAsset)
			{
				Border_SlotFrame->SetBrush(DefaultFrameBrushAsset->Brush);
			}
			else if (PanelOuterBrushAsset)
			{
				Border_SlotFrame->SetBrush(PanelOuterBrushAsset->Brush);
			}
		}
		Border_SlotFrame->SetPadding(ContentPadding);
	}

	if (bIsSelected && bChanged && bPlayTransition)
	{
		if (SelectionTransitionDuration > 0.0f)
		{
			SelectionAnimRemaining = SelectionTransitionDuration;
		}
		if (SelectionConfirmSound)
		{
			JamUIPresentationHelpers::PlayWidgetUISound(this, SelectionConfirmSound, TEXT("SelectProperty"));
		}
		else if (UIActionSound)
		{
			JamUIPresentationHelpers::PlayWidgetUISound(this, UIActionSound, TEXT("SelectProperty"));
		}
	}

	UpdateAvailabilityVisuals();
}

void UJamPropertySlotWidget::SetPropertyAvailable(bool bInAvailable)
{
	const bool bChanged = (bIsAvailable != bInAvailable);
	bIsAvailable = bInAvailable;
	if (!bIsAvailable && bIsSelected)
	{
		SetSlotSelected(false, false);
	}
	if (bChanged)
	{
		UpdateAvailabilityVisuals();
	}
}

void UJamPropertySlotWidget::UpdateAvailabilityVisuals()
{
	if (Border_SlotFrame)
	{
		const float EffectiveOpacity = bIsAvailable
			? (bIsSelected ? FMath::Clamp(PanelOpacity, 0.0f, 1.0f) : FMath::Clamp(PanelOpacity * 0.88f, 0.45f, 1.0f))
			: FMath::Clamp(PanelOpacity * 0.62f, 0.40f, 1.0f);
		Border_SlotFrame->SetRenderOpacity(EffectiveOpacity);
	}

	if (Border_Swatch)
	{
		const FLinearColor SwatchBase = bIsAvailable ? PropertyAccentColor : LockedColor;
		Border_Swatch->SetBrushColor(PropertyIconTexture
			? FLinearColor(SwatchBase.R, SwatchBase.G, SwatchBase.B, bIsSelected ? 0.24f : 0.12f)
			: SwatchBase);
	}

	JamUIPresentationHelpers::ApplyCompactIconBrush(
		Img_PropertyIcon,
		PropertyIconTexture,
		FVector2D(20.0f, 20.0f),
		bIsAvailable ? PropertyAccentColor : LockedColor);

	JamUIPresentationHelpers::ApplyCompactIconBrush(
		Img_LockIcon,
		bIsAvailable ? nullptr : LockIconTexture.Get(),
		FVector2D(15.0f, 15.0f),
		LockedColor);

	if (Txt_ColorName)
	{
		Txt_ColorName->SetColorAndOpacity(FSlateColor(bIsAvailable
			? (bIsSelected ? FLinearColor(0.96f, 0.93f, 0.85f, 1.0f) : PrimaryTextColor)
			: LockedColor));
	}

	if (Txt_LockTag)
	{
		Txt_LockTag->SetText(FText::FromString(TEXT("LOCKED")));
		Txt_LockTag->SetVisibility(bIsAvailable ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	if (Txt_PropertyMeaning)
	{
		const FString DisplayMeaning = (!bIsAvailable && !Txt_LockTag)
			? TEXT("LOCKED")
			: (BaseMeaningText.IsEmpty() ? Txt_PropertyMeaning->GetText().ToString() : BaseMeaningText);
		if (!BaseMeaningText.IsEmpty() || !bIsAvailable)
		{
			Txt_PropertyMeaning->SetText(FText::FromString(DisplayMeaning));
		}
		Txt_PropertyMeaning->SetColorAndOpacity(FSlateColor(bIsAvailable ? SecondaryTextColor : LockedColor));
	}
}

void UJamPropertySlotWidget::ApplyPresentationDefaults()
{
	if (Border_SlotFrame)
	{
		Border_SlotFrame->SetPadding(ContentPadding);
	}

	if (Txt_Shortcut)
	{
		Txt_Shortcut->SetVisibility(KeyPromptTexture ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	if (Border_Keycap)
	{
		if (KeyPromptTexture)
		{
			FSlateBrush KeyBrush;
			KeyBrush.SetResourceObject(KeyPromptTexture);
			KeyBrush.ImageSize = FVector2D(24.0f, 24.0f);
			KeyBrush.DrawAs = ESlateBrushDrawType::Image;
			KeyBrush.TintColor = FSlateColor(FLinearColor(0.91f, 0.87f, 0.79f, 0.96f));
			Border_Keycap->SetBrush(KeyBrush);
			Border_Keycap->SetPadding(FMargin(0.0f));
			Border_Keycap->SetBrushColor(FLinearColor::White);
		}
		else if (KeycapBrushAsset)
		{
			Border_Keycap->SetBrush(KeycapBrushAsset->Brush);
		}
	}

	JamUIPresentationHelpers::ApplyCompactIconBrush(
		Img_PropertyIcon,
		PropertyIconTexture,
		FVector2D(20.0f, 20.0f),
		bIsAvailable ? PropertyAccentColor : LockedColor);

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_Shortcut, NumericFont, PrimaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_ColorName, HeadingFont, PrimaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PropertyMeaning, BodyFont, SecondaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_LockTag, BodyFont, LockedColor);
	UpdateAvailabilityVisuals();
}
