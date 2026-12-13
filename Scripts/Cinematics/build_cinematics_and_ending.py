"""
Generates Small Beginnings LevelSequence assets and dedicated L_EndingTerrace.umap
using Unreal Engine 5.7.4 Editor Python APIs.

Outputs:
- /Game/Cinematics/Sequences/LS_OpeningCinematic
- /Game/Cinematics/Sequences/LS_ChapterIntroTemplate
- /Game/Cinematics/Sequences/LS_EndingCinematic
- /Game/Maps/L_EndingTerrace
Also verifies WBP_CampaignCompleteScreen & WBP_Credits standalone presentation defaults.
"""

import unreal


def ensure_dir(asset_sub, dir_path):
    if not asset_sub.does_directory_exist(dir_path):
        asset_sub.make_directory(dir_path)


def srgb(r, g, b, a=255):
    return unreal.LinearColor((r / 255.0) ** 2.2, (g / 255.0) ** 2.2, (b / 255.0) ** 2.2, a / 255.0)


def make_rotator(pitch, yaw, roll):
    r = unreal.Rotator()
    r.pitch = pitch
    r.yaw = yaw
    r.roll = roll
    return r


def create_camera_sequence(asset_sub, asset_tools, pkg_path, seq_name, duration_sec, cam_keyframes):
    """
    Creates a genuine ULevelSequence asset with a spawnable CameraActor,
    CameraCutTrack, and 3DTransform keyframes for Unreal Sequencer playback.
    """
    full_path = f"{pkg_path}/{seq_name}"
    if asset_sub.does_asset_exist(full_path):
        asset_sub.delete_asset(full_path)

    factory = unreal.LevelSequenceFactoryNew()
    seq = asset_tools.create_asset(seq_name, pkg_path, unreal.LevelSequence, factory)
    if not seq:
        raise RuntimeError(f"Failed creating LevelSequence: {full_path}")

    fps = 30
    total_frames = int(round(duration_sec * fps))
    seq.set_display_rate(unreal.FrameRate(numerator=fps, denominator=1))
    seq.set_playback_start(0)
    seq.set_playback_end(total_frames)

    lses = unreal.get_editor_subsystem(unreal.LevelSequenceEditorSubsystem)
    cam_binding = lses.add_spawnable_from_class(seq, unreal.CameraActor) if lses else seq.add_spawnable_from_class(unreal.CameraActor)
    if cam_binding:
        cam_binding.set_display_name(f"{seq_name}_Camera")
        xform_track = cam_binding.add_track(unreal.MovieScene3DTransformTrack)
        if xform_track:
            sec = xform_track.add_section()
            sec.set_range(0, total_frames)
            channels = sec.get_all_channels()
            # Channels 0,1,2 = Loc X,Y,Z; 3,4,5 = Rot Roll,Pitch,Yaw
            if len(channels) >= 6:
                for t_sec, loc, rot in cam_keyframes:
                    ft = unreal.FrameNumber(int(round(t_sec * fps)))
                    channels[0].add_key(ft, float(loc[0]))
                    channels[1].add_key(ft, float(loc[1]))
                    channels[2].add_key(ft, float(loc[2]))
                    channels[3].add_key(ft, float(rot[2]))
                    channels[4].add_key(ft, float(rot[0]))
                    channels[5].add_key(ft, float(rot[1]))

        cut_track = seq.add_track(unreal.MovieSceneCameraCutTrack)
        if cut_track:
            cut_sec = cut_track.add_section()
            cut_sec.set_range(0, total_frames)
            binding_id = unreal.MovieSceneSequenceExtensions.get_binding_id(seq, cam_binding)
            cut_sec.set_camera_binding_id(binding_id)

    asset_sub.save_asset(full_path, only_if_is_dirty=False)
    unreal.log(f"[CINEMATIC] Saved LevelSequence {full_path} ({duration_sec:.1f}s, {len(cam_keyframes)} keys)")
    return seq


def build_level_sequences(asset_sub, asset_tools):
    seq_dir = "/Game/Cinematics/Sequences"
    ensure_dir(asset_sub, "/Game/Cinematics")
    ensure_dir(asset_sub, seq_dir)

    create_camera_sequence(
        asset_sub,
        asset_tools,
        seq_dir,
        "LS_OpeningCinematic",
        35.4,
        [
            (0.0, (-360.0, 1450.0, 385.0), (-8.0, -90.0, 0.0)),
            (5.0, (-490.0, 1180.0, 295.0), (-6.0, -90.0, 0.0)),
            (10.0, (-655.0, 510.0, 152.0), (-2.0, -90.0, 0.0)),
            (14.0, (-745.0, 430.0, 138.0), (0.0, -88.0, 0.0)),
            (19.0, (-635.0, 470.0, 150.0), (0.0, -92.0, 0.0)),
            (25.4, (-580.0, 640.0, 175.0), (-2.0, -90.0, 0.0)),
            (35.4, (-450.0, 1250.0, 220.0), (0.0, -90.0, 0.0)),
        ],
    )

    create_camera_sequence(
        asset_sub,
        asset_tools,
        seq_dir,
        "LS_ChapterIntroTemplate",
        4.0,
        [
            (0.0, (-220.0, 1620.0, 310.0), (-6.0, -84.0, 0.0)),
            (2.0, (-65.0, 1420.0, 225.0), (-2.5, -88.0, 0.0)),
            (4.0, (0.0, 1250.0, 180.0), (0.0, -90.0, 0.0)),
        ],
    )

    create_camera_sequence(
        asset_sub,
        asset_tools,
        seq_dir,
        "LS_EndingCinematic",
        33.5,
        [
            (0.0, (-10.0, 440.0, 70.0), (-4.0, -96.0, 0.0)),
            (7.5, (565.0, 560.0, 95.0), (-5.0, -94.0, 0.0)),
            (19.5, (310.0, 1520.0, 275.0), (-6.5, -82.0, 0.0)),
            (33.5, (310.0, 1520.0, 275.0), (-6.5, -82.0, 0.0)),
        ],
    )


def ensure_standalone_summary_and_credits_defaults(asset_sub):
    """
    Copies HUD presentation font/brush defaults directly onto WBP_CampaignCompleteScreen and WBP_Credits
    only where unset, so L_EndingTerrace can host them independently of WBP_GameHUD.
    """
    def load_first(paths):
        for p in paths:
            if asset_sub.does_asset_exist(p):
                return asset_sub.load_asset(p)
        return None

    heading_face = load_first([
        "/Game/UI/Assets/Fonts/SpaceGrotesk-Medium",
        "/Game/UI/Assets/Fonts/SpaceGrotesk-Regular",
        "/Game/UI/Assets/Fonts/SpaceGrotesk",
    ])
    body_face = load_first([
        "/Game/UI/Assets/Fonts/Inter-Regular",
        "/Game/UI/Assets/Fonts/Inter",
    ])

    outer_brush = load_first(["/Game/UI/Assets/Styles/SB_PanelOuter", "/Game/UI/Assets/Brushes/B_PanelOuter"])
    inner_brush = load_first(["/Game/UI/Assets/Styles/SB_PanelInner", "/Game/UI/Assets/Brushes/B_PanelInner"])
    btn_def = load_first(["/Game/UI/Assets/Styles/SB_ButtonDefault", "/Game/UI/Assets/Brushes/B_ButtonDefault"])
    btn_hov = load_first(["/Game/UI/Assets/Styles/SB_ButtonHover", "/Game/UI/Assets/Brushes/B_ButtonHover"])
    btn_prs = load_first(["/Game/UI/Assets/Styles/SB_ButtonPressed", "/Game/UI/Assets/Brushes/B_ButtonPressed"])
    sfx_click = load_first(["/Game/Audio/SFX/SFX_UI_Click"])

    hud_wbp = asset_sub.load_asset("/Game/UI/Widgets/HUD/WBP_GameHUD")
    hud_cdo = unreal.get_default_object(hud_wbp.generated_class()) if hud_wbp else None

    for wbp_path in [
        "/Game/UI/Widgets/Menus/WBP_CampaignCompleteScreen",
        "/Game/UI/Widgets/Menus/WBP_Credits",
    ]:
        wbp = asset_sub.load_asset(wbp_path)
        if not wbp:
            continue
        cdo = unreal.get_default_object(wbp.generated_class())
        changed = False

        if hud_cdo:
            for prop in [
                "heading_font",
                "body_font",
                "panel_outer_brush_asset",
                "panel_inner_brush_asset",
                "button_default_brush_asset",
                "button_hover_brush_asset",
                "button_pressed_brush_asset",
            ]:
                try:
                    val = hud_cdo.get_editor_property(prop)
                    if val:
                        cdo.set_editor_property(prop, val)
                        changed = True
                except Exception:
                    pass
        else:
            if outer_brush:
                cdo.set_editor_property("panel_outer_brush_asset", outer_brush)
                changed = True
            if inner_brush:
                cdo.set_editor_property("panel_inner_brush_asset", inner_brush)
                changed = True
            if btn_def:
                cdo.set_editor_property("button_default_brush_asset", btn_def)
                changed = True
            if btn_hov:
                cdo.set_editor_property("button_hover_brush_asset", btn_hov)
                changed = True
            if btn_prs:
                cdo.set_editor_property("button_pressed_brush_asset", btn_prs)
                changed = True

        if sfx_click:
            try:
                cdo.set_editor_property("ui_click_sound", sfx_click)
                changed = True
            except Exception:
                pass

        if changed:
            unreal.BlueprintEditorLibrary.compile_blueprint(wbp)
            asset_sub.save_asset(wbp_path, only_if_is_dirty=False)
            unreal.log(f"[CINEMATIC] Synced standalone UI defaults on {wbp_path}")


def build_ending_terrace_map(asset_sub):
    map_path = "/Game/Maps/L_EndingTerrace"
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    if asset_sub.does_asset_exist(map_path):
        asset_sub.delete_asset(map_path)
    if not level_sub.new_level(map_path):
        raise RuntimeError(f"Failed creating {map_path}")

    level = level_sub.get_current_level()
    world = level.get_outer()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.JamEndingGameMode)

    # Golden late-afternoon atmospheric sunlight gazing out across open limestone colonnade
    dlight = actor_sub.spawn_actor_from_class(
        unreal.DirectionalLight,
        unreal.Vector(200.0, 450.0, 950.0),
        make_rotator(-26.0, -118.0, 0.0),
    )
    dlight.set_actor_label("Ending_SunLight")
    dlc = dlight.get_editor_property("light_component")
    dlc.set_editor_property("intensity", 5.2)
    dlc.set_editor_property("light_color", unreal.Color(r=255, g=224, b=172, a=255))

    slight = actor_sub.spawn_actor_from_class(
        unreal.SkyLight,
        unreal.Vector(200.0, 0.0, 750.0),
        make_rotator(0.0, 0.0, 0.0),
    )
    slight.set_actor_label("Ending_SkyLight")
    slc = slight.get_editor_property("light_component")
    slc.set_editor_property("intensity", 2.3)
    slc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)

    atmo = actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 0.0), make_rotator(0.0, 0.0, 0.0))
    atmo.set_actor_label("Ending_SkyAtmosphere")

    fog = actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 180.0), make_rotator(0.0, 0.0, 0.0))
    fog.set_actor_label("Ending_HeightFog")
    fc = fog.get_editor_property("component")
    fc.set_editor_property("fog_density", 0.0022)
    fc.set_editor_property("fog_height_falloff", 0.14)
    fc.set_editor_property("fog_inscattering_luminance", srgb(0xE8, 0xDF, 0xCA, 255))

    m_floor = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_FloorSlab") or asset_sub.load_asset("/Game/Art/Materials/MI_Stone_AshlarWall")
    m_wall = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_AshlarWall")
    m_trim = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_LimestoneTrim")
    m_tread = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_StairTread")

    sm_floor = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_FloorSlab")
    sm_wall = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_WallPanel")
    sm_pillar = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Pillar")
    sm_arch = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Archway")
    sm_bal = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Balustrade")
    sm_stair = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Staircase_400x200")

    def spawn_arch(label, mesh, loc, scale=(1.0, 1.0, 1.0), rot=(0.0, 0.0, 0.0), mat=None):
        if not mesh:
            return None
        act = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, loc, make_rotator(*rot))
        act.set_actor_label(label)
        smc = act.get_editor_property("static_mesh_component")
        smc.set_editor_property("static_mesh", mesh)
        if mat:
            smc.set_material(0, mat)
        smc.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
        smc.set_collision_profile_name("NoCollision")
        smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        act.set_actor_scale3d(unreal.Vector(*scale))
        return act

    # Main sunlit promenade terrace (top surface flush at Z=0)
    spawn_arch("Terrace_MainFloor", sm_floor, unreal.Vector(80.0, -40.0, -20.0), (11.5, 4.8, 1.0), mat=m_floor)
    spawn_arch("Terrace_LowerStep", sm_floor, unreal.Vector(900.0, 0.0, -140.0), (6.5, 5.2, 1.0), mat=m_floor)

    # Emergence archway behind start position (placed at X = -580 so orbiting camera at X = -340 stays unobstructed)
    spawn_arch("Terrace_EntryArch", sm_arch, unreal.Vector(-580.0, 0.0, 0.0), (2.4, 2.2, 2.7), rot=(0.0, 90.0, 0.0), mat=m_trim)
    spawn_arch("Terrace_EntryStair", sm_stair, unreal.Vector(-820.0, 0.0, -140.0), (1.1, 1.4, 0.9), rot=(0.0, 0.0, 0.0), mat=m_tread)

    # Colonnade flanking back edge (-Y) guiding gaze toward the colossal monument ahead (+X)
    for idx, px in enumerate([-440.0, -140.0, 180.0, 500.0]):
        spawn_arch(f"Terrace_Pillar_{idx}", sm_pillar, unreal.Vector(px, -230.0, 0.0), (1.6, 1.6, 3.3), mat=m_trim)
    spawn_arch("Terrace_BackBalustrade_1", sm_bal, unreal.Vector(-290.0, -245.0, 0.0), (2.3, 1.0, 1.05), mat=m_trim)
    spawn_arch("Terrace_BackBalustrade_2", sm_bal, unreal.Vector(20.0, -245.0, 0.0), (2.3, 1.0, 1.05), mat=m_trim)
    spawn_arch("Terrace_BackBalustrade_3", sm_bal, unreal.Vector(340.0, -245.0, 0.0), (2.3, 1.0, 1.05), mat=m_trim)

    # Low stone overlook curb at X = +640 (keeps vista open ahead of the robot)
    spawn_arch("Terrace_OverlookCurb", sm_bal, unreal.Vector(640.0, 0.0, -35.0), (4.6, 1.0, 0.65), rot=(0.0, 90.0, 0.0), mat=m_trim)

    # Distant monumental stepped temple sanctuary ahead (+X) symbolizing the bigger world beyond
    sm_monument = asset_sub.load_asset("/Game/Art/Environment/EndingMonument/MayanTemple")
    if sm_monument:
        monument = actor_sub.spawn_actor_from_class(
            unreal.StaticMeshActor,
            unreal.Vector(6800.0, 0.0, 420.0),
            make_rotator(0.0, 0.0, 0.0),
        )
        monument.set_actor_label("Ending_ColossalMonument")
        msc = monument.get_editor_property("static_mesh_component")
        msc.set_editor_property("static_mesh", sm_monument)
        if m_trim:
            msc.set_material(0, m_trim)
        if m_wall:
            msc.set_material(1, m_wall)
        if m_floor:
            msc.set_material(2, m_floor)
        msc.set_editor_property("mobility", unreal.ComponentMobility.STATIC)
        msc.set_collision_profile_name("NoCollision")
        msc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        monument.set_actor_scale3d(unreal.Vector(58.0, 58.0, 58.0))
        # Wide limestone plinth / approach causeway beneath the distant monument
        spawn_arch("Monument_BasePlinth", sm_floor, unreal.Vector(6800.0, 0.0, -360.0), (50.0, 50.0, 2.0), mat=m_floor)
        spawn_arch("Monument_Causeway", sm_floor, unreal.Vector(3400.0, 0.0, -360.0), (36.0, 6.5, 1.5), mat=m_floor)

    # Protagonist actor starting inside threshold archway at X=-220, Y=0, Z=0
    bot_actor = actor_sub.spawn_actor_from_class(
        unreal.JamCinematicBotActor,
        unreal.Vector(-220.0, 0.0, 0.0),
        make_rotator(0.0, 0.0, 0.0),
    )
    if bot_actor:
        bot_actor.set_actor_label("Ending_CapsuleBot")

    # Fallback scenic camera actor behind the robot looking toward the colossal monument
    cam = actor_sub.spawn_actor_from_class(
        unreal.CameraActor,
        unreal.Vector(-80.0, 125.0, 125.0),
        make_rotator(3.7, -2.7, 0.0),
    )
    if cam:
        cam.set_actor_label("Ending_FallbackCamera")
        cam.camera_component.set_editor_property("field_of_view", 56.0)

    level_sub.save_current_level()
    unreal.log(f"[CINEMATIC] Saved ending terrace map {map_path}")


def main():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    build_level_sequences(asset_sub, asset_tools)
    ensure_standalone_summary_and_credits_defaults(asset_sub)
    build_ending_terrace_map(asset_sub)
    unreal.log("[CINEMATIC] Asset and L_EndingTerrace build complete.")


if __name__ == "__main__":
    main()
