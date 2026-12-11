"""
Non-destructive Sprint 1C editor setup script for JamStarter (UE 5.7.4 Editor Python).

Adds Enhanced Input assets IA_Pause (Esc, TriggerWhenPaused=True) and IA_RetryRoom (R),
binds them into IMC_JamPuzzle and BP_JamPuzzlePlayerController (leaving GameplayHUDWidgetClass
unassigned so the Shipping-safe UJamFallbackHUDWidget renders until WBP_GameHUD is wired),
and places Sprint 1C ARoomExitActor + ARoomHazardVolume test triggers on L_ArchitecturePrototype
and L_PersistenceTest idempotently.
"""

import unreal


CREATED_OR_UPDATED = []


def make_key(key_name):
    k = unreal.Key()
    k.set_editor_property("key_name", key_name)
    return k


def ensure_input_action(asset_sub, asset_tools, package_path, asset_name, value_type, trigger_when_paused=False):
    full_path = f"{package_path}/{asset_name}"
    if asset_sub.does_asset_exist(full_path):
        ia = asset_sub.load_asset(full_path)
        current_twp = bool(ia.get_editor_property("trigger_when_paused"))
        if current_twp != trigger_when_paused:
            ia.set_editor_property("trigger_when_paused", trigger_when_paused)
            asset_sub.save_asset(full_path, only_if_is_dirty=False)
            CREATED_OR_UPDATED.append(f"[UPDATED] {full_path} (trigger_when_paused={trigger_when_paused})")
        else:
            unreal.log(f"[SKIP_EXISTS] Reusing InputAction {full_path}")
        return ia

    factory = unreal.InputAction_Factory()
    ia = asset_tools.create_asset(asset_name, package_path, unreal.InputAction, factory)
    if not ia:
        raise RuntimeError(f"Failed to create InputAction {full_path}")
    ia.set_editor_property("value_type", value_type)
    ia.set_editor_property("trigger_when_paused", trigger_when_paused)
    asset_sub.save_asset(full_path, only_if_is_dirty=False)
    CREATED_OR_UPDATED.append(f"[CREATED] {full_path}")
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


def setup_inputs_and_controller(asset_sub, asset_tools):
    ia_pause = ensure_input_action(
        asset_sub, asset_tools, "/Game/Core/Input", "IA_Pause",
        unreal.InputActionValueType.BOOLEAN, trigger_when_paused=True,
    )
    ia_retry = ensure_input_action(
        asset_sub, asset_tools, "/Game/Core/Input", "IA_RetryRoom",
        unreal.InputActionValueType.BOOLEAN, trigger_when_paused=False,
    )

    imc_path = "/Game/Core/Input/IMC_JamPuzzle"
    imc = asset_sub.load_asset(imc_path)
    if not imc:
        raise RuntimeError(f"Missing {imc_path}")

    changed = False
    if ensure_mapping(imc, ia_pause, "Escape"):
        changed = True
    if ensure_mapping(imc, ia_retry, "R"):
        changed = True
    if changed:
        asset_sub.save_asset(imc_path, only_if_is_dirty=False)
        CREATED_OR_UPDATED.append(f"[UPDATED] {imc_path} (Escape->IA_Pause, R->IA_RetryRoom)")
        unreal.log(f"[UPDATED] Added Esc/R mappings to {imc_path}")

    bp_pc_path = "/Game/Core/Blueprints/BP_JamPuzzlePlayerController"
    bp_pc = asset_sub.load_asset(bp_pc_path)
    if not bp_pc:
        raise RuntimeError(f"Missing {bp_pc_path}")

    pc_cdo = unreal.get_default_object(bp_pc.generated_class())
    pc_changed = False
    if pc_cdo.get_editor_property("pause_action") != ia_pause:
        pc_cdo.set_editor_property("pause_action", ia_pause)
        pc_changed = True
    if pc_cdo.get_editor_property("retry_room_action") != ia_retry:
        pc_cdo.set_editor_property("retry_room_action", ia_retry)
        pc_changed = True
    if pc_changed:
        unreal.BlueprintEditorLibrary.compile_blueprint(bp_pc)
        asset_sub.save_asset(bp_pc_path, only_if_is_dirty=False)
        CREATED_OR_UPDATED.append(f"[UPDATED] {bp_pc_path} (PauseAction, RetryRoomAction)")
        unreal.log(f"[UPDATED] Wired PauseAction & RetryRoomAction on {bp_pc_path}")


def find_actor_by_label(actor_sub, label):
    for a in actor_sub.get_all_level_actors():
        if a.get_actor_label() == label:
            return a
    return None


def configure_architecture_prototype_room_flow(level_sub, actor_sub):
    map_path = "/Game/Maps/L_ArchitecturePrototype"
    if not level_sub.load_level(map_path):
        raise RuntimeError(f"Failed to load {map_path}")

    cpp_rm = unreal.load_object(None, "/Script/JamStarter.RoomManager")
    cpp_exit = unreal.load_object(None, "/Script/JamStarter.RoomExitActor")
    cpp_hazard = unreal.load_object(None, "/Script/JamStarter.RoomHazardVolume")

    modified = False

    rms = [a for a in actor_sub.get_all_level_actors() if a.get_class() == cpp_rm]
    if rms:
        rm = rms[0]
        rm.set_editor_property("room_id", "Room_01_Chamber")
        rm.set_editor_property("room_display_name", unreal.Text("Chamber 1: Architectural Slice"))
        rm.set_editor_property("enable_kill_z_failure", True)
        rm.set_editor_property("kill_z_threshold", -520.0)
        modified = True

    if not find_actor_by_label(actor_sub, "Arch_RoomExit"):
        exit_actor = actor_sub.spawn_actor_from_class(
            cpp_exit,
            unreal.Vector(1235.0, 0.0, 260.0),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        exit_actor.set_actor_label("Arch_RoomExit")
        exit_actor.set_folder_path("05_LightingAndCamera")
        exit_actor.set_editor_property("next_map_name", "L_PersistenceTest")
        exit_actor.set_editor_property("completion_bonus_points", 0)
        exit_actor.set_editor_property("trigger_extent", unreal.Vector(65.0, 95.0, 110.0))
        exit_actor.set_editor_property("require_grounded", False)
        exit_actor.set_editor_property("show_exit_visual", True)
        modified = True
        CREATED_OR_UPDATED.append("[SPAWNED] L_ArchitecturePrototype:Arch_RoomExit")
    else:
        unreal.log("[SKIP_EXISTS] L_ArchitecturePrototype:Arch_RoomExit already exists")

    if not find_actor_by_label(actor_sub, "Arch_Hazard_KillFloor"):
        hazard = actor_sub.spawn_actor_from_class(
            cpp_hazard,
            unreal.Vector(0.0, 0.0, -480.0),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        hazard.set_actor_label("Arch_Hazard_KillFloor")
        hazard.set_folder_path("05_LightingAndCamera")
        hazard.set_editor_property("hazard_extent", unreal.Vector(1600.0, 200.0, 50.0))
        hazard.set_editor_property("failure_reason", unreal.RoomFailureReason.FELL_OUT_OF_BOUNDS)
        hazard.set_editor_property("failure_message", unreal.Text("Fell Into Chamber Abyss — Press R to Retry"))
        hazard.set_editor_property("show_hazard_visual", False)
        modified = True
        CREATED_OR_UPDATED.append("[SPAWNED] L_ArchitecturePrototype:Arch_Hazard_KillFloor")
    else:
        unreal.log("[SKIP_EXISTS] L_ArchitecturePrototype:Arch_Hazard_KillFloor already exists")

    if modified:
        if not level_sub.save_current_level():
            raise RuntimeError(f"Failed to save {map_path}")
        CREATED_OR_UPDATED.append(f"[SAVED] {map_path}")


def configure_persistence_test_room_flow(level_sub, actor_sub):
    map_path = "/Game/Maps/L_PersistenceTest"
    if not level_sub.load_level(map_path):
        raise RuntimeError(f"Failed to load {map_path}")

    cpp_rm = unreal.load_object(None, "/Script/JamStarter.RoomManager")
    cpp_exit = unreal.load_object(None, "/Script/JamStarter.RoomExitActor")
    cpp_hazard = unreal.load_object(None, "/Script/JamStarter.RoomHazardVolume")

    modified = False

    rms = [a for a in actor_sub.get_all_level_actors() if a.get_class() == cpp_rm]
    if rms:
        rm = rms[0]
        rm.set_editor_property("room_id", "Room_02_Persistence")
        rm.set_editor_property("room_display_name", unreal.Text("Chamber 2: Persistence Verification"))
        rm.set_editor_property("enable_kill_z_failure", True)
        rm.set_editor_property("kill_z_threshold", -450.0)
        modified = True

    if not find_actor_by_label(actor_sub, "PT_RoomExit"):
        exit_actor = actor_sub.spawn_actor_from_class(
            cpp_exit,
            unreal.Vector(560.0, 0.0, 0.0),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        exit_actor.set_actor_label("PT_RoomExit")
        exit_actor.set_editor_property("next_map_name", "")
        exit_actor.set_editor_property("completion_bonus_points", 0)
        exit_actor.set_editor_property("trigger_extent", unreal.Vector(65.0, 95.0, 110.0))
        exit_actor.set_editor_property("require_grounded", False)
        exit_actor.set_editor_property("show_exit_visual", True)
        modified = True
        CREATED_OR_UPDATED.append("[SPAWNED] L_PersistenceTest:PT_RoomExit")
    else:
        unreal.log("[SKIP_EXISTS] L_PersistenceTest:PT_RoomExit already exists")

    if not find_actor_by_label(actor_sub, "PT_Hazard_TestPad"):
        hazard = actor_sub.spawn_actor_from_class(
            cpp_hazard,
            unreal.Vector(-590.0, 0.0, 12.0),
            unreal.Rotator(0.0, 0.0, 0.0),
        )
        hazard.set_actor_label("PT_Hazard_TestPad")
        hazard.set_editor_property("hazard_extent", unreal.Vector(42.0, 95.0, 12.0))
        hazard.set_editor_property("failure_reason", unreal.RoomFailureReason.HAZARD_TRIGGERED)
        hazard.set_editor_property("failure_message", unreal.Text("Touched Floor Hazard — Press R to Retry"))
        hazard.set_editor_property("show_hazard_visual", True)
        modified = True
        CREATED_OR_UPDATED.append("[SPAWNED] L_PersistenceTest:PT_Hazard_TestPad")
    else:
        unreal.log("[SKIP_EXISTS] L_PersistenceTest:PT_Hazard_TestPad already exists")

    if modified:
        if not level_sub.save_current_level():
            raise RuntimeError(f"Failed to save {map_path}")
        CREATED_OR_UPDATED.append(f"[SAVED] {map_path}")


def main():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    setup_inputs_and_controller(asset_sub, asset_tools)
    configure_architecture_prototype_room_flow(level_sub, actor_sub)
    configure_persistence_test_room_flow(level_sub, actor_sub)

    unreal.log(f"[SUCCESS_1C] Sprint 1C setup complete ({len(CREATED_OR_UPDATED)} changes):")
    for entry in CREATED_OR_UPDATED:
        unreal.log(f"  - {entry}")


if __name__ == "__main__":
    main()
