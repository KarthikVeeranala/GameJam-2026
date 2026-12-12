"""
Deterministic Sprint 1D technical test chamber generator: Content/Maps/L_AdvancedMechanismsTest.umap.

Demonstrates:
- Property Locking (lockable Blue bridge + unlocked sibling + remote group retargeting)
- Progressive / room-scoped testing (all 3 properties enabled by default)
- Flush Hold, Latch, and Timed pressure plates with seamless Green push/pull boundaries
- Mechanical Hold Gate, Multi-plate AND Exit Gate, ClosingBlocked doorway test
- Mechanism-controlled W/S wall stairwell to upper gallery + ordinary ramp staircase
- Environmental tutorial trigger volume + kill pit hazard + room exit
"""

import os
import sys
import unreal

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

import setup_sprint1b5_architecture as arch


MAP_PATH = "/Game/Maps/L_AdvancedMechanismsTest"


def spawn_plate(actor_sub, label, x, y, z, plate_id, mode, timed_dur=5.0):
    plate = actor_sub.spawn_actor_from_class(
        unreal.PuzzlePressurePlate,
        unreal.Vector(x, y, z),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    plate.set_actor_label(label)
    plate.set_folder_path("06_Mechanisms")
    plate.set_editor_property("plate_id", plate_id)
    plate.set_editor_property("plate_mode", mode)
    plate.set_editor_property("timed_duration_seconds", timed_dur)
    plate.set_editor_property("plate_dimensions", unreal.Vector(120.0, 100.0, 16.0))
    return plate


def spawn_gate(actor_sub, label, x, y, z, mech_id, plate_ids, cond_mode):
    gate = actor_sub.spawn_actor_from_class(
        unreal.MechanicalGateActor,
        unreal.Vector(x, y, z),
        unreal.Rotator(0.0, 0.0, 0.0),
    )
    gate.set_actor_label(label)
    gate.set_folder_path("06_Mechanisms")
    recv = gate.get_mechanism_receiver()
    if recv:
        recv.set_editor_property("mechanism_id", mech_id)
        recv.set_editor_property("input_plate_ids", plate_ids)
        recv.set_editor_property("condition_mode", cond_mode)
    return gate


def build_advanced_mechanisms_test_map():
    asset_sub, level_sub, actor_sub, asset_tools = arch.get_subsystems()
    arch.ensure_stairwell_inputs(asset_sub, asset_tools)
    mats = arch.ensure_arch_materials(asset_sub, asset_tools, update_existing=False)

    cube_mesh = asset_sub.load_asset("/Engine/BasicShapes/Cube.Cube")
    bp_block_cls = asset_sub.load_asset("/Game/Core/Blueprints/BP_PropertyBlock").generated_class()
    bp_gm_cls = asset_sub.load_asset("/Game/Core/Blueprints/BP_JamPuzzleGameMode").generated_class()

    if asset_sub.does_asset_exist(MAP_PATH):
        level_sub.load_level("/Game/Levels/Blank_Empty")
        if not asset_sub.delete_asset(MAP_PATH):
            raise RuntimeError(f"Failed to delete existing {MAP_PATH}")

    if not level_sub.new_level(MAP_PATH):
        raise RuntimeError(f"Failed to create map {MAP_PATH}")
    level = level_sub.get_current_level()
    world = level.get_outer()
    if world and bp_gm_cls:
        ws = world.get_world_settings()
        ws.set_editor_property("default_game_mode", bp_gm_cls)

    # 1. Room Manager + Camera + Lighting + PlayerStart
    rm = actor_sub.spawn_actor_from_class(unreal.RoomManager, unreal.Vector(-950.0, 0.0, 200.0), unreal.Rotator(0.0, 0.0, 0.0))
    rm.set_actor_label("AdvMech_RoomManager")
    rm.set_folder_path("05_LightingAndCamera")
    rm.set_editor_property("room_id", "Sprint1D_TestChamber")
    rm.set_editor_property("room_display_name", unreal.Text("Sprint 1D: Mechanisms & Cube Physics"))
    rm.set_editor_property("room_objective", unreal.Text("Lock Blue bridge, press Hold/Latch/Timed plates (drop or carry cubes on stairs/ledges), and exit."))
    rm.set_editor_property("enable_kill_z_failure", True)
    rm.set_editor_property("kill_z_threshold", -320.0)

    ps = actor_sub.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-980.0, 0.0, 92.0), unreal.Rotator(0.0, 0.0, 0.0))
    ps.set_actor_label("AdvMech_PlayerStart")
    ps.set_folder_path("05_LightingAndCamera")

    cam = actor_sub.spawn_actor_from_class(unreal.RoomCameraActor, unreal.Vector(0.0, 1250.0, 140.0), unreal.Rotator(pitch=0.0, yaw=-90.0, roll=0.0))
    cam.set_actor_label("AdvMech_RoomCamera")
    cam.set_folder_path("05_LightingAndCamera")
    cam.set_editor_property("room_min_x", -1150.0)
    cam.set_editor_property("room_max_x", 1450.0)
    cam.set_editor_property("room_min_z", -80.0)
    cam.set_editor_property("room_max_z", 440.0)
    cam.set_editor_property("overview_distance_y", 3300.0)
    cam.set_editor_property("overview_min_x", -450.0)
    cam.set_editor_property("overview_max_x", 700.0)
    cam.apply_camera_settings()

    # Skylights & directional/sky lighting matching L_ArchitecturePrototype
    arch.spawn_box_bounds(actor_sub, cube_mesh, "Perm_SkyLightBox", -1300.0, -1200.0, -350.0, -250.0, 500.0, 560.0, mats["bg_wall"], "04_VisualDepthArchitecture", collidable=False)
    sky_atmo = actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 500.0), unreal.Rotator(0.0, 0.0, 0.0))
    sky_atmo.set_actor_label("AdvMech_SkyAtmosphere")
    sky_atmo.set_folder_path("05_LightingAndCamera")

    dir_light = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0.0, 400.0, 650.0), unreal.Rotator(pitch=-48.0, yaw=-78.0, roll=0.0))
    dir_light.set_actor_label("AdvMech_SunLight")
    dir_light.set_folder_path("05_LightingAndCamera")
    dir_light.get_editor_property("light_component").set_editor_property("intensity", 4.5)

    sky_light = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0.0, 0.0, 420.0), unreal.Rotator(0.0, 0.0, 0.0))
    sky_light.set_actor_label("AdvMech_SkyLight")
    sky_light.set_folder_path("05_LightingAndCamera")
    sl_comp = sky_light.get_editor_property("light_component")
    sl_comp.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)
    sl_comp.set_editor_property("intensity", 2.0)

    # 2. Permanent Chamber Geometry (Flush Plate Pockets at X=40, 240, 440; Pit at X=-610..-430)
    arch.build_wall(actor_sub, cube_mesh, "Perm_Boundary_L", -1220.0, -1100.0, -120.0, 680.0, material=mats["trim"])
    arch.build_wall(actor_sub, cube_mesh, "Perm_Boundary_R", 1450.0, 1570.0, -120.0, 680.0, material=mats["trim"])
    arch.build_wall(actor_sub, cube_mesh, "Perm_Ceiling", -1100.0, 1450.0, 640.0, 700.0, material=mats["trim"])
    arch.build_wall(actor_sub, cube_mesh, "Perm_BackWall", -1100.0, 1450.0, -240.0, 640.0, min_y=-320.0, max_y=-100.0, material=mats["bg_recess"], folder="04_VisualDepthArchitecture", collidable=False)

    # Left spawn floor -> Pit X=[-610..-430] -> Central floor with 3 flush plate pockets
    arch.build_floor_slab(actor_sub, cube_mesh, "Perm_Floor_Left", -1100.0, -610.0, -120.0, 0.0, material=mats["floor"])
    arch.build_floor_slab(actor_sub, cube_mesh, "Perm_PitBase", -610.0, -430.0, -220.0, -160.0, material=mats["trim"])
    arch.build_floor_slab(actor_sub, cube_mesh, "Perm_Floor_MidA", -430.0, -20.0, -120.0, 0.0, material=mats["floor"])

    # Flush pockets for Hold (40), Latch (240), Timed (440) plates (each 120 cm wide x 16 cm thick)
    arch.build_floor_slab(actor_sub, cube_mesh, "Perm_Pocket_Hold", -20.0, 100.0, -120.0, -16.0, material=mats["trim"])
    arch.build_floor_slab(actor_sub, cube_mesh, "Perm_Floor_MidB", 100.0, 180.0, -120.0, 0.0, material=mats["floor"])
    arch.build_floor_slab(actor_sub, cube_mesh, "Perm_Pocket_Latch", 180.0, 300.0, -120.0, -16.0, material=mats["trim"])
    arch.build_floor_slab(actor_sub, cube_mesh, "Perm_Floor_MidC", 300.0, 380.0, -120.0, 0.0, material=mats["floor"])
    arch.build_floor_slab(actor_sub, cube_mesh, "Perm_Pocket_Timed", 380.0, 500.0, -120.0, -16.0, material=mats["trim"])
    arch.build_floor_slab(actor_sub, cube_mesh, "Perm_Floor_Right", 500.0, 1450.0, -120.0, 0.0, material=mats["floor"])

    # Doorways for Hold Gate (X=620) and AND Exit Gate (X=1180, on Z=+180 landing)
    arch.build_doorway(actor_sub, cube_mesh, "Door_HoldGate", 590.0, 650.0, 0.0, 240.0, 640.0, mats["floor"], mats["trim"])
    arch.build_staircase_with_ramp(actor_sub, cube_mesh, "Stair_RightAscend", 740.0, 0.0, 1100.0, 180.0, step_rise=20.0, base_floor_z=0.0, mat_tread=mats["tread"], mat_base=mats["trim"])
    arch.build_floor_slab(actor_sub, cube_mesh, "Perm_Terrace_Exit", 1100.0, 1450.0, 0.0, 180.0, material=mats["floor"])
    arch.build_doorway(actor_sub, cube_mesh, "Door_ANDGate", 1150.0, 1210.0, 180.0, 240.0, 640.0, mats["floor"], mats["trim"])

    # Upper gallery reached by Latch-controlled W/S Wall Stairwell
    arch.build_floor_slab(actor_sub, cube_mesh, "Perm_Gallery_Upper", -420.0, 120.0, 220.0, 260.0, material=mats["floor"])
    arch.build_recess_bay(actor_sub, cube_mesh, "Recess_UpperGallery", -360.0, 60.0, 260.0, 440.0, mat_recess=mats["bg_recess"], mat_frame=mats["trim"])

    # 3. Pressure Plates & Mechanisms
    spawn_plate(actor_sub, "Plate_Hold_Gate", 40.0, 0.0, 0.0, "Plate_Hold_Gate", unreal.PressurePlateMode.HOLD)
    spawn_plate(actor_sub, "Plate_Latch_Stair", 240.0, 0.0, 0.0, "Plate_Latch_Stair", unreal.PressurePlateMode.LATCH)
    spawn_plate(actor_sub, "Plate_Timed_AND", 440.0, 0.0, 0.0, "Plate_Timed_AND", unreal.PressurePlateMode.TIMED, 8.0)

    spawn_gate(actor_sub, "Gate_HoldDoor", 620.0, 0.0, 0.0, "Gate_Hold", ["Plate_Hold_Gate"], unreal.MechanismConditionMode.ALL_ACTIVE)
    spawn_gate(actor_sub, "Gate_AND_Exit", 1180.0, 0.0, 180.0, "Gate_AND", ["Plate_Latch_Stair", "Plate_Timed_AND"], unreal.MechanismConditionMode.ALL_ACTIVE)

    # Controlled W/S Wall Stairwell (unlocked by Latch plate)
    stairwell = actor_sub.spawn_actor_from_class(unreal.WallStairwellActor, unreal.Vector(-280.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
    stairwell.set_actor_label("WallStairwell_Controlled")
    stairwell.set_folder_path("06_Mechanisms")
    stairwell.set_editor_property("top_exit_local_offset", unreal.Vector(0.0, 0.0, 260.0))
    stairwell.set_editor_property("require_mechanism_activation", True)
    st_recv = stairwell.get_mechanism_receiver()
    if st_recv:
        st_recv.set_editor_property("mechanism_id", "Stair_Controlled")
        st_recv.set_editor_property("input_plate_ids", ["Plate_Latch_Stair"])
        st_recv.set_editor_property("condition_mode", unreal.MechanismConditionMode.ALL_ACTIVE)

    # 4. Puzzle Blocks (Lockable Blue X bridge + X sibling + Circle mover + Circle upper sibling)
    def spawn_bp_block(label, x, z, group, block_id, dims, can_lock=False, lock_mask=0):
        b = actor_sub.spawn_actor_from_class(bp_block_cls, unreal.Vector(x, 0.0, z), unreal.Rotator(0.0, 0.0, 0.0))
        b.set_actor_label(label)
        b.set_folder_path("03_PuzzleBlocks")
        b.set_editor_property("group", group)
        b.set_editor_property("block_id", block_id)
        b.set_editor_property("block_dimensions", dims)
        b.set_editor_property("can_permanently_lock_property", can_lock)
        b.set_editor_property("allowed_lock_properties", lock_mask)
        return b

    spawn_bp_block("LockTest_X_Bridge", -520.0, -20.0, unreal.PuzzleGroup.X, "D1D_X_LockBridge", unreal.Vector(180.0, 100.0, 40.0), can_lock=True, lock_mask=2)
    spawn_bp_block("LockTest_X_Sibling", -760.0, 50.0, unreal.PuzzleGroup.X, "D1D_X_Sibling", unreal.Vector(100.0, 100.0, 100.0), can_lock=False, lock_mask=0)
    spawn_bp_block("PlateTest_O_Mover", -140.0, 50.0, unreal.PuzzleGroup.CIRCLE, "D1D_O_Mover", unreal.Vector(100.0, 100.0, 100.0), can_lock=False, lock_mask=0)
    spawn_bp_block("Upper_O_Sibling", -80.0, 310.0, unreal.PuzzleGroup.CIRCLE, "D1D_O_Remote", unreal.Vector(100.0, 100.0, 100.0), can_lock=False, lock_mask=0)

    # 5. Hazards, Tutorial Trigger Volume & Exit
    haz = actor_sub.spawn_actor_from_class(unreal.RoomHazardVolume, unreal.Vector(-520.0, 0.0, -140.0), unreal.Rotator(0.0, 0.0, 0.0))
    haz.set_actor_label("AdvMech_Hazard_Pit")
    haz.set_folder_path("06_Mechanisms")
    haz.set_editor_property("hazard_extent", unreal.Vector(85.0, 120.0, 40.0))
    haz.set_editor_property("show_hazard_visual", True)

    tut = actor_sub.spawn_actor_from_class(unreal.TutorialTriggerVolume, unreal.Vector(-840.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
    tut.set_actor_label("AdvMech_Tutorial_Locking")
    tut.set_folder_path("06_Mechanisms")
    tut.set_editor_property("tutorial_id", "Tut_PropertyLocking")

    exit_actor = actor_sub.spawn_actor_from_class(unreal.RoomExitActor, unreal.Vector(1360.0, 0.0, 180.0), unreal.Rotator(0.0, 0.0, 0.0))
    exit_actor.set_actor_label("AdvMech_Exit")
    exit_actor.set_folder_path("06_Mechanisms")

    level_sub.save_current_level()
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, True)
    print("SPRINT1D_TEST_GYM_SAVED:", MAP_PATH)


if __name__ == "__main__":
    build_advanced_mechanisms_test_map()
