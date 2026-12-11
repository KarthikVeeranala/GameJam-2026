"""
Non-destructive Sprint 1B asset updater for JamStarter (UE 5.7.4 Editor Python).

Adds Enhanced Input actions (1/2/3/LMB/E) to IMC_JamPuzzle and BP_JamPuzzleCharacter,
adds emissive HighlightColor/HighlightStrength preview parameters to M_PuzzleBlock_Base,
and places an overhead permanent LOS baffle actor in L_GameplayTest if not already present.
"""

import unreal


def make_key(key_name):
    k = unreal.Key()
    k.set_editor_property("key_name", key_name)
    return k


def ensure_input_action(asset_sub, asset_tools, package_path, asset_name, value_type):
    full_path = f"{package_path}/{asset_name}"
    if asset_sub.does_asset_exist(full_path):
        ia = asset_sub.load_asset(full_path)
        unreal.log(f"[SKIP_EXISTS] Reusing InputAction {full_path}")
        return ia

    factory = unreal.InputAction_Factory()
    ia = asset_tools.create_asset(asset_name, package_path, unreal.InputAction, factory)
    if not ia:
        raise RuntimeError(f"Failed to create InputAction {full_path}")
    ia.set_editor_property("value_type", value_type)
    asset_sub.save_asset(full_path, only_if_is_dirty=False)
    unreal.log(f"[CREATED] InputAction {full_path}")
    return ia


def ensure_mapping(imc, ia, key_name):
    dkm = imc.get_editor_property("default_key_mappings")
    mappings = list(dkm.get_editor_property("mappings"))
    for m in mappings:
        if m.get_editor_property("action") == ia and m.get_editor_property("key").export_text() == key_name:
            return False
    imc.map_key(ia, make_key(key_name))
    return True


def update_puzzle_block_material(asset_sub):
    mat_path = "/Game/Core/Materials/M_PuzzleBlock_Base"
    mat = asset_sub.load_asset(mat_path)
    if not mat:
        raise RuntimeError(f"Missing material {mat_path}")

    me = unreal.MaterialEditingLibrary
    vec_names = [str(n) for n in me.get_vector_parameter_names(mat)]
    scalar_names = [str(n) for n in me.get_scalar_parameter_names(mat)]

    modified = False
    if "HighlightColor" not in vec_names or "HighlightStrength" not in scalar_names:
        hl_color = me.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -520, 260)
        hl_color.set_editor_property("parameter_name", "HighlightColor")
        hl_color.set_editor_property("default_value", unreal.LinearColor(0.0, 0.0, 0.0, 1.0))

        hl_strength = me.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -520, 460)
        hl_strength.set_editor_property("parameter_name", "HighlightStrength")
        hl_strength.set_editor_property("default_value", 0.0)

        mul = me.create_material_expression(mat, unreal.MaterialExpressionMultiply, -240, 320)
        me.connect_material_expressions(hl_color, "", mul, "A")
        me.connect_material_expressions(hl_strength, "", mul, "B")
        me.connect_material_property(mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

        me.recompile_material(mat)
        asset_sub.save_asset(mat_path, only_if_is_dirty=False)
        modified = True
        unreal.log(f"[UPDATED] {mat_path} with HighlightColor & HighlightStrength -> EmissiveColor")
    else:
        unreal.log(f"[SKIP_EXISTS] {mat_path} already exposes HighlightColor & HighlightStrength")
    return modified


def extend_gameplay_test_map(asset_sub, level_sub, actor_sub):
    map_path = "/Game/Maps/L_GameplayTest"
    if not level_sub.load_level(map_path):
        raise RuntimeError(f"Failed to load {map_path}")

    existing_labels = {a.get_actor_label() for a in actor_sub.get_all_level_actors()}
    if "GT_Perm_OverheadLOSBaffle" in existing_labels:
        unreal.log(f"[SKIP_EXISTS] {map_path} already contains GT_Perm_OverheadLOSBaffle")
        return False

    cube_mesh = unreal.load_object(None, "/Engine/BasicShapes/Cube.Cube")
    m_perm = asset_sub.load_asset("/Game/Core/Materials/M_PermanentGeo")
    baffle = actor_sub.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector(-595.0, 0.0, 250.0),
        unreal.Rotator(),
    )
    baffle.set_actor_label("GT_Perm_OverheadLOSBaffle")
    smc = baffle.get_editor_property("static_mesh_component")
    smc.set_editor_property("static_mesh", cube_mesh)
    if m_perm:
        smc.set_material(0, m_perm)
    smc.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
    baffle.set_actor_scale3d(unreal.Vector(0.5, 1.4, 1.3))

    if not level_sub.save_current_level():
        raise RuntimeError(f"Failed to save {map_path}")
    unreal.log(f"[UPDATED] Added GT_Perm_OverheadLOSBaffle to {map_path}")
    return True


def configure_room_camera(level_sub, actor_sub, map_path, follow_y, follow_bounds, overview_y, overview_bounds):
    if not level_sub.load_level(map_path):
        raise RuntimeError(f"Failed to load {map_path}")

    cpp_cam = unreal.load_object(None, "/Script/JamStarter.RoomCameraActor")
    cams = [a for a in actor_sub.get_all_level_actors() if a.get_class() == cpp_cam]
    if not cams:
        raise RuntimeError(f"No ARoomCameraActor in {map_path}")

    cam = cams[0]
    cam.set_editor_property("follow_target", True)
    cam.set_editor_property("follow_distance_y", follow_y)
    cam.set_editor_property("follow_offset_z", 80.0)
    cam.set_editor_property("clamp_to_room_bounds", True)
    cam.set_editor_property("room_min_x", follow_bounds[0])
    cam.set_editor_property("room_max_x", follow_bounds[1])
    cam.set_editor_property("room_min_z", follow_bounds[2])
    cam.set_editor_property("room_max_z", follow_bounds[3])
    cam.set_editor_property("overview_distance_y", overview_y)
    cam.set_editor_property("overview_offset_z", 120.0)
    cam.set_editor_property("overview_min_x", overview_bounds[0])
    cam.set_editor_property("overview_max_x", overview_bounds[1])
    cam.apply_camera_settings()
    level_sub.save_current_level()
    unreal.log(f"[UPDATED] Configured 2.5D follow + Tab overview camera on {map_path}")


def main():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    ia_red = ensure_input_action(asset_sub, asset_tools, "/Game/Core/Input", "IA_SelectRed", unreal.InputActionValueType.BOOLEAN)
    ia_blue = ensure_input_action(asset_sub, asset_tools, "/Game/Core/Input", "IA_SelectBlue", unreal.InputActionValueType.BOOLEAN)
    ia_green = ensure_input_action(asset_sub, asset_tools, "/Game/Core/Input", "IA_SelectGreen", unreal.InputActionValueType.BOOLEAN)
    ia_confirm = ensure_input_action(asset_sub, asset_tools, "/Game/Core/Input", "IA_ConfirmManipulation", unreal.InputActionValueType.BOOLEAN)
    ia_interact = ensure_input_action(asset_sub, asset_tools, "/Game/Core/Input", "IA_Interact", unreal.InputActionValueType.BOOLEAN)
    ia_overview = ensure_input_action(asset_sub, asset_tools, "/Game/Core/Input", "IA_ToggleCameraOverview", unreal.InputActionValueType.BOOLEAN)
    ia_pan = ensure_input_action(asset_sub, asset_tools, "/Game/Core/Input", "IA_PanOverviewCamera", unreal.InputActionValueType.AXIS1D)

    imc_path = "/Game/Core/Input/IMC_JamPuzzle"
    imc = asset_sub.load_asset(imc_path)
    if not imc:
        raise RuntimeError(f"Missing IMC {imc_path}")

    imc_changed = False
    for ia, key_name in [
        (ia_red, "One"),
        (ia_blue, "Two"),
        (ia_green, "Three"),
        (ia_confirm, "LeftMouseButton"),
        (ia_interact, "E"),
        (ia_overview, "Tab"),
        (ia_pan, "MouseWheelAxis"),
    ]:
        if ensure_mapping(imc, ia, key_name):
            imc_changed = True

    if imc_changed:
        asset_sub.save_asset(imc_path, only_if_is_dirty=False)
        unreal.log(f"[UPDATED] Saved {imc_path}")

    bp_char_path = "/Game/Core/Blueprints/BP_JamPuzzleCharacter"
    bp_char = asset_sub.load_asset(bp_char_path)
    if not bp_char:
        raise RuntimeError(f"Missing Blueprint {bp_char_path}")

    char_cdo = unreal.get_default_object(bp_char.generated_class())
    char_cdo.set_editor_property("select_red_action", ia_red)
    char_cdo.set_editor_property("select_blue_action", ia_blue)
    char_cdo.set_editor_property("select_green_action", ia_green)
    char_cdo.set_editor_property("confirm_manipulation_action", ia_confirm)
    char_cdo.set_editor_property("interact_action", ia_interact)
    char_cdo.set_editor_property("toggle_overview_action", ia_overview)
    char_cdo.set_editor_property("pan_overview_action", ia_pan)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp_char)
    asset_sub.save_asset(bp_char_path, only_if_is_dirty=False)
    unreal.log(f"[UPDATED] Wired Sprint 1B InputActions on {bp_char_path}")

    update_puzzle_block_material(asset_sub)
    extend_gameplay_test_map(asset_sub, level_sub, actor_sub)
    configure_room_camera(
        level_sub, actor_sub, "/Game/Maps/L_GameplayTest",
        follow_y=1250.0, follow_bounds=(-980.0, 1480.0, -80.0, 320.0),
        overview_y=3200.0, overview_bounds=(-850.0, 1350.0),
    )
    configure_room_camera(
        level_sub, actor_sub, "/Game/Maps/L_PersistenceTest",
        follow_y=1250.0, follow_bounds=(-250.0, 250.0, 60.0, 220.0),
        overview_y=2000.0, overview_bounds=(-150.0, 150.0),
    )
    unreal.log("[SUCCESS_1B] Sprint 1B assets configured and saved cleanly.")


if __name__ == "__main__":
    main()
