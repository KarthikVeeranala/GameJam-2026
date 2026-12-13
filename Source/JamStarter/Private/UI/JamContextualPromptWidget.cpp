#include "UI/JamContextualPromptWidget.h"
#include "UI/JamUIPresentationHelpers.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Slate/SlateBrushAsset.h"

void UJamContextualPromptWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
}

void UJamContextualPromptWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ApplyPresentationDefaults();
}

void UJamContextualPromptWidget::SetPromptContent(const FString& KeyText, const FString& ActionText, UTexture2D* KeyIcon)
{
	UTexture2D* ResolvedIcon = KeyIcon ? KeyIcon : KeyPromptTexture.Get();

	const bool bHasKeyBadge = !KeyText.IsEmpty() || (ResolvedIcon != nullptr);
	if (Border_PromptKey)
	{
		Border_PromptKey->SetVisibility(bHasKeyBadge ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		if (ResolvedIcon)
		{
			Border_PromptKey->SetBrushColor(FLinearColor::Transparent);
			Border_PromptKey->SetPadding(FMargin(0.0f));
		}
	}

	JamUIPresentationHelpers::ApplyCompactIconBrush(Img_PromptKeyIcon, ResolvedIcon, FVector2D(36.0f, 36.0f), FLinearColor(0.95f, 0.91f, 0.82f, 1.0f));

	if (Txt_PromptKey)
	{
		Txt_PromptKey->SetText(FText::FromString(KeyText));
		// Never draw redundant text next to a Kenney keycap icon.
		Txt_PromptKey->SetVisibility((KeyText.IsEmpty() || ResolvedIcon != nullptr) ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	if (Txt_PromptAction)
	{
		Txt_PromptAction->SetText(FText::FromString(ActionText));
	}
}

void UJamContextualPromptWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		OuterPromptBorder,
		InnerPromptBorder,
		PanelOuterBrushAsset,
		PanelInnerBrushAsset,
		CustomBackgroundTexture,
		PanelNineSliceMargin,
		bUseOverridePanelBrush,
		OverridePanelBrush,
		PanelOpacity,
		ContentPadding);

	if (Border_PromptKey)
	{
		if (KeyPromptTexture)
		{
			Border_PromptKey->SetBrushColor(FLinearColor::Transparent);
			Border_PromptKey->SetPadding(FMargin(0.0f));
		}
		else if (KeycapBrushAsset)
		{
			Border_PromptKey->SetBrush(KeycapBrushAsset->Brush);
		}
	}

	FSlateFontInfo EffectiveKeyFont = BodyFont.HasValidFont() ? BodyFont : (Txt_PromptKey ? Txt_PromptKey->GetFont() : FSlateFontInfo());
	EffectiveKeyFont.Size = 20.0f;
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PromptKey, EffectiveKeyFont, PrimaryTextColor, false);

	FSlateFontInfo EffectiveActionFont = HeadingFont.HasValidFont() ? HeadingFont : (Txt_PromptAction ? Txt_PromptAction->GetFont() : FSlateFontInfo());
	EffectiveActionFont.Size = 21.0f;
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PromptAction, EffectiveActionFont, PrimaryTextColor, false);

	if (Txt_PromptKey && !EffectiveKeyFont.HasValidFont())
	{
		FSlateFontInfo FallbackKeyFont = Txt_PromptKey->GetFont();
		FallbackKeyFont.Size = 20.0f;
		Txt_PromptKey->SetFont(FallbackKeyFont);
	}
	if (Txt_PromptAction && !EffectiveActionFont.HasValidFont())
	{
		FSlateFontInfo FallbackActionFont = Txt_PromptAction->GetFont();
		FallbackActionFont.Size = 21.0f;
		Txt_PromptAction->SetFont(FallbackActionFont);
	}
}
