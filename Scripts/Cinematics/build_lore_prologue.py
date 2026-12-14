"""
Builds the Fallen Civilization Lore Prologue assets and real-time map (/Game/Maps/L_LorePrologue)
using Unreal Engine 5.7.4 Editor Python APIs, plus tightens LS_OpeningCinematic to 20.0s.

4-Beat Storyboard Alignment:
1. Beat 0 (0.0-6.5s) : Golden Age -- sunlit citadel, MayanTemple, glowing hovering X/O/Triangle monoliths & light beams
2. Beat 1 (6.5-13.0s): The Great Fracture -- smoky crimson sky, fractured red monoliths, shattering columns & NS_RedShatter
3. Beat 2 (13.0-19.0s): The Long Night -- starry moonlit ruins, overgrown arches, inert grey fallen monoliths
4. Beat 3 (19.0-25.0s): The Spark in the Dark -- shadowed alcove corner with dormant SK_CapsuleBot ember glow
"""

import math
import os
import random
import struct
import zlib
import unreal


def write_rgba_png(path, w, h, rgba_bytes):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    raw_rows = bytearray()
    stride = w * 4
    for y in range(h):
        raw_rows.append(0)
        raw_rows.extend(rgba_bytes[y * stride : (y + 1) * stride])
    ihdr = struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)
    png_data = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(bytes(raw_rows), 6)) + chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png_data)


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


def generate_and_import_stars_texture(asset_sub, asset_tools):
    ensure_dir(asset_sub, "/Game/Cinematics")
    ensure_dir(asset_sub, "/Game/Cinematics/Textures")
    ensure_dir(asset_sub, "/Game/Cinematics/Materials")
    ensure_dir(asset_sub, "/Game/Cinematics/Sequences")

    scratch_dir = os.path.join(unreal.Paths.project_intermediate_dir(), "LoreGen")
    os.makedirs(scratch_dir, exist_ok=True)
    star_png = os.path.join(scratch_dir, "T_LoreStars.png")

    w, h = 1024, 1024
    buf = bytearray(w * h * 4)
    rng = random.Random(2026)

    # Subtle diagonal milky-way band matching Beat 3 starry night sky
    for y in range(h):
        v = y / float(h)
        row_off = y * w * 4
        for x in range(w):
            u = x / float(w)
            band = max(0.0, 1.0 - abs((v - 0.15) - (1.0 - u) * 0.42) * 3.8)
            glow = int(band * band * 24)
            idx = row_off + x * 4
            buf[idx] = glow // 2
            buf[idx + 1] = int(glow * 0.72)
            buf[idx + 2] = glow
            buf[idx + 3] = 255

    def set_px(px_x, px_y, r, g, b):
        idx = (px_y * w + px_x) * 4
        buf[idx] = r
        buf[idx + 1] = g
        buf[idx + 2] = b
        buf[idx + 3] = 255

    # Crisp 2x2-3x3 pinpoint stars visible in Beat 3 night sky
    for _ in range(1100):
        sx = rng.randint(4, w - 5)
        sy = rng.randint(4, int(h * 0.78))
        bright = rng.randint(155, 255)
        set_px(sx, sy, bright, bright, min(255, bright + 15))
        if bright > 195:
            for dx, dy in [(-1, 0), (1, 0), (0, -1), (0, 1)]:
                set_px(sx + dx, sy + dy, int(bright * 0.8), int(bright * 0.8), bright)
        if bright > 235:
            for dx, dy in [(-1, -1), (1, -1), (-1, 1), (1, 1), (-2, 0), (2, 0), (0, -2), (0, 2)]:
                set_px(sx + dx, sy + dy, bright // 2, bright // 2, int(bright * 0.7))

    write_rgba_png(star_png, w, h, buf)

    dest_pkg = "/Game/Cinematics/Textures"
    full_tex = f"{dest_pkg}/T_LoreStars"
    if asset_sub.does_asset_exist(full_tex):
        asset_sub.delete_asset(full_tex)

    task = unreal.AssetImportTask()
    task.set_editor_property("filename", star_png)
    task.set_editor_property("destination_path", dest_pkg)
    task.set_editor_property("destination_name", "T_LoreStars")
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    asset_tools.import_asset_tasks([task])

    tex = asset_sub.load_asset(full_tex)
    if tex:
        tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
        tex.set_editor_property("srgb", True)
        asset_sub.save_loaded_asset(tex)
    return tex


def build_lore_materials(asset_sub, asset_tools, mel, stars_tex):
    mat_pkg = "/Game/Cinematics/Materials"

    # 1. Translucent Additive-Look Vertical Light Beam Material (M_LoreLightBeam)
    beam_path = f"{mat_pkg}/M_LoreLightBeam"
    if asset_sub.does_asset_exist(beam_path):
        asset_sub.delete_asset(beam_path)
    m_beam = asset_tools.create_asset("M_LoreLightBeam", mat_pkg, unreal.Material, unreal.MaterialFactoryNew())
    m_beam.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    m_beam.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m_beam.set_editor_property("two_sided", True)

    col_param = mel.create_material_expression(m_beam, unreal.MaterialExpressionVectorParameter, -600, -120)
    col_param.set_editor_property("parameter_name", "Color")
    col_param.set_editor_property("default_value", unreal.LinearColor(0.28, 0.72, 1.0, 1.0))

    tex_coord = mel.create_material_expression(m_beam, unreal.MaterialExpressionTextureCoordinate, -950, 120)
    mask_u = mel.create_material_expression(m_beam, unreal.MaterialExpressionComponentMask, -760, 60)
    mask_u.set_editor_property("r", True)
    mask_u.set_editor_property("g", False)
    mel.connect_material_expressions(tex_coord, "", mask_u, "")

    mask_v = mel.create_material_expression(m_beam, unreal.MaterialExpressionComponentMask, -760, 200)
    mask_v.set_editor_property("r", False)
    mask_v.set_editor_property("g", True)
    mel.connect_material_expressions(tex_coord, "", mask_v, "")

    # Vertical intensity gradient: strong glow in middle fading gently at top & floor
    pi_const = mel.create_material_expression(m_beam, unreal.MaterialExpressionConstant, -760, 320)
    pi_const.set_editor_property("r", 3.14159)
    v_mul = mel.create_material_expression(m_beam, unreal.MaterialExpressionMultiply, -560, 220)
    mel.connect_material_expressions(mask_v, "", v_mul, "A")
    mel.connect_material_expressions(pi_const, "", v_mul, "B")
    v_sin = mel.create_material_expression(m_beam, unreal.MaterialExpressionSine, -400, 220)
    mel.connect_material_expressions(v_mul, "", v_sin, "")
    v_sat = mel.create_material_expression(m_beam, unreal.MaterialExpressionSaturate, -240, 220)
    mel.connect_material_expressions(v_sin, "", v_sat, "")

    # Fresnel edge softness on cylinder shaft
    fres = mel.create_material_expression(m_beam, unreal.MaterialExpressionFresnel, -420, 40)
    fres.set_editor_property("exponent", 1.8)
    one_const = mel.create_material_expression(m_beam, unreal.MaterialExpressionConstant, -420, -40)
    one_const.set_editor_property("r", 1.0)
    one_minus_fres = mel.create_material_expression(m_beam, unreal.MaterialExpressionSubtract, -240, 40)
    mel.connect_material_expressions(one_const, "", one_minus_fres, "A")
    mel.connect_material_expressions(fres, "", one_minus_fres, "B")

    falloff = mel.create_material_expression(m_beam, unreal.MaterialExpressionMultiply, -80, 120)
    mel.connect_material_expressions(v_sat, "", falloff, "A")
    mel.connect_material_expressions(one_minus_fres, "", falloff, "B")

    em_gain = mel.create_material_expression(m_beam, unreal.MaterialExpressionConstant, -320, -220)
    em_gain.set_editor_property("r", 1.1)
    em_col = mel.create_material_expression(m_beam, unreal.MaterialExpressionMultiply, -80, -140)
    mel.connect_material_expressions(col_param, "RGB", em_col, "A")
    mel.connect_material_expressions(em_gain, "", em_col, "B")

    em_final = mel.create_material_expression(m_beam, unreal.MaterialExpressionMultiply, 140, -60)
    mel.connect_material_expressions(em_col, "", em_final, "A")
    mel.connect_material_expressions(falloff, "", em_final, "B")
    mel.connect_material_property(em_final, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    op_gain = mel.create_material_expression(m_beam, unreal.MaterialExpressionScalarParameter, -80, 260)
    op_gain.set_editor_property("parameter_name", "Opacity")
    op_gain.set_editor_property("default_value", 0.30)
    op_final = mel.create_material_expression(m_beam, unreal.MaterialExpressionMultiply, 140, 180)
    mel.connect_material_expressions(falloff, "", op_final, "A")
    mel.connect_material_expressions(op_gain, "", op_final, "B")
    mel.connect_material_property(op_final, "", unreal.MaterialProperty.MP_OPACITY)

    mel.recompile_material(m_beam)
    asset_sub.save_loaded_asset(m_beam)

    # 2. Sky Backdrop Material with dynamic starlight visibility when darkened (M_LoreSkyBackdrop)
    sky_path = f"{mat_pkg}/M_LoreSkyBackdrop"
    if asset_sub.does_asset_exist(sky_path):
        asset_sub.delete_asset(sky_path)
    m_sky = asset_tools.create_asset("M_LoreSkyBackdrop", mat_pkg, unreal.Material, unreal.MaterialFactoryNew())
    m_sky.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    m_sky.set_editor_property("two_sided", True)

    sky_col = mel.create_material_expression(m_sky, unreal.MaterialExpressionVectorParameter, -450, -140)
    sky_col.set_editor_property("parameter_name", "SkyColor")
    sky_col.set_editor_property("default_value", unreal.LinearColor(0.84, 0.79, 0.64, 1.0))

    star_uv = mel.create_material_expression(m_sky, unreal.MaterialExpressionTextureCoordinate, -650, 100)
    star_uv.set_editor_property("u_tiling", 2.4)
    star_uv.set_editor_property("v_tiling", 1.5)
    star_sample = mel.create_material_expression(m_sky, unreal.MaterialExpressionTextureSample, -450, 100)
    if stars_tex:
        star_sample.set_editor_property("texture", stars_tex)
    mel.connect_material_expressions(star_uv, "", star_sample, "UVs")

    # Compute SkyLuma proxy from R+G channel and fade stars inversely with brightness
    mask_r = mel.create_material_expression(m_sky, unreal.MaterialExpressionComponentMask, -260, -20)
    mask_r.set_editor_property("r", True)
    mask_r.set_editor_property("g", False)
    mel.connect_material_expressions(sky_col, "RGB", mask_r, "")

    dark_inv = mel.create_material_expression(m_sky, unreal.MaterialExpressionConstant, -260, -240)
    dark_inv.set_editor_property("r", 1.0)
    mul_bright = mel.create_material_expression(m_sky, unreal.MaterialExpressionConstant, -260, 60)
    mul_bright.set_editor_property("r", 5.0)
    luma_scaled = mel.create_material_expression(m_sky, unreal.MaterialExpressionMultiply, -120, 20)
    mel.connect_material_expressions(mask_r, "", luma_scaled, "A")
    mel.connect_material_expressions(mul_bright, "", luma_scaled, "B")
    sub_star = mel.create_material_expression(m_sky, unreal.MaterialExpressionSubtract, 20, 20)
    mel.connect_material_expressions(dark_inv, "", sub_star, "A")
    mel.connect_material_expressions(luma_scaled, "", sub_star, "B")
    star_weight = mel.create_material_expression(m_sky, unreal.MaterialExpressionSaturate, 160, 20)
    mel.connect_material_expressions(sub_star, "", star_weight, "")

    stars_vis = mel.create_material_expression(m_sky, unreal.MaterialExpressionMultiply, 320, 80)
    mel.connect_material_expressions(star_sample, "RGB", stars_vis, "A")
    mel.connect_material_expressions(star_weight, "", stars_vis, "B")

    sky_plus_stars = mel.create_material_expression(m_sky, unreal.MaterialExpressionAdd, 480, -40)
    mel.connect_material_expressions(sky_col, "RGB", sky_plus_stars, "A")
    mel.connect_material_expressions(stars_vis, "", sky_plus_stars, "B")
    mel.connect_material_property(sky_plus_stars, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.recompile_material(m_sky)
    asset_sub.save_loaded_asset(m_sky)

    # 3. Lit Matte Distant Hill Material (muted olive-grey valley hills for Golden -> Crimson -> Moonlit light)
    hill_path = f"{mat_pkg}/M_LoreHill"
    if asset_sub.does_asset_exist(hill_path):
        asset_sub.delete_asset(hill_path)
    m_hill = asset_tools.create_asset("M_LoreHill", mat_pkg, unreal.Material, unreal.MaterialFactoryNew())
    hill_col = mel.create_material_expression(m_hill, unreal.MaterialExpressionConstant3Vector, -200, -40)
    hill_col.set_editor_property("constant", unreal.LinearColor(0.20, 0.22, 0.14, 1.0))
    mel.connect_material_property(hill_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    hill_rough = mel.create_material_expression(m_hill, unreal.MaterialExpressionConstant, -200, 80)
    hill_rough.set_editor_property("r", 0.94)
    mel.connect_material_property(hill_rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m_hill)
    asset_sub.save_loaded_asset(m_hill)

    # 4. Warm Bot Ember Sphere Material for Beat 4 chest core spark
    ember_path = f"{mat_pkg}/M_LoreBotEmber"
    if asset_sub.does_asset_exist(ember_path):
        asset_sub.delete_asset(ember_path)
    m_ember = asset_tools.create_asset("M_LoreBotEmber", mat_pkg, unreal.Material, unreal.MaterialFactoryNew())
    m_ember.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    e_col = mel.create_material_expression(m_ember, unreal.MaterialExpressionConstant3Vector, -180, -40)
    e_col.set_editor_property("constant", unreal.LinearColor(1.0, 0.68, 0.18, 1.0))
    e_gain = mel.create_material_expression(m_ember, unreal.MaterialExpressionConstant, -180, 60)
    e_gain.set_editor_property("r", 12.0)
    e_mul = mel.create_material_expression(m_ember, unreal.MaterialExpressionMultiply, 20, 0)
    mel.connect_material_expressions(e_col, "", e_mul, "A")
    mel.connect_material_expressions(e_gain, "", e_mul, "B")
    mel.connect_material_property(e_mul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m_ember)
    asset_sub.save_loaded_asset(m_ember)

    # 5. Inert Grey Monolith Material Instances (GlowStrength = 0 for Beat 3 Fallen Stone)
    carved_master = asset_sub.load_asset("/Game/Art/PuzzleBlocks/M_CarvedPuzzleBlock_Master")
    mi_fallen_list = []
    if carved_master:
        for rune_name in ["X", "Circle", "Triangle"]:
            mi_name = f"MI_LoreFallen_{rune_name}"
            mi_path = f"{mat_pkg}/{mi_name}"
            if asset_sub.does_asset_exist(mi_path):
                asset_sub.delete_asset(mi_path)
            mi = asset_tools.create_asset(mi_name, mat_pkg, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
            mi.set_editor_property("parent", carved_master)
            rune_tex = asset_sub.load_asset(f"/Game/Art/PuzzleBlocks/Textures/T_CarvedRune_{rune_name}")
            if rune_tex:
                mel.set_material_instance_texture_parameter_value(mi, "RuneTex", rune_tex)
            mel.set_material_instance_vector_parameter_value(mi, "Color", unreal.LinearColor(0.32, 0.33, 0.36, 1.0))
            mel.set_material_instance_vector_parameter_value(mi, "GlowColor", unreal.LinearColor(0.05, 0.06, 0.08, 1.0))
            mel.set_material_instance_scalar_parameter_value(mi, "GlowStrength", 0.0)
            mel.set_material_instance_scalar_parameter_value(mi, "HighlightStrength", 0.0)
            asset_sub.save_loaded_asset(mi)
            mi_fallen_list.append(mi)

    # Active glowing carved monolith instances matching Beat 1 (Blue X, Green O, Red Triangle)
    mi_active_list = []
    if carved_master:
        specs = [
            ("X", unreal.LinearColor(0.18, 0.25, 0.34, 1.0), unreal.LinearColor(0.24, 0.78, 1.0, 1.0)),
            ("Circle", unreal.LinearColor(0.16, 0.29, 0.20, 1.0), unreal.LinearColor(0.18, 0.96, 0.44, 1.0)),
            ("Triangle", unreal.LinearColor(0.32, 0.17, 0.14, 1.0), unreal.LinearColor(1.0, 0.28, 0.16, 1.0)),
        ]
        for rune_name, base_c, glow_c in specs:
            mi_name = f"MI_LoreActive_{rune_name}"
            mi_path = f"{mat_pkg}/{mi_name}"
            if asset_sub.does_asset_exist(mi_path):
                asset_sub.delete_asset(mi_path)
            mi = asset_tools.create_asset(mi_name, mat_pkg, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
            mi.set_editor_property("parent", carved_master)
            rune_tex = asset_sub.load_asset(f"/Game/Art/PuzzleBlocks/Textures/T_CarvedRune_{rune_name}")
            if rune_tex:
                mel.set_material_instance_texture_parameter_value(mi, "RuneTex", rune_tex)
            mel.set_material_instance_vector_parameter_value(mi, "Color", base_c)
            mel.set_material_instance_vector_parameter_value(mi, "GlowColor", glow_c)
            mel.set_material_instance_scalar_parameter_value(mi, "GlowStrength", 2.8)
            mel.set_material_instance_scalar_parameter_value(mi, "HighlightStrength", 0.0)
            asset_sub.save_loaded_asset(mi)
            mi_active_list.append(mi)

    return m_beam, m_sky, m_hill, m_ember, mi_active_list, mi_fallen_list


def create_camera_sequence(asset_sub, asset_tools, pkg_path, seq_name, duration_sec, cam_keyframes):
    full_path = f"{pkg_path}/{seq_name}"
    if asset_sub.does_asset_exist(full_path):
        asset_sub.delete_asset(full_path)

    factory = unreal.LevelSequenceFactoryNew()
    seq = asset_tools.create_asset(seq_name, pkg_path, unreal.LevelSequence, factory)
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
    unreal.log(f"[LORE] Saved LevelSequence {full_path} ({duration_sec:.1f}s)")
    return seq


def build_lore_and_opening_sequences(asset_sub, asset_tools):
    seq_dir = "/Game/Cinematics/Sequences"

    # Tighten LS_OpeningCinematic cleanly to 20.0s
    create_camera_sequence(
        asset_sub,
        asset_tools,
        seq_dir,
        "LS_OpeningCinematic",
        20.0,
        [
            (0.0, (-380.0, 1180.0, 225.0), (-6.0, -90.0, 0.0)),
            (4.2, (-645.0, 490.0, 140.0), (-2.0, -90.0, 0.0)),
            (9.6, (-625.0, 480.0, 146.0), (0.0, -92.0, 0.0)),
            (14.2, (-560.0, 620.0, 170.0), (-2.0, -90.0, 0.0)),
            (20.0, (-450.0, 1250.0, 220.0), (0.0, -90.0, 0.0)),
        ],
    )

    create_camera_sequence(
        asset_sub,
        asset_tools,
        seq_dir,
        "LS_LorePrologue",
        25.0,
        [
            (0.0, (-120.0, 1280.0, 340.0), (-5.0, -82.0, 0.0)),
            (6.5, (-40.0, 1180.0, 320.0), (-4.0, -84.0, 0.0)),
            (13.0, (-85.0, 1160.0, 285.0), (-5.0, -83.0, 0.0)),
            (19.0, (150.0, 650.0, 145.0), (-6.0, -75.0, 0.0)),
            (25.0, (215.0, 520.0, 110.0), (-5.5, -72.0, 0.0)),
        ],
    )


def build_lore_prologue_map(asset_sub, m_beam, m_sky, m_hill, m_ember, mi_active_list, mi_fallen_list):
    map_path = "/Game/Maps/L_LorePrologue"
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

    if asset_sub.does_asset_exist(map_path):
        asset_sub.delete_asset(map_path)
    if not level_sub.new_level(map_path):
        raise RuntimeError(f"Failed creating {map_path}")

    level = level_sub.get_current_level()
    world = level.get_outer()
    world.get_world_settings().set_editor_property("default_game_mode", unreal.JamLoreGameMode)

    # Dynamic atmospheric controllers tagged for UpdateLorePrologueTimeline
    dlight = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(200.0, 500.0, 1100.0), make_rotator(-28.0, -118.0, 0.0))
    dlight.set_actor_label("Lore_DirectionalLight")
    dlight.tags = ["LoreDirLight"]
    dlc = dlight.get_editor_property("light_component")
    dlc.set_editor_property("intensity", 5.8)
    dlc.set_editor_property("light_color", unreal.Color(r=255, g=230, b=179, a=255))

    # Dedicated Moonlight directional caster (AtmosphereSunLight=False) enabled in Beat 3/4 night
    mlight = actor_sub.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(-300.0, 400.0, 950.0), make_rotator(-32.0, -68.0, 0.0))
    mlight.set_actor_label("Lore_MoonLight")
    mlight.tags = ["LoreMoonLight"]
    mlc = mlight.get_editor_property("light_component")
    mlc.set_editor_property("atmosphere_sun_light", False)
    mlc.set_editor_property("intensity", 0.0)
    mlc.set_editor_property("light_color", unreal.Color(r=132, g=174, b=242, a=255))

    slight = actor_sub.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0.0, 0.0, 900.0), make_rotator(0.0, 0.0, 0.0))
    slight.set_actor_label("Lore_SkyLight")
    slight.tags = ["LoreSkyLight"]
    slc = slight.get_editor_property("light_component")
    slc.set_editor_property("intensity", 2.4)
    slc.set_editor_property("real_time_capture", True)
    slc.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)

    atmo = actor_sub.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0.0, 0.0, 0.0), make_rotator(0.0, 0.0, 0.0))
    atmo.set_actor_label("Lore_SkyAtmosphere")

    fog = actor_sub.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0.0, 0.0, 120.0), make_rotator(0.0, 0.0, 0.0))
    fog.set_actor_label("Lore_HeightFog")
    fog.tags = ["LoreHeightFog"]
    fc = fog.get_editor_property("component")
    fc.set_editor_property("fog_density", 0.0022)
    fc.set_editor_property("fog_height_falloff", 0.14)
    fc.set_editor_property("fog_inscattering_luminance", srgb(0xF5, 0xDC, 0xA8, 255))

    sm_plane = asset_sub.load_asset("/Engine/BasicShapes/Plane")
    sm_sphere = asset_sub.load_asset("/Engine/BasicShapes/Sphere")
    sm_cyl = asset_sub.load_asset("/Engine/BasicShapes/Cylinder")
    sm_floor = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_FloorSlab")
    sm_wall = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_WallPanel")
    sm_pillar = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Pillar")
    sm_arch = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Archway")
    sm_bal = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Balustrade")
    sm_stair = asset_sub.load_asset("/Game/Art/Environment/Meshes/SM_Arch_Staircase_400x200")
    sm_carved = asset_sub.load_asset("/Game/Art/PuzzleBlocks/Meshes/SM_CarvedStoneBlock_100")
    sm_temple = asset_sub.load_asset("/Game/Art/Environment/EndingMonument/MayanTemple")

    m_floor = asset_sub.load_asset("/Game/Art/Materials/M_Stone_MatteLimestone") or asset_sub.load_asset("/Game/Art/Materials/MI_Stone_FloorSlab")
    m_wall = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_AshlarWall")
    m_trim = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_LimestoneTrim")
    m_tread = asset_sub.load_asset("/Game/Art/Materials/MI_Stone_StairTread")

    # ModularRuins pieces
    mr_arch_broken = asset_sub.load_asset("/Game/Art/Environment/BackgroundRuins/ModularRuins/Wall_ArchRound_Broken")
    mr_arch_overgrown = asset_sub.load_asset("/Game/Art/Environment/BackgroundRuins/ModularRuins/Wall_ArchRound_Overgrown_Broken")
    mr_arch_overgrown_intact = asset_sub.load_asset("/Game/Art/Environment/BackgroundRuins/ModularRuins/Wall_ArchRound_Overgrown")
    mr_col_short = asset_sub.load_asset("/Game/Art/Environment/BackgroundRuins/ModularRuins/Column_Round_Short")
    mr_col_round = asset_sub.load_asset("/Game/Art/Environment/BackgroundRuins/ModularRuins/Column_Round")
    mr_wall_broken = asset_sub.load_asset("/Game/Art/Environment/BackgroundRuins/ModularRuins/Wall_Broken")
    mr_wall_overgrown = asset_sub.load_asset("/Game/Art/Environment/BackgroundRuins/ModularRuins/Wall_Overgrown")
    mr_bush_2x2 = asset_sub.load_asset("/Game/Art/Environment/BackgroundRuins/ModularRuins/Bush_2x2")
    mr_bush_large = asset_sub.load_asset("/Game/Art/Environment/BackgroundRuins/ModularRuins/Bush_Large")

    def spawn_mesh(label, mesh, loc, scale=(1.0, 1.0, 1.0), rot=(0.0, 0.0, 0.0), mat=None, tags=None, movable=False, center_xy=False, bottom_z=False):
        if not mesh:
            return None
        bounds = mesh.get_bounds()
        ox, oy, oz = bounds.origin.x, bounds.origin.y, bounds.origin.z
        ex, ey, ez = bounds.box_extent.x, bounds.box_extent.y, bounds.box_extent.z

        # Compensate off-center pivots (ModularRuins exports) when requested
        local_off_x = ox * scale[0] if center_xy else 0.0
        local_off_y = oy * scale[1] if center_xy else 0.0
        local_off_z = (oz - ez) * scale[2] if bottom_z else (oz * scale[2] if center_xy else 0.0)

        yaw_rad = math.radians(rot[1])
        cos_y, sin_y = math.cos(yaw_rad), math.sin(yaw_rad)
        rot_off_x = local_off_x * cos_y - local_off_y * sin_y
        rot_off_y = local_off_x * sin_y + local_off_y * cos_y

        final_loc = unreal.Vector(loc[0] - rot_off_x, loc[1] - rot_off_y, loc[2] - local_off_z)
        act = actor_sub.spawn_actor_from_class(unreal.StaticMeshActor, final_loc, make_rotator(*rot))
        act.set_actor_label(label)
        if tags:
            act.tags = tags
        smc = act.get_editor_property("static_mesh_component")
        smc.set_editor_property("static_mesh", mesh)
        if mat:
            num_mats = mesh.get_num_sections(0) if hasattr(mesh, "get_num_sections") else 1
            for sidx in range(max(1, num_mats)):
                smc.set_material(sidx, mat)
        smc.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE if movable else unreal.ComponentMobility.STATIC)
        smc.set_collision_profile_name("NoCollision")
        smc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        act.set_actor_scale3d(unreal.Vector(*scale))
        return act

    # 1. Backdrop Night Star Wall far behind horizon (Roll=90 stands XY plane upright facing Y; visible in Beat 3/4)
    spawn_mesh(
        "Lore_SkyDome",
        sm_plane,
        (100.0, -3900.0, 1400.0),
        scale=(180.0, 95.0, 1.0),
        rot=(0.0, 0.0, 90.0),
        mat=m_sky,
        tags=["LoreSkyDome"],
        movable=True,
    )

    # 2. Distant rolling hills & lower valley floor (moved far behind courtyard so hills never touch plaza!)
    for idx, (hx, hy, hz, sx, sy, sz) in enumerate([
        (-1950.0, -2800.0, -320.0, 22.0, 11.0, 4.5),
        (-650.0, -3100.0, -320.0, 22.0, 11.0, 4.8),
        (1950.0, -2950.0, -310.0, 22.0, 11.0, 5.2),
        (-2800.0, -1900.0, -350.0, 16.0, 10.0, 3.8),
    ]):
        spawn_mesh(f"Lore_DistantHill_{idx}", sm_sphere, (hx, hy, hz), scale=(sx, sy, sz), mat=m_hill)

    # Ground base valley extending below plaza (-280 cm)
    spawn_mesh("Lore_ValleyGround", sm_floor, (0.0, -800.0, -300.0), scale=(38.0, 26.0, 1.0), mat=m_hill)

    # 3. Elevated Sanctuary Courtyard Terrace (top surface at Z=0)
    spawn_mesh("Lore_Plaza_Main", sm_floor, (0.0, -40.0, -20.0), scale=(7.6, 5.0, 1.0), mat=m_floor)
    spawn_mesh("Lore_Plaza_PlinthSub", sm_floor, (0.0, -40.0, -100.0), scale=(7.9, 5.3, 4.0), mat=m_wall)

    # Front grand staircase descending down foreground-left just like Beat 1/2
    spawn_mesh("Lore_FrontStair", sm_stair, (-220.0, 550.0, -100.0), scale=(1.1, 1.1, 1.0), rot=(0.0, 90.0, 0.0), mat=m_tread)
    spawn_mesh("Lore_FrontCurb_L", sm_bal, (-530.0, 455.0, 0.0), scale=(2.1, 1.0, 0.85), mat=m_trim)
    spawn_mesh("Lore_FrontCurb_R", sm_bal, (280.0, 455.0, 0.0), scale=(4.3, 1.0, 0.85), mat=m_trim)

    # 4. Colossal MayanTemple pyramid rising majestically behind right courtyard (+X, -Y)
    spawn_mesh(
        "Lore_MayanTemple",
        sm_temple,
        (540.0, -1180.0, -180.0),
        scale=(21.0, 21.0, 21.0),
        rot=(0.0, 0.0, 0.0),
        mat=m_trim,
    )
    spawn_mesh("Lore_TemplePlinth", sm_floor, (540.0, -1180.0, -210.0), scale=(9.0, 9.0, 2.0), mat=m_wall)

    # 5. Beat 1: Golden Age Intact Colonnades & Archways (LoreGolden)
    # Left foreground arched wing
    spawn_mesh("LoreGolden_LeftArch_0", sm_arch, (-650.0, 120.0, 0.0), scale=(1.35, 1.35, 1.45), rot=(0.0, 90.0, 0.0), mat=m_trim, tags=["LoreGolden"], movable=True)
    spawn_mesh("LoreGolden_LeftArch_1", sm_arch, (-650.0, -150.0, 0.0), scale=(1.35, 1.35, 1.45), rot=(0.0, 90.0, 0.0), mat=m_trim, tags=["LoreGolden"], movable=True)
    # Back-left intact colonnade pillars + lintel framing left side of pyramid
    for idx, px in enumerate([-560.0, -400.0, -240.0, -80.0]):
        spawn_mesh(f"LoreGolden_BackPillar_{idx}", sm_pillar, (px, -440.0, 180.0), scale=(0.85, 0.85, 0.95), mat=m_trim, tags=["LoreGolden"], movable=True)
    spawn_mesh("LoreGolden_BackLintel", sm_wall, (-320.0, -440.0, 410.0), scale=(3.0, 0.85, 0.35), mat=m_trim, tags=["LoreGolden"], movable=True)
    # Right courtyard flanking colonnade wing matching Beat 1
    for idx, py in enumerate([-260.0, -70.0, 120.0]):
        spawn_mesh(f"LoreGolden_RightPillar_{idx}", sm_pillar, (580.0, py, 180.0), scale=(0.90, 0.90, 0.95), mat=m_trim, tags=["LoreGolden"], movable=True)
    spawn_mesh("LoreGolden_RightLintel", sm_wall, (580.0, -70.0, 410.0), scale=(2.6, 0.85, 0.35), rot=(0.0, 90.0, 0.0), mat=m_trim, tags=["LoreGolden"], movable=True)

    # 6. Hovering Carved Resonance Monoliths (Blue X, Green O, Red Triangle) + Vertical Light Beams
    mon_positions = [
        (-215.0, -60.0, 310.0, srgb(0x45, 0xB8, 0xFF), unreal.Color(r=69, g=184, b=255, a=255)),
        (5.0, -60.0, 335.0, srgb(0x3D, 0xEA, 0x7A), unreal.Color(r=61, g=234, b=122, a=255)),
        (225.0, -60.0, 310.0, srgb(0xFF, 0x4A, 0x35), unreal.Color(r=255, g=74, b=53, a=255)),
    ]
    for idx, (mx, my, mz, bcol, fcol) in enumerate(mon_positions):
        mi = mi_active_list[idx] if idx < len(mi_active_list) else None
        spawn_mesh(
            f"LoreActiveMonolith_{idx}",
            sm_carved,
            (mx, my, mz),
            scale=(1.22, 0.76, 1.72),
            mat=mi,
            tags=["LoreActiveMonolith"],
            movable=True,
        )
        # Vertical glowing light beam under each hovering monolith
        beam_act = spawn_mesh(
            f"LoreMonolithBeam_{idx}",
            sm_cyl,
            (mx, my, 130.0),
            scale=(1.20, 1.20, 2.75),
            mat=m_beam,
            tags=["LoreMonolithBeam"],
            movable=True,
        )
        if beam_act:
            smc = beam_act.get_editor_property("static_mesh_component")
            mid = smc.create_dynamic_material_instance(0, m_beam)
            if mid:
                mid.set_vector_parameter_value("Color", bcol)
                mid.set_scalar_parameter_value("Opacity", 0.30)

        # Light pool casting subtle color onto the limestone pavers beneath each monolith
        pl = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(mx, my + 20.0, 185.0), make_rotator(0.0, 0.0, 0.0))
        pl.set_actor_label(f"LoreMonolithLight_{idx}")
        pl.tags = ["LoreMonolithLight"]
        plc = pl.get_editor_property("point_light_component")
        plc.set_editor_property("intensity", 95.0)
        plc.set_editor_property("attenuation_radius", 340.0)
        plc.set_editor_property("light_color", fcol)

    # 7. Beat 2: Crimson Rupture Shattered Colonnades & Debris (LoreCollapsed)
    spawn_mesh("LoreCollapsed_LeftArch_0", mr_arch_broken, (-650.0, 100.0, 0.0), scale=(1.05, 1.05, 1.05), rot=(0.0, 90.0, 0.0), mat=m_trim, tags=["LoreCollapsed"], movable=True, center_xy=True, bottom_z=True)
    spawn_mesh("LoreCollapsed_LeftWall_1", mr_wall_broken, (-640.0, -170.0, 0.0), scale=(1.25, 1.25, 1.25), rot=(0.0, 90.0, 0.0), mat=m_wall, tags=["LoreCollapsed"], movable=True, center_xy=True, bottom_z=True)
    for idx, px in enumerate([-560.0, -400.0, -240.0, -80.0]):
        sh = 1.35 if idx % 2 == 0 else 0.95
        spawn_mesh(f"LoreCollapsed_BackStump_{idx}", mr_col_short, (px, -440.0, 0.0), scale=(1.4, 1.4, sh), mat=m_trim, tags=["LoreCollapsed"], movable=True, center_xy=True, bottom_z=True)
    for idx, py in enumerate([-260.0, -70.0, 120.0]):
        spawn_mesh(f"LoreCollapsed_RightStump_{idx}", mr_col_short, (580.0, py, 0.0), scale=(1.35, 1.35, 1.25 if idx != 1 else 0.7), mat=m_trim, tags=["LoreCollapsed"], movable=True, center_xy=True, bottom_z=True)
    # Rubble slabs & fallen pillar drums strewn across the courtyard during fracture
    for idx, (rx, ry, rz, rp, ryaw, rr, rs) in enumerate([
        (-310.0, 90.0, 20.0, 14.0, 32.0, 72.0, (0.55, 0.55, 0.75)),
        (-85.0, -15.0, 16.0, -8.0, -24.0, 12.0, (0.55, 0.45, 0.30)),
        (115.0, 35.0, 18.0, 10.0, 48.0, -16.0, (0.65, 0.48, 0.32)),
        (330.0, -90.0, 22.0, -18.0, -15.0, 80.0, (0.60, 0.60, 0.85)),
    ]):
        spawn_mesh(f"LoreCollapsed_Debris_{idx}", sm_pillar if idx in (0, 3) else sm_carved, (rx, ry, rz), scale=rs, rot=(rp, ryaw, rr), mat=m_trim, tags=["LoreCollapsed"], movable=True)

    # 8. Beat 3 & 4: Moonlit Overgrown Ruins & Inert Grey Fallen Monoliths (LoreOvergrown & LoreFallenMonolith)
    spawn_mesh("LoreOvergrown_LeftArch_0", mr_arch_overgrown, (-630.0, 120.0, 0.0), scale=(1.08, 1.08, 1.08), rot=(0.0, 90.0, 0.0), tags=["LoreOvergrown"], movable=True, center_xy=True, bottom_z=True)
    spawn_mesh("LoreOvergrown_BackArch_L", mr_arch_overgrown_intact, (-360.0, -340.0, 0.0), scale=(0.98, 0.98, 0.98), rot=(0.0, 0.0, 0.0), tags=["LoreOvergrown"], movable=True, center_xy=True, bottom_z=True)
    spawn_mesh("LoreOvergrown_BackArch_C", mr_arch_overgrown, (65.0, -350.0, 0.0), scale=(0.95, 0.95, 0.95), rot=(0.0, 8.0, 0.0), tags=["LoreOvergrown"], movable=True, center_xy=True, bottom_z=True)
    spawn_mesh("LoreOvergrown_RightWall", mr_wall_overgrown, (560.0, -120.0, 0.0), scale=(1.2, 1.2, 1.2), rot=(0.0, 90.0, 0.0), tags=["LoreOvergrown"], movable=True, center_xy=True, bottom_z=True)
    for idx, (bx, by, sc) in enumerate([
        (-520.0, 190.0, 0.55),
        (-380.0, -210.0, 0.50),
        (290.0, -220.0, 0.52),
        (-130.0, 250.0, 0.45),
    ]):
        spawn_mesh(f"LoreOvergrown_Bush_{idx}", mr_bush_2x2 if idx % 2 == 0 else mr_bush_large, (bx, by, 0.0), scale=(sc, sc, sc), tags=["LoreOvergrown"], movable=True, center_xy=True, bottom_z=True)
    # Fallen broken column moved cleanly left-back of Beat 4 bot
    spawn_mesh("LoreOvergrown_FallenColumn", mr_col_round, (205.0, -165.0, 32.0), scale=(0.85, 0.85, 0.85), rot=(82.0, -25.0, 18.0), tags=["LoreOvergrown"], movable=True, center_xy=True)

    # 3 Fallen Inert Grey Carved Monoliths resting on courtyard pavers (X, O, Triangle)
    fallen_specs = [
        (-165.0, -10.0, 42.0, (-68.0, 16.0, 18.0)),
        (35.0, 25.0, 44.0, (-72.0, -14.0, -10.0)),
        (220.0, -20.0, 40.0, (-76.0, 24.0, 8.0)),
    ]
    for idx, (fx, fy, fz, frot) in enumerate(fallen_specs):
        mi_dead = mi_fallen_list[idx] if idx < len(mi_fallen_list) else None
        spawn_mesh(
            f"LoreFallenMonolith_{idx}",
            sm_carved,
            (fx, fy, fz),
            scale=(1.22, 0.76, 1.65),
            rot=frot,
            mat=mi_dead,
            tags=["LoreFallenMonolith"],
            movable=True,
        )

    # 9. Beat 4: Shadowed Stone Alcove Corner + Dormant Sitting CapsuleBot (hidden during Beats 1-3, revealed in Beat 4!)
    spawn_mesh("LoreAlcove_BackWall", sm_wall, (495.0, 105.0, 150.0), scale=(2.4, 1.0, 1.7), rot=(0.0, -24.0, 0.0), mat=m_wall, tags=["LoreAlcove"], movable=True)
    spawn_mesh("LoreAlcove_SideWall", sm_wall, (595.0, 320.0, 150.0), scale=(2.2, 1.0, 1.7), rot=(0.0, 66.0, 0.0), mat=m_wall, tags=["LoreAlcove"], movable=True)
    spawn_mesh("LoreAlcove_ShadowPillar", sm_pillar, (365.0, 115.0, 180.0), scale=(1.05, 1.05, 1.0), mat=m_trim, tags=["LoreAlcove"], movable=True)

    bot = actor_sub.spawn_actor_from_class(unreal.JamCinematicBotActor, unreal.Vector(395.0, 250.0, 0.0), make_rotator(0.0, 0.0, 0.0))
    if bot:
        bot.set_actor_label("LoreAlcoveBot")

    # Warm amber chest-core ember light illuminating the sitting bot's visor/chest and alcove stone wall
    ember_light = actor_sub.spawn_actor_from_class(unreal.PointLight, unreal.Vector(374.0, 282.0, 56.0), make_rotator(0.0, 0.0, 0.0))
    ember_light.set_actor_label("LoreBotEmberLight")
    ember_light.tags = ["LoreBotEmberLight"]
    ec = ember_light.get_editor_property("point_light_component")
    ec.set_editor_property("intensity", 0.0)
    ec.set_editor_property("attenuation_radius", 320.0)
    ec.set_editor_property("light_color", unreal.Color(r=255, g=172, b=54, a=255))

    # Default Editor preview camera aligned with Beat 1 vista
    cam = actor_sub.spawn_actor_from_class(unreal.CameraActor, unreal.Vector(-120.0, 1280.0, 340.0), make_rotator(-5.0, -82.0, 0.0))
    if cam:
        cam.set_actor_label("Lore_PreviewCamera")
        cam.camera_component.set_editor_property("field_of_view", 46.0)

    level_sub.save_current_level()
    unreal.log(f"[LORE] Built and saved {map_path}")


def main():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    mel = unreal.MaterialEditingLibrary

    stars_tex = generate_and_import_stars_texture(asset_sub, asset_tools)
    m_beam, m_sky, m_hill, m_ember, mi_active_list, mi_fallen_list = build_lore_materials(asset_sub, asset_tools, mel, stars_tex)
    build_lore_and_opening_sequences(asset_sub, asset_tools)
    build_lore_prologue_map(asset_sub, m_beam, m_sky, m_hill, m_ember, mi_active_list, mi_fallen_list)
    unreal.log("[LORE] COMPLETE_SUCCESS=True")


if __name__ == "__main__":
    main()
    unreal.SystemLibrary.quit_editor()
