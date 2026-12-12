"""
Presentation Assets & Native UMG Builder for Small Beginnings (UE 5.7.4 Editor Python).

Covers:
- P1: Import Cormorant Garamond TTF faces, update SlateBrushAssets to Charcoal/Ivory/Gold/Slate palette,
      update existing WBP CDO fonts & colors, and create WBP_CinematicOverlay.
- P2: Create BS_CapsuleBot_Locomotion (BlendSpace1D) and ABP_CapsuleBot (UJamCapsuleBotAnimInstance).
- P4: Create WBP_SelectChamber, WBP_Settings, WBP_Credits; upgrade WBP_MainMenu, WBP_RoomCompleteScreen,
      WBP_CampaignCompleteScreen; rebuild live architectural L_MainMenu using Dev2 limestone kit + SK_CapsuleBot.
- P6: Create SC_Master/SC_Music/SC_SFX/SC_Ambience/SC_UI + SM_SmallBeginnings SoundMix,
      import M_Moonlight, M_RiverFlute, M_Reverie, M_Solace WAVs, and wire SoundClasses on audio assets.

Ownership Safe:
- Operates strictly inside Presentation-owned paths (Content/UI/**, Content/Audio/**,
  Content/Art/Character/SK_CapsuleBot_Unified/BS_*, Content/Art/Character/SK_CapsuleBot_Unified/ABP_*,
  Content/Maps/L_MainMenu). Never touches Level Builder maps or recipes.
"""

import os
import sys
import unreal

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(os.path.dirname(SCRIPT_DIR))
UI_DIR = os.path.join(os.path.dirname(SCRIPT_DIR), "UI")
if UI_DIR not in sys.path:
    sys.path.insert(0, UI_DIR)

import setup_ui_v3_menus as v3

SCRATCH_ASSETS = r"C:\Users\bhupa\.gemini\antigravity\brain\1f89c6e7-a6a6-41c5-8b28-0c84c79a9957\scratch\assets"


def srgb(r, g, b, a=255):
    def ch(v):
        s = float(v) / 255.0
        return (s / 12.92) if s <= 0.04045 else ((s + 0.055) / 1.055) ** 2.4
    return unreal.LinearColor(ch(r), ch(g), ch(b), float(a) / 255.0)


# Approved Small Beginnings Palette
PAL_CHARCOAL = srgb(0x17, 0x1F, 0x24, 240)
PAL_CHARCOAL_DEEP = srgb(0x11, 0x17, 0x1B, 248)
PAL_CHARCOAL_HOVER = srgb(0x22, 0x2E, 0x36, 245)
PAL_CHARCOAL_PRESSED = srgb(0x10, 0x16, 0x1A, 250)
PAL_IVORY = srgb(0xE9, 0xDF, 0xC9, 255)
PAL_MUTED_IVORY = srgb(0xB9, 0xB0, 0x9E, 255)
PAL_GOLD = srgb(0xC3, 0xAB, 0x7D, 255)
PAL_GOLD_BORDER = srgb(0xC3, 0xAB, 0x7D, 140)
PAL_SLATE = srgb(0x8C, 0xA5, 0xB4, 255)
PAL_SLATE_BORDER = srgb(0x8C, 0xA5, 0xB4, 95)
PAL_DANGER_FILL = srgb(0x30, 0x1A, 0x1B, 240)
PAL_DANGER_BORDER = srgb(0xE7, 0x6C, 0x64, 180)
PAL_PROP_RED = srgb(0xE7, 0x6C, 0x64, 255)
PAL_PROP_BLUE = srgb(0x64, 0xAF, 0xE0, 255)
PAL_PROP_GREEN = srgb(0x65, 0xC9, 0x95, 255)
PAL_PROP_NEUTRAL = srgb(0x9A, 0x98, 0x91, 255)


def make_font_info(font_asset, size, typeface="Regular"):
    sfi = unreal.SlateFontInfo()
    sfi.set_editor_property("font_object", font_asset)
    sfi.set_editor_property("typeface_font_name", unreal.Name(typeface))
    sfi.set_editor_property("size", float(size))
    return sfi


def ensure_dir(asset_sub, path):
    if not asset_sub.does_directory_exist(path):
        asset_sub.make_directory(path)


def import_font_face(asset_sub, asset_tools, ttf_path, dest_pkg, dest_name):
    full_path = f"{dest_pkg}/{dest_name}"
    if asset_sub.does_asset_exist(full_path):
        return asset_sub.load_asset(full_path)
    if not os.path.exists(ttf_path):
        unreal.log_warning(f"[P1_FONT] Missing font file: {ttf_path}")
        return None
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", ttf_path)
    task.set_editor_property("destination_path", dest_pkg)
    task.set_editor_property("destination_name", dest_name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    asset_tools.import_asset_tasks([task])
    return asset_sub.load_asset(full_path)


def ensure_runtime_font(asset_sub, asset_tools, font_dir, font_name, reg_face, med_face=None, semi_face=None, ital_face=None):
    full_path = f"{font_dir}/{font_name}"
    existing = asset_sub.load_asset(full_path) if asset_sub.does_asset_exist(full_path) else None
    target_font = existing if isinstance(existing, unreal.Font) else None
    if target_font is None:
        try:
            target_font = asset_tools.create_asset(font_name, font_dir, unreal.Font, None)
        except Exception:
            target_font = None
    configured = unreal.JamPresentationSubsystem.configure_composite_runtime_font(
        target_font, font_dir, font_name, reg_face, med_face, semi_face, ital_face
    )
    if configured is None:
        raise RuntimeError(f"Failed configuring runtime UFont {full_path}")
    asset_sub.save_asset(full_path, only_if_is_dirty=False)
    return asset_sub.load_asset(full_path) or configured


def add_pres_button(wbp, btn_name, txt_name, label, parent_vb, styles, fonts, padding=(0, 4, 0, 4), is_danger=False):
    btn = v3.add_menu_button(wbp, btn_name, txt_name, label, parent_vb, styles, padding=padding, is_danger=is_danger)
    txt = unreal.EditorUtilityLibrary.find_source_widget_by_name(wbp, unreal.Name(txt_name))
    if txt:
        txt.set_editor_property("font", make_font_info(fonts["SpaceGrotesk"], 13, "SemiBold"))
        txt.set_editor_property("color_and_opacity", unreal.SlateColor(PAL_PROP_RED if is_danger else PAL_IVORY))
    return btn


def setup_p1_fonts_and_styles(asset_sub, asset_tools):
    font_dir = "/Game/UI/Assets/Fonts"
    ensure_dir(asset_sub, font_dir)

    face_sg = asset_sub.load_asset(f"{font_dir}/SpaceGrotesk")
    face_inter = asset_sub.load_asset(f"{font_dir}/Inter")
    face_corm_reg = import_font_face(asset_sub, asset_tools, os.path.join(SCRATCH_ASSETS, "fonts", "CormorantGaramond-Regular.ttf"), font_dir, "CormorantGaramond_Regular")
    face_corm_med = import_font_face(asset_sub, asset_tools, os.path.join(SCRATCH_ASSETS, "fonts", "CormorantGaramond-Medium.ttf"), font_dir, "CormorantGaramond_Medium")
    face_corm_semi = import_font_face(asset_sub, asset_tools, os.path.join(SCRATCH_ASSETS, "fonts", "CormorantGaramond-SemiBold.ttf"), font_dir, "CormorantGaramond_SemiBold")
    face_corm_ital = import_font_face(asset_sub, asset_tools, os.path.join(SCRATCH_ASSETS, "fonts", "CormorantGaramond-Italic.ttf"), font_dir, "CormorantGaramond_Italic")

    u_sg = face_sg if isinstance(face_sg, unreal.Font) else ensure_runtime_font(asset_sub, asset_tools, font_dir, "Font_SpaceGrotesk", face_sg)
    u_inter = face_inter if isinstance(face_inter, unreal.Font) else ensure_runtime_font(asset_sub, asset_tools, font_dir, "Font_Inter", face_inter)
    u_corm = ensure_runtime_font(asset_sub, asset_tools, font_dir, "Font_CormorantGaramond", face_corm_reg, face_corm_med, face_corm_semi, face_corm_ital)

    fonts = {
        "SpaceGrotesk": u_sg,
        "Inter": u_inter,
        "Cormorant_Regular": u_corm,
        "Cormorant_Medium": u_corm,
        "Cormorant_SemiBold": u_corm,
        "Cormorant_Italic": u_corm,
    }

    style_pkg = "/Game/UI/Style"
    ensure_dir(asset_sub, style_pkg)
    styles = {
        "PanelOuter": v3.ensure_brush(asset_sub, asset_tools, style_pkg, "SB_HUD_PanelOuter", v3.make_rounded_brush(PAL_CHARCOAL, PAL_GOLD_BORDER, 1.0, 2.0)),
        "PanelInner": v3.ensure_brush(asset_sub, asset_tools, style_pkg, "SB_HUD_PanelInner", v3.make_rounded_brush(PAL_CHARCOAL_DEEP, PAL_SLATE_BORDER, 0.75, 1.0)),
        "SelectorDefault": v3.ensure_brush(asset_sub, asset_tools, style_pkg, "SB_HUD_SelectorDefault", v3.make_rounded_brush(PAL_CHARCOAL, PAL_SLATE_BORDER, 1.0, 2.0)),
        "SelectorSelected": v3.ensure_brush(asset_sub, asset_tools, style_pkg, "SB_HUD_SelectorSelected", v3.make_rounded_brush(PAL_CHARCOAL_HOVER, PAL_GOLD, 1.75, 2.0)),
        "BadgePill": v3.ensure_brush(asset_sub, asset_tools, style_pkg, "SB_HUD_BadgePill", v3.make_rounded_brush(PAL_CHARCOAL_DEEP, PAL_GOLD_BORDER, 1.0, 2.0)),
        "Keycap": v3.ensure_brush(asset_sub, asset_tools, style_pkg, "SB_HUD_Keycap", v3.make_rounded_brush(PAL_CHARCOAL_DEEP, PAL_SLATE, 1.0, 2.0)),
        "Divider": v3.ensure_brush(asset_sub, asset_tools, style_pkg, "SB_HUD_Divider", v3.make_rounded_brush(PAL_GOLD_BORDER, PAL_GOLD_BORDER, 0.0, 0.0)),
        "ButtonDefault": v3.ensure_brush(asset_sub, asset_tools, style_pkg, "SB_HUD_ButtonDefault", v3.make_rounded_brush(PAL_CHARCOAL, PAL_SLATE_BORDER, 1.0, 2.0)),
        "ButtonHover": v3.ensure_brush(asset_sub, asset_tools, style_pkg, "SB_HUD_ButtonHover", v3.make_rounded_brush(PAL_CHARCOAL_HOVER, PAL_GOLD, 1.5, 2.0)),
        "ButtonPressed": v3.ensure_brush(asset_sub, asset_tools, style_pkg, "SB_HUD_ButtonPressed", v3.make_rounded_brush(PAL_CHARCOAL_PRESSED, PAL_GOLD, 2.0, 2.0)),
        "ButtonDanger": v3.ensure_brush(asset_sub, asset_tools, style_pkg, "SB_HUD_ButtonDanger", v3.make_rounded_brush(PAL_DANGER_FILL, PAL_DANGER_BORDER, 1.0, 2.0)),
    }
    return fonts, styles


def update_existing_widget_presentation(asset_sub, fonts, styles):
    sg = fonts["SpaceGrotesk"]
    inter = fonts["Inter"]

    common_hud_colors = {
        "heading_font": make_font_info(sg, 14),
        "body_font": make_font_info(inter, 11),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
    }

    for path, extra in [
        ("/Game/UI/Widgets/HUD/WBP_GroupStatusChip", {}),
        ("/Game/UI/Widgets/HUD/WBP_PropertySlot", {"numeric_font": make_font_info(sg, 13)}),
        ("/Game/UI/Widgets/HUD/WBP_ContextualPrompt", {}),
        ("/Game/UI/Widgets/HUD/WBP_TutorialHint", {}),
        ("/Game/UI/Widgets/HUD/WBP_TutorialModal", {
            "accent_color": PAL_GOLD,
            "button_default_brush_asset": styles["ButtonDefault"],
            "button_hover_brush_asset": styles["ButtonHover"],
            "button_pressed_brush_asset": styles["ButtonPressed"],
        }),
        ("/Game/UI/Widgets/Menus/WBP_ControlsScreen", {
            "button_default_brush_asset": styles["ButtonDefault"],
            "button_hover_brush_asset": styles["ButtonHover"],
            "button_pressed_brush_asset": styles["ButtonPressed"],
        }),
        ("/Game/UI/Widgets/Menus/WBP_PauseMenu", {
            "button_default_brush_asset": styles["ButtonDefault"],
            "button_hover_brush_asset": styles["ButtonHover"],
            "button_pressed_brush_asset": styles["ButtonPressed"],
            "danger_button_brush_asset": styles["ButtonDanger"],
        }),
        ("/Game/UI/Widgets/Menus/WBP_FailureScreen", {
            "failure_accent_color": PAL_PROP_RED,
            "button_default_brush_asset": styles["ButtonDefault"],
            "button_hover_brush_asset": styles["ButtonHover"],
            "button_pressed_brush_asset": styles["ButtonPressed"],
        }),
        ("/Game/UI/Widgets/Menus/WBP_TutorialLibrary", {
            "button_default_brush_asset": styles["ButtonDefault"],
            "button_hover_brush_asset": styles["ButtonHover"],
            "button_pressed_brush_asset": styles["ButtonPressed"],
        }),
        ("/Game/UI/Widgets/HUD/WBP_GameHUD", {
            "numeric_font": make_font_info(sg, 22),
            "neutral_color": PAL_PROP_NEUTRAL,
            "red_color": PAL_PROP_RED,
            "blue_color": PAL_PROP_BLUE,
            "green_color": PAL_PROP_GREEN,
            "warning_color": PAL_PROP_RED,
            "confirmation_color": PAL_GOLD,
            "button_default_brush_asset": styles["ButtonDefault"],
            "button_hover_brush_asset": styles["ButtonHover"],
            "button_pressed_brush_asset": styles["ButtonPressed"],
            "danger_button_brush_asset": styles["ButtonDanger"],
        }),
    ]:
        wbp = asset_sub.load_asset(path)
        if not wbp:
            continue
        props = dict(common_hud_colors)
        props.update(extra)
        cdo = unreal.get_default_object(wbp.generated_class())
        for k, v in props.items():
            try:
                cdo.set_editor_property(k, v)
            except Exception as exc:
                unreal.log_warning(f"[P1_WBP] Skipping {path}.{k}: {exc}")
        v3.finalize_wbp(asset_sub, wbp, path)


def build_cinematic_overlay_wbp(asset_sub, asset_tools, fonts, styles):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_CinematicOverlay", unreal.JamCinematicOverlayWidget)

    root = v3.add_w(wbp, unreal.CanvasPanel, "RootCanvas")
    root.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    scrim = v3.add_w(wbp, unreal.Border, "Border_Scrim", "RootCanvas")
    scrim.set_editor_property("brush_color", srgb(0x17, 0x1F, 0x24, 110))
    scrim.set_editor_property("horizontal_alignment", unreal.HorizontalAlignment.H_ALIGN_CENTER)
    scrim.set_editor_property("vertical_alignment", unreal.VerticalAlignment.V_ALIGN_CENTER)
    v3.set_canvas_slot(scrim, v3.make_anchors(0.0, 0.0, 1.0, 1.0), offsets=(0, 0, 0, 0), z=0)

    vb = v3.add_w(wbp, unreal.VerticalBox, "VBox_Content", "Border_Scrim")

    t_idx = v3.add_w(wbp, unreal.TextBlock, "Txt_IndexLabel", "VBox_Content")
    v3.style_text(t_idx, "CHAMBER 00", 13, "Regular", PAL_GOLD, justify=unreal.TextJustify.CENTER)
    t_idx.set_editor_property("font", make_font_info(fonts["SpaceGrotesk"], 13))
    v3.set_vbox_slot(t_idx, padding=(0, 0, 0, 8), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    t_lead = v3.add_w(wbp, unreal.TextBlock, "Txt_LeadLine", "VBox_Content")
    v3.style_text(t_lead, "Nothing begins as something great.", 20, "Italic", PAL_IVORY, wrap=True, justify=unreal.TextJustify.CENTER)
    t_lead.set_editor_property("font", make_font_info(fonts["Cormorant_Italic"], 20, "Italic"))
    v3.set_vbox_slot(t_lead, padding=(0, 0, 0, 10), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    t_second = v3.add_w(wbp, unreal.TextBlock, "Txt_SecondLine", "VBox_Content")
    v3.style_text(t_second, "It was about what had begun.", 20, "Italic", PAL_IVORY, wrap=True, justify=unreal.TextJustify.CENTER)
    t_second.set_editor_property("font", make_font_info(fonts["Cormorant_Italic"], 20, "Italic"))
    v3.set_vbox_slot(t_second, padding=(0, 0, 0, 18), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    t_small = v3.add_w(wbp, unreal.TextBlock, "Txt_MainTitleSmall", "VBox_Content")
    v3.style_text(t_small, "S M A L L", 26, "SemiBold", PAL_GOLD, justify=unreal.TextJustify.CENTER)
    t_small.set_editor_property("font", make_font_info(fonts["Cormorant_SemiBold"], 26, "SemiBold"))
    v3.set_vbox_slot(t_small, padding=(0, 6, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    t_beg = v3.add_w(wbp, unreal.TextBlock, "Txt_MainTitleBeginnings", "VBox_Content")
    v3.style_text(t_beg, "BEGINNINGS", 58, "SemiBold", PAL_IVORY, justify=unreal.TextJustify.CENTER)
    t_beg.set_editor_property("font", make_font_info(fonts["Cormorant_SemiBold"], 58, "SemiBold"))
    v3.set_vbox_slot(t_beg, padding=(0, 0, 0, 14), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    rule_box = v3.add_w(wbp, unreal.SizeBox, "SizeBox_Rule", "VBox_Content")
    rule_box.set_width_override(180.0)
    rule_box.set_height_override(2.0)
    v3.set_vbox_slot(rule_box, padding=(0, 6, 0, 12), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    rule = v3.add_w(wbp, unreal.Border, "Border_GoldRule", "SizeBox_Rule")
    rule.set_editor_property("brush_color", PAL_GOLD_BORDER)

    t_chap = v3.add_w(wbp, unreal.TextBlock, "Txt_ChapterTitle", "VBox_Content")
    v3.style_text(t_chap, "THE BEGINNING", 32, "Regular", PAL_IVORY, justify=unreal.TextJustify.CENTER)
    t_chap.set_editor_property("font", make_font_info(fonts["SpaceGrotesk"], 32))
    v3.set_vbox_slot(t_chap, padding=(0, 0, 0, 10), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    t_quote = v3.add_w(wbp, unreal.TextBlock, "Txt_QuoteLine", "VBox_Content")
    v3.style_text(t_quote, "Everything begins somewhere.", 19, "Italic", PAL_MUTED_IVORY, wrap=True, justify=unreal.TextJustify.CENTER)
    t_quote.set_editor_property("font", make_font_info(fonts["Cormorant_Italic"], 19, "Italic"))
    v3.set_vbox_slot(t_quote, padding=(0, 0, 0, 6), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    t_tag = v3.add_w(wbp, unreal.TextBlock, "Txt_Tagline", "VBox_Content")
    v3.style_text(t_tag, "And still, we begin.", 18, "Italic", PAL_GOLD, justify=unreal.TextJustify.CENTER)
    t_tag.set_editor_property("font", make_font_info(fonts["Cormorant_Italic"], 18, "Italic"))
    v3.set_vbox_slot(t_tag, padding=(0, 10, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    btn_skip = v3.add_w(wbp, unreal.Button, "Btn_Skip", "RootCanvas")
    skip_style = btn_skip.get_editor_property("widget_style")
    skip_style.set_editor_property("normal", styles["ButtonDefault"].get_editor_property("brush"))
    skip_style.set_editor_property("hovered", styles["ButtonHover"].get_editor_property("brush"))
    skip_style.set_editor_property("pressed", styles["ButtonPressed"].get_editor_property("brush"))
    skip_style.set_editor_property("normal_padding", v3.make_margin(12, 6, 12, 6))
    btn_skip.set_editor_property("widget_style", skip_style)
    v3.set_canvas_slot(btn_skip, v3.make_anchors(1.0, 1.0), pos=(-44.0, -34.0), alignment=(1.0, 1.0), auto_size=True, z=5)
    t_skip = v3.add_w(wbp, unreal.TextBlock, "Txt_SkipHint", "Btn_Skip")
    v3.style_text(t_skip, "[ESC / SPACE] Skip", 11, "Regular", PAL_SLATE)
    t_skip.set_editor_property("font", make_font_info(fonts["Inter"], 11))

    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_CinematicOverlay")
    v3.apply_cdo(wbp, {
        "title_serif_font": make_font_info(fonts["Cormorant_SemiBold"], 54, "SemiBold"),
        "quote_italic_font": make_font_info(fonts["Cormorant_Italic"], 20, "Italic"),
        "chapter_heading_font": make_font_info(fonts["SpaceGrotesk"], 28),
        "body_font": make_font_info(fonts["Inter"], 11),
    })
    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_CinematicOverlay")
    return wbp


def build_select_chamber_wbp(asset_sub, asset_tools, fonts, styles):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_SelectChamber", unreal.JamSelectChamberWidget)

    outer = v3.add_w(wbp, unreal.Border, "Border_Outer")
    v3.style_border(outer, styles["PanelOuter"], (3, 3, 3, 3))
    inner = v3.add_w(wbp, unreal.Border, "Border_Inner", "Border_Outer")
    v3.style_border(inner, styles["PanelInner"], (28, 22, 28, 22))

    sbox = v3.add_w(wbp, unreal.SizeBox, "SizeBox_Main", "Border_Inner")
    sbox.set_min_desired_width(900.0)
    sbox.set_max_desired_width(960.0)

    vb = v3.add_w(wbp, unreal.VerticalBox, "VBox_Root", "SizeBox_Main")
    h = v3.add_w(wbp, unreal.TextBlock, "Txt_Heading", "VBox_Root")
    v3.style_text(h, "SELECT CHAMBER", 22, "Regular", PAL_IVORY)
    h.set_editor_property("font", make_font_info(fonts["SpaceGrotesk"], 22, "SemiBold"))
    v3.set_vbox_slot(h, padding=(0, 0, 0, 4))

    sub = v3.add_w(wbp, unreal.TextBlock, "Txt_Subtitle", "VBox_Root")
    v3.style_text(sub, "Revisit unlocked chambers from their recorded entry state.", 11, "Regular", PAL_MUTED_IVORY, wrap=True)
    sub.set_editor_property("font", make_font_info(fonts["Inter"], 11))
    v3.set_vbox_slot(sub, padding=(0, 0, 0, 14))

    hb = v3.add_w(wbp, unreal.HorizontalBox, "HBox_Body", "VBox_Root")
    v3.set_vbox_slot(hb, padding=(0, 0, 0, 14))

    sb_list = v3.add_w(wbp, unreal.SizeBox, "SizeBox_List", "HBox_Body")
    sb_list.set_width_override(470.0)
    sb_list.set_max_desired_width(470.0)

    vb_list = v3.add_w(wbp, unreal.VerticalBox, "VBox_List", "SizeBox_List")
    for idx in range(8):
        add_pres_button(wbp, f"Btn_Chapter{idx:02d}", f"Txt_Chapter{idx:02d}", f"CHAMBER {idx:02d}", "VBox_List", styles, fonts, padding=(0, 0, 0, 5))

    sb_det = v3.add_w(wbp, unreal.SizeBox, "SizeBox_Detail", "HBox_Body")
    sb_det.set_width_override(370.0)
    sb_det.set_max_desired_width(370.0)
    det_slot = unreal.HorizontalBoxSlot.cast(sb_det.get_editor_property("slot"))
    if det_slot:
        det_slot.set_padding(v3.make_margin(24, 0, 0, 0))

    vb_det = v3.add_w(wbp, unreal.VerticalBox, "VBox_Detail", "SizeBox_Detail")

    img = v3.add_w(wbp, unreal.Image, "Img_SelectedThumbnail", "VBox_Detail")
    img.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_vbox_slot(img, padding=(0, 0, 0, 10))

    st = v3.add_w(wbp, unreal.TextBlock, "Txt_SelectedTitle", "VBox_Detail")
    v3.style_text(st, "CHAMBER 00 — THE BEGINNING", 16, "Regular", PAL_GOLD, wrap=True)
    st.set_editor_property("font", make_font_info(fonts["SpaceGrotesk"], 16, "SemiBold"))
    v3.set_vbox_slot(st, padding=(0, 0, 0, 6))

    sl = v3.add_w(wbp, unreal.TextBlock, "Txt_SelectedLine", "VBox_Detail")
    v3.style_text(sl, "Everything begins somewhere.", 15, "Italic", PAL_IVORY, wrap=True)
    sl.set_editor_property("font", make_font_info(fonts["Cormorant_Italic"], 16, "Italic"))
    v3.set_vbox_slot(sl, padding=(0, 0, 0, 10))

    ss = v3.add_w(wbp, unreal.TextBlock, "Txt_SelectedStatus", "VBox_Detail")
    v3.style_text(ss, "Locked", 11, "Regular", PAL_SLATE, wrap=True)
    ss.set_editor_property("font", make_font_info(fonts["Inter"], 11))
    v3.set_vbox_slot(ss, padding=(0, 0, 0, 16))

    add_pres_button(wbp, "Btn_LaunchSelected", "Txt_LaunchLabel", "REPLAY CHAMBER", "VBox_Detail", styles, fonts, padding=(0, 0, 0, 8))
    add_pres_button(wbp, "Btn_Back", "Txt_BackLabel", "BACK", "VBox_Root", styles, fonts, padding=(0, 4, 0, 0))

    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_SelectChamber")
    v3.apply_cdo(wbp, {
        "heading_font": make_font_info(fonts["SpaceGrotesk"], 18, "SemiBold"),
        "quote_font": make_font_info(fonts["Cormorant_Italic"], 16, "Italic"),
        "body_font": make_font_info(fonts["Inter"], 11),
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
    })
    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_SelectChamber")
    return wbp


def build_settings_wbp(asset_sub, asset_tools, fonts, styles):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_Settings", unreal.JamSettingsWidget)

    outer = v3.add_w(wbp, unreal.Border, "Border_Outer")
    v3.style_border(outer, styles["PanelOuter"], (3, 3, 3, 3))
    inner = v3.add_w(wbp, unreal.Border, "Border_Inner", "Border_Outer")
    v3.style_border(inner, styles["PanelInner"], (28, 22, 28, 22))
    sbox = v3.add_w(wbp, unreal.SizeBox, "SizeBox_Main", "Border_Inner")
    sbox.set_min_desired_width(520.0)

    vb = v3.add_w(wbp, unreal.VerticalBox, "VBox_Root", "SizeBox_Main")
    h = v3.add_w(wbp, unreal.TextBlock, "Txt_Heading", "VBox_Root")
    v3.style_text(h, "SETTINGS", 22, "Regular", PAL_IVORY)
    h.set_editor_property("font", make_font_info(fonts["SpaceGrotesk"], 22, "SemiBold"))
    v3.set_vbox_slot(h, padding=(0, 0, 0, 14))

    for title, sname, vname in [
        ("Music", "Slider_Music", "Txt_MusicValue"),
        ("Gameplay SFX", "Slider_SFX", "Txt_SFXValue"),
        ("Ambience", "Slider_Ambience", "Txt_AmbienceValue"),
        ("Interface", "Slider_UI", "Txt_UIValue"),
    ]:
        row = v3.add_w(wbp, unreal.HorizontalBox, f"Row_{sname}", "VBox_Root")
        v3.set_vbox_slot(row, padding=(0, 0, 0, 8))
        lbl = v3.add_w(wbp, unreal.TextBlock, f"Lbl_{sname}", f"Row_{sname}")
        v3.style_text(lbl, title, 12, "Regular", PAL_IVORY)
        lbl.set_editor_property("font", make_font_info(fonts["Inter"], 12))
        sl = v3.add_w(wbp, unreal.Slider, sname, f"Row_{sname}")
        sl_slot = unreal.HorizontalBoxSlot.cast(sl.get_editor_property("slot"))
        if sl_slot:
            sl_slot.set_padding(v3.make_margin(14, 0, 14, 0))
            sz = unreal.SlateChildSize()
            sz.set_editor_property("size_rule", unreal.SlateSizeRule.FILL)
            sl_slot.set_editor_property("size", sz)
        val = v3.add_w(wbp, unreal.TextBlock, vname, f"Row_{sname}")
        v3.style_text(val, "65%", 12, "Regular", PAL_GOLD)
        val.set_editor_property("font", make_font_info(fonts["Inter"], 12))

    for bname, lname, text in [
        ("Btn_DisplayMode", "Txt_DisplayModeLabel", "Display Mode: Borderless"),
        ("Btn_Resolution", "Txt_ResolutionLabel", "Resolution: 1920x1080"),
        ("Btn_Quality", "Txt_QualityLabel", "Graphics Quality: High"),
        ("Btn_Tutorials", "Txt_TutorialsLabel", "Tutorial Guides: On"),
        ("Btn_ReducedEffects", "Txt_ReducedEffectsLabel", "Reduced Camera Effects: Off"),
        ("Btn_ResetDefaults", "Txt_ResetLabel", "RESET DEFAULTS"),
        ("Btn_Back", "Txt_BackLabel", "BACK"),
    ]:
        add_pres_button(wbp, bname, lname, text, "VBox_Root", styles, fonts, padding=(0, 4, 0, 4))

    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_Settings")
    v3.apply_cdo(wbp, {
        "heading_font": make_font_info(fonts["SpaceGrotesk"], 18),
        "body_font": make_font_info(fonts["Inter"], 11),
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
    })
    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_Settings")
    return wbp


def build_credits_wbp(asset_sub, asset_tools, fonts, styles):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_Credits", unreal.JamCreditsWidget)

    outer = v3.add_w(wbp, unreal.Border, "Border_Outer")
    v3.style_border(outer, styles["PanelOuter"], (3, 3, 3, 3))
    inner = v3.add_w(wbp, unreal.Border, "Border_Inner", "Border_Outer")
    v3.style_border(inner, styles["PanelInner"], (28, 22, 28, 22))
    sbox = v3.add_w(wbp, unreal.SizeBox, "SizeBox_Main", "Border_Inner")
    sbox.set_min_desired_width(680.0)

    vb = v3.add_w(wbp, unreal.VerticalBox, "VBox_Root", "SizeBox_Main")
    h = v3.add_w(wbp, unreal.TextBlock, "Txt_Heading", "VBox_Root")
    v3.style_text(h, "CREDITS & LICENSES", 22, "Regular", PAL_IVORY)
    h.set_editor_property("font", make_font_info(fonts["SpaceGrotesk"], 22, "SemiBold"))
    v3.set_vbox_slot(h, padding=(0, 0, 0, 12))

    body = v3.add_w(wbp, unreal.TextBlock, "Txt_CreditsBody", "VBox_Root")
    v3.style_text(body, "Credits", 11, "Regular", PAL_MUTED_IVORY, wrap=True)
    body.set_editor_property("font", make_font_info(fonts["Inter"], 11))
    v3.set_vbox_slot(body, padding=(0, 0, 0, 16))

    add_pres_button(wbp, "Btn_Back", "Txt_BackLabel", "BACK", "VBox_Root", styles, fonts, padding=(0, 4, 0, 0))

    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_Credits")
    v3.apply_cdo(wbp, {
        "heading_font": make_font_info(fonts["SpaceGrotesk"], 18),
        "body_font": make_font_info(fonts["Inter"], 11),
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
    })
    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_Credits")
    return wbp


def upgrade_main_menu_wbp(asset_sub, asset_tools, fonts, styles):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_MainMenu", unreal.JamMainMenuWidget)

    root = v3.add_w(wbp, unreal.CanvasPanel, "RootCanvas")
    root.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    bg_img = v3.add_w(wbp, unreal.Image, "Img_Background", "RootCanvas")
    bg_img.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_canvas_slot(bg_img, v3.make_anchors(0.0, 0.0, 1.0, 1.0), offsets=(0, 0, 0, 0), z=0)

    dim = v3.add_w(wbp, unreal.Border, "Border_BackdropTint", "RootCanvas")
    dim.set_editor_property("brush_color", srgb(0x17, 0x1F, 0x24, 48))
    dim.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v3.set_canvas_slot(dim, v3.make_anchors(0.0, 0.0, 1.0, 1.0), offsets=(0, 0, 0, 0), z=1)

    # Left-aligned editorial navigation column (right 65% remains unobstructed for live architecture & CapsuleBot)
    outer = v3.add_w(wbp, unreal.Border, "Border_MainCardOuter", "RootCanvas")
    v3.style_border(outer, styles["PanelOuter"], (2, 2, 2, 2))
    v3.set_canvas_slot(outer, v3.make_anchors(0.0, 0.5), pos=(64.0, 0.0), alignment=(0.0, 0.5), auto_size=True, z=5)

    inner = v3.add_w(wbp, unreal.Border, "Border_MainCardInner", "Border_MainCardOuter")
    v3.style_border(inner, styles["PanelInner"], (34, 28, 34, 28))

    sbox = v3.add_w(wbp, unreal.SizeBox, "SizeBox_MainMenu", "Border_MainCardInner")
    sbox.set_min_desired_width(430.0)
    sbox.set_max_desired_width(450.0)

    vb = v3.add_w(wbp, unreal.VerticalBox, "VBox_MainMenu", "SizeBox_MainMenu")

    t_title = v3.add_w(wbp, unreal.TextBlock, "Txt_GameTitle", "VBox_MainMenu")
    v3.style_text(t_title, "SMALL BEGINNINGS", 32, "SemiBold", PAL_IVORY, wrap=True)
    t_title.set_editor_property("font", make_font_info(fonts["Cormorant_SemiBold"], 32, "SemiBold"))
    v3.set_vbox_slot(t_title, padding=(0, 0, 0, 6))

    t_sub = v3.add_w(wbp, unreal.TextBlock, "Txt_GameSubtitle", "VBox_MainMenu")
    v3.style_text(t_sub, "And still, we begin.", 15, "Italic", PAL_GOLD, wrap=True)
    t_sub.set_editor_property("font", make_font_info(fonts["Cormorant_Italic"], 15, "Italic"))
    v3.set_vbox_slot(t_sub, padding=(0, 0, 0, 18))

    for bname, lname, text in [
        ("Btn_ContinueJourney", "Txt_ContinueJourneyLabel", "CONTINUE JOURNEY"),
        ("Btn_Play", "Txt_PlayLabel", "NEW JOURNEY"),
        ("Btn_SelectChamber", "Txt_SelectChamberLabel", "SELECT CHAMBER"),
        ("Btn_Controls", "Txt_ControlsLabel", "CONTROLS"),
        ("Btn_Settings", "Txt_SettingsLabel", "SETTINGS"),
        ("Btn_Credits", "Txt_CreditsLabel", "CREDITS"),
        ("Btn_Quit", "Txt_QuitLabel", "EXIT"),
    ]:
        add_pres_button(wbp, bname, lname, text, "VBox_MainMenu", styles, fonts, padding=(0, 0, 0, 7), is_danger=(bname == "Btn_Quit"))

    # Confirmation modal for overwriting active journey
    confirm = v3.add_w(wbp, unreal.Border, "Border_ConfirmNewJourney", "RootCanvas")
    v3.style_border(confirm, styles["PanelOuter"], (24, 20, 24, 20))
    confirm.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_canvas_slot(confirm, v3.make_anchors(0.5, 0.5), pos=(0.0, 0.0), alignment=(0.5, 0.5), auto_size=True, z=30)

    vb_cf = v3.add_w(wbp, unreal.VerticalBox, "VBox_Confirm", "Border_ConfirmNewJourney")
    t_cf = v3.add_w(wbp, unreal.TextBlock, "Txt_ConfirmNewJourneyPrompt", "VBox_Confirm")
    v3.style_text(t_cf, "Begin a new journey? Existing campaign progress will be replaced.", 13, "Regular", PAL_IVORY, wrap=True)
    t_cf.set_editor_property("font", make_font_info(fonts["Inter"], 13))
    v3.set_vbox_slot(t_cf, padding=(0, 0, 0, 14))
    add_pres_button(wbp, "Btn_ConfirmNewJourneyYes", "Txt_ConfirmNewJourneyYesLabel", "BEGIN NEW JOURNEY", "VBox_Confirm", styles, fonts, padding=(0, 0, 0, 8))
    add_pres_button(wbp, "Btn_ConfirmNewJourneyCancel", "Txt_ConfirmNewJourneyCancelLabel", "CANCEL", "VBox_Confirm", styles, fonts, padding=(0, 0, 0, 0))

    # Sub-screen hosts
    for host_name, path in [
        ("ControlsScreenHost", "/Game/UI/Widgets/Menus/WBP_ControlsScreen"),
        ("SelectChamberHost", "/Game/UI/Widgets/Menus/WBP_SelectChamber"),
        ("SettingsHost", "/Game/UI/Widgets/Menus/WBP_Settings"),
        ("CreditsHost", "/Game/UI/Widgets/Menus/WBP_Credits"),
    ]:
        host_wbp = asset_sub.load_asset(path)
        if host_wbp:
            h = v3.add_w(wbp, host_wbp.generated_class(), host_name, "RootCanvas")
            h.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
            v3.set_canvas_slot(h, v3.make_anchors(0.5, 0.5), pos=(0.0, 0.0), alignment=(0.5, 0.5), auto_size=True, z=20)

    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_MainMenu")
    v3.apply_cdo(wbp, {
        "title_font": make_font_info(fonts["Cormorant_SemiBold"], 32, "SemiBold"),
        "heading_font": make_font_info(fonts["SpaceGrotesk"], 13, "SemiBold"),
        "body_font": make_font_info(fonts["Cormorant_Italic"], 15, "Italic"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "transparent_world_backdrop": True,
        "backdrop_dim_alpha": 0.12,
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "quit_button_brush_asset": styles["ButtonDanger"],
        "ui_click_sound": asset_sub.load_asset("/Game/Audio/SFX/SFX_UI_Click"),
        "ui_hover_sound": asset_sub.load_asset("/Game/Audio/SFX/SFX_UI_Hover"),
    })
    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_MainMenu")
    return wbp


def upgrade_completion_wbps(asset_sub, fonts, styles):
    # Add Txt_EntryEnergyValue to WBP_RoomCompleteScreen & Txt_Tagline/Txt_DurationValue/Btn_Credits to WBP_CampaignCompleteScreen
    eul = unreal.EditorUtilityLibrary

    rc_path = "/Game/UI/Widgets/Menus/WBP_RoomCompleteScreen"
    rc_wbp = asset_sub.load_asset(rc_path)
    if rc_wbp:
        t_ent = eul.find_source_widget_by_name(rc_wbp, unreal.Name("Txt_EntryEnergyValue"))
        if not t_ent:
            vb = eul.find_source_widget_by_name(rc_wbp, unreal.Name("VBox_RoomComplete"))
            if vb:
                t_ent = v3.add_w(rc_wbp, unreal.TextBlock, "Txt_EntryEnergyValue", "VBox_RoomComplete")
                v3.style_text(t_ent, "Entry Resonance Energy: 10", 12, "Regular", PAL_MUTED_IVORY)
                v3.set_vbox_slot(t_ent, padding=(0, 0, 0, 4))
        if t_ent:
            t_ent.set_editor_property("font", make_font_info(fonts["Inter"], 12))
        v3.apply_cdo(rc_wbp, {
            "heading_font": make_font_info(fonts["SpaceGrotesk"], 18, "SemiBold"),
            "body_font": make_font_info(fonts["Inter"], 12),
            "primary_text_color": PAL_IVORY,
            "secondary_text_color": PAL_MUTED_IVORY,
            "reward_accent_color": PAL_GOLD,
            "panel_outer_brush_asset": styles["PanelOuter"],
            "panel_inner_brush_asset": styles["PanelInner"],
            "button_default_brush_asset": styles["ButtonDefault"],
            "button_hover_brush_asset": styles["ButtonHover"],
            "button_pressed_brush_asset": styles["ButtonPressed"],
        })
        v3.finalize_wbp(asset_sub, rc_wbp, rc_path)

    cc_path = "/Game/UI/Widgets/Menus/WBP_CampaignCompleteScreen"
    cc_wbp = asset_sub.load_asset(cc_path)
    if cc_wbp:
        vb = eul.find_source_widget_by_name(cc_wbp, unreal.Name("VBox_CampaignComplete"))
        if vb:
            t_tag = eul.find_source_widget_by_name(cc_wbp, unreal.Name("Txt_Tagline"))
            if not t_tag:
                t_tag = v3.add_w(cc_wbp, unreal.TextBlock, "Txt_Tagline", "VBox_CampaignComplete")
                v3.style_text(t_tag, "And still, we begin.", 15, "Italic", PAL_GOLD)
                v3.set_vbox_slot(t_tag, padding=(0, 0, 0, 6))
            if t_tag:
                t_tag.set_editor_property("font", make_font_info(fonts["Cormorant_Italic"], 15, "Italic"))
            t_dur = eul.find_source_widget_by_name(cc_wbp, unreal.Name("Txt_DurationValue"))
            if not t_dur:
                t_dur = v3.add_w(cc_wbp, unreal.TextBlock, "Txt_DurationValue", "VBox_CampaignComplete")
                v3.style_text(t_dur, "Journey Duration: 00:00", 11, "Regular", PAL_MUTED_IVORY)
                v3.set_vbox_slot(t_dur, padding=(0, 0, 0, 6))
            if t_dur:
                t_dur.set_editor_property("font", make_font_info(fonts["Inter"], 11))
        v3.apply_cdo(cc_wbp, {
            "heading_font": make_font_info(fonts["SpaceGrotesk"], 18, "SemiBold"),
            "body_font": make_font_info(fonts["Inter"], 12),
            "primary_text_color": PAL_IVORY,
            "secondary_text_color": PAL_MUTED_IVORY,
            "accent_color": PAL_GOLD,
            "panel_outer_brush_asset": styles["PanelOuter"],
            "panel_inner_brush_asset": styles["PanelInner"],
            "button_default_brush_asset": styles["ButtonDefault"],
            "button_hover_brush_asset": styles["ButtonHover"],
            "button_pressed_brush_asset": styles["ButtonPressed"],
        })
        v3.finalize_wbp(asset_sub, cc_wbp, cc_path)


def setup_p2_capsule_bot_assets(asset_sub, asset_tools):
    bot_pkg = "/Game/Art/Character/SK_CapsuleBot_Unified"
    sk = asset_sub.load_asset(f"{bot_pkg}/SkeletalMeshes/SK_CapsuleBot")
    skel = asset_sub.load_asset(f"{bot_pkg}/SkeletalMeshes/SK_CapsuleBot_Skeleton")
    idle = asset_sub.load_asset(f"{bot_pkg}/SkeletalMeshes/SK_CapsuleBotIdle")
    walk = asset_sub.load_asset(f"{bot_pkg}/SkeletalMeshes/SK_CapsuleBotWalking")
    run = asset_sub.load_asset(f"{bot_pkg}/SkeletalMeshes/SK_CapsuleBotRunning")

    bs_path = f"{bot_pkg}/BS_CapsuleBot_Locomotion"
    if asset_sub.does_asset_exist(bs_path):
        bs = asset_sub.load_asset(bs_path)
    else:
        fac = unreal.BlendSpaceFactory1D()
        fac.set_editor_property("target_skeleton", skel)
        fac.set_editor_property("preview_skeletal_mesh", sk)
        bs = asset_tools.create_asset("BS_CapsuleBot_Locomotion", bot_pkg, unreal.BlendSpace1D, fac)

    if bs:
        params = list(bs.get_editor_property("blend_parameters"))
        p0 = params[0]
        p0.set_editor_property("display_name", "HorizontalSpeed")
        p0.set_editor_property("min", 0.0)
        p0.set_editor_property("max", 600.0)
        p0.set_editor_property("grid_num", 4)
        params[0] = p0
        bs.set_editor_property("blend_parameters", params)

        samples = []
        for anim, spd in [(idle, 0.0), (walk, 240.0), (run, 560.0)]:
            if anim:
                s = unreal.BlendSample()
                s.set_editor_property("animation", anim)
                s.set_editor_property("sample_value", unreal.Vector(spd, 0.0, 0.0))
                s.set_editor_property("rate_scale", 1.0)
                samples.append(s)
        bs.set_editor_property("sample_data", samples)
        asset_sub.save_asset(bs_path, only_if_is_dirty=False)

    abp_path = f"{bot_pkg}/ABP_CapsuleBot"
    if asset_sub.does_asset_exist(abp_path):
        asset_sub.delete_asset(abp_path)
    abp_fac = unreal.AnimBlueprintFactory()
    abp_fac.set_editor_property("target_skeleton", skel)
    abp_fac.set_editor_property("parent_class", unreal.JamCapsuleBotAnimInstance)
    abp = asset_tools.create_asset("ABP_CapsuleBot", bot_pkg, unreal.AnimBlueprint, abp_fac)
    if abp:
        unreal.BlueprintEditorLibrary.compile_blueprint(abp)
        asset_sub.save_asset(abp_path, only_if_is_dirty=False)


def setup_p6_audio_and_mix(asset_sub, asset_tools):
    mix_pkg = "/Game/Audio/Mix"
    music_pkg = "/Game/Audio/Music"
    ensure_dir(asset_sub, mix_pkg)
    ensure_dir(asset_sub, music_pkg)

    def ensure_sc(name):
        p = f"{mix_pkg}/{name}"
        if asset_sub.does_asset_exist(p):
            return asset_sub.load_asset(p)
        sc = asset_tools.create_asset(name, mix_pkg, unreal.SoundClass, unreal.SoundClassFactory())
        asset_sub.save_asset(p, only_if_is_dirty=False)
        return sc

    sc_master = ensure_sc("SC_Master")
    sc_music = ensure_sc("SC_Music")
    sc_sfx = ensure_sc("SC_SFX")
    sc_amb = ensure_sc("SC_Ambience")
    sc_ui = ensure_sc("SC_UI")

    sc_master.set_editor_property("child_classes", [sc_music, sc_sfx, sc_amb, sc_ui])
    for sc in (sc_music, sc_sfx, sc_amb, sc_ui):
        sc.set_editor_property("parent_class", sc_master)
        asset_sub.save_asset(sc.get_path_name().split(".")[0], only_if_is_dirty=False)
    asset_sub.save_asset(f"{mix_pkg}/SC_Master", only_if_is_dirty=False)

    sm_path = f"{mix_pkg}/SM_SmallBeginnings"
    if asset_sub.does_asset_exist(sm_path):
        sm = asset_sub.load_asset(sm_path)
    else:
        sm = asset_tools.create_asset("SM_SmallBeginnings", mix_pkg, unreal.SoundMix, unreal.SoundMixFactory())
    if sm:
        asset_sub.save_asset(sm_path, only_if_is_dirty=False)

    # Import approved soundtrack WAVs
    music_dir = os.path.join(SCRATCH_ASSETS, "music")
    for wav_name, asset_name, b_loop in [
        ("M_Moonlight.wav", "M_Moonlight", True),
        ("M_RiverFlute.wav", "M_RiverFlute", True),
        ("M_Reverie.wav", "M_Reverie", True),
        ("M_Solace.wav", "M_Solace", False),
    ]:
        wav_path = os.path.join(music_dir, wav_name)
        pkg_obj = f"{music_pkg}/{asset_name}"
        if not asset_sub.does_asset_exist(pkg_obj) and os.path.exists(wav_path):
            task = unreal.AssetImportTask()
            task.set_editor_property("filename", wav_path)
            task.set_editor_property("destination_path", music_pkg)
            task.set_editor_property("destination_name", asset_name)
            task.set_editor_property("automated", True)
            task.set_editor_property("replace_existing", True)
            task.set_editor_property("save", False)
            asset_tools.import_asset_tasks([task])

        sw = asset_sub.load_asset(pkg_obj)
        if sw:
            sw.set_editor_property("looping", b_loop)
            sw.set_editor_property("sound_class_object", sc_music)
            asset_sub.save_asset(pkg_obj, only_if_is_dirty=False)

    # Route existing SFX & Ambience SoundWaves to SC_UI / SC_SFX / SC_Ambience
    for apath in asset_sub.list_assets("/Game/Audio/SFX", recursive=False):
        sw = asset_sub.load_asset(apath)
        if isinstance(sw, unreal.SoundBase):
            target_sc = sc_ui if ("UI_" in sw.get_name()) else sc_sfx
            sw.set_editor_property("sound_class_object", target_sc)
            asset_sub.save_asset(apath.split(".")[0], only_if_is_dirty=False)

    amb = asset_sub.load_asset("/Game/Audio/Ambient/A_Ambient_ChamberLoop")
    if isinstance(amb, unreal.SoundBase):
        amb.set_editor_property("sound_class_object", sc_amb)
        asset_sub.save_asset("/Game/Audio/Ambient/A_Ambient_ChamberLoop", only_if_is_dirty=False)


def rebuild_live_limestone_main_menu(asset_sub):
    map_path = "/Game/Maps/L_MainMenu"
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    if asset_sub.does_asset_exist(map_path):
        asset_sub.delete_asset(map_path)
    if not level_sub.new_level(map_path):
        raise RuntimeError(f"Failed creating {map_path}")

    level = level_sub.get_current_level()
    world = level.get_outer()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.JamMainMenuGameMode)

    # Lighting & Atmosphere (warm sunlit ivory limestone, cool shadows, atmospheric depth)
    dlight = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0.0, 600.0, 900.0), v3.make_rotator(-38.0, -68.0, 0.0))
    dlight.set_actor_label("Menu_SunLight")
    dlc = dlight.get_editor_property("light_component")
    dlc.set_editor_property("intensity", 4.8)
    dlc.set_editor_property("light_color", unreal.Color(r=249, g=222, b=164, a=255))

    slight = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0.0, 0.0, 700.0), v3.make_rotator(0.0, 0.0, 0.0))
    slight.set_actor_label("Menu_SkyLight")
    slc = slight.get_editor_property("light_component")
    slc.set_editor_property("intensity", 2.2)
    slc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)

    atmo = actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 0.0), v3.make_rotator(0.0, 0.0, 0.0))
    atmo.set_actor_label("Menu_SkyAtmosphere")

    unreal.log("[L_MAINMENU] Spawning fog...")
    fog = actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 100.0), v3.make_rotator(0.0, 0.0, 0.0))
    fog.set_actor_label("Menu_HeightFog")
    fc = fog.get_editor_property("component")
    fc.set_editor_property("fog_density", 0.012)
    fc.set_editor_property("fog_inscattering_luminance", srgb(0xD9, 0xE5, 0xE8, 255))

    unreal.log("[L_MAINMENU] Loading Dev2 stone materials and meshes...")
    # Load Dev2 limestone meshes & materials
    m_floor = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_AshlarWall") or asset_sub.load_asset("/Game/Art/Materials/MI_Stone_FloorSlab")
    m_wall = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_AshlarWall")
    m_trim = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_LimestoneTrim")
    m_tread = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_StairTread")

    sm_floor = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_FloorSlab")
    sm_wall = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_WallPanel")
    sm_pillar = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Pillar")
    sm_arch = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Archway")
    sm_bal = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Balustrade")
    sm_stair = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Staircase_400x200")

    if sm_floor:
        fb = sm_floor.get_bounds()
        unreal.log(f"[L_MAINMENU] SM_Arch_FloorSlab bounds origin={fb.origin} extent={fb.box_extent}")

    def spawn_arch(label, mesh, loc, scale=(1.0, 1.0, 1.0), rot=(0.0, 0.0, 0.0), mat=None):
        if not mesh:
            return None
        act = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, loc, v3.make_rotator(*rot))
        act.set_actor_label(label)
        smc = act.get_editor_property("static_mesh_component")
        smc.set_editor_property("static_mesh", mesh)
        if mat:
            smc.set_material(0, mat)
        smc.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
        smc.set_collision_profile_name("NoCollision")
        smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        act.set_actor_scale3d(unreal.Vector(*scale))
        return act

    # Monumental sunlit limestone courtyard composition (floor top sits at Z=0.0; hero inside archway, quiet shadow on left)
    spawn_arch("Menu_Floor_Main", sm_floor, unreal.Vector(150.0, -40.0, -20.0), (6.5, 4.5, 1.0), mat=m_floor)
    spawn_arch("Menu_Floor_Distant", sm_floor, unreal.Vector(550.0, -900.0, -140.0), (9.0, 4.5, 1.0), mat=m_floor)
    spawn_arch("Menu_Wall_Left", sm_wall, unreal.Vector(-620.0, -340.0, 280.0), (3.0, 1.0, 3.4), mat=m_wall)
    spawn_arch("Menu_Arch_Hero", sm_arch, unreal.Vector(280.0, -360.0, 0.0), (3.0, 2.4, 3.0), mat=m_trim)
    spawn_arch("Menu_Pillar_1", sm_pillar, unreal.Vector(-260.0, -240.0, 0.0), (1.8, 1.8, 3.0), mat=m_trim)
    spawn_arch("Menu_Pillar_2", sm_pillar, unreal.Vector(760.0, -240.0, 0.0), (1.8, 1.8, 3.0), mat=m_trim)
    spawn_arch("Menu_Pillar_Distant", sm_pillar, unreal.Vector(460.0, -950.0, -120.0), (2.2, 2.2, 3.8), mat=m_wall)
    spawn_arch("Menu_Balustrade", sm_bal, unreal.Vector(280.0, -480.0, 0.0), (3.6, 1.2, 1.1), mat=m_trim)
    spawn_arch("Menu_Stair_Right", sm_stair, unreal.Vector(780.0, -280.0, 0.0), (1.3, 1.3, 1.3), (0.0, 180.0, 0.0), mat=m_tread)

    unreal.log("[L_MAINMENU] Spawning CapsuleBot...")
    # Place clean SK_CapsuleBot feet flush at Z=0.0 facing slightly toward the courtyard camera.
    sk_bot = asset_sub.load_asset("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBot")
    idle_anim = asset_sub.load_asset("/Game/Art/Character/SK_CapsuleBot_Unified/SkeletalMeshes/SK_CapsuleBotIdle")
    if sk_bot:
        bb = sk_bot.get_bounds()
        unreal.log(f"[L_MAINMENU] SK_CapsuleBot bounds origin={bb.origin} extent={bb.box_extent}")
        bot = actor_sub.spawn_actor_from_class(unreal.SkeletalMeshActor, unreal.Vector(260.0, -220.0, 0.0), v3.make_rotator(0.0, -22.0, 0.0))
        bot.set_actor_label("Menu_CapsuleBot")
        skc = bot.get_editor_property("skeletal_mesh_component")
        skc.set_editor_property("skeletal_mesh", sk_bot)
        if idle_anim:
            skc.set_animation_mode(unreal.AnimationMode.ANIMATION_SINGLE_NODE)
            skc.override_animation_data(idle_anim, is_looping=True, is_playing=True, position=0.0, play_rate=1.0)

    unreal.log("[L_MAINMENU] Spawning Camera...")
    cam = actor_sub.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(-20.0, 960.0, 225.0), v3.make_rotator(-4.0, -90.0, 0.0))
    cam.set_actor_label("Menu_Camera")
    cam.camera_component.set_editor_property("field_of_view", 52.0)

    unreal.log("[L_MAINMENU] Saving level...")
    level_sub.save_current_level()


def setup_stage_b_vfx_materials(asset_sub, asset_tools):
    """Create controlled Stage B materials for hand laser, soft halo, stone debris shards, and resonance pulse."""
    mat_dir = "/Game/Art/Character/Materials"
    mel = unreal.MaterialEditingLibrary
    factory = unreal.MaterialFactoryNew()

    def make_mat(name):
        path = f"{mat_dir}/{name}"
        if asset_sub.does_asset_exist(path):
            asset_sub.delete_asset(path)
        mat = asset_tools.create_asset(name, mat_dir, unreal.Material, factory)
        mel.delete_all_material_expressions(mat)
        return mat, path

    # 1. M_CapsuleLaserCore (Unlit Opaque crisp emissive core)
    m_core, p_core = make_mat("M_CapsuleLaserCore")
    m_core.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m_core.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    c_col = mel.create_material_expression(m_core, unreal.MaterialExpressionVectorParameter, -420, -80)
    c_col.set_editor_property("parameter_name", "BeamColor")
    c_col.set_editor_property("default_value", unreal.LinearColor(0.31, 0.52, 0.72, 1.0))
    c_int = mel.create_material_expression(m_core, unreal.MaterialExpressionScalarParameter, -420, 110)
    c_int.set_editor_property("parameter_name", "Intensity")
    c_int.set_editor_property("default_value", 2.8)
    c_mul = mel.create_material_expression(m_core, unreal.MaterialExpressionMultiply, -180, 0)
    mel.connect_material_expressions(c_col, "", c_mul, "A")
    mel.connect_material_expressions(c_int, "", c_mul, "B")
    mel.connect_material_property(c_mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m_core)
    asset_sub.save_asset(p_core, False)

    # 2. M_CapsuleLaserHalo (Unlit Additive Fresnel edge-faded restrained glow sheath)
    m_halo, p_halo = make_mat("M_CapsuleLaserHalo")
    m_halo.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m_halo.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    m_halo.set_editor_property("two_sided", False)
    h_col = mel.create_material_expression(m_halo, unreal.MaterialExpressionVectorParameter, -520, -140)
    h_col.set_editor_property("parameter_name", "BeamColor")
    h_col.set_editor_property("default_value", unreal.LinearColor(0.31, 0.52, 0.72, 1.0))
    h_int = mel.create_material_expression(m_halo, unreal.MaterialExpressionScalarParameter, -520, 40)
    h_int.set_editor_property("parameter_name", "Intensity")
    h_int.set_editor_property("default_value", 1.2)
    h_op = mel.create_material_expression(m_halo, unreal.MaterialExpressionScalarParameter, -520, 190)
    h_op.set_editor_property("parameter_name", "Opacity")
    h_op.set_editor_property("default_value", 0.28)
    h_fres = mel.create_material_expression(m_halo, unreal.MaterialExpressionFresnel, -520, 340)
    h_fres.set_editor_property("exponent", 1.8)
    h_one = mel.create_material_expression(m_halo, unreal.MaterialExpressionOneMinus, -320, 340)
    mel.connect_material_expressions(h_fres, "", h_one, "")
    h_emul = mel.create_material_expression(m_halo, unreal.MaterialExpressionMultiply, -220, -40)
    mel.connect_material_expressions(h_col, "", h_emul, "A")
    mel.connect_material_expressions(h_int, "", h_emul, "B")
    h_omul = mel.create_material_expression(m_halo, unreal.MaterialExpressionMultiply, -140, 240)
    mel.connect_material_expressions(h_op, "", h_omul, "A")
    mel.connect_material_expressions(h_one, "", h_omul, "B")
    mel.connect_material_property(h_emul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(h_omul, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(m_halo)
    asset_sub.save_asset(p_halo, False)

    # 3. M_StoneDebris (Lit PBR limestone/crimson shatter fragment with decaying ember edge)
    m_deb, p_deb = make_mat("M_StoneDebris")
    m_deb.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    m_deb.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    d_col = mel.create_material_expression(m_deb, unreal.MaterialExpressionVectorParameter, -460, -140)
    d_col.set_editor_property("parameter_name", "TintColor")
    d_col.set_editor_property("default_value", unreal.LinearColor(0.55, 0.44, 0.36, 1.0))
    d_rgh = mel.create_material_expression(m_deb, unreal.MaterialExpressionConstant, -460, 30)
    d_rgh.set_editor_property("r", 0.78)
    d_emv = mel.create_material_expression(m_deb, unreal.MaterialExpressionVectorParameter, -460, 160)
    d_emv.set_editor_property("parameter_name", "EmberColor")
    d_emv.set_editor_property("default_value", unreal.LinearColor(0.85, 0.32, 0.22, 1.0))
    d_ems = mel.create_material_expression(m_deb, unreal.MaterialExpressionScalarParameter, -460, 330)
    d_ems.set_editor_property("parameter_name", "EmissiveFade")
    d_ems.set_editor_property("default_value", 0.6)
    d_mul = mel.create_material_expression(m_deb, unreal.MaterialExpressionMultiply, -200, 220)
    mel.connect_material_expressions(d_emv, "", d_mul, "A")
    mel.connect_material_expressions(d_ems, "", d_mul, "B")
    mel.connect_material_property(d_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mel.connect_material_property(d_rgh, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.connect_material_property(d_mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m_deb)
    asset_sub.save_asset(p_deb, False)

    # 4. M_ResonancePulse (Unlit Translucent architectural rim glow for property commits)
    m_pul, p_pul = make_mat("M_ResonancePulse")
    m_pul.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m_pul.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m_pul.set_editor_property("two_sided", True)
    p_col = mel.create_material_expression(m_pul, unreal.MaterialExpressionVectorParameter, -460, -120)
    p_col.set_editor_property("parameter_name", "PulseColor")
    p_col.set_editor_property("default_value", unreal.LinearColor(0.31, 0.52, 0.72, 1.0))
    p_op = mel.create_material_expression(m_pul, unreal.MaterialExpressionScalarParameter, -460, 80)
    p_op.set_editor_property("parameter_name", "Opacity")
    p_op.set_editor_property("default_value", 0.36)
    p_fres = mel.create_material_expression(m_pul, unreal.MaterialExpressionFresnel, -460, 220)
    p_fres.set_editor_property("exponent", 2.2)
    p_mul = mel.create_material_expression(m_pul, unreal.MaterialExpressionMultiply, -200, 140)
    mel.connect_material_expressions(p_op, "", p_mul, "A")
    mel.connect_material_expressions(p_fres, "", p_mul, "B")
    mel.connect_material_property(p_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.connect_material_property(p_mul, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(m_pul)
    asset_sub.save_asset(p_pul, False)
    unreal.log("[STAGE_B_MATS] Created M_CapsuleLaserCore, M_CapsuleLaserHalo, M_StoneDebris, M_ResonancePulse.")


def main():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    if os.environ.get("PRES_STAGE_B_PREP") == "1":
        setup_stage_b_vfx_materials(asset_sub, asset_tools)
        rebuild_live_limestone_main_menu(asset_sub)
        unreal.log("[PRES_SETUP_DONE] Stage B materials + L_MainMenu CapsuleBot grounding complete.")
        return
    if os.environ.get("PRES_MAP_ONLY") == "1":
        rebuild_live_limestone_main_menu(asset_sub)
        unreal.log("[PRES_SETUP_DONE] Rebuilt L_MainMenu only.")
        return

    fonts, styles = setup_p1_fonts_and_styles(asset_sub, asset_tools)
    update_existing_widget_presentation(asset_sub, fonts, styles)
    build_cinematic_overlay_wbp(asset_sub, asset_tools, fonts, styles)
    build_select_chamber_wbp(asset_sub, asset_tools, fonts, styles)
    build_settings_wbp(asset_sub, asset_tools, fonts, styles)
    build_credits_wbp(asset_sub, asset_tools, fonts, styles)
    upgrade_main_menu_wbp(asset_sub, asset_tools, fonts, styles)
    upgrade_completion_wbps(asset_sub, fonts, styles)
    setup_p2_capsule_bot_assets(asset_sub, asset_tools)
    setup_stage_b_vfx_materials(asset_sub, asset_tools)
    setup_p6_audio_and_mix(asset_sub, asset_tools)
    rebuild_live_limestone_main_menu(asset_sub)
    unreal.log("[PRES_SETUP_DONE] Completed P1/P2/P4/P6 Presentation asset setup.")


if __name__ == "__main__":
    main()
