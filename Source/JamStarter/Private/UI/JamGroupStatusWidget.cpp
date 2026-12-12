#include "UI/JamGroupStatusWidget.h"
#include "UI/JamUIPresentationHelpers.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Slate/SlateBrushAsset.h"

void UJamGroupStatusWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
	SetGroupIdentity(CurrentGroup, GroupIconTexture);
	SetGroupProperty(CurrentProperty, false);
}

void UJamGroupStatusWidget::NativeConstruct()
{
	Super::NativeConstruct();
	ApplyPresentationDefaults();
	SetGroupIdentity(CurrentGroup, GroupIconTexture);
	SetGroupProperty(CurrentProperty, false);
}

void UJamGroupStatusWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (PulseTimeRemaining > 0.0f)
	{
		PulseTimeRemaining = FMath::Max(0.0f, PulseTimeRemaining - InDeltaTime);
		const float Duration = FMath::Max(0.01f, PulseAnimationDuration);
		const float Alpha = 1.0f - (PulseTimeRemaining / Duration);
		const float Scale = 1.0f + 0.14f * FMath::Sin(Alpha * PI);
		SetRenderScale(FVector2D(Scale, Scale));

		if (PulseTimeRemaining <= 0.0f)
		{
			SetRenderScale(FVector2D(1.0f, 1.0f));
		}
	}
}

void UJamGroupStatusWidget::SetGroupIdentity(EPuzzleGroup InGroup, UTexture2D* InGroupIcon)
{
	CurrentGroup = InGroup;
	if (InGroupIcon)
	{
		GroupIconTexture = InGroupIcon;
	}

	if (Txt_GroupSymbol)
	{
		Txt_GroupSymbol->SetText(FText::FromString(JamUIPresentationHelpers::GetGroupGlyphUpper(CurrentGroup)));
		// Prefer crisp Lucide geometric vector texture to avoid missing SpaceGrotesk Unicode glyphs (U+25B3/25CB).
		Txt_GroupSymbol->SetVisibility(GroupIconTexture ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}

	JamUIPresentationHelpers::ApplyCompactIconBrush(Img_GroupIcon, GroupIconTexture, FVector2D(17.0f, 17.0f), PrimaryTextColor);
}

void UJamGroupStatusWidget::SetGroupProperty(EPuzzleProperty InProperty, bool bPlayPulseAnimation)
{
	CurrentProperty = InProperty;

	if (Txt_PropertyName)
	{
		Txt_PropertyName->SetText(FText::FromString(JamUIPresentationHelpers::GetPropertyUpperName(CurrentProperty)));
	}

	if (Border_PropertyPill)
	{
		const FLinearColor PillColor = JamUIPresentationHelpers::ResolvePropertyColor(
			CurrentProperty, NeutralColor, RedColor, BlueColor, GreenColor);
		Border_PropertyPill->SetBrushColor(FLinearColor(PillColor.R, PillColor.G, PillColor.B, 0.88f));
	}

	if (bPlayPulseAnimation && PulseAnimationDuration > 0.0f)
	{
		PulseTimeRemaining = PulseAnimationDuration;
		if (UIActionSound)
		{
			PlaySound(UIActionSound);
		}
	}
}

void UJamGroupStatusWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		OuterChipBorder,
		nullptr,
		PanelOuterBrushAsset,
		nullptr,
		CustomBackgroundTexture,
		PanelNineSliceMargin,
		bUseOverridePanelBrush,
		OverridePanelBrush,
		PanelOpacity,
		ContentPadding);

	if (OuterChipBorder)
	{
		OuterChipBorder->SetPadding(ContentPadding);
	}

	if (Border_PropertyPill && PanelInnerBrushAsset)
	{
		Border_PropertyPill->SetBrush(PanelInnerBrushAsset->Brush);
	}

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_GroupSymbol, HeadingFont, PrimaryTextColor);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_PropertyName, BodyFont, SecondaryTextColor);
}
