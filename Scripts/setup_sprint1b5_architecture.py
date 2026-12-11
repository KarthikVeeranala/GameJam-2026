"""
Deterministic Sprint 1B.5 architectural kit & chamber generator for JamStarter (UE 5.7.4 Editor Python).

Design & Ownership:
- Editor-only script; introduces zero runtime or Shipping dependencies.
- Creates neutral placeholder MaterialInstanceConstants under /Game/Core/Materials/Architecture/
  derived from /Game/Core/Materials/M_PermanentGeo (keeping Developer 2's Content/Art and Content/UI untouched).
- Generates Content/Maps/L_ArchitecturePrototype.umap preserving L_GameplayTest, L_PersistenceTest, and Blank_Empty.
- Organized around reusable grid-aligned module builders (floors, walls, doorways, pillars, recesses,
  and continuous-ramp staircases with NoCollision treads) suitable for future structured room construction.
"""

import math
import os
import sys
import unreal


CREATED_ASSETS = []
SPAWNED_ACTORS = []


def get_subsystems():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    return asset_sub, level_sub, actor_sub, asset_tools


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
    CREATED_ASSETS.append(full_path)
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


def ensure_stairwell_inputs(asset_sub, asset_tools):
    ia_up = ensure_input_action(asset_sub, asset_tools, "/Game/Core/Input", "IA_WallStairwellUp", unreal.InputActionValueType.BOOLEAN)
    ia_down = ensure_input_action(asset_sub, asset_tools, "/Game/Core/Input", "IA_WallStairwellDown", unreal.InputActionValueType.BOOLEAN)

    imc_path = "/Game/Core/Input/IMC_JamPuzzle"
    imc = asset_sub.load_asset(imc_path)
    if imc:
        changed = False
        if ensure_mapping(imc, ia_up, "W"):
            changed = True
        if ensure_mapping(imc, ia_down, "S"):
            changed = True
        if changed:
            asset_sub.save_asset(imc_path, only_if_is_dirty=False)
            unreal.log(f"[UPDATED] Added W/S wall-stairwell mappings to {imc_path}")

    bp_char_path = "/Game/Core/Blueprints/BP_JamPuzzleCharacter"
    bp_char = asset_sub.load_asset(bp_char_path)
    if bp_char:
        char_cdo = unreal.get_default_object(bp_char.generated_class())
        char_cdo.set_editor_property("wall_stairwell_up_action", ia_up)
        char_cdo.set_editor_property("wall_stairwell_down_action", ia_down)
        unreal.BlueprintEditorLibrary.compile_blueprint(bp_char)
        asset_sub.save_asset(bp_char_path, only_if_is_dirty=False)
        unreal.log(f"[UPDATED] Wired W/S wall-stairwell actions on {bp_char_path}")


def ensure_directory(asset_sub, dir_path):
    if not asset_sub.does_directory_exist(dir_path):
        asset_sub.make_directory(dir_path)


def ensure_material_instance(asset_sub, asset_tools, package_path, asset_name, parent_mat, color_rgba, update_existing=False):
    full_path = f"{package_path}/{asset_name}"
    if asset_sub.does_asset_exist(full_path):
        mi = asset_sub.load_asset(full_path)
        if update_existing:
            unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
                mi,
                "Color",
                unreal.LinearColor(color_rgba[0], color_rgba[1], color_rgba[2], color_rgba[3]),
            )
            unreal.MaterialEditingLibrary.update_material_instance(mi)
            asset_sub.save_asset(full_path, only_if_is_dirty=False)
            unreal.log(f"[UPDATED] Updated material instance color {full_path}")
        else:
            unreal.log(f"[SKIP_EXISTS] Reusing material instance {full_path}")
        return mi

    factory = unreal.MaterialInstanceConstantFactoryNew()
    mi = asset_tools.create_asset(asset_name, package_path, unreal.MaterialInstanceConstant, factory)
    if not mi:
        raise RuntimeError(f"Failed to create MaterialInstanceConstant {full_path}")

    mi.set_editor_property("parent", parent_mat)
    unreal.MaterialEditingLibrary.set_material_instance_vector_parameter_value(
        mi,
        "Color",
        unreal.LinearColor(color_rgba[0], color_rgba[1], color_rgba[2], color_rgba[3]),
    )
    unreal.MaterialEditingLibrary.update_material_instance(mi)
    asset_sub.save_asset(full_path, only_if_is_dirty=False)
    CREATED_ASSETS.append(full_path)
    unreal.log(f"[CREATED] {full_path}")
    return mi


def ensure_arch_materials(asset_sub, asset_tools, update_existing=False):
    ensure_directory(asset_sub, "/Game/Core/Materials/Architecture")
    base_perm = asset_sub.load_asset("/Game/Core/Materials/M_PermanentGeo")
    if not base_perm:
        raise RuntimeError("Missing base material /Game/Core/Materials/M_PermanentGeo")

    # Neutral matte slate/stone palette with clear figure-ground separation between
    # gameplay lane, tread surfaces, trim, and deeper architectural recesses.
    return {
        "floor": ensure_material_instance(
            asset_sub, asset_tools, "/Game/Core/Materials/Architecture",
            "MI_Arch_GameplayFloor", base_perm, (0.45, 0.46, 0.48, 1.0), update_existing=update_existing,
        ),
        "trim": ensure_material_instance(
            asset_sub, asset_tools, "/Game/Core/Materials/Architecture",
            "MI_Arch_GameplayTrim", base_perm, (0.60, 0.62, 0.65, 1.0), update_existing=update_existing,
        ),
        "tread": ensure_material_instance(
            asset_sub, asset_tools, "/Game/Core/Materials/Architecture",
            "MI_Arch_StairTread", base_perm, (0.52, 0.54, 0.56, 1.0), update_existing=update_existing,
        ),
        "bg_wall": ensure_material_instance(
            asset_sub, asset_tools, "/Game/Core/Materials/Architecture",
            "MI_Arch_BackgroundWall", base_perm, (0.29, 0.30, 0.33, 1.0), update_existing=update_existing,
        ),
        "bg_recess": ensure_material_instance(
            asset_sub, asset_tools, "/Game/Core/Materials/Architecture",
            "MI_Arch_BackgroundRecess", base_perm, (0.18, 0.19, 0.22, 1.0), update_existing=update_existing,
        ),
    }


def make_rotator(pitch, yaw, roll=0.0):
    r = unreal.Rotator()
    r.pitch = pitch
    r.yaw = yaw
    r.roll = roll
    return r


def configure_mesh_actor(actor, label, cube_mesh, material, scale_xyz, folder, collidable=True, visible=True, hidden_in_game=False):
    actor.set_actor_label(label)
    if folder:
        actor.set_folder_path(folder)
    smc = actor.get_editor_property("static_mesh_component")
    smc.set_editor_property("static_mesh", cube_mesh)
    if material:
        smc.set_material(0, material)
    smc.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
    smc.set_editor_property("visible", visible)
    actor.set_actor_hidden_in_game(hidden_in_game)
    smc.set_editor_property("hidden_in_game", hidden_in_game)

    if collidable:
        smc.set_collision_profile_name("BlockAll")
        smc.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
    else:
        smc.set_collision_profile_name("NoCollision")
        smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        smc.set_editor_property("generate_overlap_events", False)
        if hasattr(smc, "set_can_ever_affect_navigation"):
            smc.set_can_ever_affect_navigation(False)

    actor.set_actor_scale3d(unreal.Vector(scale_xyz[0], scale_xyz[1], scale_xyz[2]))
    SPAWNED_ACTORS.append(label)
    return actor


def spawn_box_bounds(actor_sub, cube_mesh, label, min_x, max_x, min_y, max_y, min_z, max_z, material, folder, collidable=True, visible=True, hidden_in_game=False):
    cx = 0.5 * (min_x + max_x)
    cy = 0.5 * (min_y + max_y)
    cz = 0.5 * (min_z + max_z)
    sx = max(0.01, (max_x - min_x) / 100.0)
    sy = max(0.01, (max_y - min_y) / 100.0)
    sz = max(0.01, (max_z - min_z) / 100.0)
    actor = actor_sub.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector(cx, cy, cz),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    return configure_mesh_actor(actor, label, cube_mesh, material, (sx, sy, sz), folder, collidable=collidable, visible=visible, hidden_in_game=hidden_in_game)


def build_floor_slab(actor_sub, cube_mesh, label, min_x, max_x, min_z, max_z, depth_y=180.0, center_y=0.0, material=None, folder="01_GameplayGeometry", collidable=True):
    half_y = 0.5 * depth_y
    return spawn_box_bounds(
        actor_sub, cube_mesh, label,
        min_x, max_x, center_y - half_y, center_y + half_y, min_z, max_z,
        material, folder, collidable=collidable,
    )


def build_wall(actor_sub, cube_mesh, label, min_x, max_x, min_z, max_z, min_y=-90.0, max_y=90.0, material=None, folder="01_GameplayGeometry", collidable=True):
    return spawn_box_bounds(
        actor_sub, cube_mesh, label,
        min_x, max_x, min_y, max_y, min_z, max_z,
        material, folder, collidable=collidable,
    )


def build_pillar(actor_sub, cube_mesh, label, center_x, center_y, width_x, depth_y, min_z, max_z, material=None, folder="04_VisualDepthArchitecture", collidable=False):
    hx = 0.5 * width_x
    hy = 0.5 * depth_y
    return spawn_box_bounds(
        actor_sub, cube_mesh, label,
        center_x - hx, center_x + hx,
        center_y - hy, center_y + hy,
        min_z, max_z,
        material, folder, collidable=collidable,
    )


def build_doorway(actor_sub, cube_mesh, prefix, min_x, max_x, floor_z, opening_height, lintel_top_z, mat_wall, mat_trim):
    """
    Constructs a framed architectural doorway along X:
    - Solid Y=0 lintel overhead (blocks jumping over the doorway & blocks upper diagonal LOS).
    - Framing jamb pilasters and arch cap recessed just behind Y=-90 (NoCollision) so camera visibility is unobstructed.
    """
    opening_top_z = floor_z + opening_height
    build_wall(
        actor_sub, cube_mesh, f"{prefix}_LintelGameplay",
        min_x, max_x, opening_top_z, lintel_top_z,
        min_y=-90.0, max_y=90.0,
        material=mat_wall, folder="01_GameplayGeometry", collidable=True,
    )
    # Recessed visual jambs and cap behind gameplay lane (zero capsule/camera obstruction)
    build_pillar(
        actor_sub, cube_mesh, f"{prefix}_JambBack_L",
        min_x + 15.0, -110.0, 30.0, 40.0, floor_z, lintel_top_z,
        material=mat_trim, folder="04_VisualDepthArchitecture", collidable=False,
    )
    build_pillar(
        actor_sub, cube_mesh, f"{prefix}_JambBack_R",
        max_x - 15.0, -110.0, 30.0, 40.0, floor_z, lintel_top_z,
        material=mat_trim, folder="04_VisualDepthArchitecture", collidable=False,
    )
    spawn_box_bounds(
        actor_sub, cube_mesh, f"{prefix}_TrimCap",
        min_x - 15.0, max_x + 15.0, -135.0, 65.0, opening_top_z, opening_top_z + 24.0,
        mat_trim, "04_VisualDepthArchitecture", collidable=False,
    )


def build_recess_bay(actor_sub, cube_mesh, prefix, min_x, max_x, min_z, max_z, front_y=-100.0, back_y=-260.0, frame_thick=35.0, mat_recess=None, mat_frame=None):
    """Builds a deep recessed background architectural alcove (strictly NoCollision)."""
    spawn_box_bounds(
        actor_sub, cube_mesh, f"{prefix}_BackPanel",
        min_x, max_x, back_y - 30.0, back_y, min_z, max_z,
        mat_recess, "04_VisualDepthArchitecture", collidable=False,
    )
    spawn_box_bounds(
        actor_sub, cube_mesh, f"{prefix}_Pilaster_L",
        min_x - frame_thick, min_x, back_y, front_y, min_z, max_z,
        mat_frame, "04_VisualDepthArchitecture", collidable=False,
    )
    spawn_box_bounds(
        actor_sub, cube_mesh, f"{prefix}_Pilaster_R",
        max_x, max_x + frame_thick, back_y, front_y, min_z, max_z,
        mat_frame, "04_VisualDepthArchitecture", collidable=False,
    )
    spawn_box_bounds(
        actor_sub, cube_mesh, f"{prefix}_SoffitTop",
        min_x - frame_thick, max_x + frame_thick, back_y, front_y, max_z, max_z + frame_thick,
        mat_frame, "04_VisualDepthArchitecture", collidable=False,
    )


def build_staircase_with_ramp(
    actor_sub,
    cube_mesh,
    prefix,
    x_start,
    z_start,
    x_end,
    z_end,
    step_rise=20.0,
    tread_depth_y=170.0,
    ramp_depth_y=180.0,
    ramp_thickness=40.0,
    base_floor_z=-240.0,
    mat_tread=None,
    mat_base=None,
):
    """
    Constructs a staircase connecting (x_start, z_start) to (x_end, z_end):
    - Visible stepped masonry treads (NoCollision) at ~step_rise vertical increments.
    - Solid masonry skirt beneath steps down to base_floor_z (NoCollision) so stairs read grounded.
    - One continuous angled Box ramp collider (BlockAll, hidden_in_game=True) whose upper plane
      passes tangentially through all outer stair noses so CharacterMovement walks smoothly without
      step-snap camera bobbing.
    """
    dx = x_end - x_start
    dz = z_end - z_start
    run_len = abs(dx)
    rise_len = abs(dz)
    if run_len < 1.0 or rise_len < 1.0:
        raise RuntimeError(f"Invalid staircase span for {prefix}")

    num_steps = max(1, int(round(rise_len / step_rise)))
    actual_rise = dz / float(num_steps)
    actual_run = dx / float(num_steps)

    # 1. Continuous Ramp Collider aligned through outer step noses
    slope_len = math.sqrt(dx * dx + dz * dz)
    dir_x = dx / slope_len
    dir_z = dz / slope_len

    # Upward unit normal in X/Z plane (N.Z > 0) perpendicular to (dir_x, 0, dir_z)
    if dir_x >= 0.0:
        norm_x = -dir_z
        norm_z = dir_x
    else:
        norm_x = dir_z
        norm_z = -dir_x

    mid_top_x = 0.5 * (x_start + x_end)
    mid_top_z = 0.5 * (z_start + z_end)
    ramp_cx = mid_top_x - 0.5 * ramp_thickness * norm_x
    ramp_cz = mid_top_z - 0.5 * ramp_thickness * norm_z

    ramp_rot = unreal.MathLibrary.make_rot_from_xz(
        unreal.Vector(dir_x, 0.0, dir_z),
        unreal.Vector(norm_x, 0.0, norm_z),
    )
    ramp_actor = actor_sub.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector(ramp_cx, 0.0, ramp_cz),
        ramp_rot,
    )
    configure_mesh_actor(
        ramp_actor,
        f"{prefix}_RampCollider",
        cube_mesh,
        mat_base,
        (slope_len / 100.0, ramp_depth_y / 100.0, ramp_thickness / 100.0),
        "02_Staircases",
        collidable=True,
        visible=False,
        hidden_in_game=True,
    )

    # 2. Visible NoCollision stepped treads + supporting masonry blocks down to base_floor_z
    half_y = 0.5 * tread_depth_y
    for i in range(num_steps):
        sx0 = x_start + i * actual_run
        sx1 = sx0 + actual_run
        tread_min_x = min(sx0, sx1)
        tread_max_x = max(sx0, sx1)

        # Align every inner/outer step corner tangentially with Z_ramp (0..20cm below ramp surface, never poking above).
        if dz > 0.0:
            tread_top_z = z_start + i * actual_rise
        else:
            tread_top_z = z_start + (i + 1) * actual_rise

        # Supporting masonry riser body
        riser_bottom = base_floor_z
        if tread_top_z - 8.0 > riser_bottom:
            spawn_box_bounds(
                actor_sub, cube_mesh, f"{prefix}_Body_{i+1}",
                tread_min_x, tread_max_x, -half_y, half_y, riser_bottom, tread_top_z - 6.0,
                mat_base, "02_Staircases", collidable=False,
            )
        # Lighter visual tread cap
        spawn_box_bounds(
            actor_sub, cube_mesh, f"{prefix}_Tread_{i+1}",
            tread_min_x, tread_max_x, -half_y - 4.0, half_y + 4.0, tread_top_z - 6.0, tread_top_z,
            mat_tread, "02_Staircases", collidable=False,
        )

    slope_deg = math.degrees(math.atan2(rise_len, run_len))
    unreal.log(f"[STAIRCASE] {prefix}: {num_steps} treads ({rise_len:.1f} rise / {run_len:.1f} run = {slope_deg:.2f} deg)")


def build_enclosed_wall_stairwell(
    actor_sub,
    cube_mesh,
    prefix,
    bottom_pos,
    top_pos,
    interior_depth_y=-65.0,
    traversal_speed=250.0,
    mat_facade=None,
    mat_trim=None,
    mat_recess=None,
    mat_tread=None,
):
    """
    Constructs a reusable enclosed walk-in wall stairwell connecting bottom_pos -> top_pos:
    - Spawns an AWallStairwellActor (W at bottom doorway ascends, S at top doorway descends).
    - Builds framed open bottom and upper doorway mouths recessed at Y=-15..-120 (NoCollision).
    - Places interior visual stair steps along the wall path (Y=-95..-45, NoCollision) plus a cutaway
      masonry wall facade (Y=-35..-15, NoCollision) with vertical slit windows so the player is seen
      climbing behind the wall facade before emerging onto the upper terrace.
    """
    cpp_sw = unreal.load_object(None, "/Script/JamStarter.WallStairwellActor")
    if not cpp_sw:
        raise RuntimeError("Missing /Script/JamStarter.WallStairwellActor class")

    sw = actor_sub.spawn_actor_from_class(
        cpp_sw,
        unreal.Vector(bottom_pos[0], bottom_pos[1], bottom_pos[2]),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    sw.set_actor_label(f"{prefix}_Actor")
    sw.set_folder_path("02_Staircases")
    top_offset = (
        top_pos[0] - bottom_pos[0],
        top_pos[1] - bottom_pos[1],
        top_pos[2] - bottom_pos[2],
    )
    sw.set_editor_property("top_exit_local_offset", unreal.Vector(top_offset[0], top_offset[1], top_offset[2]))
    sw.set_editor_property("interior_depth_y", interior_depth_y)
    sw.set_editor_property("traversal_speed", traversal_speed)
    sw.set_editor_property("allow_descend_from_top", True)
    SPAWNED_ACTORS.append(f"{prefix}_Actor")

    # Doorway frames (NoCollision recessed alcoves right behind Y=0 lane)
    for tag, dpos in [("BottomDoor", bottom_pos), ("TopDoor", top_pos)]:
        dx, dz = dpos[0], dpos[2]
        # Dark recessed interior mouth
        spawn_box_bounds(
            actor_sub, cube_mesh, f"{prefix}_{tag}_Mouth",
            dx - 38.0, dx + 38.0, -135.0, -45.0, dz, dz + 195.0,
            mat_recess, "04_VisualDepthArchitecture", collidable=False,
        )
        # Left/right jamb pillars + arch lintel
        build_pillar(
            actor_sub, cube_mesh, f"{prefix}_{tag}_Jamb_L",
            dx - 46.0, -40.0, 16.0, 50.0, dz, dz + 205.0,
            material=mat_trim, folder="04_VisualDepthArchitecture", collidable=False,
        )
        build_pillar(
            actor_sub, cube_mesh, f"{prefix}_{tag}_Jamb_R",
            dx + 46.0, -40.0, 16.0, 50.0, dz, dz + 205.0,
            material=mat_trim, folder="04_VisualDepthArchitecture", collidable=False,
        )
        spawn_box_bounds(
            actor_sub, cube_mesh, f"{prefix}_{tag}_Lintel",
            dx - 54.0, dx + 54.0, -65.0, -12.0, dz + 195.0, dz + 216.0,
            mat_trim, "04_VisualDepthArchitecture", collidable=False,
        )

    # Interior diagonal stair steps (NoCollision, visible behind cutaway facade at Y=-95..-45)
    num_steps = max(4, int(round(abs(top_offset[2]) / 24.0)))
    step_dx = top_offset[0] / float(num_steps)
    step_dz = top_offset[2] / float(num_steps)
    for i in range(num_steps):
        x0 = bottom_pos[0] + i * step_dx
        x1 = x0 + step_dx
        sz = bottom_pos[2] + (i + 1) * step_dz
        spawn_box_bounds(
            actor_sub, cube_mesh, f"{prefix}_InnerStep_{i+1}",
            min(x0, x1), max(x0, x1), -98.0, -44.0, sz - 18.0, sz,
            mat_tread, "02_Staircases", collidable=False,
        )

    # Cutaway masonry front facade between bottom and upper doorway with 3 narrow vertical slit windows
    min_fx = min(bottom_pos[0], top_pos[0]) - 20.0
    max_fx = max(bottom_pos[0], top_pos[0]) + 20.0
    span_x = max_fx - min_fx
    num_panels = 4
    slit_w = 22.0
    panel_w = (span_x - (num_panels - 1) * slit_w) / float(num_panels)
    min_fz = min(bottom_pos[2], top_pos[2]) + 10.0
    max_fz = max(bottom_pos[2], top_pos[2]) - 15.0
    for p in range(num_panels):
        px0 = min_fx + p * (panel_w + slit_w)
        px1 = px0 + panel_w
        # Leave lower doorway entry zone clean below z+195 if overlapping bottom doorway X
        spawn_box_bounds(
            actor_sub, cube_mesh, f"{prefix}_CutawayFacade_{p+1}",
            px0, px1, -38.0, -16.0, min_fz + 195.0 if p == num_panels - 1 else min_fz + 35.0, max_fz,
            mat_facade, "04_VisualDepthArchitecture", collidable=False,
        )

    unreal.log(f"[WALL_STAIRWELL] {prefix}: ({bottom_pos[0]:.0f},{bottom_pos[2]:.0f}) -> ({top_pos[0]:.0f},{top_pos[2]:.0f})")
    return sw


def spawn_puzzle_block(actor_sub, bp_block_cls, label, group_enum, block_id, center, dims, seen_ids):
    if block_id in seen_ids:
        raise RuntimeError(f"Duplicate BlockId detected: {block_id}")
    seen_ids.add(block_id)

    block = actor_sub.spawn_actor_from_class(
        bp_block_cls,
        unreal.Vector(center[0], center[1], center[2]),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    block.set_actor_label(label)
    block.set_folder_path("03_PuzzleBlocks")
    block.set_editor_property("group", group_enum)
    block.set_editor_property("block_id", block_id)
    block.set_editor_property("block_dimensions", unreal.Vector(dims[0], dims[1], dims[2]))
    SPAWNED_ACTORS.append(f"{label}[{block_id}]")
    return block


def spawn_chamber_lighting_and_infra(actor_sub):
    # SkyAtmosphere provides real sky bounce for SkyLight SLS_CAPTURED_SCENE so recessed walls read cleanly
    sky_atmo = actor_sub.spawn_actor_from_class(
        unreal.SkyAtmosphere,
        unreal.Vector(0.0, 0.0, 0.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    sky_atmo.set_actor_label("Arch_SkyAtmosphere")
    sky_atmo.set_folder_path("05_LightingAndCamera")

    # Directional sunlight angled through the overhead ceiling skylight cutouts onto stairs and alcoves
    dir_light = actor_sub.spawn_actor_from_class(
        unreal.DirectionalLight,
        unreal.Vector(0.0, 600.0, 900.0),
        make_rotator(-48.0, -78.0, 0.0),
    )
    dir_light.set_actor_label("Arch_DirectionalLight")
    dir_light.set_folder_path("05_LightingAndCamera")
    lc = dir_light.get_editor_property("light_component")
    lc.set_editor_property("intensity", 4.5)
    lc.set_editor_property("light_color", unreal.Color(255, 245, 228, 255))
    lc.set_editor_property("cast_shadows", True)

    sky_light = actor_sub.spawn_actor_from_class(
        unreal.SkyLight,
        unreal.Vector(0.0, 0.0, 700.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    sky_light.set_actor_label("Arch_SkyLight")
    sky_light.set_folder_path("05_LightingAndCamera")
    sc = sky_light.get_editor_property("light_component")
    sc.set_editor_property("intensity", 2.2)
    sc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)

    # Gentle shadow-free architectural fill lights along +Y so chamber geometry stays readable without harsh blowout
    for tag, fx in [("L", -550.0), ("R", 520.0)]:
        fill = actor_sub.spawn_actor_from_class(
            unreal.PointLight,
            unreal.Vector(fx, 450.0, 320.0),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        fill.set_actor_label(f"Arch_AmbientFill_{tag}")
        fill.set_folder_path("05_LightingAndCamera")
        fc = fill.get_editor_property("point_light_component")
        fc.set_editor_property("intensity", 120.0)
        fc.set_editor_property("attenuation_radius", 2400.0)
        fc.set_editor_property("light_color", unreal.Color(235, 242, 255, 255))
        fc.set_editor_property("cast_shadows", False)

    # Subtle warm highlight in Destination Archway (kept soft to avoid overexposure)
    goal_light = actor_sub.spawn_actor_from_class(
        unreal.PointLight,
        unreal.Vector(1220.0, -100.0, 390.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    goal_light.set_actor_label("Arch_DestinationAlcoveLight")
    goal_light.set_folder_path("05_LightingAndCamera")
    gc = goal_light.get_editor_property("point_light_component")
    gc.set_editor_property("intensity", 180.0)
    gc.set_editor_property("attenuation_radius", 480.0)
    gc.set_editor_property("light_color", unreal.Color(255, 230, 185, 255))
    gc.set_editor_property("cast_shadows", False)

    cpp_rm = unreal.load_object(None, "/Script/JamStarter.RoomManager")
    cpp_cam = unreal.load_object(None, "/Script/JamStarter.RoomCameraActor")

    rm = actor_sub.spawn_actor_from_class(cpp_rm, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
    rm.set_actor_label("Arch_RoomManager")
    rm.set_folder_path("05_LightingAndCamera")

    cam = actor_sub.spawn_actor_from_class(
        cpp_cam,
        unreal.Vector(-1110.0, 1250.0, 200.0),
        make_rotator(0.0, -90.0, 0.0),
    )
    cam.set_actor_label("Arch_RoomCamera")
    cam.set_folder_path("05_LightingAndCamera")
    cam.set_editor_property("enforce_side_on_orientation", True)
    cam.set_editor_property("use_orthographic", False)
    cam.set_editor_property("perspective_fov", 45.0)
    cam.set_editor_property("lock_aspect_ratio", True)
    cam.set_editor_property("follow_target", True)
    cam.set_editor_property("follow_distance_y", 1250.0)
    cam.set_editor_property("follow_offset_z", 80.0)
    cam.set_editor_property("clamp_to_room_bounds", True)
    cam.set_editor_property("room_min_x", -820.0)
    cam.set_editor_property("room_max_x", 920.0)
    cam.set_editor_property("room_min_z", -60.0)
    cam.set_editor_property("room_max_z", 430.0)
    cam.set_editor_property("overview_distance_y", 3150.0)
    cam.set_editor_property("overview_offset_z", 140.0)
    cam.set_editor_property("overview_min_x", -550.0)
    cam.set_editor_property("overview_max_x", 600.0)
    cam.apply_camera_settings()

    # PlayerStart on Left Entry Terrace (top Z = +120 -> spawn at Z = +212)
    ps = actor_sub.spawn_actor_from_class(
        unreal.PlayerStart,
        unreal.Vector(-1110.0, 0.0, 212.0),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    ps.set_actor_label("Arch_PlayerStart")
    ps.set_folder_path("05_LightingAndCamera")


def build_architecture_prototype_map(asset_sub, level_sub, actor_sub, mats, rebuild=False):
    map_path = "/Game/Maps/L_ArchitecturePrototype"
    if asset_sub.does_asset_exist(map_path):
        if not rebuild:
            unreal.log(f"[SKIP_EXISTS] {map_path} already exists (pass --rebuild to regenerate cleanly).")
            return False
        unreal.log(f"[REBUILD] Deleting existing {map_path} before clean regeneration...")
        level_sub.load_level("/Game/Levels/Blank_Empty")
        if not asset_sub.delete_asset(map_path):
            raise RuntimeError(f"Failed to delete existing {map_path}")

    if not level_sub.new_level(map_path):
        raise RuntimeError(f"Failed to create map {map_path}")

    bp_gm = asset_sub.load_asset("/Game/Core/Blueprints/BP_JamPuzzleGameMode")
    bp_block = asset_sub.load_asset("/Game/Core/Blueprints/BP_PropertyBlock")
    if not bp_gm or not bp_block:
        raise RuntimeError("Missing BP_JamPuzzleGameMode or BP_PropertyBlock")

    level = level_sub.get_current_level()
    world = level.get_outer()
    world.get_world_settings().set_editor_property("default_game_mode", bp_gm.generated_class())

    cube_mesh = unreal.load_object(None, "/Engine/BasicShapes/Cube.Cube")
    spawn_chamber_lighting_and_infra(actor_sub)

    # =========================================================================
    # 01_GameplayGeometry (Y = -90 .. +90, BlockAll -> walkable floors, walls, baffles)
    # =========================================================================
    m_floor = mats["floor"]
    m_trim = mats["trim"]
    m_tread = mats["tread"]
    m_bg = mats["bg_wall"]
    m_rec = mats["bg_recess"]

    # Outer chamber perimeter framing walls
    build_wall(actor_sub, cube_mesh, "Perm_BoundaryWall_Left", -1340.0, -1240.0, -300.0, 620.0, min_y=-240.0, max_y=120.0, material=m_floor, collidable=True)
    build_wall(actor_sub, cube_mesh, "Perm_BoundaryWall_Right", 1340.0, 1440.0, -300.0, 620.0, min_y=-240.0, max_y=120.0, material=m_floor, collidable=True)

    # Zone 1: Left Entry Terrace (top Z = +120) + Descent Staircase + Lower Gallery (top Z = 0)
    build_floor_slab(actor_sub, cube_mesh, "Perm_Terrace_LeftEntry", -1240.0, -980.0, -280.0, 120.0, depth_y=180.0, material=m_floor)
    build_staircase_with_ramp(
        actor_sub, cube_mesh, "Stair_LeftGallery",
        x_start=-980.0, z_start=120.0, x_end=-740.0, z_end=0.0,
        step_rise=20.0, base_floor_z=-280.0, mat_tread=m_tread, mat_base=m_floor,
    )
    build_floor_slab(actor_sub, cube_mesh, "Perm_Floor_LowerGallery", -740.0, -480.0, -280.0, 0.0, depth_y=180.0, material=m_floor)

    # Upper Left Architectural Balcony (Z = +315..+345, clears Stair_LeftGallery by >= 195 cm headroom)
    # Accessed by pressing W at the lower wall doorway (-660, 0) to walk up inside the cutaway wall stairwell -> (-890, +345)
    build_floor_slab(actor_sub, cube_mesh, "Perm_Balcony_LeftUpper", -960.0, -580.0, 315.0, 345.0, depth_y=180.0, material=m_trim)
    build_enclosed_wall_stairwell(
        actor_sub, cube_mesh, "WallStairwell_LeftUpper",
        bottom_pos=(-660.0, 0.0, 0.0), top_pos=(-890.0, 0.0, 345.0),
        interior_depth_y=-65.0, traversal_speed=250.0,
        mat_facade=m_bg, mat_trim=m_trim, mat_recess=m_rec, mat_tread=m_tread,
    )

    # Zone 2: Central Sunken Court (floor Z = -200, Left Recovery Plinth Z = -100) + Overhead LOS Baffle
    build_floor_slab(actor_sub, cube_mesh, "Perm_Floor_SunkenCourt", -480.0, 20.0, -280.0, -200.0, depth_y=180.0, material=m_floor)
    build_floor_slab(actor_sub, cube_mesh, "Perm_Step_SunkenRecoveryLeft", -480.0, -380.0, -200.0, -100.0, depth_y=170.0, material=m_trim)
    build_wall(actor_sub, cube_mesh, "Perm_OverheadLOSBaffle_Center", -260.0, -100.0, 200.0, 560.0, min_y=-90.0, max_y=90.0, material=m_trim, collidable=True)

    # Zone 3: Center-Right Safe Landing (Z = 0) -> Ascent Staircase -> Mid-Right Terrace (Z = +120)
    build_floor_slab(actor_sub, cube_mesh, "Perm_Floor_CenterRight", 20.0, 220.0, -280.0, 0.0, depth_y=180.0, material=m_floor)
    build_staircase_with_ramp(
        actor_sub, cube_mesh, "Stair_CenterRight",
        x_start=220.0, z_start=0.0, x_end=460.0, z_end=120.0,
        step_rise=20.0, base_floor_z=-280.0, mat_tread=m_tread, mat_base=m_floor,
    )
    build_floor_slab(actor_sub, cube_mesh, "Perm_Terrace_MidRight", 460.0, 1080.0, -280.0, 120.0, depth_y=180.0, material=m_floor)

    # Framed Doorway at X = 560..640 (leaves 100 cm flat landing after stairs; opening Z = 120..360, overhead lintel 360..620)
    build_doorway(
        actor_sub, cube_mesh, "Door_MidRight",
        min_x=560.0, max_x=640.0, floor_z=120.0, opening_height=240.0, lintel_top_z=620.0,
        mat_wall=m_floor, mat_trim=m_trim,
    )

    # Elevated Recess Shelves for linked siblings (Triangle sibling & Circle sibling)
    build_floor_slab(actor_sub, cube_mesh, "Perm_Shelf_TriangleRecess", 180.0, 340.0, 310.0, 350.0, depth_y=150.0, material=m_trim)
    build_floor_slab(actor_sub, cube_mesh, "Perm_Shelf_CircleUpper", 780.0, 940.0, 360.0, 400.0, depth_y=150.0, material=m_trim)

    # Zone 4: Upper Destination Terrace (Z = +260, 140 cm above MidRight Terrace -> needs 100cm Blue Circle step)
    build_floor_slab(actor_sub, cube_mesh, "Perm_Terrace_UpperDestination", 1080.0, 1340.0, -280.0, 260.0, depth_y=180.0, material=m_floor)

    # =========================================================================
    # 04_VisualDepthArchitecture (Y <= -95, strictly NoCollision -> diorama depth & skylights)
    # =========================================================================
    # Main architectural back wall behind gameplay lane
    spawn_box_bounds(
        actor_sub, cube_mesh, "Arch_BackWall_Main",
        -1340.0, 1440.0, -320.0, -260.0, -300.0, 620.0,
        m_bg, "04_VisualDepthArchitecture", collidable=False,
    )
    # Recessed lower back masonry panel (recessed floor depth visually continuous beneath sunken pit)
    spawn_box_bounds(
        actor_sub, cube_mesh, "Arch_BackFloor_DepthApron",
        -1240.0, 1340.0, -260.0, -90.0, -280.0, -200.0,
        m_rec, "04_VisualDepthArchitecture", collidable=False,
    )

    # Framing architectural recesses (Left Entry Portal, Center Court Bay, Mid-Right Triangle Recess, Destination Portal)
    build_recess_bay(actor_sub, cube_mesh, "Recess_LeftEntryPortal", -1170.0, -1050.0, 120.0, 340.0, mat_recess=m_rec, mat_frame=m_bg)
    build_recess_bay(actor_sub, cube_mesh, "Recess_CenterCourtBay", -340.0, -40.0, -200.0, 440.0, mat_recess=m_rec, mat_frame=m_bg)
    build_recess_bay(actor_sub, cube_mesh, "Recess_TriangleAlcove", 180.0, 340.0, 200.0, 480.0, mat_recess=m_rec, mat_frame=m_bg)
    build_recess_bay(actor_sub, cube_mesh, "Recess_RightPushGallery", 700.0, 1020.0, 120.0, 460.0, mat_recess=m_rec, mat_frame=m_bg)
    build_recess_bay(actor_sub, cube_mesh, "Recess_DestinationPortal", 1150.0, 1280.0, 260.0, 490.0, mat_recess=m_trim, mat_frame=m_bg)

    # Structural pilasters dividing architectural bays along Y = -110..-260
    for idx, px in enumerate([-990.0, -470.0, 30.0, 470.0, 1070.0]):
        build_pillar(
            actor_sub, cube_mesh, f"Arch_BackPilaster_{idx+1}",
            px, -170.0, 50.0, 140.0, -280.0, 560.0,
            material=m_trim, folder="04_VisualDepthArchitecture", collidable=False,
        )

    # Ceiling / Skylight Roof Beams (Z = 560..620, open skylights at [-960..-300] and [140..1020] for directional sunlight)
    spawn_box_bounds(actor_sub, cube_mesh, "Arch_Ceiling_Left", -1340.0, -960.0, -320.0, 95.0, 560.0, 620.0, m_bg, "04_VisualDepthArchitecture", collidable=False)
    spawn_box_bounds(actor_sub, cube_mesh, "Arch_Ceiling_Center", -300.0, 140.0, -320.0, 95.0, 560.0, 620.0, m_bg, "04_VisualDepthArchitecture", collidable=False)
    spawn_box_bounds(actor_sub, cube_mesh, "Arch_Ceiling_Right", 1020.0, 1440.0, -320.0, 95.0, 560.0, 620.0, m_bg, "04_VisualDepthArchitecture", collidable=False)
    # Skylight rear perimeter lintels
    spawn_box_bounds(actor_sub, cube_mesh, "Arch_SkylightBackHeader_L", -960.0, -300.0, -320.0, -220.0, 560.0, 620.0, m_trim, "04_VisualDepthArchitecture", collidable=False)
    spawn_box_bounds(actor_sub, cube_mesh, "Arch_SkylightBackHeader_R", 140.0, 1020.0, -320.0, -220.0, 560.0, 620.0, m_trim, "04_VisualDepthArchitecture", collidable=False)

    # Subtle foreground floor skirt (Y = +90..+120, strictly below walkable Z so camera view is 100% clear)
    spawn_box_bounds(actor_sub, cube_mesh, "Arch_ForeApron_Left", -1240.0, -480.0, 90.0, 118.0, -280.0, -6.0, m_bg, "04_VisualDepthArchitecture", collidable=False)
    spawn_box_bounds(actor_sub, cube_mesh, "Arch_ForeApron_Right", 20.0, 1340.0, 90.0, 118.0, -280.0, -6.0, m_bg, "04_VisualDepthArchitecture", collidable=False)

    # =========================================================================
    # 03_PuzzleBlocks (Authoritative Neutral inheritance via ARoomManager + unique BlockIds)
    # =========================================================================
    bp_block_cls = bp_block.generated_class()
    group_enum = unreal.PuzzleGroup
    seen_ids = set()

    # Group X: Small control cube on Left Lower Gallery + Large Bridge over Sunken Court
    spawn_puzzle_block(actor_sub, bp_block_cls, "Arch_X_Control", group_enum.X, "Arch_X_Control", (-560.0, 0.0, 40.0), (80.0, 100.0, 80.0), seen_ids)
    spawn_puzzle_block(actor_sub, bp_block_cls, "Arch_X_Bridge", group_enum.X, "Arch_X_Bridge", (-180.0, 0.0, -25.0), (400.0, 100.0, 50.0), seen_ids)

    # Group Triangle: Tall doorway barrier sealed under lintel + elevated recessed sibling
    spawn_puzzle_block(actor_sub, bp_block_cls, "Arch_T_DoorBarrier", group_enum.TRIANGLE, "Arch_T_DoorBarrier", (600.0, 0.0, 220.0), (80.0, 100.0, 200.0), seen_ids)
    spawn_puzzle_block(actor_sub, bp_block_cls, "Arch_T_RecessSibling", group_enum.TRIANGLE, "Arch_T_RecessSibling", (260.0, 0.0, 400.0), (100.0, 100.0, 100.0), seen_ids)

    # Group Circle: Grounded Green push/pull crate on Mid-Right Terrace + elevated shelf sibling
    spawn_puzzle_block(actor_sub, bp_block_cls, "Arch_O_PushCrate", group_enum.CIRCLE, "Arch_O_PushCrate", (820.0, 0.0, 170.0), (100.0, 100.0, 100.0), seen_ids)
    spawn_puzzle_block(actor_sub, bp_block_cls, "Arch_O_UpperSibling", group_enum.CIRCLE, "Arch_O_UpperSibling", (860.0, 0.0, 440.0), (80.0, 100.0, 80.0), seen_ids)

    if not level_sub.save_current_level():
        raise RuntimeError(f"Failed to save {map_path}")

    unreal.log(f"[SAVED] Generated {map_path} with {len(SPAWNED_ACTORS)} actors and {len(seen_ids)} unique puzzle blocks.")
    return True


def main():
    rebuild = ("--rebuild" in sys.argv) or (os.environ.get("JAM_REBUILD_ARCH") == "1")
    asset_sub, level_sub, actor_sub, asset_tools = get_subsystems()
    ensure_stairwell_inputs(asset_sub, asset_tools)
    mats = ensure_arch_materials(asset_sub, asset_tools, update_existing=rebuild)
    build_architecture_prototype_map(asset_sub, level_sub, actor_sub, mats, rebuild=rebuild)
    unreal.log("[SUCCESS_1B5] Sprint 1B.5 architectural prototype setup complete.")


if __name__ == "__main__":
    main()
