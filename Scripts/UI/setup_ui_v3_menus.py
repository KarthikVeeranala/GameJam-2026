"""
UI.3 / UI.4 Menu, Progression Screens, and Main Menu Level Builder (UE 5.7.4 Editor Python).

Creates:
- /Game/UI/Style/SB_HUD_ButtonDefault, SB_HUD_ButtonHover, SB_HUD_ButtonPressed, SB_HUD_ButtonDanger
- /Game/UI/Widgets/Menus/WBP_ControlsScreen (UJamControlsScreenWidget)
- /Game/UI/Widgets/Menus/WBP_MainMenu (UJamMainMenuWidget)
- /Game/UI/Widgets/Menus/WBP_PauseMenu (UJamPauseMenuWidget)
- /Game/UI/Widgets/Menus/WBP_FailureScreen (UJamFailureScreenWidget)
- /Game/UI/Widgets/Menus/WBP_RoomCompleteScreen (UJamRoomCompleteScreenWidget)
- /Game/UI/Widgets/Menus/WBP_CampaignCompleteScreen (UJamCampaignCompleteScreenWidget)
- Updates /Game/UI/Widgets/HUD/WBP_GameHUD::Border_ModalBackdrop to host those 4 modular modal screens cleanly
- /Game/Maps/L_MainMenu with lightweight architectural diorama, CameraActor, and AJamMainMenuGameMode override
"""

import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(__file__))
import setup_ui_v1_widgets as v1
import reparent_ui_v2b as v2b


def rgba(r, g, b, a=1.0):
    return unreal.LinearColor(r, g, b, a)


def slate_color(color):
    sc = unreal.SlateColor()
    sc.set_editor_property("specified_color", color)
    return sc


def make_margin(l=0.0, t=0.0, r=0.0, b=0.0):
    m = unreal.Margin()
    m.set_editor_property("left", float(l))
    m.set_editor_property("top", float(t))
    m.set_editor_property("right", float(r))
    m.set_editor_property("bottom", float(b))
    return m


def make_anchors(min_x, min_y, max_x=None, max_y=None):
    if max_x is None:
        max_x = min_x
    if max_y is None:
        max_y = min_y
    a = unreal.Anchors()
    a.set_editor_property("minimum", unreal.Vector2D(float(min_x), float(min_y)))
    a.set_editor_property("maximum", unreal.Vector2D(float(max_x), float(max_y)))
    return a


def make_font(size, typeface="Bold", font_asset=None):
    if font_asset is None:
        font_asset = unreal.load_asset("/Engine/EngineFonts/Roboto")
    sfi = unreal.SlateFontInfo()
    sfi.set_editor_property("font_object", font_asset)
    sfi.set_editor_property("typeface_font_name", typeface)
    sfi.set_editor_property("size", float(size))
    return sfi


def make_rounded_brush(fill_color, outline_color, outline_width=1.5, radius=6.0, margin=0.25):
    brush = unreal.SlateBrush()
    brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.ROUNDED_BOX)
    brush.set_editor_property("tint_color", slate_color(fill_color))
    brush.set_editor_property("margin", make_margin(margin, margin, margin, margin))
    oset = unreal.SlateBrushOutlineSettings()
    oset.set_editor_property("rounding_type", unreal.SlateBrushRoundingType.FIXED_RADIUS)
    oset.set_editor_property("corner_radii", unreal.Vector4(radius, radius, radius, radius))
    oset.set_editor_property("width", float(outline_width))
    oset.set_editor_property("color", slate_color(outline_color))
    brush.set_editor_property("outline_settings", oset)
    return brush


def ensure_dir(asset_sub, dir_path):
    if not asset_sub.does_directory_exist(dir_path):
        asset_sub.make_directory(dir_path)


def ensure_brush(asset_sub, asset_tools, pkg, name, brush_val):
    full = f"{pkg}/{name}"
    if asset_sub.does_asset_exist(full):
        sba = asset_sub.load_asset(full)
    else:
        sba = asset_tools.create_asset(name, pkg, unreal.SlateBrushAsset, unreal.SlateBrushAssetFactory())
    sba.set_editor_property("brush", brush_val)
    asset_sub.save_asset(full, only_if_is_dirty=False)
    return sba


def create_native_wbp(asset_sub, asset_tools, pkg, name, native_cls):
    full = f"{pkg}/{name}"
    if asset_sub.does_asset_exist(full):
        asset_sub.delete_asset(full)
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", native_cls)
    wbp = asset_tools.create_asset(name, pkg, unreal.WidgetBlueprint, factory)
    if not wbp:
        raise RuntimeError(f"Failed creating {full}")
    return wbp


def add_w(wbp, cls, name, parent_name=""):
    eul = unreal.EditorUtilityLibrary
    p = unreal.Name(parent_name) if parent_name else unreal.Name()
    w = eul.add_source_widget(wbp, cls, unreal.Name(name), p)
    if not w:
        raise RuntimeError(f"Failed adding {name} ({cls}) under '{parent_name}' in {wbp.get_name()}")
    return w


def style_text(tb, text, size, typeface="Bold", color=None, wrap=False, justify=None):
    if color is None:
        color = rgba(0.11, 0.13, 0.16, 1.0)
    tb.set_editor_property("text", unreal.Text(text))
    tb.set_editor_property("font", make_font(size, typeface))
    tb.set_editor_property("color_and_opacity", slate_color(color))
    tb.set_editor_property("auto_wrap_text", bool(wrap))
    if justify is not None:
        tb.set_editor_property("justification", justify)
    tb.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)


def style_border(border, brush_asset, padding=(0, 0, 0, 0)):
    border.set_editor_property("background", brush_asset.get_editor_property("brush"))
    border.set_editor_property("padding", make_margin(*padding))
    border.set_editor_property("visibility", unreal.SlateVisibility.VISIBLE)


def set_vbox_slot(w, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_FILL, v_align=unreal.VerticalAlignment.V_ALIGN_CENTER):
    slot = unreal.VerticalBoxSlot.cast(w.get_editor_property("slot"))
    if slot:
        slot.set_padding(make_margin(*padding))
        slot.set_horizontal_alignment(h_align)
        slot.set_vertical_alignment(v_align)


def set_overlay_slot(w, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER, v_align=unreal.VerticalAlignment.V_ALIGN_CENTER):
    slot = unreal.OverlaySlot.cast(w.get_editor_property("slot"))
    if slot:
        slot.set_padding(make_margin(*padding))
        slot.set_horizontal_alignment(h_align)
        slot.set_vertical_alignment(v_align)


def set_canvas_slot(w, anchors, pos=(0, 0), size=(0, 0), alignment=(0.5, 0.5), auto_size=True, z=0, offsets=None):
    slot = unreal.CanvasPanelSlot.cast(w.get_editor_property("slot"))
    slot.set_anchors(anchors)
    if offsets is not None:
        slot.set_offsets(make_margin(*offsets))
    else:
        slot.set_alignment(unreal.Vector2D(float(alignment[0]), float(alignment[1])))
        slot.set_position(unreal.Vector2D(float(pos[0]), float(pos[1])))
        if not auto_size:
            slot.set_size(unreal.Vector2D(float(size[0]), float(size[1])))
        slot.set_auto_size(bool(auto_size))
    slot.set_z_order(int(z))


def add_menu_button(wbp, btn_name, txt_name, label, parent_vb, styles, padding=(0, 4, 0, 4), is_danger=False):
    btn = add_w(wbp, unreal.Button, btn_name, parent_vb)
    bstyle = btn.get_editor_property("widget_style")
    def_brush = styles["ButtonDanger"] if is_danger else styles["ButtonDefault"]
    bstyle.set_editor_property("normal", def_brush.get_editor_property("brush"))
    bstyle.set_editor_property("hovered", styles["ButtonHover"].get_editor_property("brush"))
    bstyle.set_editor_property("pressed", styles["ButtonPressed"].get_editor_property("brush"))
    bstyle.set_editor_property("normal_padding", make_margin(18, 9, 18, 9))
    bstyle.set_editor_property("pressed_padding", make_margin(18, 10, 18, 8))
    btn.set_editor_property("widget_style", bstyle)
    set_vbox_slot(btn, padding=padding, h_align=unreal.HorizontalAlignment.H_ALIGN_FILL)

    txt = add_w(wbp, unreal.TextBlock, txt_name, btn_name)
    color = rgba(0.68, 0.16, 0.18, 1.0) if is_danger else rgba(0.11, 0.13, 0.16, 1.0)
    style_text(txt, label, 13, "Bold", color, wrap=False, justify=unreal.TextJustify.CENTER)
    return btn


def apply_cdo(wbp, props):
    cdo = unreal.get_default_object(wbp.generated_class())
    for k, v in props.items():
        if v is not None:
            cdo.set_editor_property(k, v)


def finalize_wbp(asset_sub, wbp, full_path):
    unreal.BlueprintEditorLibrary.compile_blueprint(wbp)
    asset_sub.save_asset(full_path, only_if_is_dirty=False)
    unreal.log(f"[UI3_ASSET] Compiled & saved {full_path}")


# =============================================================================
# Build Style Assets & Menu Widget Blueprints
# =============================================================================

def build_button_styles(asset_sub, asset_tools):
    pkg = "/Game/UI/Style"
    ensure_dir(asset_sub, pkg)
    col_dark = rgba(0.135, 0.150, 0.180, 1.0)
    col_danger = rgba(0.680, 0.180, 0.200, 1.0)
    return {
        "PanelOuter": asset_sub.load_asset(f"{pkg}/SB_HUD_PanelOuter"),
        "PanelInner": asset_sub.load_asset(f"{pkg}/SB_HUD_PanelInner"),
        "Divider": asset_sub.load_asset(f"{pkg}/SB_HUD_Divider"),
        "ButtonDefault": ensure_brush(
            asset_sub, asset_tools, pkg, "SB_HUD_ButtonDefault",
            make_rounded_brush(rgba(0.925, 0.908, 0.865, 1.0), col_dark, outline_width=1.5, radius=5.0),
        ),
        "ButtonHover": ensure_brush(
            asset_sub, asset_tools, pkg, "SB_HUD_ButtonHover",
            make_rounded_brush(rgba(1.0, 0.992, 0.970, 1.0), col_dark, outline_width=2.5, radius=5.0),
        ),
        "ButtonPressed": ensure_brush(
            asset_sub, asset_tools, pkg, "SB_HUD_ButtonPressed",
            make_rounded_brush(rgba(0.845, 0.822, 0.770, 1.0), col_dark, outline_width=2.0, radius=5.0),
        ),
        "ButtonDanger": ensure_brush(
            asset_sub, asset_tools, pkg, "SB_HUD_ButtonDanger",
            make_rounded_brush(rgba(0.965, 0.910, 0.905, 1.0), col_danger, outline_width=1.75, radius=5.0),
        ),
    }


def common_menu_cdo_props(styles, heading_size=20, body_size=12):
    return {
        "heading_font": make_font(heading_size, "Bold"),
        "body_font": make_font(body_size, "Regular"),
        "primary_text_color": rgba(0.11, 0.13, 0.16, 1.0),
        "secondary_text_color": rgba(0.28, 0.31, 0.36, 1.0),
        "panel_outer_brush_asset": styles["PanelOuter"],
        "panel_inner_brush_asset": styles["PanelInner"],
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "panel_nine_slice_margin": make_margin(0.25, 0.25, 0.25, 0.25),
        "button_nine_slice_margin": make_margin(0.25, 0.25, 0.25, 0.25),
        "panel_opacity": 1.0,
    }


def build_controls_wbp(asset_sub, asset_tools, styles):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = create_native_wbp(asset_sub, asset_tools, pkg, "WBP_ControlsScreen", unreal.JamControlsScreenWidget)
    ink_dark = rgba(0.11, 0.13, 0.16, 1.0)
    ink_muted = rgba(0.28, 0.31, 0.36, 1.0)

    sbox = add_w(wbp, unreal.SizeBox, "SizeBox_Controls")
    sbox.set_min_desired_width(620.0)
    sbox.set_max_desired_width(780.0)

    outer = add_w(wbp, unreal.Border, "Border_ControlsOuter", "SizeBox_Controls")
    style_border(outer, styles["PanelOuter"], (4, 4, 4, 4))
    inner = add_w(wbp, unreal.Border, "Border_ControlsInner", "Border_ControlsOuter")
    style_border(inner, styles["PanelInner"], (22, 18, 22, 18))

    vb = add_w(wbp, unreal.VerticalBox, "VBox_Controls", "Border_ControlsInner")

    hdr = add_w(wbp, unreal.TextBlock, "Txt_ControlsHeading", "VBox_Controls")
    style_text(hdr, "CONTROLS & MECHANICS", 20, "Bold", ink_dark, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(hdr, padding=(0, 0, 0, 8))

    def add_section(sec_title, body_name):
        sh = add_w(wbp, unreal.TextBlock, f"Sec_{body_name}", "VBox_Controls")
        style_text(sh, sec_title, 11, "Bold", rgba(0.20, 0.43, 0.72, 1.0))
        set_vbox_slot(sh, padding=(0, 4, 0, 2))
        bt = add_w(wbp, unreal.TextBlock, body_name, "VBox_Controls")
        style_text(bt, "...", 11, "Regular", ink_muted, wrap=True)
        set_vbox_slot(bt, padding=(4, 0, 0, 4))

    add_section("MOVEMENT & TRAVERSAL", "Txt_MovementBody")
    add_section("MANIPULATION", "Txt_ManipulationBody")
    add_section("UTILITY & CAMERA", "Txt_UtilityBody")
    add_section("LINKED RULES", "Txt_RulesBody")

    m_icon = add_w(wbp, unreal.Image, "Img_MousePromptIcon", "VBox_Controls")
    m_icon.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_vbox_slot(m_icon, padding=(0, 4, 0, 4), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    add_menu_button(wbp, "Btn_Back", "Txt_BackLabel", "RETURN", "VBox_Controls", styles, padding=(80, 10, 80, 0))

    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_ControlsScreen")
    apply_cdo(wbp, {
        **common_menu_cdo_props(styles, heading_size=18, body_size=11),
        "content_padding": make_margin(22, 18, 22, 18),
    })
    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_ControlsScreen")
    return wbp


def build_main_menu_wbp(asset_sub, asset_tools, styles, controls_wbp):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = create_native_wbp(asset_sub, asset_tools, pkg, "WBP_MainMenu", unreal.JamMainMenuWidget)
    ink_dark = rgba(0.11, 0.13, 0.16, 1.0)
    ink_muted = rgba(0.32, 0.35, 0.40, 1.0)

    add_w(wbp, unreal.CanvasPanel, "RootCanvas")

    bg_img = add_w(wbp, unreal.Image, "Img_Background", "RootCanvas")
    bg_img.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_canvas_slot(bg_img, make_anchors(0, 0, 1, 1), offsets=(0, 0, 0, 0), z=0)

    dim = add_w(wbp, unreal.Border, "Border_BackdropTint", "RootCanvas")
    dim_brush = unreal.SlateBrush()
    dim_brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    dim_brush.set_editor_property("tint_color", slate_color(rgba(1, 1, 1, 1)))
    dim.set_editor_property("background", dim_brush)
    dim.set_editor_property("brush_color", rgba(0.03, 0.04, 0.06, 0.25))
    dim.set_editor_property("horizontal_alignment", unreal.HorizontalAlignment.H_ALIGN_CENTER)
    dim.set_editor_property("vertical_alignment", unreal.VerticalAlignment.V_ALIGN_CENTER)
    set_canvas_slot(dim, make_anchors(0, 0, 1, 1), offsets=(0, 0, 0, 0), z=5)

    ov = add_w(wbp, unreal.Overlay, "Overlay_MainMenu", "Border_BackdropTint")

    outer = add_w(wbp, unreal.Border, "Border_MainCardOuter", "Overlay_MainMenu")
    style_border(outer, styles["PanelOuter"], (4, 4, 4, 4))
    set_overlay_slot(outer)
    inner = add_w(wbp, unreal.Border, "Border_MainCardInner", "Border_MainCardOuter")
    style_border(inner, styles["PanelInner"], (32, 26, 32, 24))

    sbox = add_w(wbp, unreal.SizeBox, "SizeBox_MainCard", "Border_MainCardInner")
    sbox.set_min_desired_width(400.0)
    vb = add_w(wbp, unreal.VerticalBox, "VBox_MainMenu", "SizeBox_MainCard")

    logo = add_w(wbp, unreal.Image, "Img_TitleLogo", "VBox_MainMenu")
    logo.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_vbox_slot(logo, padding=(0, 0, 0, 8), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    title = add_w(wbp, unreal.TextBlock, "Txt_GameTitle", "VBox_MainMenu")
    style_text(title, "SMALL BEGINNINGS", 26, "Bold", ink_dark, wrap=True, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(title, padding=(0, 0, 0, 4))

    sub = add_w(wbp, unreal.TextBlock, "Txt_GameSubtitle", "VBox_MainMenu")
    style_text(sub, "Architectural 2.5D Puzzle Platformer", 12, "Regular", ink_muted, wrap=True, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(sub, padding=(0, 0, 0, 16))

    add_menu_button(wbp, "Btn_Play", "Txt_PlayLabel", "PLAY", "VBox_MainMenu", styles)
    add_menu_button(wbp, "Btn_Controls", "Txt_ControlsLabel", "CONTROLS", "VBox_MainMenu", styles)
    add_menu_button(wbp, "Btn_Quit", "Txt_QuitLabel", "QUIT", "VBox_MainMenu", styles, is_danger=True)

    hint = add_w(wbp, unreal.TextBlock, "Txt_FooterHint", "VBox_MainMenu")
    style_text(hint, "Placeholder Title — Theme Prototype Build", 10, "Regular", ink_muted, wrap=True, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(hint, padding=(0, 12, 0, 0))

    ctrl = add_w(wbp, controls_wbp.generated_class(), "ControlsScreenHost", "Overlay_MainMenu")
    ctrl.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_overlay_slot(ctrl)

    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_MainMenu")
    apply_cdo(wbp, {
        **common_menu_cdo_props(styles, heading_size=14, body_size=11),
        "title_font": make_font(26, "Bold"),
        "quit_button_brush_asset": styles["ButtonDanger"],
        "content_padding": make_margin(30, 24, 30, 24),
        "backdrop_dim_alpha": 0.25,
        "transparent_world_backdrop": True,
    })
    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_MainMenu")
    return wbp


def build_pause_menu_wbp(asset_sub, asset_tools, styles, controls_wbp):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = create_native_wbp(asset_sub, asset_tools, pkg, "WBP_PauseMenu", unreal.JamPauseMenuWidget)
    ink_dark = rgba(0.11, 0.13, 0.16, 1.0)
    ink_muted = rgba(0.30, 0.33, 0.38, 1.0)
    col_danger = rgba(0.68, 0.16, 0.18, 1.0)

    add_w(wbp, unreal.Overlay, "Overlay_PauseRoot")

    outer = add_w(wbp, unreal.Border, "Border_PauseOuter", "Overlay_PauseRoot")
    style_border(outer, styles["PanelOuter"], (4, 4, 4, 4))
    set_overlay_slot(outer)
    inner = add_w(wbp, unreal.Border, "Border_PauseInner", "Border_PauseOuter")
    style_border(inner, styles["PanelInner"], (24, 18, 24, 18))

    sbox = add_w(wbp, unreal.SizeBox, "SizeBox_Pause", "Border_PauseInner")
    sbox.set_min_desired_width(380.0)
    vb = add_w(wbp, unreal.VerticalBox, "VBox_Pause", "SizeBox_Pause")

    hdr = add_w(wbp, unreal.TextBlock, "Txt_PauseHeading", "VBox_Pause")
    style_text(hdr, "PAUSED", 20, "Bold", ink_dark, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(hdr, padding=(0, 0, 0, 4))

    summary = add_w(wbp, unreal.TextBlock, "Txt_PauseSummary", "VBox_Pause")
    style_text(summary, "Room 01 / 02", 11, "Regular", ink_muted, wrap=True, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(summary, padding=(0, 0, 0, 12))

    add_menu_button(wbp, "Btn_Resume", "Txt_ResumeLabel", "RESUME (ESC)", "VBox_Pause", styles)
    add_menu_button(wbp, "Btn_RetryRoom", "Txt_RetryLabel", "RETRY CHAMBER", "VBox_Pause", styles)
    add_menu_button(wbp, "Btn_Controls", "Txt_ControlsLabel", "CONTROLS", "VBox_Pause", styles)
    add_menu_button(wbp, "Btn_ReturnMainMenu", "Txt_MainMenuLabel", "RETURN TO MAIN MENU", "VBox_Pause", styles, is_danger=True)

    # Abandon Run Confirmation box
    conf = add_w(wbp, unreal.Border, "Border_ConfirmAbandon", "VBox_Pause")
    style_border(conf, styles["ButtonDanger"], (12, 10, 12, 10))
    conf.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_vbox_slot(conf, padding=(0, 8, 0, 0))

    cvb = add_w(wbp, unreal.VerticalBox, "VBox_ConfirmAbandon", "Border_ConfirmAbandon")
    ctext = add_w(wbp, unreal.TextBlock, "Txt_ConfirmAbandonPrompt", "VBox_ConfirmAbandon")
    style_text(ctext, "Abandon current run and return to Main Menu?", 11, "Bold", col_danger, wrap=True, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(ctext, padding=(0, 0, 0, 8))

    add_menu_button(wbp, "Btn_ConfirmAbandonYes", "Txt_ConfirmYesLabel", "YES, ABANDON RUN", "VBox_ConfirmAbandon", styles, padding=(0, 2, 0, 2), is_danger=True)
    add_menu_button(wbp, "Btn_ConfirmAbandonCancel", "Txt_ConfirmCancelLabel", "CANCEL", "VBox_ConfirmAbandon", styles, padding=(0, 2, 0, 0))

    ctrl = add_w(wbp, controls_wbp.generated_class(), "ControlsScreenHost", "Overlay_PauseRoot")
    ctrl.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_overlay_slot(ctrl)

    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_PauseMenu")
    apply_cdo(wbp, {
        **common_menu_cdo_props(styles, heading_size=14, body_size=11),
        "danger_button_brush_asset": styles["ButtonDanger"],
        "content_padding": make_margin(24, 18, 24, 18),
    })
    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_PauseMenu")
    return wbp


def build_failure_wbp(asset_sub, asset_tools, styles):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = create_native_wbp(asset_sub, asset_tools, pkg, "WBP_FailureScreen", unreal.JamFailureScreenWidget)
    ink_dark = rgba(0.11, 0.13, 0.16, 1.0)
    ink_muted = rgba(0.30, 0.33, 0.38, 1.0)
    col_fail = rgba(0.76, 0.19, 0.21, 1.0)

    outer = add_w(wbp, unreal.Border, "Border_FailureOuter")
    style_border(outer, styles["PanelOuter"], (4, 4, 4, 4))
    inner = add_w(wbp, unreal.Border, "Border_FailureInner", "Border_FailureOuter")
    style_border(inner, styles["PanelInner"], (26, 20, 26, 20))

    sbox = add_w(wbp, unreal.SizeBox, "SizeBox_Failure", "Border_FailureInner")
    sbox.set_min_desired_width(410.0)
    vb = add_w(wbp, unreal.VerticalBox, "VBox_Failure", "SizeBox_Failure")

    icon = add_w(wbp, unreal.Image, "Img_FailureIcon", "VBox_Failure")
    icon.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_vbox_slot(icon, padding=(0, 0, 0, 6), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    hdr = add_w(wbp, unreal.TextBlock, "Txt_FailureHeading", "VBox_Failure")
    style_text(hdr, "CHAMBER FAILED", 21, "Bold", col_fail, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(hdr, padding=(0, 0, 0, 4))

    rtype = add_w(wbp, unreal.TextBlock, "Txt_FailureReasonType", "VBox_Failure")
    style_text(rtype, "Reason: FELL INTO HAZARD PIT", 11, "Bold", col_fail, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(rtype, padding=(0, 0, 0, 4))

    msg = add_w(wbp, unreal.TextBlock, "Txt_FailureMessage", "VBox_Failure")
    style_text(msg, "Fell out of bounds.", 12, "Regular", ink_dark, wrap=True, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(msg, padding=(0, 0, 0, 8))

    rinfo = add_w(wbp, unreal.TextBlock, "Txt_RoomInfo", "VBox_Failure")
    style_text(rinfo, "Chamber 01 / 02", 10, "Regular", ink_muted, wrap=True, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(rinfo, padding=(0, 0, 0, 14))

    add_menu_button(wbp, "Btn_RetryRoom", "Txt_RetryLabel", "RETRY CHAMBER (R)", "VBox_Failure", styles)
    add_menu_button(wbp, "Btn_ReturnMainMenu", "Txt_MainMenuLabel", "RETURN TO MAIN MENU", "VBox_Failure", styles)

    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_FailureScreen")
    apply_cdo(wbp, {
        **common_menu_cdo_props(styles, heading_size=15, body_size=11),
        "failure_accent_color": col_fail,
        "content_padding": make_margin(26, 20, 26, 20),
    })
    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_FailureScreen")
    return wbp


def build_room_complete_wbp(asset_sub, asset_tools, styles):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = create_native_wbp(asset_sub, asset_tools, pkg, "WBP_RoomCompleteScreen", unreal.JamRoomCompleteScreenWidget)
    ink_dark = rgba(0.11, 0.13, 0.16, 1.0)
    ink_muted = rgba(0.30, 0.33, 0.38, 1.0)
    col_ok = rgba(0.15, 0.52, 0.28, 1.0)

    outer = add_w(wbp, unreal.Border, "Border_RoomCompleteOuter")
    style_border(outer, styles["PanelOuter"], (4, 4, 4, 4))
    inner = add_w(wbp, unreal.Border, "Border_RoomCompleteInner", "Border_RoomCompleteOuter")
    style_border(inner, styles["PanelInner"], (26, 20, 26, 20))

    sbox = add_w(wbp, unreal.SizeBox, "SizeBox_RoomComplete", "Border_RoomCompleteInner")
    sbox.set_min_desired_width(410.0)
    vb = add_w(wbp, unreal.VerticalBox, "VBox_RoomComplete", "SizeBox_RoomComplete")

    icon = add_w(wbp, unreal.Image, "Img_CompleteIcon", "VBox_RoomComplete")
    icon.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_vbox_slot(icon, padding=(0, 0, 0, 6), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    hdr = add_w(wbp, unreal.TextBlock, "Txt_RoomCompleteHeading", "VBox_RoomComplete")
    style_text(hdr, "CHAMBER CLEARED", 21, "Bold", ink_dark, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(hdr, padding=(0, 0, 0, 6))

    rinfo = add_w(wbp, unreal.TextBlock, "Txt_CompletedRoomInfo", "VBox_RoomComplete")
    style_text(rinfo, "Chamber 01 / 02", 12, "Bold", ink_dark, wrap=True, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(rinfo, padding=(0, 0, 0, 4))

    spent = add_w(wbp, unreal.TextBlock, "Txt_PointsSpentValue", "VBox_RoomComplete")
    style_text(spent, "Points Spent in Chamber: 00", 11, "Regular", ink_muted, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(spent, padding=(0, 0, 0, 2))

    rem = add_w(wbp, unreal.TextBlock, "Txt_PointsRemainingValue", "VBox_RoomComplete")
    style_text(rem, "Points Remaining: 10", 12, "Bold", ink_dark, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(rem, padding=(0, 0, 0, 4))

    rew = add_w(wbp, unreal.TextBlock, "Txt_RewardEarned", "VBox_RoomComplete")
    style_text(rew, "Completion Reward: +1 pt", 11, "Bold", col_ok, justify=unreal.TextJustify.CENTER)
    rew.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_vbox_slot(rew, padding=(0, 0, 0, 12))

    add_menu_button(wbp, "Btn_Continue", "Txt_ContinueLabel", "CONTINUE TO NEXT CHAMBER", "VBox_RoomComplete", styles)
    add_menu_button(wbp, "Btn_ReturnMainMenu", "Txt_MainMenuLabel", "RETURN TO MAIN MENU", "VBox_RoomComplete", styles)

    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_RoomCompleteScreen")
    apply_cdo(wbp, {
        **common_menu_cdo_props(styles, heading_size=15, body_size=11),
        "reward_accent_color": col_ok,
        "content_padding": make_margin(26, 20, 26, 20),
    })
    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_RoomCompleteScreen")
    return wbp


def build_campaign_complete_wbp(asset_sub, asset_tools, styles):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = create_native_wbp(asset_sub, asset_tools, pkg, "WBP_CampaignCompleteScreen", unreal.JamCampaignCompleteScreenWidget)
    ink_dark = rgba(0.11, 0.13, 0.16, 1.0)
    col_ok = rgba(0.15, 0.52, 0.28, 1.0)

    outer = add_w(wbp, unreal.Border, "Border_CampaignOuter")
    style_border(outer, styles["PanelOuter"], (4, 4, 4, 4))
    inner = add_w(wbp, unreal.Border, "Border_CampaignInner", "Border_CampaignOuter")
    style_border(inner, styles["PanelInner"], (28, 22, 28, 22))

    sbox = add_w(wbp, unreal.SizeBox, "SizeBox_Campaign", "Border_CampaignInner")
    sbox.set_min_desired_width(420.0)
    vb = add_w(wbp, unreal.VerticalBox, "VBox_Campaign", "SizeBox_Campaign")

    icon = add_w(wbp, unreal.Image, "Img_CampaignIcon", "VBox_Campaign")
    icon.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_vbox_slot(icon, padding=(0, 0, 0, 6), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    hdr = add_w(wbp, unreal.TextBlock, "Txt_CampaignHeading", "VBox_Campaign")
    style_text(hdr, "CAMPAIGN COMPLETED", 22, "Bold", col_ok, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(hdr, padding=(0, 0, 0, 8))

    rm = add_w(wbp, unreal.TextBlock, "Txt_RoomsCompletedValue", "VBox_Campaign")
    style_text(rm, "Chambers Completed: 02", 12, "Regular", ink_dark, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(rm, padding=(0, 0, 0, 4))

    pts = add_w(wbp, unreal.TextBlock, "Txt_FinalPointsValue", "VBox_Campaign")
    style_text(pts, "Final Remaining Manipulation Points: 09", 13, "Bold", ink_dark, justify=unreal.TextJustify.CENTER)
    set_vbox_slot(pts, padding=(0, 0, 0, 14))

    add_menu_button(wbp, "Btn_PlayAgain", "Txt_PlayAgainLabel", "PLAY AGAIN (NEW RUN)", "VBox_Campaign", styles)
    add_menu_button(wbp, "Btn_ReturnMainMenu", "Txt_MainMenuLabel", "RETURN TO MAIN MENU", "VBox_Campaign", styles)

    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_CampaignCompleteScreen")
    apply_cdo(wbp, {
        **common_menu_cdo_props(styles, heading_size=15, body_size=12),
        "accent_color": col_ok,
        "content_padding": make_margin(28, 22, 28, 22),
    })
    finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_CampaignCompleteScreen")
    return wbp


def upgrade_hud_modal_host(asset_sub, asset_tools, styles, pause_wbp, fail_wbp, rc_wbp, cc_wbp):
    hud_path = "/Game/UI/Widgets/HUD/WBP_GameHUD"
    pc_bp_path = "/Game/Core/Blueprints/BP_JamPuzzlePlayerController"
    bel = unreal.BlueprintEditorLibrary

    # Temporarily clear PC reference so clean rebuild of WBP_GameHUD has zero stale references/GUIDs
    pc_bp = asset_sub.load_asset(pc_bp_path)
    if pc_bp:
        unreal.get_default_object(pc_bp.generated_class()).set_editor_property("gameplay_hud_widget_class", None)
        bel.compile_blueprint(pc_bp)
        asset_sub.save_asset(pc_bp_path, only_if_is_dirty=False)

    brushes_v1 = {
        "PanelOuter": asset_sub.load_asset("/Game/UI/Style/SB_HUD_PanelOuter"),
        "PanelInner": asset_sub.load_asset("/Game/UI/Style/SB_HUD_PanelInner"),
        "SelectorDefault": asset_sub.load_asset("/Game/UI/Style/SB_HUD_SelectorDefault"),
        "SelectorSelected": asset_sub.load_asset("/Game/UI/Style/SB_HUD_SelectorSelected"),
        "BadgePill": asset_sub.load_asset("/Game/UI/Style/SB_HUD_BadgePill"),
        "Keycap": asset_sub.load_asset("/Game/UI/Style/SB_HUD_Keycap"),
        "Divider": asset_sub.load_asset("/Game/UI/Style/SB_HUD_Divider"),
    }
    chip_wbp = asset_sub.load_asset("/Game/UI/Widgets/HUD/WBP_GroupStatusChip")
    slot_wbp = asset_sub.load_asset("/Game/UI/Widgets/HUD/WBP_PropertySlot")
    prompt_wbp = asset_sub.load_asset("/Game/UI/Widgets/HUD/WBP_ContextualPrompt")
    tut_wbp = asset_sub.load_asset("/Game/UI/Widgets/HUD/WBP_TutorialHint")

    # 1. Recreate clean V1 WBP_GameHUD tree (with responsive room-title wrap)
    v1.build_game_hud_wbp(asset_sub, asset_tools, brushes_v1, chip_wbp, slot_wbp, prompt_wbp, tut_wbp)

    # 2. Reparent cleanly to native UJamGameHUDWidget preserving all 48 presentation defaults
    hud_props = [
        "HeadingFont", "BodyFont", "NumericFont",
        "PrimaryTextColor", "SecondaryTextColor",
        "PanelOuterBrushAsset", "PanelInnerBrushAsset",
        "CustomBackgroundTexture", "PanelNineSliceMargin",
        "PanelOpacity", "ContentPadding", "OverridePanelBrush", "UIActionSound",
        "SelectorDefaultBrushAsset", "SelectorSelectedBrushAsset",
        "BadgePillBrushAsset", "KeycapBrushAsset", "DividerBrushAsset",
        "NeutralColor", "RedColor", "BlueColor", "GreenColor", "WarningColor", "ConfirmationColor",
        "GroupIcon_X", "GroupIcon_Triangle", "GroupIcon_Circle",
        "PropertyIcon_Neutral", "PropertyIcon_Red", "PropertyIcon_Blue", "PropertyIcon_Green",
        "KeyPrompt_Tab", "KeyPrompt_R", "KeyPrompt_Esc", "KeyPrompt_E", "KeyPrompt_W", "KeyPrompt_S", "KeyPrompt_LMB",
        "FeedbackAnimationDuration", "GroupPulseDuration", "PointDeductionDuration",
        "SFX_SelectProperty", "SFX_ConfirmManipulation", "SFX_ActionRejected", "SFX_InteractPrompt",
        "PreviewFallbackTotalRooms", "PreviewFallbackRoomName", "PreviewFallbackRoomObjective",
    ]
    hud_wbp = v2b.reparent_preserve(asset_sub, hud_path, unreal.JamGameHUDWidget, hud_props)

    # 3. Add Border_ModalBackdrop -> Overlay_ModalScreens -> 4 dedicated modular modal screens
    backdrop = add_w(hud_wbp, unreal.Border, "Border_ModalBackdrop", "RootCanvas")
    backdrop_brush = unreal.SlateBrush()
    backdrop_brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    backdrop_brush.set_editor_property("tint_color", slate_color(rgba(0.04, 0.05, 0.08, 0.65)))
    backdrop.set_editor_property("background", backdrop_brush)
    backdrop.set_editor_property("horizontal_alignment", unreal.HorizontalAlignment.H_ALIGN_CENTER)
    backdrop.set_editor_property("vertical_alignment", unreal.VerticalAlignment.V_ALIGN_CENTER)
    backdrop.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_canvas_slot(backdrop, make_anchors(0.0, 0.0, 1.0, 1.0), offsets=(0, 0, 0, 0), z=50)

    ov = add_w(hud_wbp, unreal.Overlay, "Overlay_ModalScreens", "Border_ModalBackdrop")
    ov.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    for wname, cls in (
        ("PauseMenuWidget", pause_wbp.generated_class()),
        ("FailureScreenWidget", fail_wbp.generated_class()),
        ("RoomCompleteScreenWidget", rc_wbp.generated_class()),
        ("CampaignCompleteScreenWidget", cc_wbp.generated_class()),
    ):
        child = add_w(hud_wbp, cls, wname, "Overlay_ModalScreens")
        child.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
        set_overlay_slot(child)

    finalize_wbp(asset_sub, hud_wbp, hud_path)
    apply_cdo(hud_wbp, {
        "button_default_brush_asset": styles["ButtonDefault"],
        "button_hover_brush_asset": styles["ButtonHover"],
        "button_pressed_brush_asset": styles["ButtonPressed"],
        "danger_button_brush_asset": styles["ButtonDanger"],
        "fallback_main_menu_map_name": unreal.Name("L_MainMenu"),
    })
    finalize_wbp(asset_sub, hud_wbp, hud_path)

    # 4. Re-assign BP_JamPuzzlePlayerController.GameplayHUDWidgetClass cleanly
    if pc_bp:
        unreal.get_default_object(pc_bp.generated_class()).set_editor_property("gameplay_hud_widget_class", hud_wbp.generated_class())
        bel.compile_blueprint(pc_bp)
        asset_sub.save_asset(pc_bp_path, only_if_is_dirty=False)
        unreal.log(f"[UI3_PC_REBIND] {pc_bp_path}.GameplayHUDWidgetClass = {hud_wbp.generated_class().get_name()}")


# =============================================================================
# Build Lightweight Main Menu Map (/Game/Maps/L_MainMenu)
# =============================================================================

def make_rotator(pitch, yaw, roll=0.0):
    r = unreal.Rotator()
    r.pitch = pitch
    r.yaw = yaw
    r.roll = roll
    return r


def build_main_menu_level(asset_sub):
    map_path = "/Game/Maps/L_MainMenu"
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    ed_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)

    if asset_sub.does_asset_exist(map_path):
        asset_sub.delete_asset(map_path)

    if not level_sub.new_level(map_path):
        raise RuntimeError(f"Failed creating {map_path}")

    cube_mesh = unreal.load_object(None, "/Engine/BasicShapes/Cube.Cube")
    if not cube_mesh:
        cube_mesh = unreal.load_asset("/Engine/BasicShapes/Cube")
    unreal.log(f"[UI3_MAP_DBG] cube_mesh={cube_mesh}")
    mat_wall = asset_sub.load_asset("/Game/Core/Materials/Architecture/MI_Arch_BackgroundWall")
    mat_recess = asset_sub.load_asset("/Game/Core/Materials/Architecture/MI_Arch_BackgroundRecess")
    mat_floor = asset_sub.load_asset("/Game/Core/Materials/Architecture/MI_Arch_GameplayFloor")
    mat_trim = asset_sub.load_asset("/Game/Core/Materials/Architecture/MI_Arch_GameplayTrim")
    mat_tread = asset_sub.load_asset("/Game/Core/Materials/Architecture/MI_Arch_StairTread")

    level = level_sub.get_current_level()
    world = level.get_outer()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.JamMainMenuGameMode)
    unreal.log("[UI3_MAP_DBG] World default_game_mode set")

    dlight = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0.0, 600.0, 900.0), make_rotator(-42.0, -78.0, 0.0))
    dlight.set_actor_label("Menu_SunLight")
    dlight.get_editor_property("light_component").set_editor_property("intensity", 4.5)

    slight = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0.0, 0.0, 700.0), make_rotator(0.0, 0.0, 0.0))
    slight.set_actor_label("Menu_SkyLight")
    sc = slight.get_editor_property("light_component")
    sc.set_editor_property("intensity", 2.4)
    sc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)

    fill_l = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(-320.0, 420.0, 320.0), make_rotator(0.0, 0.0, 0.0))
    fill_l.set_actor_label("Menu_FillLightL")
    flc = fill_l.get_editor_property("light_component")
    flc.set_editor_property("intensity", 2500.0)
    flc.set_editor_property("attenuation_radius", 1800.0)
    flc.set_editor_property("cast_shadows", False)

    fill_r = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(340.0, 420.0, 320.0), make_rotator(0.0, 0.0, 0.0))
    fill_r.set_actor_label("Menu_FillLightR")
    frc = fill_r.get_editor_property("light_component")
    frc.set_editor_property("intensity", 2500.0)
    frc.set_editor_property("attenuation_radius", 1800.0)
    frc.set_editor_property("cast_shadows", False)

    atmo = actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 0.0), make_rotator(0.0, 0.0, 0.0))
    atmo.set_actor_label("Menu_SkyAtmosphere")
    unreal.log("[UI3_MAP_DBG] Spawned lighting, spawning architecture blocks...")

    def add_block(label, loc, scale, mat):
        unreal.log(f"[UI3_MAP_DBG] add_block {label}")
        sm = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, loc, unreal.Rotator(0.0, 0.0, 0.0))
        sm.set_actor_label(label)
        smc = sm.get_editor_property("static_mesh_component")
        smc.set_editor_property("static_mesh", cube_mesh)
        if mat:
            smc.set_material(0, mat)
        smc.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
        smc.set_collision_profile_name("NoCollision")
        smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        sm.set_actor_scale3d(scale)
        return sm

    # Minimal architectural gallery vignette (NoCollision props only)
    add_block("MenuArch_Floor", unreal.Vector(0.0, 0.0, -50.0), unreal.Vector(14.0, 6.0, 1.0), mat_floor)
    add_block("MenuArch_BackWall", unreal.Vector(0.0, -300.0, 320.0), unreal.Vector(16.0, 0.5, 8.0), mat_wall)
    add_block("MenuArch_Recess", unreal.Vector(0.0, -250.0, 220.0), unreal.Vector(4.5, 0.6, 4.5), mat_recess)
    add_block("MenuArch_PillarLeft", unreal.Vector(-340.0, -180.0, 260.0), unreal.Vector(1.0, 1.2, 6.2), mat_trim)
    add_block("MenuArch_PillarRight", unreal.Vector(340.0, -180.0, 260.0), unreal.Vector(1.0, 1.2, 6.2), mat_trim)
    add_block("MenuArch_TerraceLeft", unreal.Vector(-380.0, -80.0, 60.0), unreal.Vector(3.8, 2.5, 1.2), mat_floor)
    add_block("MenuArch_Stair1", unreal.Vector(-220.0, -80.0, 20.0), unreal.Vector(0.8, 2.2, 0.4), mat_tread)
    add_block("MenuArch_Stair2", unreal.Vector(-160.0, -80.0, 40.0), unreal.Vector(0.8, 2.2, 0.4), mat_tread)
    add_block("MenuArch_TerraceUpper", unreal.Vector(320.0, -120.0, 140.0), unreal.Vector(4.2, 2.8, 0.8), mat_floor)
    unreal.log("[UI3_MAP_DBG] Spawned blocks, spawning camera...")

    cam = actor_sub.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(0.0, 760.0, 210.0), make_rotator(-6.0, -90.0, 0.0))
    cam.set_actor_label("Menu_Camera")
    cam.camera_component.set_editor_property("field_of_view", 58.0)

    unreal.log("[UI3_MAP_DBG] Calling save_current_level...")
    level_sub.save_current_level()
    unreal.log(f"[UI3_MAP] Saved {map_path} with AJamMainMenuGameMode override")


def main():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    if os.environ.get("UI3_MAP_ONLY") == "1":
        build_main_menu_level(asset_sub)
        unreal.log("[UI3_DONE] Rebuilt L_MainMenu map only.")
        return

    ensure_dir(asset_sub, "/Game/UI")
    ensure_dir(asset_sub, "/Game/UI/Style")
    ensure_dir(asset_sub, "/Game/UI/Widgets")
    ensure_dir(asset_sub, "/Game/UI/Widgets/Menus")

    styles = build_button_styles(asset_sub, asset_tools)
    controls_wbp = build_controls_wbp(asset_sub, asset_tools, styles)
    build_main_menu_wbp(asset_sub, asset_tools, styles, controls_wbp)
    pause_wbp = build_pause_menu_wbp(asset_sub, asset_tools, styles, controls_wbp)
    fail_wbp = build_failure_wbp(asset_sub, asset_tools, styles)
    rc_wbp = build_room_complete_wbp(asset_sub, asset_tools, styles)
    cc_wbp = build_campaign_complete_wbp(asset_sub, asset_tools, styles)
    upgrade_hud_modal_host(asset_sub, asset_tools, styles, pause_wbp, fail_wbp, rc_wbp, cc_wbp)
    build_main_menu_level(asset_sub)
    unreal.log("[UI3_DONE] Successfully built all UI.3/UI.4 style brushes, Menu WBPs, WBP_GameHUD modal host, and L_MainMenu.")


if __name__ == "__main__":
    main()
