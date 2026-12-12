"""
UI.2B Reparenting, Modal Upgrade, and Runtime Controller Assignment (UE 5.7.4 Editor Python).

Preserves existing UI.2 Widget Blueprints under /Game/UI/Widgets/HUD/ by:
1. Capturing existing InstanceEditable presentation defaults before reparenting.
2. Clearing shadowed BP variables cleanly so native UPROPERTYs on UJam* base classes take ownership.
3. Reparenting WBP_GroupStatusChip, WBP_PropertySlot, WBP_ContextualPrompt, WBP_TutorialHint, and WBP_GameHUD
   to their native C++ base classes under Source/JamStarter/Public/UI/.
4. Adding the provisional modal overlay (Pause/Fail/Complete/CampaignComplete) to WBP_GameHUD.
5. Restoring all preserved presentation defaults onto the reparented CDOs and compiling cleanly.
6. Assigning WBP_GameHUD to BP_JamPuzzlePlayerController::GameplayHUDWidgetClass (only property touched).
"""

import unreal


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


def snapshot_cdo_props(wbp, prop_names):
    cdo = unreal.get_default_object(wbp.generated_class())
    saved = {}
    for name in prop_names:
        try:
            saved[name] = cdo.get_editor_property(name)
        except Exception:
            pass
    return saved


def restore_cdo_props(wbp, saved):
    cdo = unreal.get_default_object(wbp.generated_class())
    for name, val in saved.items():
        if val is not None:
            try:
                cdo.set_editor_property(name, val)
            except Exception as e:
                unreal.log_warning(f"[UI2B] Could not restore {wbp.get_name()}.{name}: {e}")


def reparent_preserve(asset_sub, asset_path, native_cls, prop_names):
    bel = unreal.BlueprintEditorLibrary
    wbp = asset_sub.load_asset(asset_path)
    if not wbp:
        raise RuntimeError(f"Missing WidgetBlueprint: {asset_path}")

    saved = snapshot_cdo_props(wbp, prop_names)
    removed_count = bel.remove_unused_variables(wbp)
    bel.reparent_blueprint(wbp, native_cls)
    bel.compile_blueprint(wbp)
    restore_cdo_props(wbp, saved)
    bel.compile_blueprint(wbp)
    asset_sub.save_asset(asset_path, only_if_is_dirty=False)
    unreal.log(f"[UI2B_REPARENT] {asset_path} -> {native_cls.__name__} (migrated {len(saved)} props, cleared {removed_count} shadowed BP vars)")
    return wbp


def add_w(wbp, cls, name, parent_name):
    eul = unreal.EditorUtilityLibrary
    existing = eul.find_source_widget_by_name(wbp, unreal.Name(name))
    if existing:
        return existing
    w = eul.add_source_widget(wbp, cls, unreal.Name(name), unreal.Name(parent_name))
    if not w:
        raise RuntimeError(f"Failed adding {name} under {parent_name}")
    return w


def style_modal_button(wbp, btn_name, txt_name, label, parent_vb_name, keycap_brush):
    btn = add_w(wbp, unreal.Button, btn_name, parent_vb_name)
    btn.set_editor_property("background_color", rgba(0.91, 0.89, 0.84, 1.0))

    vslot = unreal.VerticalBoxSlot.cast(btn.get_editor_property("slot"))
    vslot.set_padding(make_margin(0, 4, 0, 0))
    vslot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)

    txt = add_w(wbp, unreal.TextBlock, txt_name, btn_name)
    txt.set_editor_property("text", unreal.Text(label))
    txt.set_editor_property("font", make_font(12, "Bold"))
    txt.set_editor_property("color_and_opacity", slate_color(rgba(0.11, 0.13, 0.16, 1.0)))
    txt.set_editor_property("justification", unreal.TextJustify.CENTER)
    txt.set_editor_property("visibility", unreal.SlateVisibility.HIT_TEST_INVISIBLE)
    return btn


def ensure_modal_overlay_in_hud(asset_sub, hud_wbp):
    eul = unreal.EditorUtilityLibrary
    if eul.find_source_widget_by_name(hud_wbp, unreal.Name("Border_ModalBackdrop")):
        unreal.log("[UI2B_MODAL] Border_ModalBackdrop already present in WBP_GameHUD")
        return

    panel_outer = asset_sub.load_asset("/Game/UI/Style/SB_HUD_PanelOuter")
    panel_inner = asset_sub.load_asset("/Game/UI/Style/SB_HUD_PanelInner")
    keycap = asset_sub.load_asset("/Game/UI/Style/SB_HUD_Keycap")

    backdrop = add_w(hud_wbp, unreal.Border, "Border_ModalBackdrop", "RootCanvas")
    backdrop_brush = unreal.SlateBrush()
    backdrop_brush.set_editor_property("draw_as", unreal.SlateBrushDrawType.BOX)
    backdrop_brush.set_editor_property("tint_color", slate_color(rgba(0.04, 0.05, 0.08, 0.65)))
    backdrop.set_editor_property("background", backdrop_brush)
    backdrop.set_editor_property("horizontal_alignment", unreal.HorizontalAlignment.H_ALIGN_CENTER)
    backdrop.set_editor_property("vertical_alignment", unreal.VerticalAlignment.V_ALIGN_CENTER)
    backdrop.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)

    cslot = unreal.CanvasPanelSlot.cast(backdrop.get_editor_property("slot"))
    cslot.set_anchors(make_anchors(0.0, 0.0, 1.0, 1.0))
    cslot.set_offsets(make_margin(0, 0, 0, 0))
    cslot.set_z_order(50)

    m_outer = add_w(hud_wbp, unreal.Border, "Border_ModalOuter", "Border_ModalBackdrop")
    m_outer.set_editor_property("background", panel_outer.get_editor_property("brush"))
    m_outer.set_editor_property("padding", make_margin(4, 4, 4, 4))

    m_inner = add_w(hud_wbp, unreal.Border, "Border_ModalInner", "Border_ModalOuter")
    m_inner.set_editor_property("background", panel_inner.get_editor_property("brush"))
    m_inner.set_editor_property("padding", make_margin(24, 18, 24, 18))

    sbox = add_w(hud_wbp, unreal.SizeBox, "SizeBox_Modal", "Border_ModalInner")
    sbox.set_min_desired_width(380.0)

    vb = add_w(hud_wbp, unreal.VerticalBox, "VBox_Modal", "SizeBox_Modal")

    t_title = add_w(hud_wbp, unreal.TextBlock, "Txt_ModalTitle", "VBox_Modal")
    t_title.set_editor_property("text", unreal.Text("PAUSED"))
    t_title.set_editor_property("font", make_font(20, "Bold"))
    t_title.set_editor_property("color_and_opacity", slate_color(rgba(0.11, 0.13, 0.16, 1.0)))
    t_title.set_editor_property("justification", unreal.TextJustify.CENTER)
    unreal.VerticalBoxSlot.cast(t_title.get_editor_property("slot")).set_padding(make_margin(0, 0, 0, 6))

    t_sub = add_w(hud_wbp, unreal.TextBlock, "Txt_ModalSubtitle", "VBox_Modal")
    t_sub.set_editor_property("text", unreal.Text("Room 01 / 02"))
    t_sub.set_editor_property("font", make_font(12, "Regular"))
    t_sub.set_editor_property("color_and_opacity", slate_color(rgba(0.30, 0.33, 0.38, 1.0)))
    t_sub.set_editor_property("auto_wrap_text", True)
    t_sub.set_editor_property("justification", unreal.TextJustify.CENTER)
    unreal.VerticalBoxSlot.cast(t_sub.get_editor_property("slot")).set_padding(make_margin(0, 0, 0, 14))

    style_modal_button(hud_wbp, "Btn_ModalResume", "Txt_ModalResume", "Resume (Esc)", "VBox_Modal", keycap)
    style_modal_button(hud_wbp, "Btn_ModalContinue", "Txt_ModalContinue", "Continue to Next Chamber", "VBox_Modal", keycap)
    style_modal_button(hud_wbp, "Btn_ModalRetry", "Txt_ModalRetry", "Retry Room (R)", "VBox_Modal", keycap)
    style_modal_button(hud_wbp, "Btn_ModalReplay", "Txt_ModalReplay", "Play Again (New Run)", "VBox_Modal", keycap)
    style_modal_button(hud_wbp, "Btn_ModalMainMenu", "Txt_ModalMainMenu", "Return to Main Menu", "VBox_Modal", keycap)

    bel = unreal.BlueprintEditorLibrary
    bel.compile_blueprint(hud_wbp)
    asset_sub.save_asset("/Game/UI/Widgets/HUD/WBP_GameHUD", only_if_is_dirty=False)
    unreal.log("[UI2B_MODAL] Added provisional modal overlay inside WBP_GameHUD")


def fix_room_title_responsive_wrap(asset_sub, hud_wbp):
    eul = unreal.EditorUtilityLibrary
    size_box = eul.find_source_widget_by_name(hud_wbp, unreal.Name("SizeBox_TopLeftRoom"))
    txt_name = eul.find_source_widget_by_name(hud_wbp, unreal.Name("Txt_RoomName"))
    if size_box:
        size_box.set_max_desired_width(440.0)
    if txt_name:
        txt_name.set_editor_property("auto_wrap_text", True)
        hslot = unreal.HorizontalBoxSlot.cast(txt_name.get_editor_property("slot"))
        if hslot:
            ss = unreal.SlateChildSize()
            ss.set_editor_property("size_rule", unreal.SlateSizeRule.FILL)
            ss.set_editor_property("value", 1.0)
            hslot.set_size(ss)
            hslot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
    unreal.BlueprintEditorLibrary.compile_blueprint(hud_wbp)
    asset_sub.save_asset("/Game/UI/Widgets/HUD/WBP_GameHUD", only_if_is_dirty=False)
    unreal.log("[UI2B_WRAP] Applied responsive wrapping to SizeBox_TopLeftRoom / Txt_RoomName in WBP_GameHUD")


def main():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    bel = unreal.BlueprintEditorLibrary

    common_props = [
        "HeadingFont", "BodyFont", "NumericFont",
        "PrimaryTextColor", "SecondaryTextColor",
        "PanelOuterBrushAsset", "PanelInnerBrushAsset",
        "CustomBackgroundTexture", "PanelNineSliceMargin",
        "PanelOpacity", "ContentPadding", "OverridePanelBrush", "UIActionSound",
    ]

    reparent_preserve(
        asset_sub, "/Game/UI/Widgets/HUD/WBP_GroupStatusChip", unreal.JamGroupStatusWidget,
        common_props + ["NeutralColor", "RedColor", "BlueColor", "GreenColor", "GroupIconTexture", "PulseAnimationDuration"],
    )
    reparent_preserve(
        asset_sub, "/Game/UI/Widgets/HUD/WBP_PropertySlot", unreal.JamPropertySlotWidget,
        common_props + [
            "DefaultFrameBrushAsset", "SelectedFrameBrushAsset", "KeycapBrushAsset",
            "PropertyIconTexture", "KeyPromptTexture", "PropertyAccentColor",
            "SelectionTransitionDuration", "SelectionConfirmSound",
        ],
    )
    reparent_preserve(
        asset_sub, "/Game/UI/Widgets/HUD/WBP_ContextualPrompt", unreal.JamContextualPromptWidget,
        common_props + ["KeycapBrushAsset", "KeyPromptTexture"],
    )
    reparent_preserve(
        asset_sub, "/Game/UI/Widgets/HUD/WBP_TutorialHint", unreal.JamTutorialHintWidget,
        common_props + ["TutorialIconTexture", "DefaultDisplayDuration"],
    )

    hud_wbp = reparent_preserve(
        asset_sub, "/Game/UI/Widgets/HUD/WBP_GameHUD", unreal.JamGameHUDWidget,
        common_props + [
            "SelectorDefaultBrushAsset", "SelectorSelectedBrushAsset",
            "BadgePillBrushAsset", "KeycapBrushAsset", "DividerBrushAsset",
            "NeutralColor", "RedColor", "BlueColor", "GreenColor", "WarningColor", "ConfirmationColor",
            "GroupIcon_X", "GroupIcon_Triangle", "GroupIcon_Circle",
            "PropertyIcon_Neutral", "PropertyIcon_Red", "PropertyIcon_Blue", "PropertyIcon_Green",
            "KeyPrompt_Tab", "KeyPrompt_R", "KeyPrompt_Esc", "KeyPrompt_E", "KeyPrompt_W", "KeyPrompt_S", "KeyPrompt_LMB",
            "FeedbackAnimationDuration", "GroupPulseDuration", "PointDeductionDuration",
            "SFX_SelectProperty", "SFX_ConfirmManipulation", "SFX_ActionRejected", "SFX_InteractPrompt",
            "PreviewFallbackTotalRooms", "PreviewFallbackRoomName", "PreviewFallbackRoomObjective",
        ],
    )
    ensure_modal_overlay_in_hud(asset_sub, hud_wbp)
    fix_room_title_responsive_wrap(asset_sub, hud_wbp)

    # Assign WBP_GameHUD to BP_JamPuzzlePlayerController::GameplayHUDWidgetClass ONLY
    pc_bp_path = "/Game/Core/Blueprints/BP_JamPuzzlePlayerController"
    pc_bp = asset_sub.load_asset(pc_bp_path)
    if not pc_bp:
        raise RuntimeError(f"Missing {pc_bp_path}")
    pc_cdo = unreal.get_default_object(pc_bp.generated_class())
    pc_cdo.set_editor_property("gameplay_hud_widget_class", hud_wbp.generated_class())
    bel.compile_blueprint(pc_bp)
    asset_sub.save_asset(pc_bp_path, only_if_is_dirty=False)
    unreal.log(f"[UI2B_PC_ASSIGNED] Set {pc_bp_path}.GameplayHUDWidgetClass = {hud_wbp.generated_class().get_name()}")


if __name__ == "__main__":
    main()
