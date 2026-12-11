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
	}

	if (Img_PromptKeyIcon)
	{
		if (ResolvedIcon)
		{
			Img_PromptKeyIcon->SetBrushFromTexture(ResolvedIcon, true);
			Img_PromptKeyIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			Img_PromptKeyIcon->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (Txt_PromptKey)
	{
		Txt_PromptKey->SetText(FText::FromString(KeyText));
		Txt_PromptKey->SetVisibility(KeyText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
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

	if (Border_PromptKey && KeycapBrushAsset)
	{
		Border_PromptKey->SetBrush(KeycapBrushAsset->Brush);
	}

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PromptKey, BodyFont, PrimaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PromptAction, HeadingFont, PrimaryTextColor);
}
