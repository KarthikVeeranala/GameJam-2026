#include "UI/JamCreditsWidget.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Input/Events.h"
#include "InputCoreTypes.h"
#include "Presentation/JamPresentationTypes.h"
#include "UI/JamUIPresentationHelpers.h"

UJamCreditsWidget::UJamCreditsWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UJamCreditsWidget::NativePreConstruct()
{
	Super::NativePreConstruct();
	ApplyPresentationDefaults();
	PopulateDefaultCredits();
}

void UJamCreditsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (Btn_Back)
	{
		Btn_Back->OnClicked.AddUniqueDynamic(this, &UJamCreditsWidget::HandleBackClicked);
	}
	ApplyPresentationDefaults();
	PopulateDefaultCredits();
}

void UJamCreditsWidget::ApplyPresentationDefaults()
{
	JamUIPresentationHelpers::ApplyBorderPresentation(
		Border_Outer, Border_Inner,
		PanelOuterBrushAsset, PanelInnerBrushAsset,
		nullptr, FMargin(0.25f), false, FSlateBrush(), 0.96f, FMargin(28.0f, 22.0f, 28.0f, 22.0f));

	JamUIPresentationHelpers::ApplyFontIfValid(Txt_Heading, HeadingFont, JamPresentationPalette::Ivory(), true);
	JamUIPresentationHelpers::ApplyFontIfValid(Txt_CreditsBody, BodyFont, JamPresentationPalette::MutedIvory(), true);

	JamUIPresentationHelpers::ApplyButtonPresentation(
		Btn_Back, Txt_BackLabel, BodyFont, JamPresentationPalette::Ivory(),
		ButtonDefaultBrushAsset, ButtonHoverBrushAsset, ButtonPressedBrushAsset,
		nullptr, FMargin(0.25f), FMargin(20.0f, 10.0f, 20.0f, 10.0f));
}

void UJamCreditsWidget::PopulateDefaultCredits()
{
	if (Txt_Heading)
	{
		Txt_Heading->SetText(FText::FromString(TEXT("CREDITS & LICENSES")));
	}
	if (Txt_CreditsBody)
	{
		const FString Body = TEXT(
			"SMALL BEGINNINGS v1.1.0 — Respawn Game Jam Hyderabad 2026 (Unreal Engine 5.7.4)\n\n"
			"DEVELOPMENT & JAM CREDITS\n"
			"  Karthik Veeranala — Game Design, Puzzle Campaign, Core Architecture, Integration & v1.1.0 Maintenance\n"
			"  Developer 2 (Jam Collaborator) — Initial Environment, UI, Audio & Character Asset Curation\n\n"
			"AI ASSISTANCE DISCLOSURE\n"
			"  Painted distant vista backdrop texture (T_Bg_SanctuaryVista) generated with Antigravity image-generator (Nano Banana).\n"
			"  AI coding & research assistants (Antigravity, ChatGPT, OpenCode/Codex) assisted under human direction.\n\n"
			"MUSIC (Creative Commons Attribution 4.0 International — CC BY 4.0)\n"
			"  'Moonlight' by Scott Buckley - released under CC-BY 4.0 (www.scottbuckley.com.au)\n"
			"  'Reverie' by Scott Buckley - released under CC-BY 4.0 (www.scottbuckley.com.au)\n"
			"  'Solace' by Scott Buckley - released under CC-BY 4.0 (www.scottbuckley.com.au)\n"
			"  \"River Flute\" Kevin MacLeod (incompetech.com) — trimmed seamless loop\n"
			"  Licensed under Creative Commons: By Attribution 4.0 License (https://creativecommons.org/licenses/by/4.0/)\n\n"
			"3D MONUMENTS & RUINS (CC BY 4.0 — Modified: NoCollision staging & CC0 limestone materials)\n"
			"  Temple of Prophecy: Ruined — Duncan Anderson (https://poly.pizza/m/7LV6QMkGBNo, CC BY 4.0)\n"
			"  Greek Temple — Alexandre Thomas / Ashtom (https://poly.pizza/m/cdMQnl19MB9, CC BY 4.0)\n"
			"  Mayan Temple — Steve Atkins (https://poly.pizza/m/cf3QwX0JqGN, CC BY 4.0)\n\n"
			"TYPOGRAPHY (SIL Open Font License 1.1 — see THIRD_PARTY_LICENSES.txt)\n"
			"  Cormorant Garamond — Christian Thalmann / Catharsis Fonts (SIL OFL 1.1)\n"
			"  Space Grotesk — Florian Karsten (SIL OFL 1.1)\n"
			"  Inter — Rasmus Andersson (SIL OFL 1.1)\n\n"
			"CHARACTER, MATERIALS, RUINS, ICONS & SFX (CC0 1.0 Universal & ISC License)\n"
			"  RobotExpressive (SK_CapsuleBot) — Tomas Laulhe / Quaternius (https://quaternius.com/, CC0 1.0)\n"
			"  Modular Ruins Pack & Round Columns — Quaternius (https://poly.pizza/m/F2LAK03B0r, CC0 1.0)\n"
			"  Input Prompts & Interface/Impact/Sci-Fi/RPG Audio — Kenney (https://kenney.nl/assets, CC0 1.0)\n"
			"  UI Geometric Icons — Lucide Icons & Contributors (https://lucide.dev/, ISC License)\n"
			"  Limestone & Masonry PBR Textures — ambientCG (https://ambientcg.com/, CC0 1.0)"
		);
		Txt_CreditsBody->SetText(FText::FromString(Body));
	}
}

void UJamCreditsWidget::FocusInitialButton()
{
	if (Btn_Back)
	{
		Btn_Back->SetKeyboardFocus();
	}
}

FReply UJamCreditsWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape && !InKeyEvent.IsRepeat())
	{
		HandleBackClicked();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

void UJamCreditsWidget::HandleBackClicked()
{
	JamUIPresentationHelpers::PlayWidgetUISound(this, UIClickSound);
	OnClosed.Broadcast();
}
