"""
Deterministic Sprint 1A asset and test-map generator for JamStarter (UE 5.7.4 Editor Python).

Safety & Idempotency:
- Editor-only script; introduces zero runtime or Shipping dependencies.
- Checks whether any target Sprint 1A asset or map already exists before writing.
- Aborts cleanly without modifying assets if existing targets are detected (preserving manual edits).
- Prevents duplicate BlockIds and duplicate RoomManager actors.
- Never touches Blank_Empty.umap or Developer 2 owned paths.
"""

import os
import unreal


CREATED_ASSETS = []
SPAWNED_ACTORS = []


def get_subsystems():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    return asset_sub, level_sub, actor_sub, asset_tools


def ensure_directory(asset_sub, dir_path):
    if not asset_sub.does_directory_exist(dir_path):
        asset_sub.make_directory(dir_path)


def check_existing_targets(asset_sub, target_paths):
    existing = [path for path in target_paths if asset_sub.does_asset_exist(path)]
    return existing


def make_key(key_name):
    k = unreal.Key()
    k.set_editor_property("key_name", key_name)
    return k


def create_input_action(asset_tools, package_path, asset_name, value_type):
    factory = unreal.InputAction_Factory()
    ia = asset_tools.create_asset(asset_name, package_path, unreal.InputAction, factory)
    if not ia:
        raise RuntimeError(f"Failed to create InputAction: {package_path}/{asset_name}")
    ia.set_editor_property("value_type", value_type)
    CREATED_ASSETS.append(f"{package_path}/{asset_name}")
    return ia


def create_input_mapping_context(asset_tools, package_path, asset_name, ia_move, ia_jump):
    factory = unreal.InputMappingContext_Factory()
    imc = asset_tools.create_asset(asset_name, package_path, unreal.InputMappingContext, factory)
    if not imc:
        raise RuntimeError(f"Failed to create InputMappingContext: {package_path}/{asset_name}")

    # A -> negative X (screen left), D -> positive X (screen right), SpaceBar -> jump
    imc.map_key(ia_move, make_key("A"))
    imc.map_key(ia_move, make_key("D"))
    imc.map_key(ia_jump, make_key("SpaceBar"))

    # EnhancedActionKeyMapping is a struct (value semantics), so write InputModifierNegate back via default_key_mappings.
    dkm = imc.get_editor_property("default_key_mappings")
    mappings = list(dkm.get_editor_property("mappings"))
    for idx, mapping in enumerate(mappings):
        if mapping.get_editor_property("action") == ia_move and mapping.get_editor_property("key").export_text() == "A":
            negate = unreal.InputModifierNegate(imc)
            mapping.set_editor_property("modifiers", [negate])
            mappings[idx] = mapping
    dkm.set_editor_property("mappings", mappings)
    imc.set_editor_property("default_key_mappings", dkm)

    CREATED_ASSETS.append(f"{package_path}/{asset_name}")
    return imc


def create_color_material(asset_tools, package_path, asset_name, default_color, roughness_val, parameter_name=None):
    factory = unreal.MaterialFactoryNew()
    mat = asset_tools.create_asset(asset_name, package_path, unreal.Material, factory)
    if not mat:
        raise RuntimeError(f"Failed to create Material: {package_path}/{asset_name}")

    me = unreal.MaterialEditingLibrary
    if parameter_name:
        color_expr = me.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -320, -40)
        color_expr.set_editor_property("parameter_name", parameter_name)
        color_expr.set_editor_property("default_value", default_color)
    else:
        color_expr = me.create_material_expression(mat, unreal.MaterialExpressionConstant4Vector, -320, -40)
        color_expr.set_editor_property("constant", default_color)

    me.connect_material_property(color_expr, "", unreal.MaterialProperty.MP_BASE_COLOR)

    rough_expr = me.create_material_expression(mat, unreal.MaterialExpressionConstant, -320, 140)
    rough_expr.set_editor_property("r", roughness_val)
    me.connect_material_property(rough_expr, "", unreal.MaterialProperty.MP_ROUGHNESS)

    me.recompile_material(mat)
    CREATED_ASSETS.append(f"{package_path}/{asset_name}")
    return mat


def create_blueprint(asset_tools, package_path, asset_name, parent_class):
    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)
    bp = asset_tools.create_asset(asset_name, package_path, unreal.Blueprint, factory)
    if not bp:
        raise RuntimeError(f"Failed to create Blueprint: {package_path}/{asset_name}")
    CREATED_ASSETS.append(f"{package_path}/{asset_name}")
    return bp


def configure_blueprints_and_save(asset_sub, asset_tools):
    for d in [
        "/Game/Core",
        "/Game/Core/Input",
        "/Game/Core/Materials",
        "/Game/Core/Blueprints",
        "/Game/Maps",
    ]:
        ensure_directory(asset_sub, d)

    # 1. Enhanced Input assets
    ia_move = create_input_action(asset_tools, "/Game/Core/Input", "IA_Move", unreal.InputActionValueType.AXIS1D)
    ia_jump = create_input_action(asset_tools, "/Game/Core/Input", "IA_Jump", unreal.InputActionValueType.BOOLEAN)
    imc = create_input_mapping_context(asset_tools, "/Game/Core/Input", "IMC_JamPuzzle", ia_move, ia_jump)

    # 2. Placeholder materials
    m_block = create_color_material(
        asset_tools,
        "/Game/Core/Materials",
        "M_PuzzleBlock_Base",
        unreal.LinearColor(0.35, 0.37, 0.40, 1.0),
        0.55,
        parameter_name="Color",
    )
    m_perm = create_color_material(
        asset_tools,
        "/Game/Core/Materials",
        "M_PermanentGeo",
        unreal.LinearColor(0.14, 0.16, 0.19, 1.0),
        0.85,
        parameter_name="Color",
    )

    # 3. Blueprints referencing C++ bases and created assets
    cpp_block = unreal.load_object(None, "/Script/JamStarter.PropertyBlock")
    cpp_char = unreal.load_object(None, "/Script/JamStarter.JamPuzzleCharacter")
    cpp_pc = unreal.load_object(None, "/Script/JamStarter.JamPuzzlePlayerController")
    cpp_gm = unreal.load_object(None, "/Script/JamStarter.JamPuzzleGameMode")

    bp_block = create_blueprint(asset_tools, "/Game/Core/Blueprints", "BP_PropertyBlock", cpp_block)
    block_cdo = unreal.get_default_object(bp_block.generated_class())
    block_cdo.set_editor_property("base_material", m_block)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp_block)

    bp_char = create_blueprint(asset_tools, "/Game/Core/Blueprints", "BP_JamPuzzleCharacter", cpp_char)
    char_cdo = unreal.get_default_object(bp_char.generated_class())
    char_cdo.set_editor_property("move_action", ia_move)
    char_cdo.set_editor_property("jump_action", ia_jump)
    unreal.BlueprintEditorLibrary.compile_blueprint(bp_char)

    bp_pc = create_blueprint(asset_tools, "/Game/Core/Blueprints", "BP_JamPuzzlePlayerController", cpp_pc)
    pc_cdo = unreal.get_default_object(bp_pc.generated_class())
    pc_cdo.set_editor_property("default_mapping_context", imc)
    pc_cdo.set_editor_property("debug_transition_map_name", "L_PersistenceTest")
    unreal.BlueprintEditorLibrary.compile_blueprint(bp_pc)

    bp_gm = create_blueprint(asset_tools, "/Game/Core/Blueprints", "BP_JamPuzzleGameMode", cpp_gm)
    gm_cdo = unreal.get_default_object(bp_gm.generated_class())
    gm_cdo.set_editor_property("default_pawn_class", bp_char.generated_class())
    gm_cdo.set_editor_property("player_controller_class", bp_pc.generated_class())
    unreal.BlueprintEditorLibrary.compile_blueprint(bp_gm)

    for path in CREATED_ASSETS:
        asset_sub.save_asset(path, only_if_is_dirty=False)

    return {
        "ia_move": ia_move,
        "ia_jump": ia_jump,
        "imc": imc,
        "m_block": m_block,
        "m_perm": m_perm,
        "bp_block": bp_block,
        "bp_char": bp_char,
        "bp_pc": bp_pc,
        "bp_gm": bp_gm,
    }


def set_world_gamemode(level_sub, game_mode_class):
    level = level_sub.get_current_level()
    world = level.get_outer() if level else None
    ws = world.get_world_settings() if world else None
    if not ws:
        raise RuntimeError("Could not resolve WorldSettings for current level")
    ws.set_editor_property("default_game_mode", game_mode_class)


def make_rotator(pitch, yaw, roll=0.0):
    r = unreal.Rotator()
    r.pitch = pitch
    r.yaw = yaw
    r.roll = roll
    return r


def spawn_lighting(actor_sub, map_tag):
    dir_light = actor_sub.spawn_actor_from_class(
        unreal.DirectionalLight,
        unreal.Vector(0.0, 500.0, 800.0),
        make_rotator(-35.0, -110.0, 0.0),
    )
    dir_light.set_actor_label(f"{map_tag}_DirectionalLight")
    lc = dir_light.get_editor_property("light_component")
    lc.set_editor_property("intensity", 3.5)
    lc.set_editor_property("cast_shadows", True)
    SPAWNED_ACTORS.append(f"{map_tag}:{dir_light.get_actor_label()}")

    sky_light = actor_sub.spawn_actor_from_class(
        unreal.SkyLight,
        unreal.Vector(0.0, 0.0, 600.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    sky_light.set_actor_label(f"{map_tag}_SkyLight")
    sc = sky_light.get_editor_property("light_component")
    sc.set_editor_property("intensity", 1.2)
    sc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)
    SPAWNED_ACTORS.append(f"{map_tag}:{sky_light.get_actor_label()}")


def spawn_permanent_box(actor_sub, map_tag, label, center, dims, cube_mesh, m_perm):
    actor = actor_sub.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector(center[0], center[1], center[2]),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    actor.set_actor_label(label)
    smc = actor.get_editor_property("static_mesh_component")
    smc.set_editor_property("static_mesh", cube_mesh)
    smc.set_material(0, m_perm)
    smc.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
    actor.set_actor_scale3d(unreal.Vector(dims[0] / 100.0, dims[1] / 100.0, dims[2] / 100.0))
    SPAWNED_ACTORS.append(f"{map_tag}:{label}")
    return actor


def spawn_puzzle_block(actor_sub, map_tag, label, bp_block_class, group_enum, block_id, center, dims, seen_ids):
    if block_id in seen_ids:
        raise RuntimeError(f"Duplicate BlockId detected while building {map_tag}: {block_id}")
    seen_ids.add(block_id)

    block = actor_sub.spawn_actor_from_class(
        bp_block_class,
        unreal.Vector(center[0], center[1], center[2]),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    block.set_actor_label(label)
    block.set_editor_property("group", group_enum)
    block.set_editor_property("block_id", block_id)
    block.set_editor_property("block_dimensions", unreal.Vector(dims[0], dims[1], dims[2]))
    SPAWNED_ACTORS.append(f"{map_tag}:{label}[{block_id}]")
    return block


def spawn_room_infra(actor_sub, map_tag, camera_pos, cam_fov, spawn_pos):
    cpp_rm = unreal.load_object(None, "/Script/JamStarter.RoomManager")
    cpp_cam = unreal.load_object(None, "/Script/JamStarter.RoomCameraActor")

    # Guard against duplicate RoomManager actors in the active level
    existing_rms = [a for a in actor_sub.get_all_level_actors() if a.get_class() == cpp_rm]
    if existing_rms:
        raise RuntimeError(f"Duplicate RoomManager already present in {map_tag}")

    rm = actor_sub.spawn_actor_from_class(cpp_rm, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
    rm.set_actor_label(f"{map_tag}_RoomManager")
    SPAWNED_ACTORS.append(f"{map_tag}:{rm.get_actor_label()}")

    cam = actor_sub.spawn_actor_from_class(
        cpp_cam,
        unreal.Vector(camera_pos[0], camera_pos[1], camera_pos[2]),
        make_rotator(0.0, -90.0, 0.0),
    )
    cam.set_actor_label(f"{map_tag}_RoomCamera")
    cam.set_editor_property("enforce_side_on_orientation", True)
    cam.set_editor_property("use_orthographic", False)
    cam.set_editor_property("perspective_fov", cam_fov)
    cam.set_editor_property("lock_aspect_ratio", True)
    cam.apply_camera_settings()
    SPAWNED_ACTORS.append(f"{map_tag}:{cam.get_actor_label()}")

    ps = actor_sub.spawn_actor_from_class(
        unreal.PlayerStart,
        unreal.Vector(spawn_pos[0], spawn_pos[1], spawn_pos[2]),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    ps.set_actor_label(f"{map_tag}_PlayerStart")
    SPAWNED_ACTORS.append(f"{map_tag}:{ps.get_actor_label()}")


def build_gameplay_test_map(asset_sub, level_sub, actor_sub, assets):
    map_path = "/Game/Maps/L_GameplayTest"
    if not level_sub.new_level(map_path):
        raise RuntimeError(f"Failed to create map {map_path}")

    set_world_gamemode(level_sub, assets["bp_gm"].generated_class())
    spawn_lighting(actor_sub, "GT")
    spawn_room_infra(actor_sub, "GT", camera_pos=(250.0, 4200.0, 120.0), cam_fov=45.0, spawn_pos=(-1140.0, 0.0, 100.0))

    cube_mesh = unreal.load_object(None, "/Engine/BasicShapes/Cube.Cube")
    m_perm = assets["m_perm"]
    m_block = assets["m_block"]
    bp_block_cls = assets["bp_block"].generated_class()

    # Permanent Geometry (top surface of main slabs at Z = 0, Y = 0 plane)
    spawn_permanent_box(actor_sub, "GT", "Perm_Floor_Left", (-600.0, 0.0, -50.0), (1600.0, 300.0, 100.0), cube_mesh, m_perm)
    spawn_permanent_box(actor_sub, "GT", "Perm_Wall_LeftBound", (-1450.0, 0.0, 200.0), (100.0, 300.0, 600.0), cube_mesh, m_perm)
    spawn_permanent_box(actor_sub, "GT", "Perm_Wall_200cm_Unjumpable", (-1320.0, 0.0, 100.0), (80.0, 200.0, 200.0), cube_mesh, m_perm)
    spawn_permanent_box(actor_sub, "GT", "Perm_Plat_100cm_Step", (-940.0, 0.0, 50.0), (180.0, 200.0, 100.0), cube_mesh, m_perm)
    spawn_permanent_box(actor_sub, "GT", "Perm_Pillar_EdgeSlideStop", (-260.0, 0.0, 70.0), (60.0, 140.0, 140.0), cube_mesh, m_perm)

    # Pit (X = +200 .. +1090, pit floor top Z = -300 -> 40cm head clearance under suspended bridge bottom Z = -80)
    spawn_permanent_box(actor_sub, "GT", "Perm_PitFloor", (645.0, 0.0, -350.0), (990.0, 300.0, 100.0), cube_mesh, m_perm)
    spawn_permanent_box(actor_sub, "GT", "Perm_PitStep_1", (960.0, 0.0, -250.0), (100.0, 200.0, 100.0), cube_mesh, m_perm)
    spawn_permanent_box(actor_sub, "GT", "Perm_PitStep_2", (1040.0, 0.0, -150.0), (100.0, 200.0, 100.0), cube_mesh, m_perm)

    # Right permanent floor slab & boundary wall
    spawn_permanent_box(actor_sub, "GT", "Perm_Floor_Right", (1495.0, 0.0, -50.0), (810.0, 300.0, 100.0), cube_mesh, m_perm)
    spawn_permanent_box(actor_sub, "GT", "Perm_Wall_RightBound", (1950.0, 0.0, 200.0), (100.0, 300.0, 600.0), cube_mesh, m_perm)

    # Interactive Puzzle Blocks (unique stable BlockIds)
    seen_ids = set()
    G_X = unreal.PuzzleGroup.X
    G_T = unreal.PuzzleGroup.TRIANGLE
    G_O = unreal.PuzzleGroup.CIRCLE

    # Zone 2: Floor-resting edge-slide, narrow block, blocked-left edge-slide
    spawn_puzzle_block(actor_sub, "GT", "Block_X_Narrow_60cm", bp_block_cls, G_X, "GT_X_Narrow", (-700.0, 0.0, 50.0), (60.0, 100.0, 100.0), seen_ids)
    spawn_puzzle_block(actor_sub, "GT", "Block_T_FloorRest_Free", bp_block_cls, G_T, "GT_T_FloorRest_Free", (-490.0, 0.0, 50.0), (160.0, 100.0, 100.0), seen_ids)
    spawn_puzzle_block(actor_sub, "GT", "Block_O_FloorRest_LeftBlocked", bp_block_cls, G_O, "GT_O_FloorRest_LeftBlocked", (-150.0, 0.0, 50.0), (160.0, 100.0, 100.0), seen_ids)

    # Zone 3: Suspended switchable bridge + adjacent touching Blue seam + independent Triangle seam
    spawn_puzzle_block(actor_sub, "GT", "Block_X_Bridge_1", bp_block_cls, G_X, "GT_X_Bridge_1", (340.0, 0.0, -40.0), (240.0, 100.0, 80.0), seen_ids)
    spawn_puzzle_block(actor_sub, "GT", "Block_X_Bridge_2", bp_block_cls, G_X, "GT_X_Bridge_2", (580.0, 0.0, -40.0), (240.0, 100.0, 80.0), seen_ids)
    spawn_puzzle_block(actor_sub, "GT", "Block_T_Adjacent_Seam", bp_block_cls, G_T, "GT_T_Adjacent_Seam", (790.0, 0.0, -40.0), (180.0, 100.0, 80.0), seen_ids)

    # Zone 4: Sibling X blocks (individual Red destruction vs group propagation), Triangle helper step, Circle block, Tall X wall
    spawn_puzzle_block(actor_sub, "GT", "Block_X_Sibling_A", bp_block_cls, G_X, "GT_X_Sibling_A", (1200.0, 0.0, 50.0), (110.0, 100.0, 100.0), seen_ids)
    spawn_puzzle_block(actor_sub, "GT", "Block_X_Sibling_B", bp_block_cls, G_X, "GT_X_Sibling_B", (1370.0, 0.0, 50.0), (110.0, 100.0, 100.0), seen_ids)
    spawn_puzzle_block(actor_sub, "GT", "Block_T_HelperStep", bp_block_cls, G_T, "GT_T_HelperStep", (1530.0, 0.0, 50.0), (110.0, 100.0, 100.0), seen_ids)
    spawn_puzzle_block(actor_sub, "GT", "Block_O_Indep_RedTest", bp_block_cls, G_O, "GT_O_Indep_RedTest", (1690.0, 0.0, 50.0), (110.0, 100.0, 100.0), seen_ids)
    spawn_puzzle_block(actor_sub, "GT", "Block_X_TallWall_200cm", bp_block_cls, G_X, "GT_X_TallWall", (1830.0, 0.0, 100.0), (80.0, 100.0, 200.0), seen_ids)

    if not level_sub.save_current_level():
        raise RuntimeError(f"Failed to save {map_path}")
    CREATED_ASSETS.append(map_path)


def build_persistence_test_map(asset_sub, level_sub, actor_sub, assets):
    map_path = "/Game/Maps/L_PersistenceTest"
    if not level_sub.new_level(map_path):
        raise RuntimeError(f"Failed to create map {map_path}")

    set_world_gamemode(level_sub, assets["bp_gm"].generated_class())
    spawn_lighting(actor_sub, "PT")
    spawn_room_infra(actor_sub, "PT", camera_pos=(0.0, 1800.0, 150.0), cam_fov=45.0, spawn_pos=(-450.0, 0.0, 100.0))

    cube_mesh = unreal.load_object(None, "/Engine/BasicShapes/Cube.Cube")
    m_perm = assets["m_perm"]
    m_block = assets["m_block"]
    bp_block_cls = assets["bp_block"].generated_class()

    spawn_permanent_box(actor_sub, "PT", "Perm_Floor", (0.0, 0.0, -50.0), (1300.0, 300.0, 100.0), cube_mesh, m_perm)
    spawn_permanent_box(actor_sub, "PT", "Perm_Wall_Left", (-700.0, 0.0, 200.0), (100.0, 300.0, 600.0), cube_mesh, m_perm)
    spawn_permanent_box(actor_sub, "PT", "Perm_Wall_Right", (700.0, 0.0, 200.0), (100.0, 300.0, 600.0), cube_mesh, m_perm)

    seen_ids = set()
    spawn_puzzle_block(actor_sub, "PT", "Block_PT_X", bp_block_cls, unreal.PuzzleGroup.X, "PT_X_1", (-150.0, 0.0, 50.0), (120.0, 100.0, 100.0), seen_ids)
    spawn_puzzle_block(actor_sub, "PT", "Block_PT_T", bp_block_cls, unreal.PuzzleGroup.TRIANGLE, "PT_T_1", (50.0, 0.0, 50.0), (120.0, 100.0, 100.0), seen_ids)
    spawn_puzzle_block(actor_sub, "PT", "Block_PT_O", bp_block_cls, unreal.PuzzleGroup.CIRCLE, "PT_O_1", (250.0, 0.0, 50.0), (120.0, 100.0, 100.0), seen_ids)

    if not level_sub.save_current_level():
        raise RuntimeError(f"Failed to save {map_path}")
    CREATED_ASSETS.append(map_path)


def main():
    asset_sub, level_sub, actor_sub, asset_tools = get_subsystems()

    target_assets = [
        "/Game/Core/Input/IA_Move",
        "/Game/Core/Input/IA_Jump",
        "/Game/Core/Input/IMC_JamPuzzle",
        "/Game/Core/Materials/M_PuzzleBlock_Base",
        "/Game/Core/Materials/M_PermanentGeo",
        "/Game/Core/Blueprints/BP_PropertyBlock",
        "/Game/Core/Blueprints/BP_JamPuzzleCharacter",
        "/Game/Core/Blueprints/BP_JamPuzzlePlayerController",
        "/Game/Core/Blueprints/BP_JamPuzzleGameMode",
        "/Game/Maps/L_GameplayTest",
        "/Game/Maps/L_PersistenceTest",
    ]

    existing = check_existing_targets(asset_sub, target_assets)
    allow_overwrite = os.environ.get("JAM_ALLOW_OVERWRITE", "0") == "1"
    if existing and not allow_overwrite:
        unreal.log_warning(
            f"[ABORT] Existing Sprint 1A assets detected ({len(existing)}): {', '.join(existing)}. "
            "Aborting safely to prevent overwriting manually refined assets."
        )
        return

    assets = configure_blueprints_and_save(asset_sub, asset_tools)
    build_gameplay_test_map(asset_sub, level_sub, actor_sub, assets)
    build_persistence_test_map(asset_sub, level_sub, actor_sub, assets)

    unreal.log(f"[SUCCESS] Created/saved {len(CREATED_ASSETS)} Sprint 1A assets/maps:")
    for item in CREATED_ASSETS:
        unreal.log(f"  - {item}")
    unreal.log(f"[SUCCESS] Spawned {len(SPAWNED_ACTORS)} actors across L_GameplayTest and L_PersistenceTest.")


if __name__ == "__main__":
    main()
