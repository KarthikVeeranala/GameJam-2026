"""
HUD V1 Asset & Widget Blueprint Builder for JamStarter UI Workstream (UE 5.7.4 Editor Python).

Ownership & Boundaries:
- Operates strictly within Content/UI/** (plus this script in Scripts/UI/).
- Does NOT modify Source/**, Config/**, *.uproject, Content/Core/**, or existing gameplay maps.
- Creates reusable SlateBrushAssets under /Game/UI/Style/ and modular Widget Blueprints under
  /Game/UI/Widgets/HUD/ with InstanceEditable presentation variables so Developer 2 / Lead can
  swap textures, fonts, brushes, colors, icons, padding, durations, and UI sounds via Blueprint
  defaults / Details panels without touching logic or layout hierarchy.
"""

import unreal


CREATED_ASSETS = []
UPDATED_ASSETS = []


# =============================================================================
# Helper Utilities
# =============================================================================

def get_tools():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    return asset_sub, asset_tools


def ensure_dir(asset_sub, dir_path):
    if not asset_sub.does_directory_exist(dir_path):
        asset_sub.make_directory(dir_path)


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


def make_solid_brush(fill_color):
    brush = unreal.SlateBrush()
    brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    brush.set_editor_property("tint_color", slate_color(fill_color))
    return brush


def ensure_slate_brush_asset(asset_sub, asset_tools, package_path, asset_name, brush_value):
    full_path = f"{package_path}/{asset_name}"
    exists = asset_sub.does_asset_exist(full_path)
    if exists:
        sba = asset_sub.load_asset(full_path)
    else:
        factory = unreal.SlateBrushAssetFactory() if hasattr(unreal, "SlateBrushAssetFactory") else None
        sba = asset_tools.create_asset(asset_name, package_path, unreal.SlateBrushAsset, factory)
        if not sba:
            raise RuntimeError(f"Failed to create SlateBrushAsset: {full_path}")
    sba.set_editor_property("brush", brush_value)
    asset_sub.save_asset(full_path, only_if_is_dirty=False)
    (UPDATED_ASSETS if exists else CREATED_ASSETS).append(full_path)
    return sba


def reset_or_create_widget_blueprint(asset_sub, asset_tools, package_path, asset_name):
    full_path = f"{package_path}/{asset_name}"
    if asset_sub.does_asset_exist(full_path):
        asset_sub.delete_asset(full_path)
    factory = unreal.WidgetBlueprintFactory()
    factory.set_editor_property("parent_class", unreal.UserWidget)
    wbp = asset_tools.create_asset(asset_name, package_path, unreal.WidgetBlueprint, factory)
    if not wbp:
        raise RuntimeError(f"Failed to create WidgetBlueprint: {full_path}")
    CREATED_ASSETS.append(full_path)
    return wbp


def add_w(wbp, cls, name, parent_name=""):
    eul = unreal.EditorUtilityLibrary
    p_name = unreal.Name(parent_name) if parent_name else unreal.Name()
    w = eul.add_source_widget(wbp, cls, unreal.Name(name), p_name)
    if not w:
        raise RuntimeError(f"Failed to add widget '{name}' ({cls}) under '{parent_name}' in {wbp.get_name()}")
    return w


def style_text(tb, text, font_size, typeface="Bold", color=None, wrap=False, justify=None):
    if color is None:
        color = rgba(0.11, 0.13, 0.16, 1.0)
    tb.set_editor_property("text", unreal.Text(text))
    tb.set_editor_property("font", make_font(font_size, typeface))
    tb.set_editor_property("color_and_opacity", slate_color(color))
    tb.set_editor_property("auto_wrap_text", bool(wrap))
    if justify is not None:
        tb.set_editor_property("justification", justify)
    tb.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)


def style_border_from_asset(border, brush_asset, padding=(0, 0, 0, 0), h_align=None, v_align=None, tint=None):
    border.set_editor_property("background", brush_asset.get_editor_property("brush"))
    border.set_editor_property("padding", make_margin(*padding))
    border.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    if tint is not None:
        border.set_editor_property("brush_color", tint)
    if h_align is not None:
        border.set_editor_property("horizontal_alignment", h_align)
    if v_align is not None:
        border.set_editor_property("vertical_alignment", v_align)


def set_canvas_slot(widget, anchors, pos=(0.0, 0.0), size=(0.0, 0.0), alignment=(0.0, 0.0), auto_size=True, z=0):
    slot = unreal.CanvasPanelSlot.cast(widget.get_editor_property("slot"))
    slot.set_anchors(anchors)
    slot.set_alignment(unreal.Vector2D(float(alignment[0]), float(alignment[1])))
    slot.set_position(unreal.Vector2D(float(pos[0]), float(pos[1])))
    if not auto_size:
        slot.set_size(unreal.Vector2D(float(size[0]), float(size[1])))
    slot.set_auto_size(bool(auto_size))
    slot.set_z_order(int(z))


def set_box_slot(widget, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_FILL, v_align=unreal.VerticalAlignment.V_ALIGN_CENTER, fill_rule=None):
    raw_slot = widget.get_editor_property("slot")
    for cls in (unreal.HorizontalBoxSlot, unreal.VerticalBoxSlot):
        if isinstance(raw_slot, cls):
            raw_slot.set_padding(make_margin(*padding))
            raw_slot.set_horizontal_alignment(h_align)
            raw_slot.set_vertical_alignment(v_align)
            if fill_rule is not None:
                ss = unreal.SlateChildSize()
                ss.set_editor_property("size_rule", fill_rule)
                ss.set_editor_property("value", 1.0)
                raw_slot.set_size(ss)
            return


def add_editable_var(wbp, name, pin_type, default_val=None, category="Presentation"):
    bel = unreal.BlueprintEditorLibrary
    ok = bel.add_member_variable(wbp, unreal.Name(name), pin_type)
    if ok:
        bel.set_blueprint_variable_instance_editable(wbp, unreal.Name(name), True)
    return ok


def apply_cdo_defaults(wbp, defaults_dict):
    cdo = unreal.get_default_object(wbp.generated_class())
    for k, v in defaults_dict.items():
        if v is not None:
            cdo.set_editor_property(k, v)


# =============================================================================
# 1. Shared Style Assets (/Game/UI/Style)
# =============================================================================

def build_style_assets(asset_sub, asset_tools):
    style_dir = "/Game/UI/Style"
    ensure_dir(asset_sub, "/Game/UI")
    ensure_dir(asset_sub, style_dir)

    col_cream = rgba(0.955, 0.942, 0.910, 0.96)
    col_ivory = rgba(0.980, 0.972, 0.950, 0.92)
    col_dark_outline = rgba(0.135, 0.150, 0.180, 1.0)
    col_inner_outline = rgba(0.760, 0.735, 0.680, 1.0)
    col_sel_bg = rgba(1.0, 0.995, 0.980, 0.98)
    col_slot_bg = rgba(0.935, 0.920, 0.885, 0.96)
    col_slot_outline = rgba(0.350, 0.370, 0.410, 1.0)
    col_keycap_bg = rgba(0.895, 0.875, 0.835, 1.0)
    col_keycap_out = rgba(0.240, 0.260, 0.300, 1.0)
    col_divider = rgba(0.720, 0.695, 0.640, 0.85)
    col_white = rgba(1.0, 1.0, 1.0, 1.0)

    brushes = {
        "PanelOuter": ensure_slate_brush_asset(
            asset_sub, asset_tools, style_dir, "SB_HUD_PanelOuter",
            make_rounded_brush(col_cream, col_dark_outline, outline_width=1.75, radius=7.0),
        ),
        "PanelInner": ensure_slate_brush_asset(
            asset_sub, asset_tools, style_dir, "SB_HUD_PanelInner",
            make_rounded_brush(col_ivory, col_inner_outline, outline_width=1.0, radius=4.5),
        ),
        "SelectorDefault": ensure_slate_brush_asset(
            asset_sub, asset_tools, style_dir, "SB_HUD_SelectorDefault",
            make_rounded_brush(col_slot_bg, col_slot_outline, outline_width=1.5, radius=5.0),
        ),
        "SelectorSelected": ensure_slate_brush_asset(
            asset_sub, asset_tools, style_dir, "SB_HUD_SelectorSelected",
            make_rounded_brush(col_sel_bg, col_dark_outline, outline_width=3.0, radius=5.0),
        ),
        "BadgePill": ensure_slate_brush_asset(
            asset_sub, asset_tools, style_dir, "SB_HUD_BadgePill",
            make_rounded_brush(col_white, col_dark_outline, outline_width=1.0, radius=4.0),
        ),
        "Keycap": ensure_slate_brush_asset(
            asset_sub, asset_tools, style_dir, "SB_HUD_Keycap",
            make_rounded_brush(col_keycap_bg, col_keycap_out, outline_width=1.25, radius=3.5),
        ),
        "Divider": ensure_slate_brush_asset(
            asset_sub, asset_tools, style_dir, "SB_HUD_Divider",
            make_solid_brush(col_divider),
        ),
    }
    return brushes


# =============================================================================
# 2. Child Widget Blueprints (/Game/UI/Widgets/HUD)
# =============================================================================

def add_presentation_vars_common(wbp, extras=None):
    bel = unreal.BlueprintEditorLibrary
    t_float = bel.get_basic_type_by_name("real")
    t_color = bel.get_struct_type(unreal.LinearColor.static_struct())
    t_font = bel.get_struct_type(unreal.SlateFontInfo.static_struct())
    t_brush = bel.get_struct_type(unreal.SlateBrush.static_struct())
    t_margin = bel.get_struct_type(unreal.Margin.static_struct())
    t_tex = bel.get_object_reference_type(unreal.Texture2D.static_class())
    t_sfx = bel.get_object_reference_type(unreal.SoundBase.static_class())
    t_sba = bel.get_object_reference_type(unreal.SlateBrushAsset.static_class())

    add_editable_var(wbp, "HeadingFont", t_font)
    add_editable_var(wbp, "BodyFont", t_font)
    add_editable_var(wbp, "NumericFont", t_font)
    add_editable_var(wbp, "PrimaryTextColor", t_color)
    add_editable_var(wbp, "SecondaryTextColor", t_color)
    add_editable_var(wbp, "PanelOuterBrushAsset", t_sba)
    add_editable_var(wbp, "PanelInnerBrushAsset", t_sba)
    add_editable_var(wbp, "CustomBackgroundTexture", t_tex)
    add_editable_var(wbp, "PanelNineSliceMargin", t_margin)
    add_editable_var(wbp, "PanelOpacity", t_float)
    add_editable_var(wbp, "ContentPadding", t_margin)
    add_editable_var(wbp, "OverridePanelBrush", t_brush)
    add_editable_var(wbp, "UIActionSound", t_sfx)
    if extras:
        for name, ptype in extras:
            add_editable_var(wbp, name, ptype)


def build_group_chip_wbp(asset_sub, asset_tools, brushes):
    pkg = "/Game/UI/Widgets/HUD"
    wbp = reset_or_create_widget_blueprint(asset_sub, asset_tools, pkg, "WBP_GroupStatusChip")

    root = add_w(wbp, unreal.Border, "OuterChipBorder")
    style_border_from_asset(root, brushes["BadgePill"], padding=(6, 3, 6, 3), tint=rgba(0.98, 0.97, 0.94, 0.95))

    hb = add_w(wbp, unreal.HorizontalBox, "HBox_Chip", "OuterChipBorder")
    hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    img_icon = add_w(wbp, unreal.Image, "Img_GroupIcon", "HBox_Chip")
    img_icon.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_box_slot(img_icon, padding=(0, 0, 4, 0))

    txt_sym = add_w(wbp, unreal.TextBlock, "Txt_GroupSymbol", "HBox_Chip")
    style_text(txt_sym, "X", 13, "Bold", rgba(0.11, 0.13, 0.16, 1.0))
    set_box_slot(txt_sym, padding=(0, 0, 5, 0))

    pill = add_w(wbp, unreal.Border, "Border_PropertyPill", "HBox_Chip")
    style_border_from_asset(pill, brushes["BadgePill"], padding=(7, 2, 7, 2), tint=rgba(0.24, 0.49, 0.79, 1.0))
    set_box_slot(pill, padding=(0, 0, 0, 0))

    txt_prop = add_w(wbp, unreal.TextBlock, "Txt_PropertyName", "Border_PropertyPill")
    style_text(txt_prop, "BLUE", 10, "Bold", rgba(1.0, 1.0, 1.0, 1.0))

    bel = unreal.BlueprintEditorLibrary
    t_color = bel.get_struct_type(unreal.LinearColor.static_struct())
    t_tex = bel.get_object_reference_type(unreal.Texture2D.static_class())
    t_float = bel.get_basic_type_by_name("real")
    add_presentation_vars_common(wbp, extras=[
        ("NeutralColor", t_color),
        ("RedColor", t_color),
        ("BlueColor", t_color),
        ("GreenColor", t_color),
        ("GroupIconTexture", t_tex),
        ("PulseAnimationDuration", t_float),
    ])

    bel.compile_blueprint(wbp)
    apply_cdo_defaults(wbp, {
        "HeadingFont": make_font(13, "Bold"),
        "BodyFont": make_font(10, "Bold"),
        "NumericFont": make_font(12, "Bold"),
        "PrimaryTextColor": rgba(0.11, 0.13, 0.16, 1.0),
        "SecondaryTextColor": rgba(1.0, 1.0, 1.0, 1.0),
        "PanelOuterBrushAsset": brushes["BadgePill"],
        "PanelInnerBrushAsset": brushes["BadgePill"],
        "PanelNineSliceMargin": make_margin(0.25, 0.25, 0.25, 0.25),
        "PanelOpacity": 1.0,
        "ContentPadding": make_margin(6, 3, 6, 3),
        "NeutralColor": rgba(0.45, 0.48, 0.53, 1.0),
        "RedColor": rgba(0.80, 0.23, 0.23, 1.0),
        "BlueColor": rgba(0.22, 0.49, 0.80, 1.0),
        "GreenColor": rgba(0.23, 0.62, 0.36, 1.0),
        "PulseAnimationDuration": 0.35,
    })
    asset_sub.save_asset(f"{pkg}/WBP_GroupStatusChip", only_if_is_dirty=False)
    return wbp


def build_property_slot_wbp(asset_sub, asset_tools, brushes):
    pkg = "/Game/UI/Widgets/HUD"
    wbp = reset_or_create_widget_blueprint(asset_sub, asset_tools, pkg, "WBP_PropertySlot")

    sb_size = add_w(wbp, unreal.SizeBox, "SizeBox_Slot")
    sb_size.set_width_override(142.0)
    sb_size.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    outer = add_w(wbp, unreal.Border, "Border_SlotFrame", "SizeBox_Slot")
    style_border_from_asset(outer, brushes["SelectorDefault"], padding=(8, 5, 8, 5))

    vb = add_w(wbp, unreal.VerticalBox, "VBox_Slot", "Border_SlotFrame")
    vb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    hb = add_w(wbp, unreal.HorizontalBox, "HBox_TopLine", "VBox_Slot")
    hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    set_box_slot(hb, padding=(0, 0, 0, 2))

    b_key = add_w(wbp, unreal.Border, "Border_Keycap", "HBox_TopLine")
    style_border_from_asset(b_key, brushes["Keycap"], padding=(5, 1, 5, 1))
    set_box_slot(b_key, padding=(0, 0, 6, 0))

    txt_key = add_w(wbp, unreal.TextBlock, "Txt_Shortcut", "Border_Keycap")
    style_text(txt_key, "1", 11, "Bold", rgba(0.14, 0.16, 0.20, 1.0))

    txt_name = add_w(wbp, unreal.TextBlock, "Txt_ColorName", "HBox_TopLine")
    style_text(txt_name, "RED", 12, "Bold", rgba(0.11, 0.13, 0.16, 1.0))
    set_box_slot(txt_name, padding=(0, 0, 6, 0), fill_rule=unreal.SlateSizeRule.FILL)

    b_swatch = add_w(wbp, unreal.Border, "Border_Swatch", "HBox_TopLine")
    style_border_from_asset(b_swatch, brushes["BadgePill"], padding=(6, 6, 6, 6), tint=rgba(0.80, 0.23, 0.23, 1.0))
    set_box_slot(b_swatch, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_RIGHT)

    img_prop = add_w(wbp, unreal.Image, "Img_PropertyIcon", "Border_Swatch")
    img_prop.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)

    txt_meaning = add_w(wbp, unreal.TextBlock, "Txt_PropertyMeaning", "VBox_Slot")
    style_text(txt_meaning, "DESTRUCTIBLE", 9, "Regular", rgba(0.28, 0.31, 0.36, 1.0))
    set_box_slot(txt_meaning, padding=(0, 0, 0, 0))

    bel = unreal.BlueprintEditorLibrary
    t_sba = bel.get_object_reference_type(unreal.SlateBrushAsset.static_class())
    t_tex = bel.get_object_reference_type(unreal.Texture2D.static_class())
    t_color = bel.get_struct_type(unreal.LinearColor.static_struct())
    t_float = bel.get_basic_type_by_name("real")
    t_sfx = bel.get_object_reference_type(unreal.SoundBase.static_class())
    add_presentation_vars_common(wbp, extras=[
        ("DefaultFrameBrushAsset", t_sba),
        ("SelectedFrameBrushAsset", t_sba),
        ("KeycapBrushAsset", t_sba),
        ("PropertyIconTexture", t_tex),
        ("KeyPromptTexture", t_tex),
        ("PropertyAccentColor", t_color),
        ("SelectionTransitionDuration", t_float),
        ("SelectionConfirmSound", t_sfx),
    ])

    bel.compile_blueprint(wbp)
    apply_cdo_defaults(wbp, {
        "HeadingFont": make_font(12, "Bold"),
        "BodyFont": make_font(9, "Regular"),
        "NumericFont": make_font(11, "Bold"),
        "PrimaryTextColor": rgba(0.11, 0.13, 0.16, 1.0),
        "SecondaryTextColor": rgba(0.28, 0.31, 0.36, 1.0),
        "PanelOuterBrushAsset": brushes["SelectorDefault"],
        "PanelInnerBrushAsset": brushes["SelectorSelected"],
        "PanelNineSliceMargin": make_margin(0.25, 0.25, 0.25, 0.25),
        "PanelOpacity": 1.0,
        "ContentPadding": make_margin(8, 5, 8, 5),
        "DefaultFrameBrushAsset": brushes["SelectorDefault"],
        "SelectedFrameBrushAsset": brushes["SelectorSelected"],
        "KeycapBrushAsset": brushes["Keycap"],
        "PropertyAccentColor": rgba(0.80, 0.23, 0.23, 1.0),
        "SelectionTransitionDuration": 0.15,
    })
    asset_sub.save_asset(f"{pkg}/WBP_PropertySlot", only_if_is_dirty=False)
    return wbp


def build_contextual_prompt_wbp(asset_sub, asset_tools, brushes):
    pkg = "/Game/UI/Widgets/HUD"
    wbp = reset_or_create_widget_blueprint(asset_sub, asset_tools, pkg, "WBP_ContextualPrompt")

    outer = add_w(wbp, unreal.Border, "OuterPromptBorder")
    style_border_from_asset(outer, brushes["PanelOuter"], padding=(3, 3, 3, 3))

    inner = add_w(wbp, unreal.Border, "InnerPromptBorder", "OuterPromptBorder")
    style_border_from_asset(inner, brushes["PanelInner"], padding=(8, 4, 8, 4))

    hb = add_w(wbp, unreal.HorizontalBox, "HBox_Prompt", "InnerPromptBorder")
    hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    b_key = add_w(wbp, unreal.Border, "Border_PromptKey", "HBox_Prompt")
    style_border_from_asset(b_key, brushes["Keycap"], padding=(5, 1, 5, 1))
    set_box_slot(b_key, padding=(0, 0, 6, 0))

    hb_key = add_w(wbp, unreal.HorizontalBox, "HBox_PromptKeyContent", "Border_PromptKey")
    hb_key.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    img_key = add_w(wbp, unreal.Image, "Img_PromptKeyIcon", "HBox_PromptKeyContent")
    img_key.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_box_slot(img_key, padding=(0, 0, 3, 0))

    txt_key = add_w(wbp, unreal.TextBlock, "Txt_PromptKey", "HBox_PromptKeyContent")
    style_text(txt_key, "W", 10, "Bold", rgba(0.11, 0.13, 0.16, 1.0))

    txt_act = add_w(wbp, unreal.TextBlock, "Txt_PromptAction", "HBox_Prompt")
    style_text(txt_act, "Enter Wall Stairs", 11, "Bold", rgba(0.13, 0.15, 0.18, 1.0))

    bel = unreal.BlueprintEditorLibrary
    t_tex = bel.get_object_reference_type(unreal.Texture2D.static_class())
    t_sba = bel.get_object_reference_type(unreal.SlateBrushAsset.static_class())
    add_presentation_vars_common(wbp, extras=[
        ("KeycapBrushAsset", t_sba),
        ("KeyPromptTexture", t_tex),
    ])

    bel.compile_blueprint(wbp)
    apply_cdo_defaults(wbp, {
        "HeadingFont": make_font(11, "Bold"),
        "BodyFont": make_font(10, "Bold"),
        "NumericFont": make_font(10, "Bold"),
        "PrimaryTextColor": rgba(0.13, 0.15, 0.18, 1.0),
        "SecondaryTextColor": rgba(0.30, 0.33, 0.38, 1.0),
        "PanelOuterBrushAsset": brushes["PanelOuter"],
        "PanelInnerBrushAsset": brushes["PanelInner"],
        "PanelNineSliceMargin": make_margin(0.25, 0.25, 0.25, 0.25),
        "PanelOpacity": 1.0,
        "ContentPadding": make_margin(8, 4, 8, 4),
        "KeycapBrushAsset": brushes["Keycap"],
    })
    asset_sub.save_asset(f"{pkg}/WBP_ContextualPrompt", only_if_is_dirty=False)
    return wbp


def build_tutorial_hint_wbp(asset_sub, asset_tools, brushes):
    pkg = "/Game/UI/Widgets/HUD"
    wbp = reset_or_create_widget_blueprint(asset_sub, asset_tools, pkg, "WBP_TutorialHint")

    outer = add_w(wbp, unreal.Border, "OuterTutorialBorder")
    style_border_from_asset(outer, brushes["PanelOuter"], padding=(3, 3, 3, 3))

    inner = add_w(wbp, unreal.Border, "InnerTutorialBorder", "OuterTutorialBorder")
    style_border_from_asset(inner, brushes["PanelInner"], padding=(12, 7, 12, 7))

    hb = add_w(wbp, unreal.HorizontalBox, "HBox_Tutorial", "InnerTutorialBorder")
    hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    img_icon = add_w(wbp, unreal.Image, "Img_TutorialInputIcon", "HBox_Tutorial")
    img_icon.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_box_slot(img_icon, padding=(0, 0, 8, 0))

    txt_msg = add_w(wbp, unreal.TextBlock, "Txt_TutorialMessage", "HBox_Tutorial")
    style_text(txt_msg, "Blocks with the same symbol change together.", 12, "Bold", rgba(0.12, 0.14, 0.18, 1.0), wrap=True)
    set_box_slot(txt_msg, padding=(0, 0, 0, 0))

    bel = unreal.BlueprintEditorLibrary
    t_tex = bel.get_object_reference_type(unreal.Texture2D.static_class())
    t_float = bel.get_basic_type_by_name("real")
    add_presentation_vars_common(wbp, extras=[
        ("TutorialIconTexture", t_tex),
        ("DefaultDisplayDuration", t_float),
    ])

    bel.compile_blueprint(wbp)
    apply_cdo_defaults(wbp, {
        "HeadingFont": make_font(12, "Bold"),
        "BodyFont": make_font(11, "Regular"),
        "NumericFont": make_font(12, "Bold"),
        "PrimaryTextColor": rgba(0.12, 0.14, 0.18, 1.0),
        "SecondaryTextColor": rgba(0.30, 0.33, 0.38, 1.0),
        "PanelOuterBrushAsset": brushes["PanelOuter"],
        "PanelInnerBrushAsset": brushes["PanelInner"],
        "PanelNineSliceMargin": make_margin(0.25, 0.25, 0.25, 0.25),
        "PanelOpacity": 1.0,
        "ContentPadding": make_margin(12, 7, 12, 7),
        "DefaultDisplayDuration": 6.0,
    })
    asset_sub.save_asset(f"{pkg}/WBP_TutorialHint", only_if_is_dirty=False)
    return wbp


# =============================================================================
# 3. Main WBP_GameHUD (/Game/UI/Widgets/HUD/WBP_GameHUD)
# =============================================================================

def build_game_hud_wbp(asset_sub, asset_tools, brushes, chip_wbp, slot_wbp, prompt_wbp, tut_wbp):
    pkg = "/Game/UI/Widgets/HUD"
    wbp = reset_or_create_widget_blueprint(asset_sub, asset_tools, pkg, "WBP_GameHUD")

    ink_dark = rgba(0.11, 0.13, 0.16, 1.0)
    ink_muted = rgba(0.32, 0.35, 0.40, 1.0)
    col_red = rgba(0.80, 0.23, 0.23, 1.0)
    col_blue = rgba(0.22, 0.49, 0.80, 1.0)
    col_green = rgba(0.23, 0.62, 0.36, 1.0)
    col_grey = rgba(0.45, 0.48, 0.53, 1.0)

    root = add_w(wbp, unreal.CanvasPanel, "RootCanvas")
    root.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    # -------------------------------------------------------------------------
    # A. Top-Left: Compact Room Info + Linked Groups Panel (slightly compact per UI.2)
    # -------------------------------------------------------------------------
    tl_size = add_w(wbp, unreal.SizeBox, "SizeBox_TopLeftRoom", "RootCanvas")
    tl_size.set_max_desired_width(440.0)
    tl_size.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    set_canvas_slot(tl_size, make_anchors(0.0, 0.0), pos=(22.0, 18.0), alignment=(0.0, 0.0), auto_size=True, z=10)

    tl_outer = add_w(wbp, unreal.Border, "Border_RoomInfoOuter", "SizeBox_TopLeftRoom")
    style_border_from_asset(tl_outer, brushes["PanelOuter"], padding=(3, 3, 3, 3))

    tl_inner = add_w(wbp, unreal.Border, "Border_RoomInfoInner", "Border_RoomInfoOuter")
    style_border_from_asset(tl_inner, brushes["PanelInner"], padding=(10, 6, 10, 6))

    tl_vb = add_w(wbp, unreal.VerticalBox, "VBox_RoomInfo", "Border_RoomInfoInner")
    tl_vb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    hdr_hb = add_w(wbp, unreal.HorizontalBox, "HBox_RoomTitle", "VBox_RoomInfo")
    hdr_hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    set_box_slot(hdr_hb, padding=(0, 0, 0, 2))

    txt_room_num = add_w(wbp, unreal.TextBlock, "Txt_RoomNumber", "HBox_RoomTitle")
    style_text(txt_room_num, "ROOM 01 / 07", 17, "Bold", ink_dark)
    set_box_slot(txt_room_num, padding=(0, 0, 10, 0))

    txt_room_name = add_w(wbp, unreal.TextBlock, "Txt_RoomName", "HBox_RoomTitle")
    style_text(txt_room_name, "FIRST CONTACT", 12, "Bold", ink_muted, wrap=True)
    set_box_slot(txt_room_name, padding=(0, 1, 0, 0), fill_rule=unreal.SlateSizeRule.FILL)

    txt_obj = add_w(wbp, unreal.TextBlock, "Txt_RoomObjective", "VBox_RoomInfo")
    style_text(txt_obj, "Objective: Restore the bridge and reach the exit.", 11, "Regular", ink_muted, wrap=True)
    set_box_slot(txt_obj, padding=(0, 0, 0, 6))

    div_img = add_w(wbp, unreal.Border, "Border_RoomDivider", "VBox_RoomInfo")
    style_border_from_asset(div_img, brushes["Divider"], padding=(0, 1, 0, 0))
    set_box_slot(div_img, padding=(0, 0, 0, 6))

    grp_hb = add_w(wbp, unreal.HorizontalBox, "HBox_GroupIndicators", "VBox_RoomInfo")
    grp_hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    set_box_slot(grp_hb, padding=(0, 0, 0, 0))

    chip_cls = chip_wbp.generated_class()
    c_x = add_w(wbp, chip_cls, "Chip_GroupX", "HBox_GroupIndicators")
    set_box_slot(c_x, padding=(0, 0, 6, 0))
    c_t = add_w(wbp, chip_cls, "Chip_GroupTriangle", "HBox_GroupIndicators")
    set_box_slot(c_t, padding=(0, 0, 6, 0))
    c_o = add_w(wbp, chip_cls, "Chip_GroupCircle", "HBox_GroupIndicators")
    set_box_slot(c_o, padding=(0, 0, 0, 0))

    # -------------------------------------------------------------------------
    # B. Top-Right: Resource Panel (prominent remaining count, secondary spent)
    # -------------------------------------------------------------------------
    tr_outer = add_w(wbp, unreal.Border, "Border_ResourceOuter", "RootCanvas")
    style_border_from_asset(tr_outer, brushes["PanelOuter"], padding=(3, 3, 3, 3))
    set_canvas_slot(tr_outer, make_anchors(1.0, 0.0), pos=(-22.0, 18.0), alignment=(1.0, 0.0), auto_size=True, z=10)

    tr_inner = add_w(wbp, unreal.Border, "Border_ResourceInner", "Border_ResourceOuter")
    style_border_from_asset(tr_inner, brushes["PanelInner"], padding=(12, 7, 12, 7))

    tr_vb = add_w(wbp, unreal.VerticalBox, "VBox_Resource", "Border_ResourceInner")
    tr_vb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    pts_hb = add_w(wbp, unreal.HorizontalBox, "HBox_PointsRemaining", "VBox_Resource")
    pts_hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    set_box_slot(pts_hb, padding=(0, 0, 0, 1), h_align=unreal.HorizontalAlignment.H_ALIGN_RIGHT)

    txt_pts_val = add_w(wbp, unreal.TextBlock, "Txt_PointsRemainingValue", "HBox_PointsRemaining")
    style_text(txt_pts_val, "10", 26, "Bold", ink_dark)
    set_box_slot(txt_pts_val, padding=(0, 0, 7, 0), v_align=unreal.VerticalAlignment.V_ALIGN_CENTER)

    txt_pts_lbl = add_w(wbp, unreal.TextBlock, "Txt_PointsRemainingLabel", "HBox_PointsRemaining")
    style_text(txt_pts_lbl, "POINTS\nREMAINING", 10, "Bold", ink_muted)
    set_box_slot(txt_pts_lbl, padding=(0, 0, 0, 0), v_align=unreal.VerticalAlignment.V_ALIGN_CENTER)

    spent_hb = add_w(wbp, unreal.HorizontalBox, "HBox_PointsSpent", "VBox_Resource")
    spent_hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    set_box_slot(spent_hb, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_RIGHT)

    txt_delta = add_w(wbp, unreal.TextBlock, "Txt_PointDelta", "HBox_PointsSpent")
    style_text(txt_delta, "-1", 11, "Bold", col_red)
    txt_delta.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_box_slot(txt_delta, padding=(0, 0, 8, 0))

    txt_spent = add_w(wbp, unreal.TextBlock, "Txt_PointsSpentRoom", "HBox_PointsSpent")
    style_text(txt_spent, "00 SPENT THIS ROOM", 10, "Bold", ink_muted)
    set_box_slot(txt_spent, padding=(0, 0, 0, 0))

    # -------------------------------------------------------------------------
    # C. Top-Center: Reusable Tutorial Layer (Collapsed unless requested)
    # -------------------------------------------------------------------------
    tut_w = add_w(wbp, tut_wbp.generated_class(), "Banner_TutorialHint", "RootCanvas")
    tut_w.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_canvas_slot(tut_w, make_anchors(0.5, 0.0), pos=(0.0, 18.0), alignment=(0.5, 0.0), auto_size=True, z=15)

    # -------------------------------------------------------------------------
    # D. Bottom-Center Stack: Feedback + Preview + Overview Bar + Property Selector
    # -------------------------------------------------------------------------
    bc_vb = add_w(wbp, unreal.VerticalBox, "VBox_BottomCenterStack", "RootCanvas")
    bc_vb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    set_canvas_slot(bc_vb, make_anchors(0.5, 1.0), pos=(0.0, -16.0), alignment=(0.5, 1.0), auto_size=True, z=12)

    # D.1 Transient Feedback Toast (Collapsed unless showing confirmation/rejection)
    fb_outer = add_w(wbp, unreal.Border, "Border_FeedbackOuter", "VBox_BottomCenterStack")
    style_border_from_asset(fb_outer, brushes["PanelOuter"], padding=(3, 3, 3, 3))
    fb_outer.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_box_slot(fb_outer, padding=(0, 0, 0, 6), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    fb_inner = add_w(wbp, unreal.Border, "Border_FeedbackInner", "Border_FeedbackOuter")
    style_border_from_asset(fb_inner, brushes["PanelInner"], padding=(10, 4, 10, 4))

    txt_fb = add_w(wbp, unreal.TextBlock, "Txt_FeedbackBanner", "Border_FeedbackInner")
    style_text(txt_fb, "GROUP X -> RED  |  2 blocks changed.", 11, "Bold", ink_dark)

    # D.2 Compact Manipulation Preview Panel (Collapsed when no target/locked)
    pv_outer = add_w(wbp, unreal.Border, "Border_PreviewOuter", "VBox_BottomCenterStack")
    style_border_from_asset(pv_outer, brushes["PanelOuter"], padding=(3, 3, 3, 3))
    pv_outer.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_box_slot(pv_outer, padding=(0, 0, 0, 6), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    pv_inner = add_w(wbp, unreal.Border, "Border_PreviewInner", "Border_PreviewOuter")
    style_border_from_asset(pv_inner, brushes["PanelInner"], padding=(12, 5, 12, 5))

    pv_vb = add_w(wbp, unreal.VerticalBox, "VBox_Preview", "Border_PreviewInner")
    pv_vb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    pv_row1 = add_w(wbp, unreal.HorizontalBox, "HBox_PreviewHeader", "VBox_Preview")
    pv_row1.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)
    set_box_slot(pv_row1, padding=(0, 0, 0, 1), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    txt_pv_grp = add_w(wbp, unreal.TextBlock, "Txt_PreviewTarget", "HBox_PreviewHeader")
    style_text(txt_pv_grp, "TARGET: GROUP X", 11, "Bold", ink_dark)
    set_box_slot(txt_pv_grp, padding=(0, 0, 10, 0))

    txt_pv_tr = add_w(wbp, unreal.TextBlock, "Txt_PreviewTransition", "HBox_PreviewHeader")
    style_text(txt_pv_tr, "BLUE -> RED", 11, "Bold", col_red)
    set_box_slot(txt_pv_tr, padding=(0, 0, 0, 0))

    txt_pv_det = add_w(wbp, unreal.TextBlock, "Txt_PreviewDetails", "VBox_Preview")
    style_text(txt_pv_det, "2 BLOCKS AFFECTED  |  COST: 1 PT  |  [LMB] Confirm", 10, "Regular", ink_muted, justify=unreal.TextJustify.CENTER)
    set_box_slot(txt_pv_det, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    # D.3 Overview Instruction Bar (Collapsed unless in Room Overview Mode)
    ov_outer = add_w(wbp, unreal.Border, "Border_OverviewOuter", "VBox_BottomCenterStack")
    style_border_from_asset(ov_outer, brushes["PanelOuter"], padding=(3, 3, 3, 3))
    ov_outer.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_box_slot(ov_outer, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    ov_inner = add_w(wbp, unreal.Border, "Border_OverviewInner", "Border_OverviewOuter")
    style_border_from_asset(ov_inner, brushes["PanelInner"], padding=(16, 7, 16, 7))

    txt_ov = add_w(wbp, unreal.TextBlock, "Txt_OverviewInstructions", "Border_OverviewInner")
    style_text(txt_ov, "ROOM OVERVIEW  —  Scroll to pan.   |   [TAB] Return to gameplay.", 12, "Bold", ink_dark)

    # D.4 Compact Bottom Property Selector Strip (reduced height & padding per UI.2)
    sel_outer = add_w(wbp, unreal.Border, "Border_SelectorOuter", "VBox_BottomCenterStack")
    style_border_from_asset(sel_outer, brushes["PanelOuter"], padding=(3, 3, 3, 3))
    set_box_slot(sel_outer, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    sel_inner = add_w(wbp, unreal.Border, "Border_SelectorInner", "Border_SelectorOuter")
    style_border_from_asset(sel_inner, brushes["PanelInner"], padding=(6, 4, 6, 4))

    sel_hb = add_w(wbp, unreal.HorizontalBox, "HBox_PropertySlots", "Border_SelectorInner")
    sel_hb.set_editor_property("visibility", unreal.SlateVisibility.SELF_HIT_TEST_INVISIBLE)

    slot_cls = slot_wbp.generated_class()
    s_red = add_w(wbp, slot_cls, "Slot_Red", "HBox_PropertySlots")
    set_box_slot(s_red, padding=(0, 0, 6, 0))
    s_blue = add_w(wbp, slot_cls, "Slot_Blue", "HBox_PropertySlots")
    set_box_slot(s_blue, padding=(0, 0, 6, 0))
    s_green = add_w(wbp, slot_cls, "Slot_Green", "HBox_PropertySlots")
    set_box_slot(s_green, padding=(0, 0, 0, 0))

    # -------------------------------------------------------------------------
    # E. Bottom-Right: Compact Persistent Utility Shortcuts (NO Debug M)
    # -------------------------------------------------------------------------
    br_outer = add_w(wbp, unreal.Border, "Border_ShortcutsOuter", "RootCanvas")
    style_border_from_asset(br_outer, brushes["PanelOuter"], padding=(2, 2, 2, 2))
    set_canvas_slot(br_outer, make_anchors(1.0, 1.0), pos=(-22.0, -16.0), alignment=(1.0, 1.0), auto_size=True, z=10)

    br_inner = add_w(wbp, unreal.Border, "Border_ShortcutsInner", "Border_ShortcutsOuter")
    style_border_from_asset(br_inner, brushes["PanelInner"], padding=(9, 4, 9, 4))

    txt_short = add_w(wbp, unreal.TextBlock, "Txt_UtilityShortcuts", "Border_ShortcutsInner")
    style_text(txt_short, "[TAB] Overview   [R] Retry   [ESC] Pause", 9, "Bold", ink_muted)

    # -------------------------------------------------------------------------
    # F. World-Space Contextual Interaction Prompt (Projected Overlay, Collapsed by default)
    # -------------------------------------------------------------------------
    prompt_w = add_w(wbp, prompt_wbp.generated_class(), "Prompt_WorldContextual", "RootCanvas")
    prompt_w.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_canvas_slot(prompt_w, make_anchors(0.0, 0.0), pos=(960.0, 540.0), alignment=(0.5, 1.0), auto_size=True, z=20)

    # -------------------------------------------------------------------------
    # Expose Configurable Presentation Variables on WBP_GameHUD
    # -------------------------------------------------------------------------
    bel = unreal.BlueprintEditorLibrary
    t_color = bel.get_struct_type(unreal.LinearColor.static_struct())
    t_float = bel.get_basic_type_by_name("real")
    t_sba = bel.get_object_reference_type(unreal.SlateBrushAsset.static_class())
    t_tex = bel.get_object_reference_type(unreal.Texture2D.static_class())
    t_str = bel.get_basic_type_by_name("string")
    t_int = bel.get_basic_type_by_name("int")
    t_sfx = bel.get_object_reference_type(unreal.SoundBase.static_class())

    add_presentation_vars_common(wbp, extras=[
        ("SelectorDefaultBrushAsset", t_sba),
        ("SelectorSelectedBrushAsset", t_sba),
        ("BadgePillBrushAsset", t_sba),
        ("KeycapBrushAsset", t_sba),
        ("DividerBrushAsset", t_sba),
        ("NeutralColor", t_color),
        ("RedColor", t_color),
        ("BlueColor", t_color),
        ("GreenColor", t_color),
        ("WarningColor", t_color),
        ("ConfirmationColor", t_color),
        ("GroupIcon_X", t_tex),
        ("GroupIcon_Triangle", t_tex),
        ("GroupIcon_Circle", t_tex),
        ("PropertyIcon_Neutral", t_tex),
        ("PropertyIcon_Red", t_tex),
        ("PropertyIcon_Blue", t_tex),
        ("PropertyIcon_Green", t_tex),
        ("KeyPrompt_Tab", t_tex),
        ("KeyPrompt_R", t_tex),
        ("KeyPrompt_Esc", t_tex),
        ("KeyPrompt_E", t_tex),
        ("KeyPrompt_W", t_tex),
        ("KeyPrompt_S", t_tex),
        ("KeyPrompt_LMB", t_tex),
        ("FeedbackAnimationDuration", t_float),
        ("GroupPulseDuration", t_float),
        ("PointDeductionDuration", t_float),
        ("SFX_SelectProperty", t_sfx),
        ("SFX_ConfirmManipulation", t_sfx),
        ("SFX_ActionRejected", t_sfx),
        ("SFX_InteractPrompt", t_sfx),
        # Isolated Preview / Fallback Metadata (overridden cleanly once Sprint 1C exposes room metadata)
        ("PreviewFallbackTotalRooms", t_int),
        ("PreviewFallbackRoomName", t_str),
        ("PreviewFallbackRoomObjective", t_str),
    ])

    bel.compile_blueprint(wbp)
    apply_cdo_defaults(wbp, {
        "HeadingFont": make_font(17, "Bold"),
        "BodyFont": make_font(11, "Regular"),
        "NumericFont": make_font(25, "Bold"),
        "PrimaryTextColor": ink_dark,
        "SecondaryTextColor": ink_muted,
        "PanelOuterBrushAsset": brushes["PanelOuter"],
        "PanelInnerBrushAsset": brushes["PanelInner"],
        "PanelNineSliceMargin": make_margin(0.25, 0.25, 0.25, 0.25),
        "PanelOpacity": 1.0,
        "ContentPadding": make_margin(11, 8, 11, 8),
        "SelectorDefaultBrushAsset": brushes["SelectorDefault"],
        "SelectorSelectedBrushAsset": brushes["SelectorSelected"],
        "BadgePillBrushAsset": brushes["BadgePill"],
        "KeycapBrushAsset": brushes["Keycap"],
        "DividerBrushAsset": brushes["Divider"],
        "NeutralColor": col_grey,
        "RedColor": col_red,
        "BlueColor": col_blue,
        "GreenColor": col_green,
        "WarningColor": rgba(0.84, 0.28, 0.22, 1.0),
        "ConfirmationColor": rgba(0.18, 0.56, 0.34, 1.0),
        "FeedbackAnimationDuration": 2.25,
        "GroupPulseDuration": 0.35,
        "PointDeductionDuration": 1.25,
        "PreviewFallbackTotalRooms": 1,
        "PreviewFallbackRoomName": "CHAMBER PROTOTYPE",
        "PreviewFallbackRoomObjective": "Navigate the chamber and reach the upper exit.",
    })
    asset_sub.save_asset(f"{pkg}/WBP_GameHUD", only_if_is_dirty=False)
    return wbp


def main():
    asset_sub, asset_tools = get_tools()
    ensure_dir(asset_sub, "/Game/UI/Widgets")
    ensure_dir(asset_sub, "/Game/UI/Widgets/HUD")

    brushes = build_style_assets(asset_sub, asset_tools)
    chip_wbp = build_group_chip_wbp(asset_sub, asset_tools, brushes)
    slot_wbp = build_property_slot_wbp(asset_sub, asset_tools, brushes)
    prompt_wbp = build_contextual_prompt_wbp(asset_sub, asset_tools, brushes)
    tut_wbp = build_tutorial_hint_wbp(asset_sub, asset_tools, brushes)
    hud_wbp = build_game_hud_wbp(asset_sub, asset_tools, brushes, chip_wbp, slot_wbp, prompt_wbp, tut_wbp)

    unreal.log(f"[UI_V1_DONE] Created: {len(CREATED_ASSETS)} | Updated: {len(UPDATED_ASSETS)} | RootHUD={hud_wbp.get_path_name()}")


if __name__ == "__main__":
    main()
