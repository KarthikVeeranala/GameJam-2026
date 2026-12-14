"""
Builds one unified temporary staging map (/Game/Cinematics/_TempBrandStage) with two isolated dioramas:
- X = -5000: Icon Studio Diorama (dark slate wall + limestone ledge + SK_CapsuleBot + laser + Blue Triangle cube)
- X =     0: Sunlit Sanctuary Vista (hills + MayanTemple + courtyard + arch/stairs + Bot + laser + Blue/Red/Green cubes)
with 3 tagged CameraActors (Cam_Icon, Cam_Cover, Cam_Banner), captured in one 1920x1080 offscreen render pass.
"""

import sys
import unreal


def make_rotator(pitch, yaw, roll):
    r = unreal.Rotator()
    r.pitch = pitch
    r.yaw = yaw
    r.roll = roll
    return r


def spawn_mesh(actor_sub, label, mesh, loc, scale=(1.0, 1.0, 1.0), rot=(0.0, 0.0, 0.0), mat=None):
    if not mesh:
        return None
    act = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), make_rotator(*rot))
    act.set_actor_label(label)
    smc = act.get_editor_property("static_mesh_component")
    smc.set_editor_property("static_mesh", mesh)
    if mat:
        num_mats = mesh.get_num_sections(0) if hasattr(mesh, "get_num_sections") else 1
        for i in range(max(1, num_mats)):
            smc.set_material(i, mat)
    smc.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
    smc.set_collision_profile_name("NoCollision")
    smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    act.set_actor_scale3d(unreal.Vector(*scale))
    return act


def spawn_laser_ray(actor_sub, asset_sub, start_pt, end_pt):
    sm_cyl = asset_sub.load_asset("/Engine/BasicShapes/Cylinder")
    sm_sphere = asset_sub.load_asset("/Engine/BasicShapes/Sphere")
    m_core = asset_sub.load_asset("/Game/Art/Character/Materials/M_CapsuleLaserCore")
    m_halo = asset_sub.load_asset("/Game/Art/Character/Materials/M_CapsuleLaserHalo")
    if not sm_cyl or not m_core:
        return

    s = unreal.Vector(*start_pt)
    e = unreal.Vector(*end_pt)
    delta = e - s
    length = max(1.0, delta.length())
    mid = (s + e) * 0.5
    rot_z = unreal.MathLibrary.make_rot_from_z(delta)

    spawn_mesh(actor_sub, "LaserCore", sm_cyl, (mid.x, mid.y, mid.z), (0.042, 0.042, length / 100.0), (rot_z.pitch, rot_z.yaw, rot_z.roll), m_core)
    if m_halo:
        spawn_mesh(actor_sub, "LaserHalo", sm_cyl, (mid.x, mid.y, mid.z), (0.135, 0.135, length / 100.0), (rot_z.pitch, rot_z.yaw, rot_z.roll), m_halo)
    if sm_sphere:
        spawn_mesh(actor_sub, "LaserMuzzle", sm_sphere, start_pt, (0.11, 0.11, 0.11), mat=m_core)
        spawn_mesh(actor_sub, "LaserImpact", sm_sphere, end_pt, (0.16, 0.16, 0.16), mat=m_core)
        if m_halo:
            spawn_mesh(actor_sub, "LaserImpactHalo", sm_sphere, end_pt, (0.38, 0.38, 0.38), mat=m_halo)


def set_bot_pose_safe(bot, yaw_deg):
    if not bot:
        return
    bot.set_mesh_facing_yaw(float(yaw_deg))


def build_dark_backdrop_material(asset_sub, asset_tools, mel):
    pkg = "/Game/Cinematics/Materials"
    full = f"{pkg}/M_BrandDarkSlate"
    if asset_sub.does_asset_exist(full):
        return asset_sub.load_asset(full)
    m = asset_tools.create_asset("M_BrandDarkSlate", pkg, unreal.Material, unreal.MaterialFactoryNew())
    col = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -200, -40)
    col.set_editor_property("constant", unreal.LinearColor(0.010, 0.014, 0.022, 1.0))
    mel.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rgh = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -200, 80)
    rgh.set_editor_property("r", 0.95)
    mel.connect_material_property(rgh, "", unreal.MaterialProperty.MP_ROUGHNESS)
    spec = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -200, 160)
    spec.set_editor_property("r", 0.05)
    mel.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)
    mel.recompile_material(m)
    asset_sub.save_loaded_asset(m)
    return m


def spawn_tagged_camera(actor_sub, tag, cam_loc, look_target, fov):
    look_rot = unreal.MathLibrary.find_look_at_rotation(unreal.Vector(*cam_loc), unreal.Vector(*look_target))
    cam = actor_sub.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(*cam_loc), look_rot)
    cam.set_actor_label(tag)
    cam.tags = [tag]
    cc = cam.get_editor_property("camera_component")
    cc.set_editor_property("field_of_view", float(fov))
    cc.set_editor_property("constrain_aspect_ratio", False)
    return cam


def build_stage():
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    mel = unreal.MaterialEditingLibrary

    map_path = "/Game/Cinematics/_TempBrandStage"
    if asset_sub.does_asset_exist(map_path):
        asset_sub.delete_asset(map_path)
    level_sub.new_level(map_path)
    world = level_sub.get_current_level().get_outer()
    # Keep neutral GameModeBase so JamLoreGameMode never overrides studio bot poses/cameras.
    world.get_world_settings().set_editor_property("default_game_mode", unreal.GameModeBase)

    # Shared golden sunlit atmosphere & lighting
    dlight = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(200.0, 500.0, 1100.0), make_rotator(-26.0, -112.0, 0.0))
    dlc = dlight.get_editor_property("light_component")
    dlc.set_editor_property("intensity", 4.6)
    dlc.set_editor_property("light_color", unreal.Color(r=255, g=232, b=188, a=255))

    slight = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0.0, 0.0, 800.0), make_rotator(0.0, 0.0, 0.0))
    slc = slight.get_editor_property("light_component")
    slc.set_editor_property("intensity", 2.0)
    slc.set_editor_property("real_time_capture", True)
    slc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)

    actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 0.0), make_rotator(0.0, 0.0, 0.0))
    fog = actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 140.0), make_rotator(0.0, 0.0, 0.0))
    fc = fog.get_editor_property("component")
    fc.set_editor_property("fog_density", 0.0018)
    fc.set_editor_property("fog_height_falloff", 0.14)
    fc.set_editor_property("fog_inscattering_luminance", unreal.LinearColor(0.95, 0.87, 0.68, 1.0))

    m_slate = build_dark_backdrop_material(asset_sub, asset_tools, mel)
    m_floor = asset_sub.load_asset("/Game/Art/Materials/M_Stone_MatteLimestone") or asset_sub.load_asset("/Game/Art/Materials/MI_Stone_FloorSlab")
    m_wall = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_AshlarWall")
    m_trim = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_LimestoneTrim")
    m_tread = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_StairTread")
    m_hill = asset_sub.load_asset("/Game/Cinematics/Materials/M_LoreHill")

    sm_floor = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_FloorSlab")
    sm_wall = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_WallPanel")
    sm_bal = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Balustrade")
    sm_arch = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Archway")
    sm_stair = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Staircase_400x200")
    sm_pillar = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Pillar")
    sm_sphere = asset_sub.load_asset("/Engine/BasicShapes/Sphere")
    sm_temple = asset_sub.load_asset("/Game/Art/Environment/EndingMonument/MayanTemple")
    sm_carved = asset_sub.load_asset("/Game/Art/PuzzleBlocks/Meshes/SM_CarvedStoneBlock_100")

    mi_blue = asset_sub.load_asset("/Game/Art/PuzzleBlocks/MI_CarvedBlock_Blue_Triangle")
    mi_red = asset_sub.load_asset("/Game/Art/PuzzleBlocks/MI_CarvedBlock_Red_X")
    mi_green = asset_sub.load_asset("/Game/Art/PuzzleBlocks/MI_CarvedBlock_Green_Circle")

    def spawn_carved(label, loc, rot, scale, mi, glow):
        b = spawn_mesh(actor_sub, label, sm_carved, loc, scale, rot=rot, mat=mi)
        if b:
            smc = b.get_editor_property("static_mesh_component")
            mid = smc.create_dynamic_material_instance(0, mi)
            if mid:
                mid.set_scalar_parameter_value("GlowStrength", glow)
        return b

    # =========================================================================
    # DIORAMA 1 (X = -5000): App Icon Studio Stage
    # =========================================================================
    ox = -5000.0
    spawn_mesh(actor_sub, "Icon_DarkBackdrop", sm_wall, (ox, -180.0, 90.0), (14.0, 0.6, 8.0), mat=m_slate)
    spawn_mesh(actor_sub, "Icon_LedgeSub", sm_wall, (ox, 6.0, -70.0), (4.5, 0.85, 0.55), mat=m_wall)
    spawn_mesh(actor_sub, "Icon_LedgeTop", sm_floor, (ox, 14.0, -20.0), (4.5, 0.80, 1.0), mat=m_floor)

    icon_bot = actor_sub.spawn_actor_from_class(unreal.JamCinematicBotActor, unreal.Vector(ox - 78.0, 16.0, 0.0), make_rotator(0.0, 0.0, 0.0))
    if icon_bot:
        icon_bot.set_actor_label("Icon_CapsuleBot")
        set_bot_pose_safe(icon_bot, -68.0)

    spawn_carved("Icon_BlueTriangleBlock", (ox + 76.0, 8.0, 72.0), (4.0, -24.0, -5.0), (0.86, 0.86, 0.86), mi_blue, 2.5)
    spawn_laser_ray(actor_sub, asset_sub, (ox - 48.0, 52.0, 44.0), (ox + 38.0, 26.0, 72.0))

    cyan_pt1 = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(ox + 18.0, 52.0, 72.0), make_rotator(0.0, 0.0, 0.0))
    cp1 = cyan_pt1.get_editor_property("point_light_component")
    cp1.set_editor_property("intensity", 1.8)
    cp1.set_editor_property("attenuation_radius", 240.0)
    cp1.set_editor_property("light_color", unreal.Color(r=72, g=214, b=255, a=255))

    bot_fill = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(ox - 105.0, 145.0, 95.0), make_rotator(0.0, 0.0, 0.0))
    bf = bot_fill.get_editor_property("point_light_component")
    bf.set_editor_property("intensity", 1.6)
    bf.set_editor_property("attenuation_radius", 280.0)
    bf.set_editor_property("light_color", unreal.Color(r=255, g=228, b=188, a=255))

    spawn_tagged_camera(actor_sub, "Cam_Icon", (ox, 595.0, 62.0), (ox - 2.0, 0.0, 52.0), 44.0)

    # =========================================================================
    # DIORAMA 2 (X = 0): Sunlit Sanctuary Vista for itch.io Cover & Banner
    # =========================================================================
    for idx, (hx, hy, hz, sx, sy, sz) in enumerate([
        (-1900.0, -3000.0, -360.0, 22.0, 11.0, 4.4),
        (-300.0, -3300.0, -380.0, 22.0, 11.0, 4.6),
        (1950.0, -3100.0, -360.0, 22.0, 11.0, 5.0),
    ]):
        spawn_mesh(actor_sub, f"Cover_Hill_{idx}", sm_sphere, (hx, hy, hz), (sx, sy, sz), mat=m_hill)
    spawn_mesh(actor_sub, "Cover_Valley", sm_floor, (0.0, -1000.0, -320.0), (44.0, 30.0, 1.0), mat=m_hill)

    if sm_temple:
        spawn_mesh(actor_sub, "Cover_Citadel", sm_temple, (490.0, -1180.0, -170.0), (19.0, 19.0, 19.0), mat=m_trim)

    spawn_mesh(actor_sub, "Cover_Plaza", sm_floor, (0.0, -40.0, -20.0), (6.6, 4.5, 1.0), mat=m_floor)
    spawn_mesh(actor_sub, "Cover_SubPlinth", sm_floor, (0.0, -40.0, -120.0), (6.8, 4.7, 5.0), mat=m_wall)
    spawn_mesh(actor_sub, "Cover_LeftArch", sm_arch, (-315.0, -165.0, 0.0), (0.92, 0.92, 1.02), rot=(0.0, 24.0, 0.0), mat=m_trim)
    spawn_mesh(actor_sub, "Cover_LeftStair", sm_stair, (-255.0, 35.0, -60.0), (0.58, 0.65, 0.62), rot=(0.0, -90.0, 0.0), mat=m_tread)
    spawn_mesh(actor_sub, "Cover_RightCurb", sm_bal, (335.0, 125.0, 0.0), (1.7, 1.0, 0.90), rot=(0.0, -28.0, 0.0), mat=m_trim)
    spawn_mesh(actor_sub, "Cover_RightPillar", sm_pillar, (455.0, 45.0, 110.0), (0.70, 0.70, 0.65), mat=m_trim)

    cover_bot = actor_sub.spawn_actor_from_class(unreal.JamCinematicBotActor, unreal.Vector(-115.0, 45.0, 0.0), make_rotator(0.0, 0.0, 0.0))
    if cover_bot:
        cover_bot.set_actor_label("Cover_CapsuleBot")
        set_bot_pose_safe(cover_bot, -70.0)

    spawn_carved("Cover_BlueTriangle", (105.0, -25.0, 122.0), (6.0, -22.0, -8.0), (0.92, 0.92, 0.92), mi_blue, 2.8)
    spawn_carved("Cover_RedX", (5.0, -125.0, 38.0), (0.0, 16.0, 0.0), (0.76, 0.76, 0.76), mi_red, 2.5)
    spawn_carved("Cover_GreenCircle", (195.0, 42.0, 40.0), (0.0, -22.0, 0.0), (0.80, 0.80, 0.80), mi_green, 2.5)

    spawn_laser_ray(actor_sub, asset_sub, (-84.0, 78.0, 45.0), (66.0, -4.0, 118.0))

    cyan_pt2 = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(62.0, 22.0, 122.0), make_rotator(0.0, 0.0, 0.0))
    cp2 = cyan_pt2.get_editor_property("point_light_component")
    cp2.set_editor_property("intensity", 2.2)
    cp2.set_editor_property("attenuation_radius", 240.0)
    cp2.set_editor_property("light_color", unreal.Color(r=65, g=205, b=255, a=255))

    spawn_tagged_camera(actor_sub, "Cam_Cover", (8.0, 735.0, 152.0), (45.0, -135.0, 148.0), 53.0)
    spawn_tagged_camera(actor_sub, "Cam_Banner", (-30.0, 860.0, 140.0), (95.0, -170.0, 136.0), 62.0)

    level_sub.save_current_level()
    unreal.log(f"[BRAND] Saved {map_path}")


def cleanup():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    for m in ["/Game/Cinematics/_TempBrandStage", "/Game/Cinematics/_TempBrandIcon", "/Game/Cinematics/_TempBrandCover", "/Game/Cinematics/_TempBrandBanner"]:
        if asset_sub.does_asset_exist(m):
            asset_sub.delete_asset(m)
            unreal.log(f"[BRAND] Cleaned {m}")


def main():
    mode = sys.argv[1] if len(sys.argv) > 1 else "build"
    if mode == "cleanup":
        cleanup()
        return
    build_stage()
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    level_sub.load_level("/Game/Maps/L_MainMenu")
    unreal.log("[BRAND] COMPLETE_SUCCESS=True")


if __name__ == "__main__":
    main()
    unreal.SystemLibrary.quit_editor()
