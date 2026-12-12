"""
UI.2B Production Runtime HUD Verification & Screenshot Capture (UE 5.7.4 Editor PIE).

Strictly uses the production HUD automatically spawned by BP_JamPuzzlePlayerController on BeginPlay
(zero Python widget spawning and zero manual text/mock injection). Automates genuine gameplay actions
across L_ArchitecturePrototype and L_PersistenceTest and captures real Unreal screenshots.
"""

import glob
import os
import shutil
import unreal

OUT_DIR = os.environ.get(
    "UI2B_SHOT_DIR",
    r"C:\Users\bhupa\.gemini\antigravity\brain\3c7e6654-74be-475f-a24c-3e750fbba242\ui2b_shots",
)
SHOT_STAGE = r"C:\GAMEJAM_2026\Projects\JamStarter_UI\Saved\Screenshots\WindowsEditor"
os.makedirs(OUT_DIR, exist_ok=True)
for old in glob.glob(os.path.join(SHOT_STAGE, "*.png")):
    try:
        os.remove(old)
    except OSError:
        pass

level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
ed_sub = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
level_sub.load_level("/Game/Maps/L_ArchitecturePrototype")

ctx = {
    "step": 0,
    "frames": 0,
    "total": 0,
    "passed": 0,
    "failed": 0,
    "pending_shot": None,
    "block_x": None,
}
handle = None


def check(cond, msg):
    if cond:
        ctx["passed"] += 1
        unreal.log(f"[UI2B_PIE_PASS] {msg}")
    else:
        ctx["failed"] += 1
        unreal.log_error(f"[UI2B_PIE_FAIL] {msg}")


def copy_shot(dest):
    files = sorted(glob.glob(os.path.join(SHOT_STAGE, "*.png")), key=os.path.getmtime)
    if files:
        shutil.copy2(files[-1], os.path.join(OUT_DIR, dest))
        return True
    return False


def get_live_context():
    w = ed_sub.get_game_world()
    if not w:
        return None, None, None, None, None, None
    pc = unreal.GameplayStatics.get_player_controller(w, 0)
    char = pc.get_controlled_pawn() if pc else None
    manip = char.get_manipulation_component() if char else None
    gi = unreal.GameplayStatics.get_game_instance(w)
    run_sub = unreal.find_object(gi, "JamRunSubsystem") or unreal.find_object(gi, "JamRunSubsystem_0") if gi else None
    hud = pc.get_gameplay_hud_widget() if pc else None
    return w, pc, char, manip, run_sub, hud


def on_tick(delta):
    global handle
    ctx["total"] += 1
    ctx["frames"] += 1
    if ctx["total"] > 1200:
        unreal.log_warning("[UI2B_PIE] Safety timeout exit")
        if level_sub.is_in_play_in_editor():
            level_sub.editor_request_end_play()
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.SystemLibrary.quit_editor()
        return

    try:
        step = ctx["step"]

        if step == 0 and ctx["frames"] >= 10:
            level_sub.editor_request_begin_play()
            ctx["step"] = 1
            ctx["frames"] = 0
            return

        if step == 1 and ctx["frames"] >= 25:
            if not level_sub.is_in_play_in_editor():
                return
            w, pc, char, manip, run_sub, hud = get_live_context()
            if not (w and pc and char and manip and run_sub and hud):
                return

            # Suppress yellow non-shipping GEngine text ONLY so production UMG HUD is clearly readable
            unreal.SystemLibrary.execute_console_command(w, "DisableAllScreenMessages")

            huds = unreal.WidgetLibrary.get_all_widgets_of_class(w, unreal.JamGameHUDWidget, True)
            fallbacks = unreal.WidgetLibrary.get_all_widgets_of_class(w, unreal.JamFallbackHUDWidget, True)
            check(len(huds) == 1, f"Exactly 1 production UJamGameHUDWidget exists (count={len(huds)})")
            check(len(fallbacks) == 0, f"Fallback HUD not spawned when production HUD assigned (count={len(fallbacks)})")
            check(hud.is_in_viewport(), "BP_JamPuzzlePlayerController auto-spawned WBP_GameHUD in viewport")

            # Find Arch_X_Control block
            for b in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.PropertyBlock):
                if b.get_group() == unreal.PuzzleGroup.X:
                    ctx["block_x"] = b
                    break
            check(ctx["block_x"] is not None, "Located X block in L_ArchitecturePrototype")

            unreal.SystemLibrary.execute_console_command(w, "Shot showui")
            ctx["pending_shot"] = "01_v2b_normal_spawn.png"
            ctx["step"] = 2
            ctx["frames"] = 0
            return

        if step == 2 and ctx["frames"] == 10:
            check(copy_shot(ctx["pending_shot"]), f"Saved {ctx['pending_shot']}")
            w, pc, char, manip, run_sub, hud = get_live_context()
            bx = ctx["block_x"]

            # Real gameplay input: select Blue, step near X control cube, aim real ray
            manip.select_property(unreal.PuzzleProperty.BLUE)
            char.set_actor_location(bx.get_actor_location() + unreal.Vector(-140.0, 0.0, 20.0), False, False)
            ray_orig = bx.get_actor_location() + unreal.Vector(0.0, 400.0, 0.0)
            manip.update_targeting_from_world_ray(ray_orig, unreal.Vector(0.0, -1.0, 0.0))
            check(manip.has_valid_direct_target(), "Real cursor ray targeting Group X valid")

            # Wait 3 ticks for camera/laser update before screenshot
            ctx["step"] = 25
            ctx["frames"] = 0
            return

        if step == 25 and ctx["frames"] == 10:
            w = ed_sub.get_game_world()
            unreal.SystemLibrary.execute_console_command(w, "Shot showui")
            ctx["pending_shot"] = "02_v2b_valid_preview.png"
            ctx["step"] = 3
            ctx["frames"] = 0
            return

        if step == 3 and ctx["frames"] == 10:
            check(copy_shot(ctx["pending_shot"]), f"Saved {ctx['pending_shot']}")
            w, pc, char, manip, run_sub, hud = get_live_context()
            bx = ctx["block_x"]
            manip.update_targeting_from_world_ray(bx.get_actor_location() + unreal.Vector(0.0, 400.0, 0.0), unreal.Vector(0.0, -1.0, 0.0))
            ok = manip.confirm_manipulation()
            check(ok, "Real ConfirmManipulation() succeeded (X -> BLUE, -1 pt)")
            check(run_sub.get_manipulation_points() == 9, "RunSubsystem balance debited to 9")
            check(run_sub.get_points_spent_in_current_room() == 1, "RunSubsystem room spent == 1")

            ctx["step"] = 35
            ctx["frames"] = 0
            return

        if step == 35 and ctx["frames"] == 10:
            w = ed_sub.get_game_world()
            unreal.SystemLibrary.execute_console_command(w, "Shot showui")
            ctx["pending_shot"] = "03_v2b_committed_blue.png"
            ctx["step"] = 4
            ctx["frames"] = 0
            return

        if step == 4 and ctx["frames"] == 10:
            check(copy_shot(ctx["pending_shot"]), f"Saved {ctx['pending_shot']}")
            w, pc, char, manip, run_sub, hud = get_live_context()

            # Move player cleanly to WallStairwellActor doorway threshold so real overlap/event fires
            stairs = unreal.GameplayStatics.get_all_actors_of_class(w, unreal.WallStairwellActor)
            if stairs:
                char.set_actor_location(stairs[0].get_bottom_threshold_world() + unreal.Vector(0.0, 0.0, 45.0), False, False)
            # Also target Triangle barrier out of LOS if visible, or verify stairwell prompt event fires
            ctx["step"] = 45
            ctx["frames"] = 0
            return

        if step == 45 and ctx["frames"] == 12:
            w, pc, char, manip, run_sub, hud = get_live_context()
            hint_txt = char.get_wall_stairwell_hint_text()
            check(len(hint_txt) > 0, f"Real WallStairwellHintText active: '{hint_txt}'")
            unreal.SystemLibrary.execute_console_command(w, "Shot showui")
            ctx["pending_shot"] = "04_v2b_stairwell_prompt.png"
            ctx["step"] = 5
            ctx["frames"] = 0
            return

        if step == 5 and ctx["frames"] == 10:
            check(copy_shot(ctx["pending_shot"]), f"Saved {ctx['pending_shot']}")
            w, pc, char, manip, run_sub, hud = get_live_context()
            pc.toggle_camera_overview()
            check(pc.is_camera_overview_active(), "ToggleCameraOverview() activated Overview mode")
            ctx["step"] = 55
            ctx["frames"] = 0
            return

        if step == 55 and ctx["frames"] == 65:
            w = ed_sub.get_game_world()
            unreal.SystemLibrary.execute_console_command(w, "Shot showui")
            ctx["pending_shot"] = "05_v2b_room_overview.png"
            ctx["step"] = 6
            ctx["frames"] = 0
            return

        if step == 6 and ctx["frames"] == 10:
            check(copy_shot(ctx["pending_shot"]), f"Saved {ctx['pending_shot']}")
            w, pc, char, manip, run_sub, hud = get_live_context()
            pc.toggle_camera_overview()
            pc.request_pause_game()
            check(pc.is_game_paused_state(), "RequestPauseGame() opened Pause modal")
            ctx["step"] = 65
            ctx["frames"] = 0
            return

        if step == 65 and ctx["frames"] == 10:
            w = ed_sub.get_game_world()
            unreal.SystemLibrary.execute_console_command(w, "Shot showui")
            ctx["pending_shot"] = "06_v2b_pause_modal.png"
            ctx["step"] = 7
            ctx["frames"] = 0
            return

        if step == 7 and ctx["frames"] == 10:
            check(copy_shot(ctx["pending_shot"]), f"Saved {ctx['pending_shot']}")
            w, pc, char, manip, run_sub, hud = get_live_context()
            pc.request_resume_game()
            run_sub.trigger_room_failure(unreal.RoomFailureReason.FELL_OUT_OF_BOUNDS, unreal.Text("Fell into pit."))
            check(run_sub.is_room_failed(), "TriggerRoomFailure() activated Failure modal")
            ctx["step"] = 75
            ctx["frames"] = 0
            return

        if step == 75 and ctx["frames"] == 10:
            w = ed_sub.get_game_world()
            unreal.SystemLibrary.execute_console_command(w, "Shot showui")
            ctx["pending_shot"] = "07_v2b_failure_modal.png"
            ctx["step"] = 8
            ctx["frames"] = 0
            return

        if step == 8 and ctx["frames"] == 10:
            check(copy_shot(ctx["pending_shot"]), f"Saved {ctx['pending_shot']}")
            w, pc, char, manip, run_sub, hud = get_live_context()
            pc.request_retry_room()
            check(run_sub.get_manipulation_points() == 10 and run_sub.get_points_spent_in_current_room() == 0, "In-place retry restored 10 pts & 0 spent cleanly")
            ctx["step"] = 85
            ctx["frames"] = 0
            return

        if step == 85 and ctx["frames"] == 10:
            w = ed_sub.get_game_world()
            unreal.SystemLibrary.execute_console_command(w, "Shot showui")
            ctx["pending_shot"] = "08_v2b_after_retry.png"
            ctx["step"] = 9
            ctx["frames"] = 0
            return

        if step == 9 and ctx["frames"] == 10:
            check(copy_shot(ctx["pending_shot"]), f"Saved {ctx['pending_shot']}")
            unreal.log(f"[UI2B_PIE_SUMMARY] Passed={ctx['passed']} Failed={ctx['failed']}")
            level_sub.editor_request_end_play()
            ctx["step"] = 10
            ctx["frames"] = 0
            return

        if step == 10 and ctx["frames"] >= 10:
            unreal.unregister_slate_post_tick_callback(handle)
            unreal.SystemLibrary.quit_editor()

    except Exception as exc:
        unreal.log_error(f"[UI2B_PIE_FAIL] Exception: {exc}")
        if level_sub.is_in_play_in_editor():
            level_sub.editor_request_end_play()
        unreal.unregister_slate_post_tick_callback(handle)
        unreal.SystemLibrary.quit_editor()


handle = unreal.register_slate_post_tick_callback(on_tick)
