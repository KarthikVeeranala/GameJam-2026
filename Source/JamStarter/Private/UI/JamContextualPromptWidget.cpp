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

	JamUIPresentationHelpers::ApplyCompactIconBrush(Img_PromptKeyIcon, ResolvedIcon, FVector2D(22.0f, 22.0f), FLinearColor(0.91f, 0.87f, 0.79f, 1.0f));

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

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PromptKey, BodyFont, PrimaryTextColor, true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PromptAction, HeadingFont, PrimaryTextColor, true);
}
