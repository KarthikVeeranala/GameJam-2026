"""
Stage D Native UMG Redesign Builder for Small Beginnings (UE 5.7.4 Editor Python).

Adopts Stage C reference principles (Journey, GRIS, Monument Valley, Ori, Genshin Impact):
- Strips heavy double-border outer chrome and uniform outlined button stacks.
- Imports curated Lucide architectural icons (ISC), Kenney Input Prompts 1.5A (CC0 1.0),
  directional Charcoal scrims, and Antique Gold hairline dividers.
- Rebuilds every HUD and Menu WBP with readable typographic hierarchy (16-58 px scale),
  clean spacing, semantic color restraint, and properly bound icons/keycaps/audio.
"""

import glob
import os
import sys
import unreal

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(os.path.dirname(SCRIPT_DIR))
UI_DIR = os.path.join(os.path.dirname(SCRIPT_DIR), "UI")
for p in (SCRIPT_DIR, UI_DIR):
    if p not in sys.path:
        sys.path.insert(0, p)

import setup_ui_v3_menus as v3
import setup_ui_v4b_and_audio as v4b
import setup_presentation_assets as pres

REDESIGNED_PNG_ROOT = r"C:\Users\bhupa\.gemini\antigravity\brain\1f89c6e7-a6a6-41c5-8b28-0c84c79a9957\scratch\ui_redesigned_png"


def srgb(r, g, b, a=255):
    return pres.srgb(r, g, b, a)


PAL_NONE = unreal.LinearColor(0.0, 0.0, 0.0, 0.0)
PAL_CHARCOAL = srgb(0x13, 0x1A, 0x1F, 212)
PAL_CHARCOAL_LIGHT = srgb(0x14, 0x1C, 0x22, 165)
PAL_CHARCOAL_MODAL = srgb(0x12, 0x18, 0x1D, 232)
PAL_CHARCOAL_HOVER = srgb(0x20, 0x2C, 0x34, 178)
PAL_CHARCOAL_PRESSED = srgb(0x0E, 0x14, 0x18, 225)
PAL_IVORY = srgb(0xE9, 0xDF, 0xC9, 255)
PAL_MUTED_IVORY = srgb(0xB9, 0xB0, 0x9E, 255)
PAL_GOLD = srgb(0xC3, 0xAB, 0x7D, 255)
PAL_GOLD_LINE = srgb(0xC3, 0xAB, 0x7D, 150)
PAL_GOLD_STRONG = srgb(0xC3, 0xAB, 0x7D, 225)
PAL_SLATE = srgb(0x8C, 0xA5, 0xB4, 255)
PAL_SLATE_SUBTLE = srgb(0x8C, 0xA5, 0xB4, 52)
PAL_DANGER_FILL = srgb(0x32, 0x16, 0x18, 125)
PAL_DANGER_TEXT = srgb(0xE0, 0x6A, 0x62, 255)
PAL_RED = srgb(0xD9, 0x58, 0x48, 255)
PAL_BLUE = srgb(0x4F, 0x84, 0xB8, 255)
PAL_GREEN = srgb(0x5D, 0xA8, 0x72, 255)
PAL_NEUTRAL = srgb(0x8F, 0x92, 0x8C, 255)


def make_nodraw_brush():
    brush = unreal.SlateBrush()
    brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.NO_DRAW_TYPE)
    brush.set_editor_property("tint_color", v3.slate_color(PAL_NONE))
    return brush


def make_font(font_asset, size, typeface="Regular"):
    return pres.make_font_info(font_asset, size, typeface)


def import_ui_pngs(asset_sub, asset_tools):
    if not os.path.isdir(REDESIGNED_PNG_ROOT):
        unreal.log("[STAGE_D] External PNG source dir not present; reusing already-imported UI textures cleanly.")
        return
    for sub, pkg in (
        ("Icons", "/Game/UI/Assets/Icons"),
        ("KeyPrompts", "/Game/UI/Assets/KeyPrompts"),
    ):
        pres.ensure_dir(asset_sub, pkg)
        src_dir = os.path.join(REDESIGNED_PNG_ROOT, sub)
        for png_path in sorted(glob.glob(os.path.join(src_dir, "*.png"))):
            name = os.path.splitext(os.path.basename(png_path))[0]
            task = unreal.AssetImportTask()
            task.set_editor_property("filename", png_path)
            task.set_editor_property("destination_path", pkg)
            task.set_editor_property("destination_name", name)
            task.set_editor_property("automated", True)
            task.set_editor_property("replace_existing", True)
            task.set_editor_property("save", False)
            asset_tools.import_asset_tasks([task])

            asset_path = f"{pkg}/{name}"
            tex = asset_sub.load_asset(asset_path)
            if tex:
                tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
                tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
                tex.set_editor_property("srgb", True)
                asset_sub.save_asset(asset_path, only_if_is_dirty=False)
    unreal.log("[STAGE_D] Imported all redesigned Lucide, Kenney, and scrim UI textures cleanly.")


def load_fonts(asset_sub):
    fdir = "/Game/UI/Assets/Fonts"
    return {
        "Cormorant": asset_sub.load_asset(f"{fdir}/Font_CormorantGaramond"),
        "SpaceGrotesk": asset_sub.load_asset(f"{fdir}/Font_SpaceGrotesk") or asset_sub.load_asset(f"{fdir}/SpaceGrotesk"),
        "Inter": asset_sub.load_asset(f"{fdir}/Font_Inter") or asset_sub.load_asset(f"{fdir}/Inter"),
    }


def load_icons():
    g = lambda p: v4b.load_tex(p)
    return {
        "Group_X": g("/Game/UI/Assets/Icons/T_Icon_Group_X"),
        "Group_Triangle": g("/Game/UI/Assets/Icons/T_Icon_Group_Triangle"),
        "Group_Circle": g("/Game/UI/Assets/Icons/T_Icon_Group_Circle"),
        "Prop_Red": g("/Game/UI/Assets/Icons/T_Icon_Prop_Red"),
        "Prop_Blue": g("/Game/UI/Assets/Icons/T_Icon_Prop_Blue"),
        "Prop_Green": g("/Game/UI/Assets/Icons/T_Icon_Prop_Green"),
        "Prop_Neutral": g("/Game/UI/Assets/Icons/T_Icon_Prop_Neutral"),
        "Points": g("/Game/UI/Assets/Icons/T_Icon_HUD_Points"),
        "Lock": g("/Game/UI/Assets/Icons/T_Icon_HUD_Lock"),
        "Audio": g("/Game/UI/Assets/Icons/T_Icon_HUD_Audio"),
        "Pause": g("/Game/UI/Assets/Icons/T_Icon_HUD_Pause"),
        "Retry": g("/Game/UI/Assets/Icons/T_Icon_HUD_Retry"),
        "Exit": g("/Game/UI/Assets/Icons/T_Icon_HUD_Exit"),
        "Hazard": g("/Game/UI/Assets/Icons/T_Icon_HUD_Hazard"),
        "Compass": g("/Game/UI/Assets/Icons/T_Icon_HUD_Compass"),
        "Book": g("/Game/UI/Assets/Icons/T_Icon_HUD_Book"),
        "ScrimLeft": g("/Game/UI/Assets/Icons/T_UI_Scrim_Left"),
        "ScrimTop": g("/Game/UI/Assets/Icons/T_UI_Scrim_Top"),
        "RadialGlow": g("/Game/UI/Assets/Icons/T_UI_RadialGlow"),
        "DividerOrn": g("/Game/UI/Assets/Icons/T_UI_Divider_Ornament"),
        "RuleLeft": g("/Game/UI/Assets/Icons/T_UI_Rule_Left"),
        "Key_1": g("/Game/UI/Assets/KeyPrompts/T_Key_1"),
        "Key_2": g("/Game/UI/Assets/KeyPrompts/T_Key_2"),
        "Key_3": g("/Game/UI/Assets/KeyPrompts/T_Key_3"),
        "Key_E": g("/Game/UI/Assets/KeyPrompts/T_Key_E"),
        "Key_W": g("/Game/UI/Assets/KeyPrompts/T_Key_W"),
        "Key_S": g("/Game/UI/Assets/KeyPrompts/T_Key_S"),
        "Key_R": g("/Game/UI/Assets/KeyPrompts/T_Key_R"),
        "Key_Tab": g("/Game/UI/Assets/KeyPrompts/T_Key_Tab"),
        "Key_Esc": g("/Game/UI/Assets/KeyPrompts/T_Key_Esc"),
        "Key_LMB": g("/Game/UI/Assets/KeyPrompts/T_Key_LMB"),
    }


def rebuild_stage_d_styles(asset_sub, asset_tools):
    pkg = "/Game/UI/Style"
    pres.ensure_dir(asset_sub, pkg)
    return {
        # Frameless outer container so no boxy double-borders wrap HUD or Menu widgets
        "PanelOuter": v3.ensure_brush(asset_sub, asset_tools, pkg, "SB_HUD_PanelOuter", make_nodraw_brush()),
        # Clean subtle charcoal veil without harsh outline stroke
        "PanelInner": v3.ensure_brush(asset_sub, asset_tools, pkg, "SB_HUD_PanelInner", v3.make_rounded_brush(PAL_CHARCOAL, PAL_NONE, 0.0, 3.0)),
        "SelectorDefault": v3.ensure_brush(asset_sub, asset_tools, pkg, "SB_HUD_SelectorDefault", v3.make_rounded_brush(PAL_CHARCOAL_LIGHT, PAL_SLATE_SUBTLE, 1.0, 3.0)),
        "SelectorSelected": v3.ensure_brush(asset_sub, asset_tools, pkg, "SB_HUD_SelectorSelected", v3.make_rounded_brush(PAL_CHARCOAL_MODAL, PAL_GOLD_STRONG, 1.5, 3.0)),
        "BadgePill": v3.ensure_brush(asset_sub, asset_tools, pkg, "SB_HUD_BadgePill", v3.make_rounded_brush(srgb(0x16, 0x1E, 0x24, 175), PAL_NONE, 0.0, 2.5)),
        "Keycap": v3.ensure_brush(asset_sub, asset_tools, pkg, "SB_HUD_Keycap", make_nodraw_brush()),
        "Divider": v3.ensure_brush(asset_sub, asset_tools, pkg, "SB_HUD_Divider", v3.make_rounded_brush(PAL_GOLD_LINE, PAL_NONE, 0.0, 0.0)),
        # Unboxed typographic action items: 0 alpha normal, warm illuminated charcoal+gold hairline hover
        "ButtonDefault": v3.ensure_brush(asset_sub, asset_tools, pkg, "SB_HUD_ButtonDefault", make_nodraw_brush()),
        "ButtonHover": v3.ensure_brush(asset_sub, asset_tools, pkg, "SB_HUD_ButtonHover", v3.make_rounded_brush(PAL_CHARCOAL_HOVER, PAL_GOLD_LINE, 1.0, 2.5)),
        "ButtonPressed": v3.ensure_brush(asset_sub, asset_tools, pkg, "SB_HUD_ButtonPressed", v3.make_rounded_brush(PAL_CHARCOAL_PRESSED, PAL_GOLD, 1.5, 2.5)),
        "ButtonDanger": v3.ensure_brush(asset_sub, asset_tools, pkg, "SB_HUD_ButtonDanger", make_nodraw_brush()),
    }


def add_unboxed_button(wbp, btn_name, txt_name, label, parent_vb, styles, fonts, font_size=15, padding=(0, 3, 0, 3), h_align=unreal.HorizontalAlignment.H_ALIGN_FILL, justify=unreal.TextJustify.CENTER, is_danger=False):
    btn = v3.add_w(wbp, unreal.Button, btn_name, parent_vb)
    bstyle = btn.get_editor_property("widget_style")
    def_brush = styles["ButtonDanger"] if is_danger else styles["ButtonDefault"]
    bstyle.set_editor_property("normal", def_brush.get_editor_property("brush"))
    bstyle.set_editor_property("hovered", styles["ButtonHover"].get_editor_property("brush"))
    bstyle.set_editor_property("pressed", styles["ButtonPressed"].get_editor_property("brush"))
    bstyle.set_editor_property("normal_padding", v3.make_margin(16, 8, 16, 8))
    bstyle.set_editor_property("pressed_padding", v3.make_margin(16, 9, 16, 7))
    btn.set_editor_property("widget_style", bstyle)
    v3.set_vbox_slot(btn, padding=padding, h_align=h_align)

    txt = v3.add_w(wbp, unreal.TextBlock, txt_name, btn_name)
    txt.set_editor_property("text", unreal.Text(label))
    txt.set_editor_property("font", make_font(fonts["SpaceGrotesk"], font_size, "Medium"))
    txt.set_editor_property("color_and_opacity", v3.slate_color(PAL_DANGER_TEXT if is_danger else PAL_IVORY))
    txt.set_editor_property("justification", justify)
    txt.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    return btn


def add_gold_divider(wbp, name, parent_vb, icons, width=420.0, height=10.0, padding=(0, 8, 0, 12), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER, left_rule=False):
    sb = v3.add_w(wbp, unreal.SizeBox, f"SB_{name}", parent_vb)
    sb.set_width_override(width)
    sb.set_height_override(height)
    sb.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    v3.set_vbox_slot(sb, padding=padding, h_align=h_align)

    img = v3.add_w(wbp, unreal.Image, name, f"SB_{name}")
    tex = icons["RuleLeft"] if left_rule else icons["DividerOrn"]
    if tex:
        img.set_brush_from_texture(tex, False)
    img.set_color_and_opacity(PAL_GOLD)
    img.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    return img


def style_tb(tb, text, font_asset, size, typeface="Regular", color=PAL_IVORY, wrap=False, justify=None):
    tb.set_editor_property("text", unreal.Text(text))
    tb.set_editor_property("font", make_font(font_asset, size, typeface))
    tb.set_editor_property("color_and_opacity", v3.slate_color(color))
    tb.set_editor_property("auto_wrap_text", bool(wrap))
    if justify is not None:
        tb.set_editor_property("justification", justify)
    tb.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)


def rebuild_hud_subwidgets(asset_sub, asset_tools, styles, fonts, icons, sfx):
    pkg = "/Game/UI/Widgets/HUD"

    # 1. WBP_GroupStatusChip (clean unboxed geometric icon + subtle property status pill)
    chip_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_GroupStatusChip", unreal.JamGroupStatusWidget)
    root = v3.add_w(chip_wbp, unreal.Border, "OuterChipBorder")
    v3.style_border(root, styles["PanelOuter"], (2, 2, 2, 2))
    root.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    hb = v3.add_w(chip_wbp, unreal.HorizontalBox, "HBox_Chip", "OuterChipBorder")
    hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    img_icon = v3.add_w(chip_wbp, unreal.Image, "Img_GroupIcon", "HBox_Chip")
    img_icon.set_brush_from_texture(icons["Group_X"], False)
    img_icon.set_desired_size_override(unreal.Vector2D(17.0, 17.0))
    v4b.set_hbox_slot(img_icon, padding=(0, 0, 6, 0))

    txt_sym = v3.add_w(chip_wbp, unreal.TextBlock, "Txt_GroupSymbol", "HBox_Chip")
    style_tb(txt_sym, "X", fonts["SpaceGrotesk"], 13, "Bold", PAL_IVORY)
    txt_sym.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v4b.set_hbox_slot(txt_sym, padding=(0, 0, 5, 0))

    pill = v3.add_w(chip_wbp, unreal.Border, "Border_PropertyPill", "HBox_Chip")
    v3.style_border(pill, styles["BadgePill"], (8, 2, 8, 2))
    pill.set_editor_property("brush_color", PAL_NEUTRAL)
    pill.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v4b.set_hbox_slot(pill, padding=(0, 0, 0, 0))

    txt_prop = v3.add_w(chip_wbp, unreal.TextBlock, "Txt_PropertyName", "Border_PropertyPill")
    style_tb(txt_prop, "GREY", fonts["SpaceGrotesk"], 11, "Bold", PAL_IVORY)

    v3.finalize_wbp(asset_sub, chip_wbp, f"{pkg}/WBP_GroupStatusChip")
    v3.apply_cdo(chip_wbp, {
        "heading_font": make_font(fonts["SpaceGrotesk"], 13, "Bold"),
        "body_font": make_font(fonts["SpaceGrotesk"], 11, "Bold"),
        "numeric_font": make_font(fonts["SpaceGrotesk"], 12, "Bold"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_IVORY,
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["BadgePill"],
        "content_padding": v3.make_margin(2, 2, 2, 2),
        "neutral_color": PAL_NEUTRAL,
        "red_color": PAL_RED,
        "blue_color": PAL_BLUE,
        "green_color": PAL_GREEN,
        "group_icon_texture": icons["Group_X"],
    })
    v3.finalize_wbp(asset_sub, chip_wbp, f"{pkg}/WBP_GroupStatusChip")

    # 2. WBP_PropertySlot (Architectural ability medallion with crisp Kenney keycap & Lucide emblem)
    slot_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_PropertySlot", unreal.JamPropertySlotWidget)
    sb_size = v3.add_w(slot_wbp, unreal.SizeBox, "SizeBox_Slot")
    sb_size.set_width_override(168.0)
    sb_size.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    outer = v3.add_w(slot_wbp, unreal.Border, "Border_SlotFrame", "SizeBox_Slot")
    v3.style_border(outer, styles["SelectorDefault"], (12, 8, 12, 8))
    outer.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    vb = v3.add_w(slot_wbp, unreal.VerticalBox, "VBox_Slot", "Border_SlotFrame")
    vb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    hb = v3.add_w(slot_wbp, unreal.HorizontalBox, "HBox_TopLine", "VBox_Slot")
    hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v3.set_vbox_slot(hb, padding=(0, 0, 0, 3))

    sb_key = v3.add_w(slot_wbp, unreal.SizeBox, "SizeBox_Keycap", "HBox_TopLine")
    sb_key.set_width_override(24.0)
    sb_key.set_height_override(24.0)
    sb_key.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    v4b.set_hbox_slot(sb_key, padding=(0, 0, 8, 0))

    b_key = v3.add_w(slot_wbp, unreal.Border, "Border_Keycap", "SizeBox_Keycap")
    v3.style_border(b_key, styles["Keycap"], (0, 0, 0, 0))
    txt_key = v3.add_w(slot_wbp, unreal.TextBlock, "Txt_Shortcut", "Border_Keycap")
    style_tb(txt_key, "1", fonts["SpaceGrotesk"], 12, "Bold", PAL_IVORY)
    txt_key.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)

    txt_name = v3.add_w(slot_wbp, unreal.TextBlock, "Txt_ColorName", "HBox_TopLine")
    style_tb(txt_name, "RED", fonts["SpaceGrotesk"], 14, "SemiBold", PAL_IVORY)
    v4b.set_hbox_slot(txt_name, padding=(0, 0, 6, 0), fill=True)

    img_lock = v3.add_w(slot_wbp, unreal.Image, "Img_LockIcon", "HBox_TopLine")
    img_lock.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v4b.set_hbox_slot(img_lock, padding=(0, 0, 5, 0))

    b_swatch = v3.add_w(slot_wbp, unreal.Border, "Border_Swatch", "HBox_TopLine")
    v3.style_border(b_swatch, styles["BadgePill"], (4, 4, 4, 4))
    b_swatch.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    v4b.set_hbox_slot(b_swatch, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_RIGHT)

    img_prop = v3.add_w(slot_wbp, unreal.Image, "Img_PropertyIcon", "Border_Swatch")
    img_prop.set_brush_from_texture(icons["Prop_Red"], False)
    img_prop.set_desired_size_override(unreal.Vector2D(20.0, 20.0))

    txt_meaning = v3.add_w(slot_wbp, unreal.TextBlock, "Txt_PropertyMeaning", "VBox_Slot")
    style_tb(txt_meaning, "DESTRUCTIBLE", fonts["Inter"], 11, "Regular", PAL_MUTED_IVORY)
    v3.set_vbox_slot(txt_meaning, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    txt_lock = v3.add_w(slot_wbp, unreal.TextBlock, "Txt_LockTag", "VBox_Slot")
    style_tb(txt_lock, "LOCKED", fonts["Inter"], 10, "Regular", PAL_SLATE)
    txt_lock.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_vbox_slot(txt_lock, padding=(0, 1, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    v3.finalize_wbp(asset_sub, slot_wbp, f"{pkg}/WBP_PropertySlot")
    v3.apply_cdo(slot_wbp, {
        "heading_font": make_font(fonts["SpaceGrotesk"], 14, "SemiBold"),
        "body_font": make_font(fonts["Inter"], 11, "Regular"),
        "numeric_font": make_font(fonts["SpaceGrotesk"], 12, "Bold"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "panel_outer_brush_asset": styles["SelectorDefault"],
        "panel_inner_brush_asset": styles["SelectorSelected"],
        "content_padding": v3.make_margin(12, 8, 12, 8),
        "default_frame_brush_asset": styles["SelectorDefault"],
        "selected_frame_brush_asset": styles["SelectorSelected"],
        "keycap_brush_asset": styles["Keycap"],
        "lock_icon_texture": icons["Lock"],
        "locked_color": srgb(0x6E, 0x7A, 0x82, 200),
        "selection_confirm_sound": sfx["SelectProp"],
        "ui_action_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, slot_wbp, f"{pkg}/WBP_PropertySlot")

    # 3. WBP_ContextualPrompt (Single-frame dark scrim pill, clean Kenney keycap icon, zero duplicate text)
    prompt_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_ContextualPrompt", unreal.JamContextualPromptWidget)
    outer_p = v3.add_w(prompt_wbp, unreal.Border, "OuterPromptBorder")
    v3.style_border(outer_p, styles["PanelOuter"], (0, 0, 0, 0))
    outer_p.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    inner_p = v3.add_w(prompt_wbp, unreal.Border, "InnerPromptBorder", "OuterPromptBorder")
    v3.style_border(inner_p, styles["PanelInner"], (12, 6, 12, 6))
    inner_p.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    hb_p = v3.add_w(prompt_wbp, unreal.HorizontalBox, "HBox_Prompt", "InnerPromptBorder")
    hb_p.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    b_key_p = v3.add_w(prompt_wbp, unreal.Border, "Border_PromptKey", "HBox_Prompt")
    v3.style_border(b_key_p, styles["Keycap"], (0, 0, 0, 0))
    b_key_p.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    v4b.set_hbox_slot(b_key_p, padding=(0, 0, 8, 0))

    hb_pk = v3.add_w(prompt_wbp, unreal.HorizontalBox, "HBox_PromptKeyContent", "Border_PromptKey")
    img_kp = v3.add_w(prompt_wbp, unreal.Image, "Img_PromptKeyIcon", "HBox_PromptKeyContent")
    img_kp.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v4b.set_hbox_slot(img_kp, padding=(0, 0, 0, 0))

    txt_kp = v3.add_w(prompt_wbp, unreal.TextBlock, "Txt_PromptKey", "HBox_PromptKeyContent")
    style_tb(txt_kp, "E", fonts["SpaceGrotesk"], 12, "Bold", PAL_IVORY)

    txt_act = v3.add_w(prompt_wbp, unreal.TextBlock, "Txt_PromptAction", "HBox_Prompt")
    style_tb(txt_act, "Interact", fonts["Inter"], 13, "Medium", PAL_IVORY)

    v3.finalize_wbp(asset_sub, prompt_wbp, f"{pkg}/WBP_ContextualPrompt")
    v3.apply_cdo(prompt_wbp, {
        "heading_font": make_font(fonts["Inter"], 13, "Medium"),
        "body_font": make_font(fonts["SpaceGrotesk"], 12, "Bold"),
        "numeric_font": make_font(fonts["SpaceGrotesk"], 12, "Bold"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "content_padding": v3.make_margin(12, 6, 12, 6),
        "keycap_brush_asset": styles["Keycap"],
    })
    v3.finalize_wbp(asset_sub, prompt_wbp, f"{pkg}/WBP_ContextualPrompt")

    # 4. WBP_TutorialHint (Clean top-center architectural whisper bar)
    tut_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_TutorialHint", unreal.JamTutorialHintWidget)
    outer_t = v3.add_w(tut_wbp, unreal.Border, "OuterTutorialBorder")
    v3.style_border(outer_t, styles["PanelOuter"], (0, 0, 0, 0))
    outer_t.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    inner_t = v3.add_w(tut_wbp, unreal.Border, "InnerTutorialBorder", "OuterTutorialBorder")
    v3.style_border(inner_t, styles["PanelInner"], (16, 9, 16, 9))
    inner_t.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    hb_t = v3.add_w(tut_wbp, unreal.HorizontalBox, "HBox_Tutorial", "InnerTutorialBorder")
    img_ti = v3.add_w(tut_wbp, unreal.Image, "Img_TutorialInputIcon", "HBox_Tutorial")
    img_ti.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v4b.set_hbox_slot(img_ti, padding=(0, 0, 10, 0))

    txt_tm = v3.add_w(tut_wbp, unreal.TextBlock, "Txt_TutorialMessage", "HBox_Tutorial")
    style_tb(txt_tm, "Blocks sharing a symbol resonate together.", fonts["Inter"], 13, "Medium", PAL_IVORY, wrap=True)

    v3.finalize_wbp(asset_sub, tut_wbp, f"{pkg}/WBP_TutorialHint")
    v3.apply_cdo(tut_wbp, {
        "heading_font": make_font(fonts["Inter"], 13, "Medium"),
        "body_font": make_font(fonts["Inter"], 13, "Regular"),
        "numeric_font": make_font(fonts["SpaceGrotesk"], 13, "Bold"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "tutorial_icon_texture": icons["Book"],
        "content_padding": v3.make_margin(16, 9, 16, 9),
        "default_display_duration": 6.0,
    })
    v3.finalize_wbp(asset_sub, tut_wbp, f"{pkg}/WBP_TutorialHint")

    return chip_wbp, slot_wbp, prompt_wbp, tut_wbp


def rebuild_all_menus(asset_sub, asset_tools, styles, fonts, icons, sfx):
    pkg = "/Game/UI/Widgets/Menus"

    # 1. WBP_ControlsScreen (Clean layout + Kenney mouse icon + Antique Gold section headers)
    ctrl_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_ControlsScreen", unreal.JamControlsScreenWidget)
    sb_c = v3.add_w(ctrl_wbp, unreal.SizeBox, "SizeBox_Controls")
    sb_c.set_min_desired_width(680.0)
    sb_c.set_max_desired_width(760.0)
    co = v3.add_w(ctrl_wbp, unreal.Border, "Border_ControlsOuter", "SizeBox_Controls")
    v3.style_border(co, styles["PanelOuter"], (0, 0, 0, 0))
    ci = v3.add_w(ctrl_wbp, unreal.Border, "Border_ControlsInner", "Border_ControlsOuter")
    v3.style_border(ci, styles["PanelInner"], (36, 28, 36, 28))
    vb_c = v3.add_w(ctrl_wbp, unreal.VerticalBox, "VBox_Controls", "Border_ControlsInner")

    h_c = v3.add_w(ctrl_wbp, unreal.TextBlock, "Txt_ControlsHeading", "VBox_Controls")
    style_tb(h_c, "CONTROLS & MECHANICS", fonts["Cormorant"], 28, "SemiBold", PAL_IVORY, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(h_c, padding=(0, 0, 0, 4))
    add_gold_divider(ctrl_wbp, "Img_ControlsRule", "VBox_Controls", icons, 360.0, 12.0, (0, 2, 0, 14))

    sb_cscroll = v3.add_w(ctrl_wbp, unreal.SizeBox, "SizeBox_ControlsScroll", "VBox_Controls")
    sb_cscroll.set_max_desired_height(450.0)
    v3.set_vbox_slot(sb_cscroll, padding=(0, 0, 0, 8))
    sc_ctrl = v3.add_w(ctrl_wbp, unreal.ScrollBox, "ScrollBox_Controls", "SizeBox_ControlsScroll")
    vb_cs = v3.add_w(ctrl_wbp, unreal.VerticalBox, "VBox_ControlsBody", "ScrollBox_Controls")

    for sec_title, body_name in (
        ("MOVEMENT & TRAVERSAL", "Txt_MovementBody"),
        ("RESONANCE MANIPULATION", "Txt_ManipulationBody"),
        ("CHAMBER UTILITIES", "Txt_UtilityBody"),
        ("LINKED BLOCK RULES", "Txt_RulesBody"),
    ):
        sh = v3.add_w(ctrl_wbp, unreal.TextBlock, f"Sec_{body_name}", "VBox_ControlsBody")
        style_tb(sh, sec_title, fonts["SpaceGrotesk"], 12, "SemiBold", PAL_GOLD)
        v3.set_vbox_slot(sh, padding=(0, 6, 0, 2), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)
        bt = v3.add_w(ctrl_wbp, unreal.TextBlock, body_name, "VBox_ControlsBody")
        style_tb(bt, "...", fonts["Inter"], 13, "Regular", PAL_MUTED_IVORY, wrap=True)
        v3.set_vbox_slot(bt, padding=(0, 0, 0, 6), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    m_icon = v3.add_w(ctrl_wbp, unreal.Image, "Img_MousePromptIcon", "VBox_ControlsBody")
    m_icon.set_desired_size_override(unreal.Vector2D(28.0, 28.0))
    m_icon.set_color_and_opacity(PAL_IVORY)
    v3.set_vbox_slot(m_icon, padding=(0, 6, 0, 8), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    add_unboxed_button(ctrl_wbp, "Btn_Back", "Txt_BackLabel", "RETURN", "VBox_Controls", styles, fonts, 14, padding=(0, 8, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)
    v3.finalize_wbp(asset_sub, ctrl_wbp, f"{pkg}/WBP_ControlsScreen")
    v3.apply_cdo(ctrl_wbp, {
        "heading_font": make_font(fonts["Cormorant"], 28, "SemiBold"),
        "body_font": make_font(fonts["Inter"], 13, "Regular"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "mouse_prompt_texture": icons["Key_LMB"],
        "content_padding": v3.make_margin(36, 28, 36, 28),
        "ui_click_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, ctrl_wbp, f"{pkg}/WBP_ControlsScreen")

    # 2. WBP_SelectChamber (Monument Valley / GRIS Gallery Composition)
    sel_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_SelectChamber", unreal.JamSelectChamberWidget)
    so = v3.add_w(sel_wbp, unreal.Border, "Border_Outer")
    v3.style_border(so, styles["PanelOuter"], (0, 0, 0, 0))
    si = v3.add_w(sel_wbp, unreal.Border, "Border_Inner", "Border_Outer")
    v3.style_border(si, styles["PanelInner"], (38, 28, 38, 28))
    sbox_s = v3.add_w(sel_wbp, unreal.SizeBox, "SizeBox_Main", "Border_Inner")
    sbox_s.set_min_desired_width(940.0)
    sbox_s.set_max_desired_width(1020.0)

    vb_s = v3.add_w(sel_wbp, unreal.VerticalBox, "VBox_Root", "SizeBox_Main")
    hs = v3.add_w(sel_wbp, unreal.TextBlock, "Txt_Heading", "VBox_Root")
    style_tb(hs, "SELECT CHAMBER", fonts["Cormorant"], 30, "SemiBold", PAL_IVORY)
    v3.set_vbox_slot(hs, padding=(0, 0, 0, 2), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    subs = v3.add_w(sel_wbp, unreal.TextBlock, "Txt_Subtitle", "VBox_Root")
    style_tb(subs, "Revisit unlocked chambers from their recorded entry state without altering campaign progression.", fonts["Inter"], 13, "Regular", PAL_MUTED_IVORY, wrap=True)
    v3.set_vbox_slot(subs, padding=(0, 0, 0, 8), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)
    add_gold_divider(sel_wbp, "Img_SelRule", "VBox_Root", icons, 520.0, 10.0, (0, 2, 0, 14), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT, left_rule=True)

    hb_s = v3.add_w(sel_wbp, unreal.HorizontalBox, "HBox_Body", "VBox_Root")
    v3.set_vbox_slot(hb_s, padding=(0, 0, 0, 14))

    sb_list = v3.add_w(sel_wbp, unreal.SizeBox, "SizeBox_List", "HBox_Body")
    sb_list.set_width_override(510.0)
    sb_list.set_max_desired_width(510.0)
    vb_list = v3.add_w(sel_wbp, unreal.VerticalBox, "VBox_List", "SizeBox_List")
    for idx in range(8):
        add_unboxed_button(sel_wbp, f"Btn_Chapter{idx:02d}", f"Txt_Chapter{idx:02d}", f"CHAMBER {idx:02d}", "VBox_List", styles, fonts, font_size=13, padding=(0, 2, 0, 2), justify=unreal.TextJustify.LEFT)

    sb_det = v3.add_w(sel_wbp, unreal.SizeBox, "SizeBox_Detail", "HBox_Body")
    sb_det.set_width_override(390.0)
    sb_det.set_max_desired_width(390.0)
    v4b.set_hbox_slot(sb_det, padding=(28, 0, 0, 0))
    vb_det = v3.add_w(sel_wbp, unreal.VerticalBox, "VBox_Detail", "SizeBox_Detail")

    sb_thumb = v3.add_w(sel_wbp, unreal.SizeBox, "SizeBox_Thumbnail", "VBox_Detail")
    sb_thumb.set_width_override(340.0)
    sb_thumb.set_height_override(191.0)
    sb_thumb.set_max_desired_width(340.0)
    v3.set_vbox_slot(sb_thumb, padding=(0, 0, 0, 12), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    img_thumb = v3.add_w(sel_wbp, unreal.Image, "Img_SelectedThumbnail", "SizeBox_Thumbnail")
    img_thumb.set_desired_size_override(unreal.Vector2D(340.0, 191.0))
    img_thumb.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)

    st = v3.add_w(sel_wbp, unreal.TextBlock, "Txt_SelectedTitle", "VBox_Detail")
    style_tb(st, "CHAMBER 00 — THE BEGINNING", fonts["SpaceGrotesk"], 18, "SemiBold", PAL_GOLD, wrap=True)
    v3.set_vbox_slot(st, padding=(0, 0, 0, 6), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    sl = v3.add_w(sel_wbp, unreal.TextBlock, "Txt_SelectedLine", "VBox_Detail")
    style_tb(sl, "Everything begins somewhere.", fonts["Cormorant"], 18, "Italic", PAL_IVORY, wrap=True)
    v3.set_vbox_slot(sl, padding=(0, 0, 0, 10), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    ss = v3.add_w(sel_wbp, unreal.TextBlock, "Txt_SelectedStatus", "VBox_Detail")
    style_tb(ss, "Locked", fonts["Inter"], 13, "Regular", PAL_SLATE, wrap=True)
    v3.set_vbox_slot(ss, padding=(0, 0, 0, 18), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    add_unboxed_button(sel_wbp, "Btn_LaunchSelected", "Txt_LaunchLabel", "REPLAY CHAMBER", "VBox_Detail", styles, fonts, 15, padding=(0, 0, 0, 8), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT, justify=unreal.TextJustify.LEFT)
    add_unboxed_button(sel_wbp, "Btn_Back", "Txt_BackLabel", "RETURN", "VBox_Root", styles, fonts, 14, padding=(0, 6, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT, justify=unreal.TextJustify.LEFT)

    v3.finalize_wbp(asset_sub, sel_wbp, f"{pkg}/WBP_SelectChamber")
    v3.apply_cdo(sel_wbp, {
        "heading_font": make_font(fonts["Cormorant"], 24, "SemiBold"),
        "quote_font": make_font(fonts["Cormorant"], 18, "Italic"),
        "body_font": make_font(fonts["Inter"], 13, "Regular"),
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "ui_click_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, sel_wbp, f"{pkg}/WBP_SelectChamber")

    # 3. WBP_Settings
    set_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_Settings", unreal.JamSettingsWidget)
    to = v3.add_w(set_wbp, unreal.Border, "Border_Outer")
    v3.style_border(to, styles["PanelOuter"], (0, 0, 0, 0))
    ti = v3.add_w(set_wbp, unreal.Border, "Border_Inner", "Border_Outer")
    v3.style_border(ti, styles["PanelInner"], (36, 28, 36, 28))
    sbox_t = v3.add_w(set_wbp, unreal.SizeBox, "SizeBox_Main", "Border_Inner")
    sbox_t.set_min_desired_width(580.0)
    vb_t = v3.add_w(set_wbp, unreal.VerticalBox, "VBox_Root", "SizeBox_Main")

    ht = v3.add_w(set_wbp, unreal.TextBlock, "Txt_Heading", "VBox_Root")
    style_tb(ht, "SETTINGS", fonts["Cormorant"], 28, "SemiBold", PAL_IVORY, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(ht, padding=(0, 0, 0, 4))
    add_gold_divider(set_wbp, "Img_SettingsRule", "VBox_Root", icons, 340.0, 10.0, (0, 2, 0, 12))

    sb_sscroll = v3.add_w(set_wbp, unreal.SizeBox, "SizeBox_SettingsScroll", "VBox_Root")
    sb_sscroll.set_max_desired_height(430.0)
    v3.set_vbox_slot(sb_sscroll, padding=(0, 0, 0, 8))
    sc_set = v3.add_w(set_wbp, unreal.ScrollBox, "ScrollBox_Settings", "SizeBox_SettingsScroll")
    vb_ss = v3.add_w(set_wbp, unreal.VerticalBox, "VBox_SettingsBody", "ScrollBox_Settings")

    for title, sname, vname in (
        ("Music", "Slider_Music", "Txt_MusicValue"),
        ("Gameplay SFX", "Slider_SFX", "Txt_SFXValue"),
        ("Ambience", "Slider_Ambience", "Txt_AmbienceValue"),
        ("Interface", "Slider_UI", "Txt_UIValue"),
    ):
        row = v3.add_w(set_wbp, unreal.HorizontalBox, f"Row_{sname}", "VBox_SettingsBody")
        v3.set_vbox_slot(row, padding=(0, 4, 0, 8))
        sb_lbl = v3.add_w(set_wbp, unreal.SizeBox, f"SB_Lbl_{sname}", f"Row_{sname}")
        sb_lbl.set_width_override(155.0)
        v4b.set_hbox_slot(sb_lbl, padding=(0, 0, 12, 0))
        lbl = v3.add_w(set_wbp, unreal.TextBlock, f"Lbl_{sname}", f"SB_Lbl_{sname}")
        style_tb(lbl, title, fonts["Inter"], 14, "Regular", PAL_IVORY)
        sb_sl = v3.add_w(set_wbp, unreal.SizeBox, f"SB_Slider_{sname}", f"Row_{sname}")
        sb_sl.set_width_override(250.0)
        sb_sl.set_min_desired_width(250.0)
        v4b.set_hbox_slot(sb_sl, padding=(8, 0, 14, 0), v_align=unreal.VerticalAlignment.V_ALIGN_CENTER)
        sl = v3.add_w(set_wbp, unreal.Slider, sname, f"SB_Slider_{sname}")
        sl.set_editor_property("slider_bar_color", srgb(0x4E, 0x62, 0x70, 235))
        sl.set_editor_property("slider_handle_color", PAL_GOLD)
        try:
            ss = sl.get_editor_property("widget_style")
            ss.set_editor_property("bar_thickness", 5.0)
            bar_n = ss.get_editor_property("normal_bar_image")
            bar_n.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
            bar_n.set_editor_property("tint_color", v3.slate_color(srgb(0x4E, 0x62, 0x70, 235)))
            ss.set_editor_property("normal_bar_image", bar_n)
            bar_h = ss.get_editor_property("hovered_bar_image")
            bar_h.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
            bar_h.set_editor_property("tint_color", v3.slate_color(PAL_GOLD))
            ss.set_editor_property("hovered_bar_image", bar_h)
            th = ss.get_editor_property("normal_thumb_image")
            th.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
            th.set_editor_property("tint_color", v3.slate_color(PAL_GOLD))
            ss.set_editor_property("normal_thumb_image", th)
            ss.set_editor_property("hovered_thumb_image", th)
            sl.set_editor_property("widget_style", ss)
        except Exception as exc:
            print(f"[Settings] Slider style note: {exc}")
        val = v3.add_w(set_wbp, unreal.TextBlock, vname, f"Row_{sname}")
        style_tb(val, "65%", fonts["SpaceGrotesk"], 14, "Medium", PAL_GOLD)

    add_gold_divider(set_wbp, "Img_SettingsMidRule", "VBox_SettingsBody", icons, 340.0, 10.0, (0, 8, 0, 8))
    for bname, lname, text in (
        ("Btn_DisplayMode", "Txt_DisplayModeLabel", "Display Mode: Borderless"),
        ("Btn_Resolution", "Txt_ResolutionLabel", "Resolution: 1920x1080"),
        ("Btn_Quality", "Txt_QualityLabel", "Graphics Quality: High"),
        ("Btn_MaxFPS", "Txt_MaxFPSLabel", "Frame Rate Limit: 60 FPS"),
        ("Btn_Tutorials", "Txt_TutorialsLabel", "Tutorial Guides: On"),
        ("Btn_ReducedEffects", "Txt_ReducedEffectsLabel", "Reduced Camera Effects: Off"),
        ("Btn_Cutscenes", "Txt_CutscenesLabel", "Play Cutscenes: On"),
    ):
        add_unboxed_button(set_wbp, bname, lname, text, "VBox_SettingsBody", styles, fonts, 14, padding=(0, 2, 0, 2))

    add_unboxed_button(set_wbp, "Btn_ResetDefaults", "Txt_ResetLabel", "RESET DEFAULTS", "VBox_Root", styles, fonts, 14, padding=(0, 2, 0, 2))
    add_unboxed_button(set_wbp, "Btn_Back", "Txt_BackLabel", "RETURN", "VBox_Root", styles, fonts, 14, padding=(0, 2, 0, 0))

    v3.finalize_wbp(asset_sub, set_wbp, f"{pkg}/WBP_Settings")
    v3.apply_cdo(set_wbp, {
        "heading_font": make_font(fonts["Cormorant"], 28, "SemiBold"),
        "body_font": make_font(fonts["Inter"], 14, "Regular"),
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "ui_click_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, set_wbp, f"{pkg}/WBP_Settings")

    # 4. WBP_Credits
    crd_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_Credits", unreal.JamCreditsWidget)
    co = v3.add_w(crd_wbp, unreal.Border, "Border_Outer")
    v3.style_border(co, styles["PanelOuter"], (0, 0, 0, 0))
    ci = v3.add_w(crd_wbp, unreal.Border, "Border_Inner", "Border_Outer")
    v3.style_border(ci, styles["PanelInner"], (38, 28, 38, 28))
    sb_cr = v3.add_w(crd_wbp, unreal.SizeBox, "SizeBox_Main", "Border_Inner")
    sb_cr.set_min_desired_width(720.0)
    vb_cr = v3.add_w(crd_wbp, unreal.VerticalBox, "VBox_Root", "SizeBox_Main")

    hcr = v3.add_w(crd_wbp, unreal.TextBlock, "Txt_Heading", "VBox_Root")
    style_tb(hcr, "CREDITS & LICENSES", fonts["Cormorant"], 28, "SemiBold", PAL_IVORY)
    v3.set_vbox_slot(hcr, padding=(0, 0, 0, 4), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)
    add_gold_divider(crd_wbp, "Img_CreditsRule", "VBox_Root", icons, 420.0, 10.0, (0, 2, 0, 14), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT, left_rule=True)

    sb_crscroll = v3.add_w(crd_wbp, unreal.SizeBox, "SizeBox_CreditsScroll", "VBox_Root")
    sb_crscroll.set_max_desired_height(430.0)
    v3.set_vbox_slot(sb_crscroll, padding=(0, 0, 0, 14))
    sc_crd = v3.add_w(crd_wbp, unreal.ScrollBox, "ScrollBox_Credits", "SizeBox_CreditsScroll")

    bcr = v3.add_w(crd_wbp, unreal.TextBlock, "Txt_CreditsBody", "ScrollBox_Credits")
    style_tb(bcr, "Credits", fonts["Inter"], 13, "Regular", PAL_MUTED_IVORY, wrap=True)

    add_unboxed_button(crd_wbp, "Btn_Back", "Txt_BackLabel", "RETURN", "VBox_Root", styles, fonts, 14, padding=(0, 4, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT, justify=unreal.TextJustify.LEFT)
    v3.finalize_wbp(asset_sub, crd_wbp, f"{pkg}/WBP_Credits")
    v3.apply_cdo(crd_wbp, {
        "heading_font": make_font(fonts["Cormorant"], 28, "SemiBold"),
        "body_font": make_font(fonts["Inter"], 13, "Regular"),
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "ui_click_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, crd_wbp, f"{pkg}/WBP_Credits")

    # 5. WBP_TutorialModal
    tmod_wbp = v3.create_native_wbp(asset_sub, asset_tools, "/Game/UI/Widgets/HUD", "WBP_TutorialModal", unreal.JamTutorialModalWidget)
    to = v3.add_w(tmod_wbp, unreal.Border, "Border_TutorialOuter")
    v3.style_border(to, styles["PanelOuter"], (0, 0, 0, 0))
    ti = v3.add_w(tmod_wbp, unreal.Border, "Border_TutorialInner", "Border_TutorialOuter")
    v3.style_border(ti, styles["PanelInner"], (34, 26, 34, 26))
    sb_tm = v3.add_w(tmod_wbp, unreal.SizeBox, "SizeBox_Tutorial", "Border_TutorialInner")
    sb_tm.set_min_desired_width(520.0)
    sb_tm.set_max_desired_width(600.0)
    vb_tm = v3.add_w(tmod_wbp, unreal.VerticalBox, "VBox_Tutorial", "SizeBox_Tutorial")

    hb_tm = v3.add_w(tmod_wbp, unreal.HorizontalBox, "HBox_Header", "VBox_Tutorial")
    v3.set_vbox_slot(hb_tm, padding=(0, 0, 0, 8))
    img_tmi = v3.add_w(tmod_wbp, unreal.Image, "Img_TutorialIcon", "HBox_Header")
    img_tmi.set_desired_size_override(unreal.Vector2D(24.0, 24.0))
    v4b.set_hbox_slot(img_tmi, padding=(0, 0, 10, 0))
    vb_thdr = v3.add_w(tmod_wbp, unreal.VerticalBox, "VBox_HeaderText", "HBox_Header")
    v4b.set_hbox_slot(vb_thdr, fill=True)
    t_bdg = v3.add_w(tmod_wbp, unreal.TextBlock, "Txt_TutorialBadge", "VBox_HeaderText")
    style_tb(t_bdg, "FIELD GUIDE", fonts["SpaceGrotesk"], 12, "SemiBold", PAL_GOLD)
    t_ttl = v3.add_w(tmod_wbp, unreal.TextBlock, "Txt_TutorialTitle", "VBox_HeaderText")
    style_tb(t_ttl, "Mechanic Guide", fonts["Cormorant"], 26, "SemiBold", PAL_IVORY, wrap=True)
    add_gold_divider(tmod_wbp, "Img_TutRule", "VBox_Tutorial", icons, 420.0, 10.0, (0, 2, 0, 10), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT, left_rule=True)

    sb_tmscroll = v3.add_w(tmod_wbp, unreal.SizeBox, "SizeBox_TutorialScroll", "VBox_Tutorial")
    sb_tmscroll.set_max_desired_height(430.0)
    v3.set_vbox_slot(sb_tmscroll, padding=(0, 0, 0, 10))
    sc_tm = v3.add_w(tmod_wbp, unreal.ScrollBox, "ScrollBox_Tutorial", "SizeBox_TutorialScroll")
    vb_tms = v3.add_w(tmod_wbp, unreal.VerticalBox, "VBox_TutorialBody", "ScrollBox_Tutorial")

    t_bdy = v3.add_w(tmod_wbp, unreal.TextBlock, "Txt_TutorialBody", "VBox_TutorialBody")
    style_tb(t_bdy, "Mechanic explanation.", fonts["Inter"], 14, "Regular", PAL_MUTED_IVORY, wrap=True)
    v3.set_vbox_slot(t_bdy, padding=(0, 2, 0, 12), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    m_frame = v3.add_w(tmod_wbp, unreal.Border, "Border_MediaFrame", "VBox_TutorialBody")
    v3.style_border(m_frame, styles["PanelInner"], (6, 6, 6, 6))
    m_frame.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_vbox_slot(m_frame, padding=(0, 0, 0, 12))
    m_ov = v3.add_w(tmod_wbp, unreal.Overlay, "Overlay_Media", "Border_MediaFrame")
    anim_b = v3.add_w(tmod_wbp, unreal.SizeBox, "Box_AnimatedDemo", "Overlay_Media")
    anim_b.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    img_m = v3.add_w(tmod_wbp, unreal.Image, "Img_MediaPreview", "Overlay_Media")
    img_m.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    t_mph = v3.add_w(tmod_wbp, unreal.TextBlock, "Txt_MediaPlaceholder", "Overlay_Media")
    style_tb(t_mph, "", fonts["Inter"], 13, "Regular", PAL_MUTED_IVORY, wrap=True, justify=unreal.TextJustify.CENTER)
    t_mph.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)

    t_inp = v3.add_w(tmod_wbp, unreal.TextBlock, "Txt_TutorialInputs", "VBox_TutorialBody")
    style_tb(t_inp, "[1/2/3] Select  |  [LMB] Confirm", fonts["SpaceGrotesk"], 13, "Medium", PAL_GOLD, wrap=True)
    v3.set_vbox_slot(t_inp, padding=(0, 0, 0, 6), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    add_unboxed_button(tmod_wbp, "Btn_GotIt", "Txt_GotItLabel", "UNDERSTOOD (ESC)", "VBox_Tutorial", styles, fonts, 14, padding=(0, 4, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT, justify=unreal.TextJustify.LEFT)
    v3.finalize_wbp(asset_sub, tmod_wbp, "/Game/UI/Widgets/HUD/WBP_TutorialModal")
    v3.apply_cdo(tmod_wbp, {
        "heading_font": make_font(fonts["Cormorant"], 24, "SemiBold"),
        "body_font": make_font(fonts["Inter"], 14, "Regular"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "accent_color": PAL_GOLD,
        "default_tutorial_icon": icons["Book"],
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "content_padding": v3.make_margin(34, 26, 34, 26),
        "ui_click_sound": sfx["Click"],
        "tutorial_dismiss_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, tmod_wbp, "/Game/UI/Widgets/HUD/WBP_TutorialModal")

    # 6. WBP_TutorialLibrary
    tlib_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_TutorialLibrary", unreal.JamTutorialLibraryWidget)
    v3.add_w(tlib_wbp, unreal.Overlay, "Overlay_LibRoot")
    lo = v3.add_w(tlib_wbp, unreal.Border, "Border_LibraryOuter", "Overlay_LibRoot")
    v3.style_border(lo, styles["PanelOuter"], (0, 0, 0, 0))
    v3.set_overlay_slot(lo)
    li = v3.add_w(tlib_wbp, unreal.Border, "Border_LibraryInner", "Border_LibraryOuter")
    v3.style_border(li, styles["PanelInner"], (34, 26, 34, 26))
    sb_l = v3.add_w(tlib_wbp, unreal.SizeBox, "SizeBox_Lib", "Border_LibraryInner")
    sb_l.set_min_desired_width(480.0)
    sb_l.set_max_desired_width(560.0)
    vb_l = v3.add_w(tlib_wbp, unreal.VerticalBox, "VBox_Lib", "SizeBox_Lib")

    hl = v3.add_w(tlib_wbp, unreal.TextBlock, "Txt_LibraryHeading", "VBox_Lib")
    style_tb(hl, "FIELD GUIDE", fonts["Cormorant"], 26, "SemiBold", PAL_IVORY, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(hl, padding=(0, 0, 0, 4))
    slb = v3.add_w(tlib_wbp, unreal.TextBlock, "Txt_LibrarySubtitle", "VBox_Lib")
    style_tb(slb, "Select an introduced mechanic to review.", fonts["Inter"], 13, "Regular", PAL_MUTED_IVORY, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(slb, padding=(0, 0, 0, 10))
    sb_lscroll = v3.add_w(tlib_wbp, unreal.SizeBox, "SizeBox_LibScroll", "VBox_Lib")
    sb_lscroll.set_max_desired_height(410.0)
    v3.set_vbox_slot(sb_lscroll, padding=(0, 0, 0, 10))
    sc_lib = v3.add_w(tlib_wbp, unreal.ScrollBox, "ScrollBox_LibEntries", "SizeBox_LibScroll")
    vb_ls = v3.add_w(tlib_wbp, unreal.VerticalBox, "VBox_LibBody", "ScrollBox_LibEntries")

    emp = v3.add_w(tlib_wbp, unreal.TextBlock, "Txt_EmptyLibraryNotice", "VBox_LibBody")
    style_tb(emp, "No mechanics introduced yet in this chamber.", fonts["Inter"], 13, "Regular", PAL_MUTED_IVORY, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(emp, padding=(0, 4, 0, 10))
    ent = v3.add_w(tlib_wbp, unreal.VerticalBox, "Box_TutorialEntries", "VBox_LibBody")
    v3.set_vbox_slot(ent, padding=(0, 0, 0, 12))
    add_unboxed_button(tlib_wbp, "Btn_Back", "Txt_BackLabel", "RETURN (ESC)", "VBox_Lib", styles, fonts, 14, padding=(0, 6, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)
    v3.finalize_wbp(asset_sub, tlib_wbp, f"{pkg}/WBP_TutorialLibrary")
    v3.apply_cdo(tlib_wbp, {
        "heading_font": make_font(fonts["Cormorant"], 26, "SemiBold"),
        "body_font": make_font(fonts["Inter"], 13, "Regular"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "content_padding": v3.make_margin(34, 26, 34, 26),
        "ui_click_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, tlib_wbp, f"{pkg}/WBP_TutorialLibrary")

    # 7. WBP_PauseMenu (Unboxed centered editorial menu)
    pm_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_PauseMenu", unreal.JamPauseMenuWidget)
    v3.add_w(pm_wbp, unreal.Overlay, "Overlay_PauseRoot")
    po = v3.add_w(pm_wbp, unreal.Border, "Border_PauseOuter", "Overlay_PauseRoot")
    v3.style_border(po, styles["PanelOuter"], (0, 0, 0, 0))
    v3.set_overlay_slot(po)
    pi = v3.add_w(pm_wbp, unreal.Border, "Border_PauseInner", "Border_PauseOuter")
    v3.style_border(pi, styles["PanelInner"], (40, 30, 40, 30))
    sb_pm = v3.add_w(pm_wbp, unreal.SizeBox, "SizeBox_Pause", "Border_PauseInner")
    sb_pm.set_min_desired_width(420.0)
    vb_pm = v3.add_w(pm_wbp, unreal.VerticalBox, "VBox_Pause", "SizeBox_Pause")

    hp = v3.add_w(pm_wbp, unreal.TextBlock, "Txt_PauseHeading", "VBox_Pause")
    style_tb(hp, "PAUSED", fonts["Cormorant"], 30, "SemiBold", PAL_IVORY, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(hp, padding=(0, 0, 0, 4))
    sp = v3.add_w(pm_wbp, unreal.TextBlock, "Txt_PauseSummary", "VBox_Pause")
    style_tb(sp, "Room 01 / 08", fonts["Inter"], 13, "Regular", PAL_GOLD, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(sp, padding=(0, 0, 0, 4))
    add_gold_divider(pm_wbp, "Img_PauseRule", "VBox_Pause", icons, 300.0, 10.0, (0, 4, 0, 14))

    add_unboxed_button(pm_wbp, "Btn_Resume", "Txt_ResumeLabel", "RESUME JOURNEY", "VBox_Pause", styles, fonts, 15, padding=(0, 3, 0, 3))
    add_unboxed_button(pm_wbp, "Btn_RetryRoom", "Txt_RetryLabel", "RETRY CHAMBER", "VBox_Pause", styles, fonts, 15, padding=(0, 3, 0, 3))
    add_unboxed_button(pm_wbp, "Btn_PreviousRoom", "Txt_PreviousRoomLabel", "PLAY PREVIOUS CHAMBER", "VBox_Pause", styles, fonts, 15, padding=(0, 3, 0, 3))
    add_unboxed_button(pm_wbp, "Btn_Controls", "Txt_ControlsLabel", "CONTROLS", "VBox_Pause", styles, fonts, 15, padding=(0, 3, 0, 3))
    add_unboxed_button(pm_wbp, "Btn_Tutorials", "Txt_TutorialsLabel", "TUTORIALS", "VBox_Pause", styles, fonts, 15, padding=(0, 3, 0, 3))
    add_unboxed_button(pm_wbp, "Btn_Hint", "Txt_HintLabel", "HINT (0/3)", "VBox_Pause", styles, fonts, 15, padding=(0, 3, 0, 3))
    add_unboxed_button(pm_wbp, "Btn_Settings", "Txt_SettingsLabel", "SETTINGS", "VBox_Pause", styles, fonts, 15, padding=(0, 3, 0, 3))
    add_unboxed_button(pm_wbp, "Btn_ReturnMainMenu", "Txt_MainMenuLabel", "RETURN TO MAIN MENU", "VBox_Pause", styles, fonts, 15, padding=(0, 10, 0, 2), is_danger=True)

    conf = v3.add_w(pm_wbp, unreal.Border, "Border_ConfirmAbandon", "VBox_Pause")
    v3.style_border(conf, styles["ButtonDanger"], (14, 12, 14, 12))
    conf.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_vbox_slot(conf, padding=(0, 10, 0, 0))
    cvb = v3.add_w(pm_wbp, unreal.VerticalBox, "VBox_ConfirmAbandon", "Border_ConfirmAbandon")
    ctxt = v3.add_w(pm_wbp, unreal.TextBlock, "Txt_ConfirmAbandonPrompt", "VBox_ConfirmAbandon")
    style_tb(ctxt, "Leave the active chamber and return to Main Menu?", fonts["Inter"], 13, "Medium", PAL_IVORY, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(ctxt, padding=(0, 0, 0, 8))
    add_unboxed_button(pm_wbp, "Btn_ConfirmAbandonYes", "Txt_ConfirmYesLabel", "YES, RETURN TO MENU", "VBox_ConfirmAbandon", styles, fonts, 13, padding=(0, 2, 0, 2), is_danger=True)
    add_unboxed_button(pm_wbp, "Btn_ConfirmAbandonCancel", "Txt_ConfirmCancelLabel", "CANCEL", "VBox_ConfirmAbandon", styles, fonts, 13, padding=(0, 2, 0, 0))

    p_ctrl = v3.add_w(pm_wbp, ctrl_wbp.generated_class(), "ControlsScreenHost", "Overlay_PauseRoot")
    p_ctrl.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_overlay_slot(p_ctrl)
    p_tlib = v3.add_w(pm_wbp, tlib_wbp.generated_class(), "TutorialLibraryHost", "Overlay_PauseRoot")
    p_tlib.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_overlay_slot(p_tlib)
    p_set = v3.add_w(pm_wbp, set_wbp.generated_class(), "SettingsHost", "Overlay_PauseRoot")
    p_set.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_overlay_slot(p_set)

    hb_p = v3.add_w(pm_wbp, unreal.Border, "Border_HintPanel", "Overlay_PauseRoot")
    v3.style_border(hb_p, styles["PanelOuter"], (34, 26, 34, 26))
    hb_p.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_overlay_slot(hb_p)
    sb_hp = v3.add_w(pm_wbp, unreal.SizeBox, "SizeBox_Hint", "Border_HintPanel")
    sb_hp.set_min_desired_width(520.0)
    sb_hp.set_max_desired_width(600.0)
    vb_hp = v3.add_w(pm_wbp, unreal.VerticalBox, "VBox_HintPanel", "SizeBox_Hint")
    hh = v3.add_w(pm_wbp, unreal.TextBlock, "Txt_HintHeading", "VBox_HintPanel")
    style_tb(hh, "PROGRESSIVE CHAMBER HINT", fonts["Cormorant"], 26, "SemiBold", PAL_IVORY, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(hh, padding=(0, 0, 0, 4))
    hsb = v3.add_w(pm_wbp, unreal.TextBlock, "Txt_HintStageBadge", "VBox_HintPanel")
    style_tb(hsb, "REVEALED: 0 / 3  (0 ENERGY COST)", fonts["SpaceGrotesk"], 12, "SemiBold", PAL_GOLD, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(hsb, padding=(0, 0, 0, 8))
    add_gold_divider(pm_wbp, "Img_HintRule", "VBox_HintPanel", icons, 360.0, 10.0, (0, 2, 0, 10))
    sb_hscroll = v3.add_w(pm_wbp, unreal.SizeBox, "SizeBox_HintScroll", "VBox_HintPanel")
    sb_hscroll.set_max_desired_height(340.0)
    v3.set_vbox_slot(sb_hscroll, padding=(0, 0, 0, 12))
    sc_hp = v3.add_w(pm_wbp, unreal.ScrollBox, "ScrollBox_HintBody", "SizeBox_HintScroll")
    hbody = v3.add_w(pm_wbp, unreal.TextBlock, "Txt_HintBody", "ScrollBox_HintBody")
    style_tb(hbody, "Hint text.", fonts["Inter"], 14, "Regular", PAL_MUTED_IVORY, wrap=True)
    add_unboxed_button(pm_wbp, "Btn_NextHint", "Txt_NextHintLabel", "REVEAL HINT (1/3)", "VBox_HintPanel", styles, fonts, 14, padding=(0, 4, 0, 4))
    add_unboxed_button(pm_wbp, "Btn_HintClose", "Txt_HintCloseLabel", "RETURN (ESC)", "VBox_HintPanel", styles, fonts, 14, padding=(0, 2, 0, 0))

    v3.finalize_wbp(asset_sub, pm_wbp, f"{pkg}/WBP_PauseMenu")
    v3.apply_cdo(pm_wbp, {
        "heading_font": make_font(fonts["Cormorant"], 28, "SemiBold"),
        "body_font": make_font(fonts["Inter"], 13, "Regular"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "danger_text_color": PAL_DANGER_TEXT,
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "danger_button_brush_asset": styles["ButtonDanger"],
        "content_padding": v3.make_margin(40, 30, 40, 30),
        "ui_click_sound": sfx["Click"],
        "ui_hover_sound": sfx["Hover"],
    })
    v3.finalize_wbp(asset_sub, pm_wbp, f"{pkg}/WBP_PauseMenu")

    # 8. WBP_FailureScreen
    fail_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_FailureScreen", unreal.JamFailureScreenWidget)
    fo = v3.add_w(fail_wbp, unreal.Border, "Border_FailureOuter")
    v3.style_border(fo, styles["PanelOuter"], (0, 0, 0, 0))
    fi = v3.add_w(fail_wbp, unreal.Border, "Border_FailureInner", "Border_FailureOuter")
    v3.style_border(fi, styles["PanelInner"], (40, 30, 40, 30))
    sb_f = v3.add_w(fail_wbp, unreal.SizeBox, "SizeBox_Failure", "Border_FailureInner")
    sb_f.set_min_desired_width(450.0)
    vb_f = v3.add_w(fail_wbp, unreal.VerticalBox, "VBox_Failure", "SizeBox_Failure")

    f_ic = v3.add_w(fail_wbp, unreal.Image, "Img_FailureIcon", "VBox_Failure")
    f_ic.set_desired_size_override(unreal.Vector2D(26.0, 26.0))
    f_ic.set_color_and_opacity(PAL_DANGER_TEXT)
    v3.set_vbox_slot(f_ic, padding=(0, 0, 0, 8), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    hf = v3.add_w(fail_wbp, unreal.TextBlock, "Txt_FailureHeading", "VBox_Failure")
    style_tb(hf, "CHAMBER FAILED", fonts["Cormorant"], 30, "SemiBold", PAL_DANGER_TEXT, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(hf, padding=(0, 0, 0, 4))
    rt = v3.add_w(fail_wbp, unreal.TextBlock, "Txt_FailureReasonType", "VBox_Failure")
    style_tb(rt, "Reason: Hazard Triggered", fonts["SpaceGrotesk"], 13, "Medium", PAL_GOLD, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(rt, padding=(0, 0, 0, 6))
    fm = v3.add_w(fail_wbp, unreal.TextBlock, "Txt_FailureMessage", "VBox_Failure")
    style_tb(fm, "Fell out of bounds.", fonts["Inter"], 14, "Regular", PAL_IVORY, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(fm, padding=(0, 0, 0, 6))
    fri = v3.add_w(fail_wbp, unreal.TextBlock, "Txt_RoomInfo", "VBox_Failure")
    style_tb(fri, "Chamber 01 / 08", fonts["Inter"], 12, "Regular", PAL_MUTED_IVORY, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(fri, padding=(0, 0, 0, 4))
    add_gold_divider(fail_wbp, "Img_FailRule", "VBox_Failure", icons, 300.0, 10.0, (0, 4, 0, 14))

    add_unboxed_button(fail_wbp, "Btn_RetryRoom", "Txt_RetryLabel", "RETRY CHAMBER (R)", "VBox_Failure", styles, fonts, 15, padding=(0, 3, 0, 3))
    add_unboxed_button(fail_wbp, "Btn_ReturnMainMenu", "Txt_MainMenuLabel", "RETURN TO MAIN MENU", "VBox_Failure", styles, fonts, 14, padding=(0, 3, 0, 0))
    v3.finalize_wbp(asset_sub, fail_wbp, f"{pkg}/WBP_FailureScreen")
    v3.apply_cdo(fail_wbp, {
        "heading_font": make_font(fonts["Cormorant"], 28, "SemiBold"),
        "body_font": make_font(fonts["Inter"], 14, "Regular"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "failure_accent_color": PAL_DANGER_TEXT,
        "failure_icon_texture": icons["Retry"],
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "content_padding": v3.make_margin(40, 30, 40, 30),
        "ui_click_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, fail_wbp, f"{pkg}/WBP_FailureScreen")

    # 9. WBP_RoomCompleteScreen
    rc_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_RoomCompleteScreen", unreal.JamRoomCompleteScreenWidget)
    rco = v3.add_w(rc_wbp, unreal.Border, "Border_RoomCompleteOuter")
    v3.style_border(rco, styles["PanelOuter"], (0, 0, 0, 0))
    rci = v3.add_w(rc_wbp, unreal.Border, "Border_RoomCompleteInner", "Border_RoomCompleteOuter")
    v3.style_border(rci, styles["PanelInner"], (42, 32, 42, 32))
    sb_rc = v3.add_w(rc_wbp, unreal.SizeBox, "SizeBox_RoomComplete", "Border_RoomCompleteInner")
    sb_rc.set_min_desired_width(470.0)
    vb_rc = v3.add_w(rc_wbp, unreal.VerticalBox, "VBox_RoomComplete", "SizeBox_RoomComplete")

    rc_ic = v3.add_w(rc_wbp, unreal.Image, "Img_CompleteIcon", "VBox_RoomComplete")
    rc_ic.set_desired_size_override(unreal.Vector2D(28.0, 28.0))
    rc_ic.set_color_and_opacity(PAL_GOLD)
    v3.set_vbox_slot(rc_ic, padding=(0, 0, 0, 8), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    hrc = v3.add_w(rc_wbp, unreal.TextBlock, "Txt_RoomCompleteHeading", "VBox_RoomComplete")
    style_tb(hrc, "CHAMBER COMPLETE", fonts["Cormorant"], 30, "SemiBold", PAL_IVORY, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(hrc, padding=(0, 0, 0, 4))

    rci_t = v3.add_w(rc_wbp, unreal.TextBlock, "Txt_CompletedRoomInfo", "VBox_RoomComplete")
    style_tb(rci_t, "Chamber 01 / 08 — The Beginning", fonts["Cormorant"], 19, "Italic", PAL_GOLD, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(rci_t, padding=(0, 0, 0, 4))
    add_gold_divider(rc_wbp, "Img_RCRule", "VBox_RoomComplete", icons, 320.0, 10.0, (0, 4, 0, 12))

    for tname, ttext, tcol, tsize in (
        ("Txt_EntryEnergyValue", "Entry Resonance Energy: 10", PAL_MUTED_IVORY, 14),
        ("Txt_PointsSpentValue", "Energy Consumed: 01", PAL_MUTED_IVORY, 14),
        ("Txt_RewardEarned", "Energy Recovered: +1", PAL_GOLD, 14),
        ("Txt_PointsRemainingValue", "Energy Carried Forward: 10", PAL_IVORY, 16),
    ):
        tb = v3.add_w(rc_wbp, unreal.TextBlock, tname, "VBox_RoomComplete")
        style_tb(tb, ttext, fonts["SpaceGrotesk"], tsize, "Medium", tcol, justify=unreal.TextJustify.CENTER)
        v3.set_vbox_slot(tb, padding=(0, 2, 0, 4))

    add_gold_divider(rc_wbp, "Img_RCBotRule", "VBox_RoomComplete", icons, 320.0, 10.0, (0, 8, 0, 12))
    add_unboxed_button(rc_wbp, "Btn_Continue", "Txt_ContinueLabel", "CONTINUE JOURNEY", "VBox_RoomComplete", styles, fonts, 15, padding=(0, 3, 0, 3))
    add_unboxed_button(rc_wbp, "Btn_RetryPractice", "Txt_RetryPracticeLabel", "RETRY PRACTICE", "VBox_RoomComplete", styles, fonts, 15, padding=(0, 3, 0, 3))
    add_unboxed_button(rc_wbp, "Btn_ReturnMainMenu", "Txt_MainMenuLabel", "RETURN TO MAIN MENU", "VBox_RoomComplete", styles, fonts, 14, padding=(0, 3, 0, 0))
    v3.finalize_wbp(asset_sub, rc_wbp, f"{pkg}/WBP_RoomCompleteScreen")
    v3.apply_cdo(rc_wbp, {
        "heading_font": make_font(fonts["Cormorant"], 28, "SemiBold"),
        "body_font": make_font(fonts["SpaceGrotesk"], 14, "Regular"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "reward_accent_color": PAL_GOLD,
        "complete_icon_texture": icons["Points"],
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "content_padding": v3.make_margin(42, 32, 42, 32),
        "ui_click_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, rc_wbp, f"{pkg}/WBP_RoomCompleteScreen")

    # 10. WBP_CampaignCompleteScreen
    cc_wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_CampaignCompleteScreen", unreal.JamCampaignCompleteScreenWidget)
    cco = v3.add_w(cc_wbp, unreal.Border, "Border_CampaignOuter")
    v3.style_border(cco, styles["PanelOuter"], (0, 0, 0, 0))
    cci = v3.add_w(cc_wbp, unreal.Border, "Border_CampaignInner", "Border_CampaignOuter")
    v3.style_border(cci, styles["PanelInner"], (44, 34, 44, 34))
    sb_cc = v3.add_w(cc_wbp, unreal.SizeBox, "SizeBox_Campaign", "Border_CampaignInner")
    sb_cc.set_min_desired_width(480.0)
    vb_cc = v3.add_w(cc_wbp, unreal.VerticalBox, "VBox_Campaign", "SizeBox_Campaign")

    cc_ic = v3.add_w(cc_wbp, unreal.Image, "Img_CampaignIcon", "VBox_Campaign")
    cc_ic.set_desired_size_override(unreal.Vector2D(30.0, 30.0))
    cc_ic.set_color_and_opacity(PAL_GOLD)
    v3.set_vbox_slot(cc_ic, padding=(0, 0, 0, 8), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    hcc = v3.add_w(cc_wbp, unreal.TextBlock, "Txt_CampaignHeading", "VBox_Campaign")
    style_tb(hcc, "JOURNEY COMPLETE", fonts["Cormorant"], 32, "SemiBold", PAL_IVORY, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(hcc, padding=(0, 0, 0, 4))

    t_tag = v3.add_w(cc_wbp, unreal.TextBlock, "Txt_Tagline", "VBox_Campaign")
    style_tb(t_tag, "And still, we begin.", fonts["Cormorant"], 20, "Italic", PAL_GOLD, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(t_tag, padding=(0, 0, 0, 6))
    add_gold_divider(cc_wbp, "Img_CCRule", "VBox_Campaign", icons, 340.0, 10.0, (0, 4, 0, 12))

    for tname, ttext, tcol, tsize in (
        ("Txt_RoomsCompletedValue", "Chambers Completed: 08", PAL_IVORY, 15),
        ("Txt_FinalPointsValue", "Final Resonance Energy: 10", PAL_GOLD, 16),
        ("Txt_DurationValue", "Journey Duration: 00:00", PAL_MUTED_IVORY, 13),
    ):
        tb = v3.add_w(cc_wbp, unreal.TextBlock, tname, "VBox_Campaign")
        style_tb(tb, ttext, fonts["SpaceGrotesk"], tsize, "Medium", tcol, justify=unreal.TextJustify.CENTER)
        v3.set_vbox_slot(tb, padding=(0, 2, 0, 4))

    add_gold_divider(cc_wbp, "Img_CCBotRule", "VBox_Campaign", icons, 340.0, 10.0, (0, 8, 0, 12))
    add_unboxed_button(cc_wbp, "Btn_PlayAgain", "Txt_PlayAgainLabel", "BEGIN AGAIN", "VBox_Campaign", styles, fonts, 15, padding=(0, 3, 0, 3))
    add_unboxed_button(cc_wbp, "Btn_Credits", "Txt_CreditsLabel", "CREDITS", "VBox_Campaign", styles, fonts, 14, padding=(0, 3, 0, 3))
    add_unboxed_button(cc_wbp, "Btn_ReturnMainMenu", "Txt_MainMenuLabel", "RETURN TO MAIN MENU", "VBox_Campaign", styles, fonts, 14, padding=(0, 3, 0, 0))
    v3.finalize_wbp(asset_sub, cc_wbp, f"{pkg}/WBP_CampaignCompleteScreen")
    v3.apply_cdo(cc_wbp, {
        "heading_font": make_font(fonts["Cormorant"], 30, "SemiBold"),
        "body_font": make_font(fonts["SpaceGrotesk"], 14, "Regular"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "accent_color": PAL_GOLD,
        "campaign_icon_texture": icons["Points"],
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "content_padding": v3.make_margin(44, 34, 44, 34),
        "ui_click_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, cc_wbp, f"{pkg}/WBP_CampaignCompleteScreen")

    return {
        "Controls": ctrl_wbp,
        "SelectChamber": sel_wbp,
        "Settings": set_wbp,
        "Credits": crd_wbp,
        "TutorialModal": tmod_wbp,
        "TutorialLibrary": tlib_wbp,
        "PauseMenu": pm_wbp,
        "Failure": fail_wbp,
        "RoomComplete": rc_wbp,
        "CampaignComplete": cc_wbp,
    }


def rebuild_main_menu_stage_d(asset_sub, asset_tools, styles, fonts, icons, menus, sfx):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_MainMenu", unreal.JamMainMenuWidget)

    root = v3.add_w(wbp, unreal.CanvasPanel, "RootCanvas")
    root.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    bg_img = v3.add_w(wbp, unreal.Image, "Img_Background", "RootCanvas")
    bg_img.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_canvas_slot(bg_img, v3.make_anchors(0.0, 0.0, 1.0, 1.0), offsets=(0, 0, 0, 0), z=0)

    # Full-height soft directional Charcoal scrim over left half so sunlit courtyard stays clear on right
    left_scrim = v3.add_w(wbp, unreal.Image, "Img_LeftScrim", "RootCanvas")
    if icons["ScrimLeft"]:
        left_scrim.set_brush_from_texture(icons["ScrimLeft"], False)
    left_scrim.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    v3.set_canvas_slot(left_scrim, v3.make_anchors(0.0, 0.0, 0.56, 1.0), offsets=(0, 0, 0, 0), z=2)

    dim = v3.add_w(wbp, unreal.Border, "Border_BackdropTint", "RootCanvas")
    dim.set_editor_property("brush_color", srgb(0x13, 0x1A, 0x1F, 18))
    dim.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v3.set_canvas_slot(dim, v3.make_anchors(0.0, 0.0, 1.0, 1.0), offsets=(0, 0, 0, 0), z=1)

    # Unboxed editorial typography & frameless navigation stack on left edge
    outer = v3.add_w(wbp, unreal.Border, "Border_MainCardOuter", "RootCanvas")
    v3.style_border(outer, styles["PanelOuter"], (0, 0, 0, 0))
    outer.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v3.set_canvas_slot(outer, v3.make_anchors(0.0, 0.5), pos=(84.0, 0.0), alignment=(0.0, 0.5), auto_size=True, z=5)

    inner = v3.add_w(wbp, unreal.Border, "Border_MainCardInner", "Border_MainCardOuter")
    v3.style_border(inner, styles["PanelOuter"], (0, 0, 0, 0))
    inner.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    sbox = v3.add_w(wbp, unreal.SizeBox, "SizeBox_MainMenu", "Border_MainCardInner")
    sbox.set_min_desired_width(400.0)
    sbox.set_max_desired_width(460.0)
    sbox.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    vb = v3.add_w(wbp, unreal.VerticalBox, "VBox_MainMenu", "SizeBox_MainMenu")
    vb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    eyebrow = v3.add_w(wbp, unreal.TextBlock, "Txt_Eyebrow", "VBox_MainMenu")
    style_tb(eyebrow, "CHAMBERS OF STONE & LIGHT", fonts["SpaceGrotesk"], 11, "Medium", PAL_GOLD)
    v3.set_vbox_slot(eyebrow, padding=(4, 0, 0, 4), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    t_title = v3.add_w(wbp, unreal.TextBlock, "Txt_GameTitle", "VBox_MainMenu")
    style_tb(t_title, "SMALL BEGINNINGS", fonts["Cormorant"], 44, "SemiBold", PAL_IVORY, wrap=True)
    v3.set_vbox_slot(t_title, padding=(2, 0, 0, 6), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    add_gold_divider(wbp, "Img_TitleRule", "VBox_MainMenu", icons, 340.0, 8.0, (4, 2, 0, 8), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT, left_rule=True)

    t_sub = v3.add_w(wbp, unreal.TextBlock, "Txt_GameSubtitle", "VBox_MainMenu")
    style_tb(t_sub, "And still, we begin.", fonts["Cormorant"], 19, "Italic", PAL_GOLD, wrap=True)
    v3.set_vbox_slot(t_sub, padding=(4, 0, 0, 26), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    for bname, lname, text, pad, is_dng in (
        ("Btn_ContinueJourney", "Txt_ContinueJourneyLabel", "CONTINUE JOURNEY", (0, 2, 0, 4), False),
        ("Btn_Play", "Txt_PlayLabel", "NEW JOURNEY", (0, 2, 0, 4), False),
        ("Btn_SelectChamber", "Txt_SelectChamberLabel", "SELECT CHAMBER", (0, 2, 0, 4), False),
        ("Btn_Controls", "Txt_ControlsLabel", "CONTROLS", (0, 2, 0, 4), False),
        ("Btn_Settings", "Txt_SettingsLabel", "SETTINGS", (0, 2, 0, 4), False),
        ("Btn_Credits", "Txt_CreditsLabel", "CREDITS", (0, 2, 0, 4), False),
        ("Btn_Quit", "Txt_QuitLabel", "EXIT", (0, 12, 0, 0), True),
    ):
        add_unboxed_button(
            wbp, bname, lname, text, "VBox_MainMenu", styles, fonts,
            font_size=15, padding=pad,
            h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT,
            justify=unreal.TextJustify.LEFT,
            is_danger=is_dng,
        )

    # Confirm New Journey Modal
    confirm = v3.add_w(wbp, unreal.Border, "Border_ConfirmNewJourney", "RootCanvas")
    v3.style_border(confirm, styles["PanelInner"], (34, 26, 34, 26))
    confirm.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_canvas_slot(confirm, v3.make_anchors(0.5, 0.5), pos=(0.0, 0.0), alignment=(0.5, 0.5), auto_size=True, z=30)

    vb_cf = v3.add_w(wbp, unreal.VerticalBox, "VBox_Confirm", "Border_ConfirmNewJourney")
    t_cf = v3.add_w(wbp, unreal.TextBlock, "Txt_ConfirmNewJourneyPrompt", "VBox_Confirm")
    style_tb(t_cf, "Begin a new journey? Existing campaign progress will be replaced.", fonts["Inter"], 14, "Regular", PAL_IVORY, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(t_cf, padding=(0, 0, 0, 14))
    add_unboxed_button(wbp, "Btn_ConfirmNewJourneyYes", "Txt_ConfirmNewJourneyYesLabel", "BEGIN NEW JOURNEY", "VBox_Confirm", styles, fonts, 14, padding=(0, 0, 0, 6))
    add_unboxed_button(wbp, "Btn_ConfirmNewJourneyCancel", "Txt_ConfirmNewJourneyCancelLabel", "CANCEL", "VBox_Confirm", styles, fonts, 14)

    for host_name, host_wbp in (
        ("ControlsScreenHost", menus["Controls"]),
        ("SelectChamberHost", menus["SelectChamber"]),
        ("SettingsHost", menus["Settings"]),
        ("CreditsHost", menus["Credits"]),
    ):
        h = v3.add_w(wbp, host_wbp.generated_class(), host_name, "RootCanvas")
        h.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
        v3.set_canvas_slot(h, v3.make_anchors(0.5, 0.5), pos=(0.0, 0.0), alignment=(0.5, 0.5), auto_size=True, z=20)

    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_MainMenu")
    v3.apply_cdo(wbp, {
        "title_font": make_font(fonts["Cormorant"], 44, "SemiBold"),
        "heading_font": make_font(fonts["SpaceGrotesk"], 15, "Medium"),
        "body_font": make_font(fonts["Cormorant"], 19, "Italic"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "transparent_world_backdrop": True,
        "backdrop_dim_alpha": 0.04,
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "quit_button_brush_asset": styles["ButtonDanger"],
        "ui_click_sound": sfx["Click"],
        "ui_hover_sound": sfx["Hover"],
    })
    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_MainMenu")
    return wbp


def rebuild_game_hud_stage_d(asset_sub, asset_tools, styles, fonts, icons, subwidgets, menus, sfx):
    pkg = "/Game/UI/Widgets/HUD"
    hud_path = f"{pkg}/WBP_GameHUD"
    pc_bp_path = "/Game/Core/Blueprints/BP_JamPuzzlePlayerController"
    bel = unreal.BlueprintEditorLibrary

    # Detach PC reference safely before recreating root WBP_GameHUD
    pc_bp = asset_sub.load_asset(pc_bp_path)
    if pc_bp:
        unreal.get_default_object(pc_bp.generated_class()).set_editor_property("gameplay_hud_widget_class", None)
        bel.compile_blueprint(pc_bp)
        asset_sub.save_asset(pc_bp_path, only_if_is_dirty=False)

    chip_wbp, slot_wbp, prompt_wbp, tut_wbp = subwidgets
    wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_GameHUD", unreal.JamGameHUDWidget)

    root = v3.add_w(wbp, unreal.CanvasPanel, "RootCanvas")
    root.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    # A. Top-Left Frameless Architectural Chamber Header + Group State Chips
    tl_size = v3.add_w(wbp, unreal.SizeBox, "SizeBox_TopLeftRoom", "RootCanvas")
    tl_size.set_max_desired_width(500.0)
    tl_size.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v3.set_canvas_slot(tl_size, v3.make_anchors(0.0, 0.0), pos=(28.0, 22.0), alignment=(0.0, 0.0), auto_size=True, z=10)

    tl_outer = v3.add_w(wbp, unreal.Border, "Border_RoomInfoOuter", "SizeBox_TopLeftRoom")
    v3.style_border(tl_outer, styles["PanelOuter"], (0, 0, 0, 0))
    tl_outer.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    tl_inner = v3.add_w(wbp, unreal.Border, "Border_RoomInfoInner", "Border_RoomInfoOuter")
    v3.style_border(tl_inner, styles["PanelInner"], (16, 12, 18, 12))
    tl_inner.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    tl_vb = v3.add_w(wbp, unreal.VerticalBox, "VBox_RoomInfo", "Border_RoomInfoInner")
    tl_vb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    txt_room_num = v3.add_w(wbp, unreal.TextBlock, "Txt_RoomNumber", "VBox_RoomInfo")
    style_tb(txt_room_num, "ROOM 01 / 08", fonts["SpaceGrotesk"], 12, "SemiBold", PAL_GOLD)
    v3.set_vbox_slot(txt_room_num, padding=(0, 0, 0, 2), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    txt_room_name = v3.add_w(wbp, unreal.TextBlock, "Txt_RoomName", "VBox_RoomInfo")
    style_tb(txt_room_name, "LEVEL 00: THE BEGINNING", fonts["SpaceGrotesk"], 18, "SemiBold", PAL_IVORY, wrap=True)
    v3.set_vbox_slot(txt_room_name, padding=(0, 0, 0, 4), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    txt_obj = v3.add_w(wbp, unreal.TextBlock, "Txt_RoomObjective", "VBox_RoomInfo")
    style_tb(txt_obj, "Objective: Navigate the chamber and reach the upper exit.", fonts["Inter"], 13, "Regular", PAL_MUTED_IVORY, wrap=True)
    v3.set_vbox_slot(txt_obj, padding=(0, 0, 0, 8), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT)

    div_img = v3.add_w(wbp, unreal.Border, "Border_RoomDivider", "VBox_RoomInfo")
    v3.style_border(div_img, styles["Divider"], (0, 1, 0, 0))
    v3.set_vbox_slot(div_img, padding=(0, 0, 0, 8))

    grp_hb = v3.add_w(wbp, unreal.HorizontalBox, "HBox_GroupIndicators", "VBox_RoomInfo")
    grp_hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    chip_cls = chip_wbp.generated_class()
    for idx, cname in enumerate(("Chip_GroupX", "Chip_GroupTriangle", "Chip_GroupCircle")):
        cw = v3.add_w(wbp, chip_cls, cname, "HBox_GroupIndicators")
        v4b.set_hbox_slot(cw, padding=(0, 0, 10 if idx < 2 else 0, 0))

    # B. Top-Right: Prominent Resonance Energy Readout
    tr_outer = v3.add_w(wbp, unreal.Border, "Border_ResourceOuter", "RootCanvas")
    v3.style_border(tr_outer, styles["PanelOuter"], (0, 0, 0, 0))
    tr_outer.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v3.set_canvas_slot(tr_outer, v3.make_anchors(1.0, 0.0), pos=(-28.0, 22.0), alignment=(1.0, 0.0), auto_size=True, z=10)

    tr_inner = v3.add_w(wbp, unreal.Border, "Border_ResourceInner", "Border_ResourceOuter")
    v3.style_border(tr_inner, styles["PanelInner"], (18, 10, 18, 10))
    tr_inner.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    tr_vb = v3.add_w(wbp, unreal.VerticalBox, "VBox_Resource", "Border_ResourceInner")
    tr_vb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    pts_hb = v3.add_w(wbp, unreal.HorizontalBox, "HBox_PointsRemaining", "VBox_Resource")
    pts_hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v3.set_vbox_slot(pts_hb, padding=(0, 0, 0, 2), h_align=unreal.HorizontalAlignment.H_ALIGN_RIGHT)

    img_pts = v3.add_w(wbp, unreal.Image, "Img_ResonanceEmblem", "HBox_PointsRemaining")
    if icons["Points"]:
        img_pts.set_brush_from_texture(icons["Points"], False)
    img_pts.set_desired_size_override(unreal.Vector2D(24.0, 24.0))
    img_pts.set_color_and_opacity(PAL_GOLD)
    img_pts.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    v4b.set_hbox_slot(img_pts, padding=(0, 0, 10, 0))

    txt_pts_val = v3.add_w(wbp, unreal.TextBlock, "Txt_PointsRemainingValue", "HBox_PointsRemaining")
    style_tb(txt_pts_val, "10", fonts["SpaceGrotesk"], 34, "Bold", PAL_IVORY)
    v4b.set_hbox_slot(txt_pts_val, padding=(0, 0, 10, 0))

    txt_pts_lbl = v3.add_w(wbp, unreal.TextBlock, "Txt_PointsRemainingLabel", "HBox_PointsRemaining")
    style_tb(txt_pts_lbl, "RESONANCE\nENERGY", fonts["SpaceGrotesk"], 11, "SemiBold", PAL_GOLD)
    v4b.set_hbox_slot(txt_pts_lbl, padding=(0, 0, 0, 0))

    spent_hb = v3.add_w(wbp, unreal.HorizontalBox, "HBox_PointsSpent", "VBox_Resource")
    spent_hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v3.set_vbox_slot(spent_hb, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_RIGHT)

    txt_delta = v3.add_w(wbp, unreal.TextBlock, "Txt_PointDelta", "HBox_PointsSpent")
    style_tb(txt_delta, "-1", fonts["SpaceGrotesk"], 13, "Bold", PAL_RED)
    txt_delta.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v4b.set_hbox_slot(txt_delta, padding=(0, 0, 8, 0))

    txt_spent = v3.add_w(wbp, unreal.TextBlock, "Txt_PointsSpentRoom", "HBox_PointsSpent")
    style_tb(txt_spent, "00 SPENT THIS ROOM", fonts["Inter"], 11, "Medium", PAL_SLATE)
    v4b.set_hbox_slot(txt_spent, padding=(0, 0, 0, 0))

    # C. Top-Center Tutorial & Timed Plate Alerts
    tut_w = v3.add_w(wbp, tut_wbp.generated_class(), "Banner_TutorialHint", "RootCanvas")
    tut_w.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_canvas_slot(tut_w, v3.make_anchors(0.5, 0.0), pos=(0.0, 22.0), alignment=(0.5, 0.0), auto_size=True, z=15)

    tp_outer = v3.add_w(wbp, unreal.Border, "Border_TimedPlatesOuter", "RootCanvas")
    v3.style_border(tp_outer, styles["PanelOuter"], (0, 0, 0, 0))
    tp_outer.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_canvas_slot(tp_outer, v3.make_anchors(0.5, 0.0), pos=(0.0, 80.0), alignment=(0.5, 0.0), auto_size=True, z=15)

    tp_inner = v3.add_w(wbp, unreal.Border, "Border_TimedPlatesInner", "Border_TimedPlatesOuter")
    v3.style_border(tp_inner, styles["PanelInner"], (16, 8, 16, 8))
    tp_vb = v3.add_w(wbp, unreal.VerticalBox, "VBox_TimedPlates", "Border_TimedPlatesInner")
    tp_title = v3.add_w(wbp, unreal.TextBlock, "Txt_TimedPlatesTitle", "VBox_TimedPlates")
    style_tb(tp_title, "ACTIVE TIMER", fonts["SpaceGrotesk"], 12, "SemiBold", PAL_RED, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(tp_title, padding=(0, 0, 0, 2))
    tp_list = v3.add_w(wbp, unreal.TextBlock, "Txt_TimedPlatesList", "VBox_TimedPlates")
    style_tb(tp_list, "", fonts["SpaceGrotesk"], 14, "Bold", PAL_IVORY, wrap=True, justify=unreal.TextJustify.CENTER)

    # D. Bottom-Center Stack: Feedback + Preview + Overview + Ability Triad (no heavy outer box!)
    bc_vb = v3.add_w(wbp, unreal.VerticalBox, "VBox_BottomCenterStack", "RootCanvas")
    bc_vb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v3.set_canvas_slot(bc_vb, v3.make_anchors(0.5, 1.0), pos=(0.0, -20.0), alignment=(0.5, 1.0), auto_size=True, z=12)

    fb_outer = v3.add_w(wbp, unreal.Border, "Border_FeedbackOuter", "VBox_BottomCenterStack")
    v3.style_border(fb_outer, styles["PanelOuter"], (0, 0, 0, 0))
    fb_outer.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_vbox_slot(fb_outer, padding=(0, 0, 0, 8), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)
    fb_inner = v3.add_w(wbp, unreal.Border, "Border_FeedbackInner", "Border_FeedbackOuter")
    v3.style_border(fb_inner, styles["PanelInner"], (16, 6, 16, 6))
    txt_fb = v3.add_w(wbp, unreal.TextBlock, "Txt_FeedbackBanner", "Border_FeedbackInner")
    style_tb(txt_fb, "GROUP X -> RED  |  2 blocks changed.", fonts["Inter"], 13, "Medium", PAL_IVORY)

    pv_outer = v3.add_w(wbp, unreal.Border, "Border_PreviewOuter", "VBox_BottomCenterStack")
    v3.style_border(pv_outer, styles["PanelOuter"], (0, 0, 0, 0))
    pv_outer.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_vbox_slot(pv_outer, padding=(0, 0, 0, 10), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)
    pv_inner = v3.add_w(wbp, unreal.Border, "Border_PreviewInner", "Border_PreviewOuter")
    v3.style_border(pv_inner, styles["PanelInner"], (18, 8, 18, 8))
    pv_vb = v3.add_w(wbp, unreal.VerticalBox, "VBox_Preview", "Border_PreviewInner")
    pv_row1 = v3.add_w(wbp, unreal.HorizontalBox, "HBox_PreviewHeader", "VBox_Preview")
    v3.set_vbox_slot(pv_row1, padding=(0, 0, 0, 2), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)
    txt_pv_grp = v3.add_w(wbp, unreal.TextBlock, "Txt_PreviewTarget", "HBox_PreviewHeader")
    style_tb(txt_pv_grp, "TARGET: GROUP X", fonts["SpaceGrotesk"], 13, "SemiBold", PAL_IVORY)
    v4b.set_hbox_slot(txt_pv_grp, padding=(0, 0, 12, 0))
    txt_pv_tr = v3.add_w(wbp, unreal.TextBlock, "Txt_PreviewTransition", "HBox_PreviewHeader")
    style_tb(txt_pv_tr, "GREY -> BLUE", fonts["SpaceGrotesk"], 13, "SemiBold", PAL_BLUE)
    txt_pv_det = v3.add_w(wbp, unreal.TextBlock, "Txt_PreviewDetails", "VBox_Preview")
    style_tb(txt_pv_det, "2 BLOCKS AFFECTED  |  COST: 1 PT  |  [LMB] Confirm", fonts["Inter"], 12, "Regular", PAL_MUTED_IVORY, justify=unreal.TextJustify.CENTER)

    ov_outer = v3.add_w(wbp, unreal.Border, "Border_OverviewOuter", "VBox_BottomCenterStack")
    v3.style_border(ov_outer, styles["PanelOuter"], (0, 0, 0, 0))
    ov_outer.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_vbox_slot(ov_outer, padding=(0, 0, 0, 4), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)
    ov_inner = v3.add_w(wbp, unreal.Border, "Border_OverviewInner", "Border_OverviewOuter")
    v3.style_border(ov_inner, styles["PanelInner"], (18, 8, 18, 8))
    txt_ov = v3.add_w(wbp, unreal.TextBlock, "Txt_OverviewInstructions", "Border_OverviewInner")
    style_tb(txt_ov, "ROOM OVERVIEW  —  Scroll to pan.   |   [TAB] Return to gameplay.", fonts["Inter"], 13, "Medium", PAL_IVORY)

    # Unboxed Ability Triad (Border_SelectorOuter/Inner invisible/frameless; individual slots float cleanly spaced)
    sel_outer = v3.add_w(wbp, unreal.Border, "Border_SelectorOuter", "VBox_BottomCenterStack")
    v3.style_border(sel_outer, styles["PanelOuter"], (0, 0, 0, 0))
    sel_outer.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v3.set_vbox_slot(sel_outer, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    sel_inner = v3.add_w(wbp, unreal.Border, "Border_SelectorInner", "Border_SelectorOuter")
    v3.style_border(sel_inner, styles["PanelOuter"], (0, 0, 0, 0))
    sel_inner.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    sel_hb = v3.add_w(wbp, unreal.HorizontalBox, "HBox_PropertySlots", "Border_SelectorInner")
    sel_hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    slot_cls = slot_wbp.generated_class()
    for idx, sname in enumerate(("Slot_Red", "Slot_Blue", "Slot_Green")):
        sw = v3.add_w(wbp, slot_cls, sname, "HBox_PropertySlots")
        v4b.set_hbox_slot(sw, padding=(0, 0, 12 if idx < 2 else 0, 0))

    # E. Bottom-Right: Frameless Quiet Utility Shortcuts
    br_outer = v3.add_w(wbp, unreal.Border, "Border_ShortcutsOuter", "RootCanvas")
    v3.style_border(br_outer, styles["PanelOuter"], (0, 0, 0, 0))
    br_outer.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    v3.set_canvas_slot(br_outer, v3.make_anchors(1.0, 1.0), pos=(-28.0, -22.0), alignment=(1.0, 1.0), auto_size=True, z=10)

    br_inner = v3.add_w(wbp, unreal.Border, "Border_ShortcutsInner", "Border_ShortcutsOuter")
    v3.style_border(br_inner, styles["PanelInner"], (12, 6, 12, 6))
    txt_short = v3.add_w(wbp, unreal.TextBlock, "Txt_UtilityShortcuts", "Border_ShortcutsInner")
    style_tb(txt_short, "[TAB] Overview   [R] Retry   [ESC] Pause", fonts["Inter"], 12, "Medium", PAL_MUTED_IVORY)

    # F. World-Space Contextual Interaction Prompt
    prompt_w = v3.add_w(wbp, prompt_wbp.generated_class(), "Prompt_WorldContextual", "RootCanvas")
    prompt_w.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_canvas_slot(prompt_w, v3.make_anchors(0.0, 0.0), pos=(960.0, 540.0), alignment=(0.5, 1.0), auto_size=True, z=20)

    # G. Modal Backdrop + Sub-screens
    backdrop = v3.add_w(wbp, unreal.Border, "Border_ModalBackdrop", "RootCanvas")
    backdrop_brush = unreal.SlateBrush()
    backdrop_brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    backdrop_brush.set_editor_property("tint_color", v3.slate_color(srgb(0x0C, 0x11, 0x15, 185)))
    backdrop.set_editor_property("background", backdrop_brush)
    backdrop.set_editor_property("horizontal_alignment", unreal.HorizontalAlignment.H_ALIGN_CENTER)
    backdrop.set_editor_property("vertical_alignment", unreal.VerticalAlignment.V_ALIGN_CENTER)
    backdrop.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_canvas_slot(backdrop, v3.make_anchors(0.0, 0.0, 1.0, 1.0), offsets=(0, 0, 0, 0), z=50)

    ov = v3.add_w(wbp, unreal.Overlay, "Overlay_ModalScreens", "Border_ModalBackdrop")
    ov.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    for wname, mw in (
        ("PauseMenuWidget", menus["PauseMenu"]),
        ("FailureScreenWidget", menus["Failure"]),
        ("RoomCompleteScreenWidget", menus["RoomComplete"]),
        ("CampaignCompleteScreenWidget", menus["CampaignComplete"]),
        ("TutorialModalWidget", menus["TutorialModal"]),
    ):
        child = v3.add_w(wbp, mw.generated_class(), wname, "Overlay_ModalScreens")
        child.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
        v3.set_overlay_slot(child)

    v3.finalize_wbp(asset_sub, wbp, hud_path)
    v3.apply_cdo(wbp, {
        "heading_font": make_font(fonts["Cormorant"], 22, "SemiBold"),
        "body_font": make_font(fonts["Inter"], 13, "Regular"),
        "numeric_font": make_font(fonts["SpaceGrotesk"], 34, "Bold"),
        "primary_text_color": PAL_IVORY,
        "secondary_text_color": PAL_MUTED_IVORY,
        "neutral_color": PAL_NEUTRAL,
        "red_color": PAL_RED,
        "blue_color": PAL_BLUE,
        "green_color": PAL_GREEN,
        "warning_color": PAL_RED,
        "confirmation_color": PAL_GOLD,
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "selector_default_brush_asset": styles["SelectorDefault"],
        "selector_selected_brush_asset": styles["SelectorSelected"],
        "badge_pill_brush_asset": styles["BadgePill"],
        "keycap_brush_asset": styles["Keycap"],
        "divider_brush_asset": styles["Divider"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "danger_button_brush_asset": styles["ButtonDanger"],
        "content_padding": v3.make_margin(16, 12, 18, 12),
        "panel_opacity": 1.0,
        "group_icon_x": icons["Group_X"],
        "group_icon_triangle": icons["Group_Triangle"],
        "group_icon_circle": icons["Group_Circle"],
        "property_icon_neutral": icons["Prop_Neutral"],
        "property_icon_red": icons["Prop_Red"],
        "property_icon_blue": icons["Prop_Blue"],
        "property_icon_green": icons["Prop_Green"],
        "property_lock_icon": icons["Lock"],
        "points_icon_texture": icons["Points"],
        "pause_icon_texture": icons["Pause"],
        "hazard_icon_texture": icons["Hazard"],
        "audio_icon_texture": icons["Audio"],
        "key_prompt_tab": icons["Key_Tab"],
        "key_prompt_r": icons["Key_R"],
        "key_prompt_esc": icons["Key_Esc"],
        "key_prompt_e": icons["Key_E"],
        "key_prompt_w": icons["Key_W"],
        "key_prompt_s": icons["Key_S"],
        "key_prompt_lmb": icons["Key_LMB"],
        "key_prompt_1": icons["Key_1"],
        "key_prompt_2": icons["Key_2"],
        "key_prompt_3": icons["Key_3"],
        "ui_action_sound": sfx["Click"],
        "ui_hover_sound": sfx["Hover"],
        "sfx_select_property": sfx["SelectProp"],
        "sfx_confirm_manipulation": sfx["ConfirmBlue"],
        "sfx_confirm_red": sfx["ConfirmRed"],
        "sfx_confirm_blue": sfx["ConfirmBlue"],
        "sfx_confirm_green": sfx["ConfirmGreen"],
        "sfx_action_rejected": sfx["Rejected"],
        "sfx_interact_prompt": sfx["Interact"],
        "sfx_room_clear": sfx["RoomClear"],
        "sfx_campaign_clear": sfx["RoomClear"],
        "sfx_room_fail": sfx["RoomFail"],
        "sfx_property_lock": v4b.load_sfx("/Game/Audio/SFX/SFX_PropertyLock"),
        "sfx_property_unlock": v4b.load_sfx("/Game/Audio/SFX/SFX_PropertyUnlock"),
        "sfx_tutorial_open": sfx["Click"],
        "sfx_tutorial_dismiss": sfx["Click"],
        "fallback_main_menu_map_name": unreal.Name("L_MainMenu"),
    })
    v3.finalize_wbp(asset_sub, wbp, hud_path)

    if pc_bp:
        unreal.get_default_object(pc_bp.generated_class()).set_editor_property("gameplay_hud_widget_class", wbp.generated_class())
        bel.compile_blueprint(pc_bp)
        asset_sub.save_asset(pc_bp_path, only_if_is_dirty=False)
        unreal.log(f"[STAGE_D] Rebound {pc_bp_path} GameplayHUDWidgetClass -> {wbp.generated_class().get_name()}")
    return wbp


def run():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    import_ui_pngs(asset_sub, asset_tools)
    fonts = load_fonts(asset_sub)
    icons = load_icons()
    sfx = v4b.load_audio_assets()
    styles = rebuild_stage_d_styles(asset_sub, asset_tools)

    subwidgets = rebuild_hud_subwidgets(asset_sub, asset_tools, styles, fonts, icons, sfx)
    menus = rebuild_all_menus(asset_sub, asset_tools, styles, fonts, icons, sfx)
    rebuild_main_menu_stage_d(asset_sub, asset_tools, styles, fonts, icons, menus, sfx)
    rebuild_game_hud_stage_d(asset_sub, asset_tools, styles, fonts, icons, subwidgets, menus, sfx)
    pres.build_cinematic_overlay_wbp(asset_sub, asset_tools, {
        "SpaceGrotesk": fonts["SpaceGrotesk"],
        "Inter": fonts["Inter"],
        "Cormorant_SemiBold": fonts["Cormorant"],
        "Cormorant_Italic": fonts["Cormorant"],
    }, styles)
    v4b.recompile_core_blueprints(asset_sub)
    unreal.log("[STAGE_D_DONE] Redesigned HUD and all Menu WBPs cleanly.")


if __name__ == "__main__":
    run()
