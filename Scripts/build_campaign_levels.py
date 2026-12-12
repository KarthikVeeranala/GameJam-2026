"""
Deterministic Campaign Level Builder for JamStarter (UE 5.7.4 Editor Python).

Reads validated JSON recipes from Campaign/L_LevelXX.json (via Campaign/campaign_manifest.json)
and builds production /Game/Maps/L_LevelXX.umap assets using:
- Developer 2's sunlit cut-limestone architectural materials (/Game/Art/Materials/MI_Stone_*)
  and static meshes (/Game/Art/Environment/Meshes/SM_Arch_*).
- Strict separation between BlockAll gameplay collision (01_GameplayGeometry) and
  NoCollision architectural depth (04_VisualDepthArchitecture).
- Reusable C++ / Blueprint gameplay actors (BP_JamPuzzleGameMode, BP_PropertyBlock,
  RoomManager, RoomCameraActor, PuzzlePressurePlate, MechanicalGateActor, WallStairwellActor,
  RoomHazardVolume, TutorialTriggerVolume, RoomExitActor).

Never modifies unowned maps (Blank_Empty, L_GameplayTest, L_PersistenceTest,
L_ArchitecturePrototype, L_AdvancedMechanismsTest, Dev2_AssetShowcase).
"""

import json
import os
import sys
import unreal

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
REPO_ROOT = os.path.dirname(SCRIPT_DIR)
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import setup_sprint1b5_architecture as arch
import validate_campaign as validator

ALLOWED_OWNED_MAP_PREFIX = "/Game/Maps/L_Level"

PROPERTY_BIT_MAP = {
    "Red": 1,
    "Blue": 2,
    "Green": 4,
}

GROUP_ENUM_MAP = {
    "X": unreal.PuzzleGroup.X,
    "Triangle": unreal.PuzzleGroup.TRIANGLE,
    "Circle": unreal.PuzzleGroup.CIRCLE,
}

PLATE_MODE_MAP = {
    "Hold": unreal.PressurePlateMode.HOLD,
    "Latch": unreal.PressurePlateMode.LATCH,
    "Timed": unreal.PressurePlateMode.TIMED,
}

COND_MODE_MAP = {
    "AllActive": unreal.MechanismConditionMode.ALL_ACTIVE,
    "AnyActive": unreal.MechanismConditionMode.ANY_ACTIVE,
}


def load_limestone_kit(asset_sub):
    """Loads Dev 2 limestone PBR materials and architectural static meshes with safe fallbacks."""
    fallback_mats = arch.ensure_arch_materials(asset_sub, unreal.AssetToolsHelpers.get_asset_tools(), update_existing=False)

    def load_or(path, fallback):
        asset = asset_sub.load_asset(path) if asset_sub.does_asset_exist(path) else None
        return asset if asset else fallback

    mats = {
        "floor": load_or("/Game/Art/Materials/MI_Stone_FloorSlab", fallback_mats["floor"]),
        "wall": load_or("/Game/Art/Materials/MI_Stone_AshlarWall", fallback_mats["bg_wall"]),
        "trim": load_or("/Game/Art/Materials/MI_Stone_LimestoneTrim", fallback_mats["trim"]),
        "tread": load_or("/Game/Art/Materials/MI_Stone_StairTread", fallback_mats["tread"]),
        "door_panel": load_or("/Game/Art/Materials/MI_Stone_DoorPanel", fallback_mats["trim"]),
        "recess": load_or("/Game/Art/Materials/MI_Stone_AshlarWall", fallback_mats["bg_recess"]),
    }

    meshes = {
        "cube": asset_sub.load_asset("/Engine/BasicShapes/Cube.Cube"),
        "pillar": asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Pillar"),
        "balustrade": asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Balustrade"),
        "archway": asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Archway"),
        "doorframe": asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Doorframe"),
        "recess_frame": asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_RecessFrame"),
    }
    return mats, meshes


def spawn_nocollision_sm(actor_sub, label, static_mesh, pos, scale=(1.0, 1.0, 1.0), rot=(0.0, 0.0, 0.0), folder="04_VisualDepthArchitecture", material_override=None):
    if not static_mesh:
        unreal.log_warning(f"[LevelBuilder] Missing decorative mesh for {label}, skipping.")
        return None
    actor = actor_sub.spawn_actor_from_class(
        unreal.StaticMeshActor,
        unreal.Vector(pos[0], pos[1], pos[2]),
        unreal.Rotator(pitch=rot[0], yaw=rot[1], roll=rot[2]),
    )
    actor.set_actor_label(label)
    actor.set_folder_path(folder)
    smc = actor.get_editor_property("static_mesh_component")
    smc.set_editor_property("static_mesh", static_mesh)
    if material_override:
        smc.set_material(0, material_override)
    smc.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
    smc.set_collision_profile_name("NoCollision")
    smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    smc.set_editor_property("generate_overlap_events", False)
    if hasattr(smc, "set_can_ever_affect_navigation"):
        smc.set_can_ever_affect_navigation(False)
    actor.set_actor_scale3d(unreal.Vector(scale[0], scale[1], scale[2]))
    return actor


def mask_from_list(prop_names):
    total = 0
    for p in prop_names:
        if p in PROPERTY_BIT_MAP:
            total |= PROPERTY_BIT_MAP[p]
    return total


def build_level_from_recipe(recipe_path, manifest_room=None):
    with open(recipe_path, "r", encoding="utf-8") as f:
        recipe = json.load(f)

    map_path = recipe["map_path"]
    if not map_path.startswith(ALLOWED_OWNED_MAP_PREFIX):
        raise RuntimeError(f"Refusing to overwrite non-campaign map '{map_path}'")

    # Static geometry check before generating Unreal assets
    static_errs, static_warns = validator.validate_static_geometry(recipe)
    for w in static_warns:
        unreal.log_warning(f"[LevelBuilder:{recipe['level_id']}] {w}")
    if static_errs:
        raise RuntimeError(f"Static geometry validation failed for {recipe['level_id']}: {static_errs}")

    asset_sub, level_sub, actor_sub, asset_tools = arch.get_subsystems()
    # Confirm Sprint 1B.5 W/S inputs exist without modifying or re-saving BP_JamPuzzleCharacter.uasset
    if not asset_sub.does_asset_exist("/Game/Core/Input/IA_WallStairwellUp") or not asset_sub.does_asset_exist("/Game/Core/Input/IA_WallStairwellDown"):
        arch.ensure_stairwell_inputs(asset_sub, asset_tools)
    mats, meshes = load_limestone_kit(asset_sub)
    cube_mesh = meshes["cube"]

    bp_block_cls = asset_sub.load_asset("/Game/Core/Blueprints/BP_PropertyBlock").generated_class()
    bp_gm_cls = asset_sub.load_asset("/Game/Core/Blueprints/BP_JamPuzzleGameMode").generated_class()

    if asset_sub.does_asset_exist(map_path):
        if not level_sub.load_level(map_path):
            raise RuntimeError(f"Failed to load existing map {map_path}")
        preserved_classes = {"WorldSettings", "DefaultPhysicsVolume", "Brush", "AbstractNavData", "RecastNavMesh"}
        for existing_actor in list(actor_sub.get_all_level_actors()):
            if existing_actor and existing_actor.get_class().get_name() not in preserved_classes:
                actor_sub.destroy_actor(existing_actor)
    else:
        if not level_sub.new_level(map_path):
            raise RuntimeError(f"Failed to create map {map_path}")

    level = level_sub.get_current_level()
    world = level.get_outer()
    if world and bp_gm_cls:
        ws = world.get_world_settings()
        ws.set_editor_property("default_game_mode", bp_gm_cls)

    # 1. Room Manager
    rm_cfg = recipe["room_manager"]
    rm_pos = rm_cfg["position"]
    rm = actor_sub.spawn_actor_from_class(unreal.RoomManager, unreal.Vector(rm_pos[0], rm_pos[1], rm_pos[2]), unreal.Rotator(0.0, 0.0, 0.0))
    rm.set_actor_label(rm_cfg.get("label", f"{recipe['level_id']}_RoomManager"))
    rm.set_folder_path("05_LightingAndCamera")
    rm.set_editor_property("room_id", rm_cfg["room_id"])
    rm.set_editor_property("room_display_name", unreal.Text(rm_cfg["room_display_name"]))
    rm.set_editor_property("room_objective", unreal.Text(rm_cfg["room_objective"]))
    rm.set_editor_property("enable_kill_z_failure", bool(rm_cfg.get("enable_kill_z_failure", True)))
    rm.set_editor_property("kill_z_threshold", float(rm_cfg.get("kill_z_threshold", -500.0)))
    if rm_cfg.get("override_allowed_properties", False):
        rm.set_editor_property("override_allowed_properties", True)
        rm.set_editor_property("allowed_properties_override_mask", mask_from_list(rm_cfg.get("allowed_properties", ["Blue"])))

    # 2. Player Start
    ps_cfg = recipe["player_start"]
    ps_pos = ps_cfg["position"]
    ps = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(ps_pos[0], ps_pos[1], ps_pos[2]), unreal.Rotator(0.0, 0.0, 0.0))
    ps.set_actor_label(ps_cfg.get("label", f"{recipe['level_id']}_PlayerStart"))
    ps.set_folder_path("05_LightingAndCamera")

    # 3. Camera
    cam_cfg = recipe["camera"]
    cam_pos = cam_cfg["position"]
    cam = actor_sub.spawn_actor_from_class(
        unreal.RoomCameraActor,
        unreal.Vector(cam_pos[0], cam_pos[1], cam_pos[2]),
        unreal.Rotator(pitch=0.0, yaw=-90.0, roll=0.0),
    )
    cam.set_actor_label(cam_cfg.get("label", f"{recipe['level_id']}_RoomCamera"))
    cam.set_folder_path("05_LightingAndCamera")
    cam.set_editor_property("follow_distance_y", float(cam_cfg.get("follow_distance_y", 1250.0)))
    cam.set_editor_property("follow_offset_z", float(cam_cfg.get("follow_offset_z", 80.0)))
    cam.set_editor_property("room_min_x", float(cam_cfg["room_min_x"]))
    cam.set_editor_property("room_max_x", float(cam_cfg["room_max_x"]))
    cam.set_editor_property("room_min_z", float(cam_cfg["room_min_z"]))
    cam.set_editor_property("room_max_z", float(cam_cfg["room_max_z"]))
    cam.set_editor_property("overview_distance_y", float(cam_cfg.get("overview_distance_y", 2600.0)))
    cam.set_editor_property("overview_offset_z", float(cam_cfg.get("overview_offset_z", 100.0)))
    cam.set_editor_property("overview_min_x", float(cam_cfg["overview_min_x"]))
    cam.set_editor_property("overview_max_x", float(cam_cfg["overview_max_x"]))
    cam.apply_camera_settings()

    # 4. Sunlit Limestone Diorama Lighting
    light_cfg = recipe.get("lighting", {})
    sky_atmo = actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 500.0), unreal.Rotator(0.0, 0.0, 0.0))
    sky_atmo.set_actor_label(f"{recipe['level_id']}_SkyAtmosphere")
    sky_atmo.set_folder_path("05_LightingAndCamera")

    dir_light = actor_sub.spawn_actor_from_class(
        unreal.DirectionalLight,
        unreal.Vector(0.0, 400.0, 650.0),
        unreal.Rotator(pitch=float(light_cfg.get("sun_pitch", -46.0)), yaw=float(light_cfg.get("sun_yaw", -72.0)), roll=0.0),
    )
    dir_light.set_actor_label(f"{recipe['level_id']}_SunLight")
    dir_light.set_folder_path("05_LightingAndCamera")
    dl_comp = dir_light.get_editor_property("light_component")
    dl_comp.set_editor_property("intensity", float(light_cfg.get("sun_intensity", 4.5)))

    sky_light = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0.0, 0.0, 420.0), unreal.Rotator(0.0, 0.0, 0.0))
    sky_light.set_actor_label(f"{recipe['level_id']}_SkyLight")
    sky_light.set_folder_path("05_LightingAndCamera")
    sl_comp = sky_light.get_editor_property("light_component")
    sl_comp.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)
    sl_comp.set_editor_property("intensity", float(light_cfg.get("sky_intensity", 2.0)))

    # Soft shadow-free chamber fill lights along +Y so recessed masonry and lower galleries remain crisp
    bounds_cfg = recipe.get("bounds", {})
    b_min_x = float(bounds_cfg.get("min_x", -900.0))
    b_max_x = float(bounds_cfg.get("max_x", 900.0))
    fill_mid_x = 0.5 * (b_min_x + b_max_x)
    fill_span = max(300.0, 0.30 * (b_max_x - b_min_x))
    for tag, fx in (("L", fill_mid_x - fill_span), ("R", fill_mid_x + fill_span)):
        fill = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(fx, 450.0, 320.0), unreal.Rotator(0.0, 0.0, 0.0))
        fill.set_actor_label(f"{recipe['level_id']}_AmbientFill_{tag}")
        fill.set_folder_path("05_LightingAndCamera")
        fc = fill.get_editor_property("point_light_component")
        fc.set_editor_property("intensity", 120.0)
        fc.set_editor_property("attenuation_radius", 2600.0)
        fc.set_editor_property("light_color", unreal.Color(235, 242, 255, 255))
        fc.set_editor_property("cast_shadows", False)

    # 5. Functional Floors & Walls (01_GameplayGeometry, BlockAll)
    for fl in recipe.get("floors", []):
        mat = mats.get(fl.get("material", "floor"), mats["floor"])
        arch.spawn_box_bounds(
            actor_sub, cube_mesh, fl["label"],
            float(fl["min_x"]), float(fl["max_x"]),
            float(fl.get("min_y", -100.0)), float(fl.get("max_y", 100.0)),
            float(fl["min_z"]), float(fl["max_z"]),
            mat, "01_GameplayGeometry", collidable=True,
        )

    for wl in recipe.get("walls", []):
        mat = mats.get(wl.get("material", "wall"), mats["wall"])
        arch.spawn_box_bounds(
            actor_sub, cube_mesh, wl["label"],
            float(wl["min_x"]), float(wl["max_x"]),
            float(wl.get("min_y", -100.0)), float(wl.get("max_y", 100.0)),
            float(wl["min_z"]), float(wl["max_z"]),
            mat, "01_GameplayGeometry", collidable=True,
        )

    for dw in recipe.get("doorways", []):
        arch.build_doorway(
            actor_sub, cube_mesh, dw["label"],
            float(dw["min_x"]), float(dw["max_x"]),
            float(dw["floor_z"]), float(dw.get("opening_height", 240.0)), float(dw["lintel_top_z"]),
            mats["wall"], mats["trim"],
        )

    for st in recipe.get("staircases", []):
        arch.build_staircase_with_ramp(
            actor_sub, cube_mesh, st["label"],
            float(st["x_start"]), float(st["z_start"]),
            float(st["x_end"]), float(st["z_end"]),
            step_rise=float(st.get("step_rise", 20.0)),
            base_floor_z=float(st.get("base_floor_z", min(st["z_start"], st["z_end"]) - 40.0)),
            mat_tread=mats["tread"], mat_base=mats["wall"],
        )

    for ws_cfg in recipe.get("wall_stairwells", []):
        bpos = ws_cfg["bottom_threshold"]
        tpos = ws_cfg["top_threshold"]
        lbl = ws_cfg["label"]
        sw = actor_sub.spawn_actor_from_class(
            unreal.WallStairwellActor,
            unreal.Vector(float(bpos[0]), float(bpos[1]), float(bpos[2])),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        sw.set_actor_label(lbl)
        sw.set_folder_path("02_Staircases")
        sw.set_editor_property("top_exit_local_offset", unreal.Vector(tpos[0] - bpos[0], tpos[1] - bpos[1], tpos[2] - bpos[2]))
        sw.set_editor_property("allow_descend_from_top", bool(ws_cfg.get("allow_descend_from_top", True)))
        if ws_cfg.get("input_plate_ids"):
            sw.set_editor_property("require_mechanism_activation", True)
            recv = sw.get_mechanism_receiver()
            if recv:
                recv.set_editor_property("mechanism_id", ws_cfg.get("mechanism_id", lbl))
                recv.set_editor_property("input_plate_ids", ws_cfg["input_plate_ids"])
                recv.set_editor_property("condition_mode", COND_MODE_MAP.get(ws_cfg.get("condition_mode", "AllActive"), unreal.MechanismConditionMode.ALL_ACTIVE))

        # Sculpted NoCollision recessed limestone doorway mouths & inner steps strictly behind Y=-95
        for tag, dpos in (("BottomDoor", bpos), ("TopDoor", tpos)):
            dx, dz = float(dpos[0]), float(dpos[2])
            arch.spawn_box_bounds(
                actor_sub, cube_mesh, f"{lbl}_{tag}_Mouth",
                dx - 42.0, dx + 42.0, -145.0, -100.0, dz, dz + 205.0,
                mats["recess"], "04_VisualDepthArchitecture", collidable=False,
            )
            spawn_nocollision_sm(actor_sub, f"{lbl}_{tag}_Frame", meshes["doorframe"], [dx, -105.0, dz + 110.0], [0.85, 0.85, 0.90])

        # Recessed diagonal stair treads behind gameplay lane (zero occlusion of Y=0 puzzle blocks)
        num_steps = max(6, int(round(abs(tpos[2] - bpos[2]) / 24.0)))
        step_dx = (tpos[0] - bpos[0]) / float(num_steps)
        step_dz = (tpos[2] - bpos[2]) / float(num_steps)
        tread_pad_x = 22.0 if abs(step_dx) < 5.0 else 6.0
        for i in range(num_steps):
            x0 = bpos[0] + i * step_dx
            x1 = x0 + step_dx
            sz = bpos[2] + (i + 1) * step_dz
            arch.spawn_box_bounds(
                actor_sub, cube_mesh, f"{lbl}_InnerStep_{i + 1}",
                min(x0, x1) - tread_pad_x, max(x0, x1) + tread_pad_x, -138.0, -106.0, sz - 18.0, sz,
                mats["tread"], "02_Staircases", collidable=False,
            )

    # 6. Decorative Limestone Diorama Architecture (04_VisualDepthArchitecture, STRICT NoCollision)
    for dec in recipe.get("architecture_decor", []):
        dtype = dec["type"]
        lbl = dec["label"]
        if dtype in ("back_wall", "chasm_abyss_floor", "cornice_ledge", "ledge_moulding"):
            mat = mats.get(dec.get("material", "wall"), mats["wall"])
            arch.spawn_box_bounds(
                actor_sub, cube_mesh, lbl,
                float(dec["min_x"]), float(dec["max_x"]),
                float(dec["min_y"]), float(dec["max_y"]),
                float(dec["min_z"]), float(dec["max_z"]),
                mat, "04_VisualDepthArchitecture", collidable=False,
            )
        elif dtype == "recess_bay":
            arch.build_recess_bay(
                actor_sub, cube_mesh, lbl,
                float(dec["min_x"]), float(dec["max_x"]),
                float(dec["min_z"]), float(dec["max_z"]),
                front_y=float(dec.get("front_y", -115.0)),
                back_y=float(dec.get("back_y", -275.0)),
                mat_recess=mats["recess"], mat_frame=mats["trim"],
            )
        elif dtype == "pillar":
            spawn_nocollision_sm(actor_sub, lbl, meshes["pillar"], dec["position"], dec.get("scale", [1.0, 1.0, 1.0]))
        elif dtype == "balustrade":
            spawn_nocollision_sm(actor_sub, lbl, meshes["balustrade"], dec["position"], dec.get("scale", [1.0, 1.0, 1.0]))
        elif dtype == "archway":
            spawn_nocollision_sm(actor_sub, lbl, meshes["archway"], dec["position"], dec.get("scale", [1.0, 1.0, 1.0]))
        elif dtype == "doorframe":
            spawn_nocollision_sm(actor_sub, lbl, meshes["doorframe"], dec["position"], dec.get("scale", [1.0, 1.0, 1.0]))
        else:
            unreal.log_warning(f"[LevelBuilder] Unknown architecture_decor type '{dtype}' for {lbl}")

    # 7. Puzzle Blocks
    for blk in recipe.get("blocks", []):
        pos = blk["center"]
        dims = blk["dimensions"]
        b = actor_sub.spawn_actor_from_class(
            bp_block_cls,
            unreal.Vector(float(pos[0]), float(pos[1]), float(pos[2])),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        b.set_actor_label(blk.get("label", blk["block_id"]))
        b.set_folder_path("03_PuzzleBlocks")
        b.set_editor_property("group", GROUP_ENUM_MAP[blk["group"]])
        b.set_editor_property("block_id", blk["block_id"])
        b.set_editor_property("block_dimensions", unreal.Vector(float(dims[0]), float(dims[1]), float(dims[2])))
        b.set_editor_property("can_permanently_lock_property", bool(blk.get("can_lock", False)))
        b.set_editor_property("allowed_lock_properties", mask_from_list(blk.get("allowed_lock_properties", [])))

    # 8. Pressure Plates & Gates
    for pl in recipe.get("plates", []):
        pos = pl["surface_pos"]
        dims = pl.get("dimensions", [120.0, 100.0, 16.0])
        plate = actor_sub.spawn_actor_from_class(
            unreal.PuzzlePressurePlate,
            unreal.Vector(float(pos[0]), float(pos[1]), float(pos[2])),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        plate.set_actor_label(pl.get("label", pl["plate_id"]))
        plate.set_folder_path("06_Mechanisms")
        plate.set_editor_property("plate_id", pl["plate_id"])
        plate.set_editor_property("plate_mode", PLATE_MODE_MAP[pl["mode"]])
        plate.set_editor_property("timed_duration_seconds", float(pl.get("timed_duration_seconds", 5.0)))
        plate.set_editor_property("plate_dimensions", unreal.Vector(float(dims[0]), float(dims[1]), float(dims[2])))

    for gt in recipe.get("gates", []):
        pos = gt["leaf_center"]
        dims = gt.get("dimensions", [40.0, 180.0, 240.0])
        # AMechanicalGateActor pivots at the bottom of its closed leaf (QueryCenter = Z + dims.Z * 0.5)
        gate = actor_sub.spawn_actor_from_class(
            unreal.MechanicalGateActor,
            unreal.Vector(float(pos[0]), float(pos[1]), float(pos[2]) - float(dims[2]) * 0.5),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        gate.set_actor_label(gt.get("label", gt["gate_id"]))
        gate.set_folder_path("06_Mechanisms")
        gate.set_editor_property("gate_dimensions", unreal.Vector(float(dims[0]), float(dims[1]), float(dims[2])))
        gate.set_editor_property("start_open", bool(gt.get("start_open", False)))
        recv = gate.get_mechanism_receiver()
        if recv:
            recv.set_editor_property("mechanism_id", gt["gate_id"])
            recv.set_editor_property("input_plate_ids", gt.get("input_plate_ids", []))
            recv.set_editor_property("condition_mode", COND_MODE_MAP.get(gt.get("condition_mode", "AllActive"), unreal.MechanismConditionMode.ALL_ACTIVE))
            recv.set_editor_property("invert_output", bool(gt.get("invert_output", False)))

    # 9. Hazards, Tutorials & Exit
    for hz in recipe.get("hazards", []):
        pos = hz["center"]
        ext = hz["extent"]
        haz = actor_sub.spawn_actor_from_class(
            unreal.RoomHazardVolume,
            unreal.Vector(float(pos[0]), float(pos[1]), float(pos[2])),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        haz.set_actor_label(hz["label"])
        haz.set_folder_path("06_Mechanisms")
        haz.set_editor_property("hazard_extent", unreal.Vector(float(ext[0]), float(ext[1]), float(ext[2])))
        haz.set_editor_property("show_hazard_visual", bool(hz.get("show_visual", True)))

    for tut in recipe.get("tutorials", []):
        pos = tut["position"]
        ext = tut.get("extent", [80.0, 100.0, 120.0])
        tv = actor_sub.spawn_actor_from_class(
            unreal.TutorialTriggerVolume,
            unreal.Vector(float(pos[0]), float(pos[1]), float(pos[2])),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        tv.set_actor_label(tut["label"])
        tv.set_folder_path("06_Mechanisms")
        tv.set_editor_property("tutorial_id", tut["tutorial_id"])
        tv.set_editor_property("trigger_extent", unreal.Vector(float(ext[0]), float(ext[1]), float(ext[2])))

    ex_cfg = recipe["exit"]
    ex_pos = ex_cfg["position"]
    ex_actor = actor_sub.spawn_actor_from_class(
        unreal.RoomExitActor,
        unreal.Vector(float(ex_pos[0]), float(ex_pos[1]), float(ex_pos[2])),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    ex_actor.set_actor_label(ex_cfg.get("label", f"{recipe['level_id']}_Exit"))
    ex_actor.set_folder_path("06_Mechanisms")
    ex_actor.set_editor_property("require_grounded", bool(ex_cfg.get("require_grounded", True)))
    ex_actor.set_editor_property("completion_bonus_points", int(ex_cfg.get("completion_bonus_points", 0)))
    next_map = ex_cfg.get("next_map_name", "")
    if next_map:
        ex_actor.set_editor_property("next_map_name", next_map)

    level_sub.save_current_level()
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    print(f"CAMPAIGN_LEVEL_BUILT: {map_path}")


def main():
    manifest_path = os.path.join(REPO_ROOT, "Campaign", "campaign_manifest.json")
    with open(manifest_path, "r", encoding="utf-8") as f:
        manifest = json.load(f)

    target_filter = os.environ.get("JAM_BUILD_LEVEL", "").strip()
    built = 0
    for room in manifest.get("rooms", []):
        if target_filter and room["map_name"] != target_filter:
            continue
        recipe_abs = os.path.join(REPO_ROOT, room["recipe_file"])
        build_level_from_recipe(recipe_abs, manifest_room=room)
        built += 1

    print(f"CAMPAIGN_BUILD_COMPLETE: count={built}")


if __name__ == "__main__":
    main()
