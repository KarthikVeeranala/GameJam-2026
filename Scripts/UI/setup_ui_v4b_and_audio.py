"""
UI.4B + UI.5A Widget Blueprint & Asset Integration Script (UE 5.7.4 Editor Python).

Idempotently:
1. Creates /Game/UI/Widgets/HUD/WBP_TutorialModal (UJamTutorialModalWidget).
2. Creates /Game/UI/Widgets/Menus/WBP_TutorialLibrary (UJamTutorialLibraryWidget).
3. Extends /Game/UI/Widgets/HUD/WBP_PropertySlot with Img_LockIcon + Txt_LockTag.
4. Updates /Game/UI/Widgets/Menus/WBP_PauseMenu with Btn_Tutorials + TutorialLibraryHost.
5. Extends /Game/UI/Widgets/HUD/WBP_GameHUD with Border_TimedPlatesOuter/Inner + TutorialModalWidget.
6. Wires verified Developer 2 icons, key prompts, and CC0 UI audio assets across WBP CDOs
   (preserving missing SFX cleanly as None and keeping all visual polish deferred to UI.5B).
"""

import os
import sys
import unreal

sys.path.insert(0, os.path.dirname(__file__))
import setup_ui_v3_menus as v3


def load_tex(path):
    tex = unreal.EditorAssetLibrary.load_asset(path)
    if not tex:
        unreal.log_warning(f"[UI4B] Optional texture not found: {path}")
    return tex


def load_sfx(path):
    sfx = unreal.EditorAssetLibrary.load_asset(path)
    if not sfx:
        unreal.log_warning(f"[UI5A] Optional SFX not found: {path}")
    return sfx


def load_styles(asset_sub):
    return {
        "PanelOuter": asset_sub.load_asset("/Game/UI/Style/SB_HUD_PanelOuter"),
        "PanelInner": asset_sub.load_asset("/Game/UI/Style/SB_HUD_PanelInner"),
        "SelectorDefault": asset_sub.load_asset("/Game/UI/Style/SB_HUD_SelectorDefault"),
        "SelectorSelected": asset_sub.load_asset("/Game/UI/Style/SB_HUD_SelectorSelected"),
        "BadgePill": asset_sub.load_asset("/Game/UI/Style/SB_HUD_BadgePill"),
        "Keycap": asset_sub.load_asset("/Game/UI/Style/SB_HUD_Keycap"),
        "Divider": asset_sub.load_asset("/Game/UI/Style/SB_HUD_Divider"),
        "ButtonDefault": asset_sub.load_asset("/Game/UI/Style/SB_HUD_ButtonDefault"),
        "ButtonHover": asset_sub.load_asset("/Game/UI/Style/SB_HUD_ButtonHover"),
        "ButtonPressed": asset_sub.load_asset("/Game/UI/Style/SB_HUD_ButtonPressed"),
        "ButtonDanger": asset_sub.load_asset("/Game/UI/Style/SB_HUD_ButtonDanger"),
    }


def load_audio_assets():
    return {
        "Click": load_sfx("/Game/Audio/SFX/SFX_UI_Click"),
        "Hover": load_sfx("/Game/Audio/SFX/SFX_UI_Hover"),
        "SelectProp": load_sfx("/Game/Audio/SFX/SFX_SelectProperty"),
        "ConfirmRed": load_sfx("/Game/Audio/SFX/SFX_Confirm_Red"),
        "ConfirmBlue": load_sfx("/Game/Audio/SFX/SFX_Confirm_Blue"),
        "ConfirmGreen": load_sfx("/Game/Audio/SFX/SFX_Confirm_Green"),
        "Rejected": load_sfx("/Game/Audio/SFX/SFX_ActionRejected"),
        "Interact": load_sfx("/Game/Audio/SFX/SFX_InteractPrompt"),
        "RoomClear": load_sfx("/Game/Audio/SFX/SFX_RoomClear"),
        "RoomFail": load_sfx("/Game/Audio/SFX/SFX_RoomFail"),
    }


def set_hbox_slot(w, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_LEFT, v_align=unreal.VerticalAlignment.V_ALIGN_CENTER, fill=False):
    slot = unreal.HorizontalBoxSlot.cast(w.get_editor_property("slot"))
    if slot:
        slot.set_padding(v3.make_margin(*padding))
        slot.set_horizontal_alignment(h_align)
        slot.set_vertical_alignment(v_align)
        size = unreal.SlateChildSize()
        size.set_editor_property("size_rule", unreal.SlateSizeRule.FILL if fill else unreal.SlateSizeRule.AUTOMATIC)
        size.set_editor_property("value", 1.0)
        slot.set_editor_property("size", size)


def ensure_w(wbp, cls, name, parent_name=""):
    eul = unreal.EditorUtilityLibrary
    existing = eul.find_source_widget_by_name(wbp, unreal.Name(name))
    if existing:
        return existing, False
    p = unreal.Name(parent_name) if parent_name else unreal.Name()
    w = eul.add_source_widget(wbp, cls, unreal.Name(name), p)
    if not w:
        raise RuntimeError(f"Failed creating {name} under '{parent_name}' in {wbp.get_name()}")
    return w, True


def build_tutorial_modal_wbp(asset_sub, asset_tools, styles, sfx):
    pkg = "/Game/UI/Widgets/HUD"
    wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_TutorialModal", unreal.JamTutorialModalWidget)

    ink_dark = v3.rgba(0.11, 0.13, 0.16, 1.0)
    ink_muted = v3.rgba(0.28, 0.31, 0.36, 1.0)
    accent = v3.rgba(0.18, 0.45, 0.78, 1.0)

    outer, _ = ensure_w(wbp, unreal.Border, "Border_TutorialOuter")
    v3.style_border(outer, styles["PanelOuter"], (4, 4, 4, 4))

    inner, _ = ensure_w(wbp, unreal.Border, "Border_TutorialInner", "Border_TutorialOuter")
    v3.style_border(inner, styles["PanelInner"], (26, 20, 26, 20))

    sbox, _ = ensure_w(wbp, unreal.SizeBox, "SizeBox_Tutorial", "Border_TutorialInner")
    sbox.set_min_desired_width(480.0)
    sbox.set_max_desired_width(580.0)

    vb, _ = ensure_w(wbp, unreal.VerticalBox, "VBox_Tutorial", "SizeBox_Tutorial")

    hb, _ = ensure_w(wbp, unreal.HorizontalBox, "HBox_Header", "VBox_Tutorial")
    v3.set_vbox_slot(hb, padding=(0, 0, 0, 6))

    img_icon, _ = ensure_w(wbp, unreal.Image, "Img_TutorialIcon", "HBox_Header")
    img_icon.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    set_hbox_slot(img_icon, padding=(0, 0, 8, 0))

    vb_hdr, _ = ensure_w(wbp, unreal.VerticalBox, "VBox_HeaderText", "HBox_Header")
    set_hbox_slot(vb_hdr, fill=True)

    t_badge, _ = ensure_w(wbp, unreal.TextBlock, "Txt_TutorialBadge", "VBox_HeaderText")
    v3.style_text(t_badge, "NEW MECHANIC", 10, "Bold", accent)
    v3.set_vbox_slot(t_badge, padding=(0, 0, 0, 2))

    t_title, _ = ensure_w(wbp, unreal.TextBlock, "Txt_TutorialTitle", "VBox_HeaderText")
    v3.style_text(t_title, "Mechanic Guide", 18, "Bold", ink_dark, wrap=True)

    t_body, _ = ensure_w(wbp, unreal.TextBlock, "Txt_TutorialBody", "VBox_Tutorial")
    v3.style_text(t_body, "Mechanic explanation.", 12, "Regular", ink_muted, wrap=True)
    v3.set_vbox_slot(t_body, padding=(0, 4, 0, 10))

    # Optional Animated Widget / Media preview container (collapsed cleanly when absent)
    m_frame, _ = ensure_w(wbp, unreal.Border, "Border_MediaFrame", "VBox_Tutorial")
    v3.style_border(m_frame, styles["PanelOuter"], (8, 8, 8, 8))
    m_frame.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_vbox_slot(m_frame, padding=(0, 0, 0, 10))

    m_ov, _ = ensure_w(wbp, unreal.Overlay, "Overlay_Media", "Border_MediaFrame")

    anim_box, _ = ensure_w(wbp, unreal.SizeBox, "Box_AnimatedDemo", "Overlay_Media")
    anim_box.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_overlay_slot(anim_box)

    img_media, _ = ensure_w(wbp, unreal.Image, "Img_MediaPreview", "Overlay_Media")
    img_media.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_overlay_slot(img_media)

    t_mph, _ = ensure_w(wbp, unreal.TextBlock, "Txt_MediaPlaceholder", "Overlay_Media")
    v3.style_text(t_mph, "", 11, "Regular", ink_muted, wrap=True, justify=unreal.TextJustify.CENTER)
    t_mph.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_overlay_slot(t_mph)

    t_inputs, _ = ensure_w(wbp, unreal.TextBlock, "Txt_TutorialInputs", "VBox_Tutorial")
    v3.style_text(t_inputs, "[1/2/3] Select  |  [LMB] Confirm", 12, "Bold", accent, wrap=True)
    v3.set_vbox_slot(t_inputs, padding=(0, 0, 0, 12))

    v3.add_menu_button(wbp, "Btn_GotIt", "Txt_GotItLabel", "GOT IT (ESC)", "VBox_Tutorial", styles, padding=(0, 2, 0, 0))

    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_TutorialModal")
    v3.apply_cdo(wbp, {
        **v3.common_menu_cdo_props(styles, heading_size=15, body_size=12),
        "default_tutorial_icon": load_tex("/Game/UI/Assets/Icons/T_Icon_HUD_Audio"),
        "content_padding": v3.make_margin(26, 20, 26, 20),
        "ui_click_sound": sfx["Click"],
        "tutorial_dismiss_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_TutorialModal")
    return wbp


def build_tutorial_library_wbp(asset_sub, asset_tools, styles, sfx):
    pkg = "/Game/UI/Widgets/Menus"
    wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_TutorialLibrary", unreal.JamTutorialLibraryWidget)

    ink_dark = v3.rgba(0.11, 0.13, 0.16, 1.0)
    ink_muted = v3.rgba(0.28, 0.31, 0.36, 1.0)

    ensure_w(wbp, unreal.Overlay, "Overlay_LibRoot")

    outer, _ = ensure_w(wbp, unreal.Border, "Border_LibraryOuter", "Overlay_LibRoot")
    v3.style_border(outer, styles["PanelOuter"], (4, 4, 4, 4))
    v3.set_overlay_slot(outer)

    inner, _ = ensure_w(wbp, unreal.Border, "Border_LibraryInner", "Border_LibraryOuter")
    v3.style_border(inner, styles["PanelInner"], (22, 18, 22, 18))

    sbox, _ = ensure_w(wbp, unreal.SizeBox, "SizeBox_Lib", "Border_LibraryInner")
    sbox.set_min_desired_width(440.0)
    sbox.set_max_desired_width(520.0)

    vb, _ = ensure_w(wbp, unreal.VerticalBox, "VBox_Lib", "SizeBox_Lib")

    hdr, _ = ensure_w(wbp, unreal.TextBlock, "Txt_LibraryHeading", "VBox_Lib")
    v3.style_text(hdr, "FIELD GUIDE — TUTORIALS", 18, "Bold", ink_dark, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(hdr, padding=(0, 0, 0, 4))

    sub, _ = ensure_w(wbp, unreal.TextBlock, "Txt_LibrarySubtitle", "VBox_Lib")
    v3.style_text(sub, "Select any introduced mechanic to replay its guide.", 11, "Regular", ink_muted, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(sub, padding=(0, 0, 0, 10))

    empty_lbl, _ = ensure_w(wbp, unreal.TextBlock, "Txt_EmptyLibraryNotice", "VBox_Lib")
    v3.style_text(empty_lbl, "No mechanics introduced yet in this run.", 11, "Regular", ink_muted, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(empty_lbl, padding=(0, 4, 0, 10))

    entries_vb, _ = ensure_w(wbp, unreal.VerticalBox, "Box_TutorialEntries", "VBox_Lib")
    v3.set_vbox_slot(entries_vb, padding=(0, 0, 0, 12))

    v3.add_menu_button(wbp, "Btn_Back", "Txt_BackLabel", "BACK (ESC)", "VBox_Lib", styles, padding=(0, 4, 0, 0))

    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_TutorialLibrary")
    v3.apply_cdo(wbp, {
        **v3.common_menu_cdo_props(styles, heading_size=14, body_size=11),
        "content_padding": v3.make_margin(22, 18, 22, 18),
        "ui_click_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, wbp, f"{pkg}/WBP_TutorialLibrary")
    return wbp


def update_property_slot_wbp(asset_sub, styles, sfx):
    path = "/Game/UI/Widgets/HUD/WBP_PropertySlot"
    wbp = asset_sub.load_asset(path)
    if not wbp:
        raise RuntimeError(f"Missing {path}")

    img_lock, created_img = ensure_w(wbp, unreal.Image, "Img_LockIcon", "HBox_TopLine")
    if created_img:
        img_lock.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
        set_hbox_slot(img_lock, padding=(0, 0, 4, 0))

    txt_lock, created_txt = ensure_w(wbp, unreal.TextBlock, "Txt_LockTag", "VBox_Slot")
    if created_txt:
        v3.style_text(txt_lock, "LOCKED", 9, "Bold", v3.rgba(0.45, 0.48, 0.52, 0.85))
        txt_lock.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
        v3.set_vbox_slot(txt_lock, padding=(0, 1, 0, 0))

    v3.finalize_wbp(asset_sub, wbp, path)
    v3.apply_cdo(wbp, {
        "lock_icon_texture": load_tex("/Game/UI/Assets/Icons/T_Icon_HUD_Lock"),
        "selection_confirm_sound": sfx["SelectProp"],
        "ui_action_sound": sfx["Click"],
    })
    v3.finalize_wbp(asset_sub, wbp, path)
    return wbp


def update_pause_menu_wbp(asset_sub, asset_tools, styles, controls_wbp, tut_lib_wbp, sfx):
    pkg = "/Game/UI/Widgets/Menus"
    path = f"{pkg}/WBP_PauseMenu"
    # Rebuild cleanly with deterministic vertical button ordering: Resume, Retry, Controls, Tutorials, Return to Main Menu
    wbp = v3.create_native_wbp(asset_sub, asset_tools, pkg, "WBP_PauseMenu", unreal.JamPauseMenuWidget)

    ink_dark = v3.rgba(0.11, 0.13, 0.16, 1.0)
    ink_muted = v3.rgba(0.30, 0.33, 0.38, 1.0)
    col_danger = v3.rgba(0.68, 0.16, 0.18, 1.0)

    ensure_w(wbp, unreal.Overlay, "Overlay_PauseRoot")

    outer, _ = ensure_w(wbp, unreal.Border, "Border_PauseOuter", "Overlay_PauseRoot")
    v3.style_border(outer, styles["PanelOuter"], (4, 4, 4, 4))
    v3.set_overlay_slot(outer)
    inner, _ = ensure_w(wbp, unreal.Border, "Border_PauseInner", "Border_PauseOuter")
    v3.style_border(inner, styles["PanelInner"], (24, 18, 24, 18))

    sbox, _ = ensure_w(wbp, unreal.SizeBox, "SizeBox_Pause", "Border_PauseInner")
    sbox.set_min_desired_width(380.0)
    vb, _ = ensure_w(wbp, unreal.VerticalBox, "VBox_Pause", "SizeBox_Pause")

    hdr, _ = ensure_w(wbp, unreal.TextBlock, "Txt_PauseHeading", "VBox_Pause")
    v3.style_text(hdr, "PAUSED", 20, "Bold", ink_dark, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(hdr, padding=(0, 0, 0, 4))

    summary, _ = ensure_w(wbp, unreal.TextBlock, "Txt_PauseSummary", "VBox_Pause")
    v3.style_text(summary, "Room 01 / 02", 11, "Regular", ink_muted, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(summary, padding=(0, 0, 0, 12))

    v3.add_menu_button(wbp, "Btn_Resume", "Txt_ResumeLabel", "RESUME (ESC)", "VBox_Pause", styles)
    v3.add_menu_button(wbp, "Btn_RetryRoom", "Txt_RetryLabel", "RETRY CHAMBER", "VBox_Pause", styles)
    v3.add_menu_button(wbp, "Btn_Controls", "Txt_ControlsLabel", "CONTROLS", "VBox_Pause", styles)
    v3.add_menu_button(wbp, "Btn_Tutorials", "Txt_TutorialsLabel", "TUTORIALS", "VBox_Pause", styles)
    v3.add_menu_button(wbp, "Btn_ReturnMainMenu", "Txt_MainMenuLabel", "RETURN TO MAIN MENU", "VBox_Pause", styles, is_danger=True)

    conf, _ = ensure_w(wbp, unreal.Border, "Border_ConfirmAbandon", "VBox_Pause")
    v3.style_border(conf, styles["ButtonDanger"], (12, 10, 12, 10))
    conf.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_vbox_slot(conf, padding=(0, 8, 0, 0))

    ensure_w(wbp, unreal.VerticalBox, "VBox_ConfirmAbandon", "Border_ConfirmAbandon")
    ctext, _ = ensure_w(wbp, unreal.TextBlock, "Txt_ConfirmAbandonPrompt", "VBox_ConfirmAbandon")
    v3.style_text(ctext, "Abandon current run and return to Main Menu?", 11, "Bold", col_danger, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(ctext, padding=(0, 0, 0, 8))

    v3.add_menu_button(wbp, "Btn_ConfirmAbandonYes", "Txt_ConfirmYesLabel", "YES, ABANDON RUN", "VBox_ConfirmAbandon", styles, padding=(0, 2, 0, 2), is_danger=True)
    v3.add_menu_button(wbp, "Btn_ConfirmAbandonCancel", "Txt_ConfirmCancelLabel", "CANCEL", "VBox_ConfirmAbandon", styles, padding=(0, 2, 0, 0))

    ctrl, _ = ensure_w(wbp, controls_wbp.generated_class(), "ControlsScreenHost", "Overlay_PauseRoot")
    ctrl.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_overlay_slot(ctrl)

    tlib, _ = ensure_w(wbp, tut_lib_wbp.generated_class(), "TutorialLibraryHost", "Overlay_PauseRoot")
    tlib.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
    v3.set_overlay_slot(tlib)

    v3.finalize_wbp(asset_sub, wbp, path)
    v3.apply_cdo(wbp, {
        **v3.common_menu_cdo_props(styles, heading_size=14, body_size=11),
        "danger_button_brush_asset": styles["ButtonDanger"],
        "content_padding": v3.make_margin(24, 18, 24, 18),
        "ui_click_sound": sfx["Click"],
        "ui_hover_sound": sfx["Hover"],
    })
    v3.finalize_wbp(asset_sub, wbp, path)
    return wbp


def update_game_hud_wbp(asset_sub, styles, pause_wbp, tut_modal_wbp, sfx):
    hud_path = "/Game/UI/Widgets/HUD/WBP_GameHUD"
    hud_wbp = asset_sub.load_asset(hud_path)
    if not hud_wbp:
        raise RuntimeError(f"Missing {hud_path}")

    ink_dark = v3.rgba(0.11, 0.13, 0.16, 1.0)
    warn_col = v3.rgba(0.84, 0.28, 0.22, 1.0)

    # 1. Contextual Timed Pressure Plate countdown panel (top-center, collapsed unless 1+ Timed plates active)
    tp_outer, tp_created = ensure_w(hud_wbp, unreal.Border, "Border_TimedPlatesOuter", "RootCanvas")
    if tp_created:
        v3.style_border(tp_outer, styles["PanelOuter"], (3, 3, 3, 3))
        tp_outer.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
        v3.set_canvas_slot(tp_outer, v3.make_anchors(0.5, 0.0), pos=(0, 74), alignment=(0.5, 0.0), auto_size=True, z=15)

    tp_inner, _ = ensure_w(hud_wbp, unreal.Border, "Border_TimedPlatesInner", "Border_TimedPlatesOuter")
    v3.style_border(tp_inner, styles["PanelInner"], (12, 6, 12, 6))

    tp_vb, _ = ensure_w(hud_wbp, unreal.VerticalBox, "VBox_TimedPlates", "Border_TimedPlatesInner")

    tp_title, _ = ensure_w(hud_wbp, unreal.TextBlock, "Txt_TimedPlatesTitle", "VBox_TimedPlates")
    v3.style_text(tp_title, "ACTIVE TIMER", 10, "Bold", warn_col, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(tp_title, padding=(0, 0, 0, 2), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    tp_list, _ = ensure_w(hud_wbp, unreal.TextBlock, "Txt_TimedPlatesList", "VBox_TimedPlates")
    v3.style_text(tp_list, "", 12, "Bold", ink_dark, wrap=True, justify=unreal.TextJustify.CENTER)
    v3.set_vbox_slot(tp_list, padding=(0, 0, 0, 0), h_align=unreal.HorizontalAlignment.H_ALIGN_CENTER)

    # 2. Refresh PauseMenuWidget reference inside Overlay_ModalScreens so rebuilt WBP_PauseMenu class compiles cleanly
    eul = unreal.EditorUtilityLibrary
    existing_pause = eul.find_source_widget_by_name(hud_wbp, unreal.Name("PauseMenuWidget"))
    if existing_pause and existing_pause.get_class() != pause_wbp.generated_class():
        eul.remove_source_widget(hud_wbp, existing_pause)
        existing_pause = None
    if not existing_pause:
        child_pause, _ = ensure_w(hud_wbp, pause_wbp.generated_class(), "PauseMenuWidget", "Overlay_ModalScreens")
        child_pause.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
        v3.set_overlay_slot(child_pause)

    # 3. Add TutorialModalWidget inside Overlay_ModalScreens (above PauseMenuWidget)
    existing_tut = eul.find_source_widget_by_name(hud_wbp, unreal.Name("TutorialModalWidget"))
    if existing_tut and existing_tut.get_class() != tut_modal_wbp.generated_class():
        eul.remove_source_widget(hud_wbp, existing_tut)
        existing_tut = None
    if not existing_tut:
        child_tut, _ = ensure_w(hud_wbp, tut_modal_wbp.generated_class(), "TutorialModalWidget", "Overlay_ModalScreens")
        child_tut.set_editor_property("visibility", unreal.SlateVisibility.COLLAPSED)
        v3.set_overlay_slot(child_tut)

    v3.finalize_wbp(asset_sub, hud_wbp, hud_path)
    v3.apply_cdo(hud_wbp, {
        "group_icon_x": load_tex("/Game/UI/Assets/Icons/T_Icon_Group_X"),
        "group_icon_triangle": load_tex("/Game/UI/Assets/Icons/T_Icon_Group_Triangle"),
        "group_icon_circle": load_tex("/Game/UI/Assets/Icons/T_Icon_Group_Circle"),
        "property_icon_neutral": load_tex("/Game/UI/Assets/Icons/T_Icon_Prop_Neutral"),
        "property_icon_red": load_tex("/Game/UI/Assets/Icons/T_Icon_Prop_Red"),
        "property_icon_blue": load_tex("/Game/UI/Assets/Icons/T_Icon_Prop_Blue"),
        "property_icon_green": load_tex("/Game/UI/Assets/Icons/T_Icon_Prop_Green"),
        "property_lock_icon": load_tex("/Game/UI/Assets/Icons/T_Icon_HUD_Lock"),
        "points_icon_texture": load_tex("/Game/UI/Assets/Icons/T_Icon_HUD_Points"),
        "pause_icon_texture": load_tex("/Game/UI/Assets/Icons/T_Icon_HUD_Pause"),
        "hazard_icon_texture": load_tex("/Game/UI/Assets/Icons/T_Icon_HUD_Hazard"),
        "audio_icon_texture": load_tex("/Game/UI/Assets/Icons/T_Icon_HUD_Audio"),
        "key_prompt_tab": load_tex("/Game/UI/Assets/KeyPrompts/T_Key_Tab"),
        "key_prompt_r": load_tex("/Game/UI/Assets/KeyPrompts/T_Key_R"),
        "key_prompt_esc": load_tex("/Game/UI/Assets/KeyPrompts/T_Key_Esc"),
        "key_prompt_e": load_tex("/Game/UI/Assets/KeyPrompts/T_Key_E"),
        "key_prompt_w": load_tex("/Game/UI/Assets/KeyPrompts/T_Key_W"),
        "key_prompt_s": load_tex("/Game/UI/Assets/KeyPrompts/T_Key_S"),
        "key_prompt_lmb": load_tex("/Game/UI/Assets/KeyPrompts/T_Key_LMB"),
        "key_prompt_1": load_tex("/Game/UI/Assets/KeyPrompts/T_Key_1"),
        "key_prompt_2": load_tex("/Game/UI/Assets/KeyPrompts/T_Key_2"),
        "key_prompt_3": load_tex("/Game/UI/Assets/KeyPrompts/T_Key_3"),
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
    })
    v3.finalize_wbp(asset_sub, hud_wbp, hud_path)
    return hud_wbp


def wire_other_wbp_sounds(asset_sub, sfx):
    updates = {
        "/Game/UI/Widgets/Menus/WBP_MainMenu": {"ui_click_sound": sfx["Click"], "ui_hover_sound": sfx["Hover"]},
        "/Game/UI/Widgets/Menus/WBP_ControlsScreen": {"ui_click_sound": sfx["Click"]},
        "/Game/UI/Widgets/Menus/WBP_FailureScreen": {"ui_click_sound": sfx["Click"]},
        "/Game/UI/Widgets/Menus/WBP_RoomCompleteScreen": {"ui_click_sound": sfx["Click"]},
        "/Game/UI/Widgets/Menus/WBP_CampaignCompleteScreen": {"ui_click_sound": sfx["Click"]},
    }
    for path, props in updates.items():
        wbp = asset_sub.load_asset(path)
        if wbp:
            v3.apply_cdo(wbp, props)
            v3.finalize_wbp(asset_sub, wbp, path)


def recompile_core_blueprints(asset_sub):
    bel = unreal.BlueprintEditorLibrary
    for bp_path in (
        "/Game/Core/Blueprints/BP_JamPuzzleCharacter",
        "/Game/Core/Blueprints/BP_JamPuzzlePlayerController",
        "/Game/Core/Blueprints/BP_PropertyBlock",
    ):
        bp = asset_sub.load_asset(bp_path)
        if bp:
            bel.compile_blueprint(bp)
            asset_sub.save_asset(bp_path, only_if_is_dirty=False)


def run():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    styles = load_styles(asset_sub)
    sfx = load_audio_assets()

    controls_wbp = asset_sub.load_asset("/Game/UI/Widgets/Menus/WBP_ControlsScreen")
    if not controls_wbp:
        raise RuntimeError("Missing /Game/UI/Widgets/Menus/WBP_ControlsScreen")

    tut_modal_wbp = build_tutorial_modal_wbp(asset_sub, asset_tools, styles, sfx)
    tut_lib_wbp = build_tutorial_library_wbp(asset_sub, asset_tools, styles, sfx)
    update_property_slot_wbp(asset_sub, styles, sfx)
    pause_wbp = update_pause_menu_wbp(asset_sub, asset_tools, styles, controls_wbp, tut_lib_wbp, sfx)
    hud_wbp = update_game_hud_wbp(asset_sub, styles, pause_wbp, tut_modal_wbp, sfx)
    wire_other_wbp_sounds(asset_sub, sfx)

    pc_bp_path = "/Game/Core/Blueprints/BP_JamPuzzlePlayerController"
    pc_bp = asset_sub.load_asset(pc_bp_path)
    if pc_bp:
        unreal.get_default_object(pc_bp.generated_class()).set_editor_property("gameplay_hud_widget_class", hud_wbp.generated_class())
        unreal.BlueprintEditorLibrary.compile_blueprint(pc_bp)
        asset_sub.save_asset(pc_bp_path, only_if_is_dirty=False)

    recompile_core_blueprints(asset_sub)
    unreal.log("[UI4B_5A] Widget Blueprints, icons, key prompts, and audio CDOs updated cleanly.")


if __name__ == "__main__":
    run()
