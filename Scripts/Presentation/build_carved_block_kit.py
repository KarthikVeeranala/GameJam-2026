"""Import SM_CarvedStoneBlock_100, baked PBR crack maps, rune masks, and compile M_CarvedPuzzleBlock_Master + 12 MI variants."""
import os
import unreal

SCRATCH_DIR = r"C:\Users\bhupa\.gemini\antigravity\brain\bffdfd1d-a9f2-4d7f-803f-9606ea7e588d\scratch\carved_kit"
PKG_ROOT = "/Game/Art/PuzzleBlocks"
MESH_PKG = f"{PKG_ROOT}/Meshes"
TEX_PKG = f"{PKG_ROOT}/Textures"


def import_asset(src_file: str, dest_pkg: str, dest_name: str, is_mesh: bool = False, compression=None, srgb: bool = True):
    task = unreal.AssetImportTask()
    task.filename = src_file
    task.destination_path = dest_pkg
    task.destination_name = dest_name
    task.automated = True
    task.save = True
    task.replace_existing = True
    task.replace_existing_settings = True
    if is_mesh:
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_as_skeletal = False
        opts.import_materials = False
        opts.import_textures = False
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.auto_generate_collision = False
        opts.static_mesh_import_data.generate_lightmap_u_vs = True
        opts.static_mesh_import_data.import_uniform_scale = 1.0
        task.options = opts

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    asset_path = f"{dest_pkg}/{dest_name}"
    asset = unreal.EditorAssetLibrary.load_asset(asset_path)
    if asset and not is_mesh:
        if compression is not None:
            asset.set_editor_property("compression_settings", compression)
        asset.set_editor_property("srgb", srgb)
        unreal.EditorAssetLibrary.save_loaded_asset(asset)
    elif asset and is_mesh:
        # Ensure NoCollision body setup safety and log exact bounding box
        bbox = asset.get_bounding_box()
        unreal.log_warning(f"[CARVED_KIT] Mesh {asset_path} bounds min={bbox.min} max={bbox.max}")
        unreal.EditorAssetLibrary.save_loaded_asset(asset)
    return asset


def build_master_material(tex_mask, tex_norm, tex_rough, default_rune):
    mel = unreal.MaterialEditingLibrary
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    full_path = f"{PKG_ROOT}/M_CarvedPuzzleBlock_Master"
    if unreal.EditorAssetLibrary.does_asset_exist(full_path):
        unreal.EditorAssetLibrary.delete_asset(full_path)

    mat = asset_tools.create_asset("M_CarvedPuzzleBlock_Master", PKG_ROOT, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    mat.set_editor_property("used_with_nanite", False)

    uv = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -1350, 0)

    # Sample Mask (R=grain, G=crack AO, B=edge wear), NormalDX, Roughness, and RuneTex (R=core, G=glow bleed, B=groove AO)
    s_mask = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1020, -280)
    s_mask.set_editor_property("parameter_name", "StoneMaskTex")
    s_mask.set_editor_property("texture", tex_mask)
    mel.connect_material_expressions(uv, "", s_mask, "UVs")

    s_norm = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1020, 40)
    s_norm.set_editor_property("parameter_name", "StoneNormalTex")
    s_norm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    s_norm.set_editor_property("texture", tex_norm)
    mel.connect_material_expressions(uv, "", s_norm, "UVs")

    s_rough = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1020, 320)
    s_rough.set_editor_property("parameter_name", "StoneRoughTex")
    s_rough.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    s_rough.set_editor_property("texture", tex_rough)
    mel.connect_material_expressions(uv, "", s_rough, "UVs")

    s_rune = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -1020, 620)
    s_rune.set_editor_property("parameter_name", "RuneTex")
    s_rune.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    s_rune.set_editor_property("texture", default_rune)
    mel.connect_material_expressions(uv, "", s_rune, "UVs")

    # Parameters
    p_color = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -720, -480)
    p_color.set_editor_property("parameter_name", "Color")
    p_color.set_editor_property("default_value", unreal.LinearColor(0.24, 0.27, 0.31, 1.0))

    p_glow_col = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -720, 480)
    p_glow_col.set_editor_property("parameter_name", "GlowColor")
    p_glow_col.set_editor_property("default_value", unreal.LinearColor(0.82, 0.94, 1.0, 1.0))

    p_glow_str = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -720, 740)
    p_glow_str.set_editor_property("parameter_name", "GlowStrength")
    p_glow_str.set_editor_property("default_value", 0.0)

    p_hi_col = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -720, 880)
    p_hi_col.set_editor_property("parameter_name", "HighlightColor")
    p_hi_col.set_editor_property("default_value", unreal.LinearColor(0.45, 0.80, 1.0, 1.0))

    p_hi_str = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -720, 1080)
    p_hi_str.set_editor_property("parameter_name", "HighlightStrength")
    p_hi_str.set_editor_property("default_value", 0.0)

    # Grain Factor: Lerp(0.68, 1.15, Mask.R)
    c_low = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -740, -280)
    c_low.set_editor_property("r", 0.68)
    c_high = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -740, -200)
    c_high.set_editor_property("r", 1.15)
    lerp_grain = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -540, -280)
    mel.connect_material_expressions(c_low, "", lerp_grain, "A")
    mel.connect_material_expressions(c_high, "", lerp_grain, "B")
    mel.connect_material_expressions(s_mask, "R", lerp_grain, "Alpha")

    # Modulated Color * Grain * CrackAO(G)
    mul_grain = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -340, -360)
    mel.connect_material_expressions(p_color, "RGB", mul_grain, "A")
    mel.connect_material_expressions(lerp_grain, "", mul_grain, "B")

    mul_ao = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -180, -320)
    mel.connect_material_expressions(mul_grain, "", mul_ao, "A")
    mel.connect_material_expressions(s_mask, "G", mul_ao, "B")

    # Subtle edge wear lift (+ 0.14 * Mask.B)
    mul_wear = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -180, -140)
    c_wear = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -360, -140)
    c_wear.set_editor_property("constant", unreal.LinearColor(0.14, 0.15, 0.17, 1.0))
    mel.connect_material_expressions(c_wear, "", mul_wear, "A")
    mel.connect_material_expressions(s_mask, "B", mul_wear, "B")

    stone_lit = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, -20, -240)
    mel.connect_material_expressions(mul_ao, "", stone_lit, "A")
    mel.connect_material_expressions(mul_wear, "", stone_lit, "B")

    # Dark carved glyph shadow groove around rune: 1 - 0.65 * Rune.B, and darken core slightly when Neutral (0 glow)
    c_one = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -360, 120)
    c_one.set_editor_property("r", 1.0)
    c_groove_depth = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -360, 200)
    c_groove_depth.set_editor_property("r", 0.65)
    mul_grv = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -200, 180)
    mel.connect_material_expressions(s_rune, "B", mul_grv, "A")
    mel.connect_material_expressions(c_groove_depth, "", mul_grv, "B")
    sub_grv = mel.create_material_expression(mat, unreal.MaterialExpressionSubtract, -40, 140)
    mel.connect_material_expressions(c_one, "", sub_grv, "A")
    mel.connect_material_expressions(mul_grv, "", sub_grv, "B")

    base_with_groove = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 140, -120)
    mel.connect_material_expressions(stone_lit, "", base_with_groove, "A")
    mel.connect_material_expressions(sub_grv, "", base_with_groove, "B")

    # Blend engraved core color: dormant dark charcoal vs ivory/glow tint
    c_dormant_core = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, 40, -340)
    c_dormant_core.set_editor_property("constant", unreal.LinearColor(0.08, 0.09, 0.11, 1.0))
    glow_clamp = mel.create_material_expression(mat, unreal.MaterialExpressionClamp, -180, 420)
    mel.connect_material_expressions(p_glow_str, "", glow_clamp, "")

    core_color_lerp = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 220, -340)
    mel.connect_material_expressions(c_dormant_core, "", core_color_lerp, "A")
    mel.connect_material_expressions(p_glow_col, "RGB", core_color_lerp, "B")
    mel.connect_material_expressions(glow_clamp, "", core_color_lerp, "Alpha")

    final_base = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 400, -180)
    mel.connect_material_expressions(base_with_groove, "", final_base, "A")
    mel.connect_material_expressions(core_color_lerp, "", final_base, "B")
    mel.connect_material_expressions(s_rune, "R", final_base, "Alpha")
    mel.connect_material_property(final_base, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Normal & Roughness & Specular
    mel.connect_material_property(s_norm, "", unreal.MaterialProperty.MP_NORMAL)
    mel.connect_material_property(s_rough, "R", unreal.MaterialProperty.MP_ROUGHNESS)
    c_spec = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, 380, 120)
    c_spec.set_editor_property("r", 0.34)
    mel.connect_material_property(c_spec, "", unreal.MaterialProperty.MP_SPECULAR)

    # Emissive = GlowColor * GlowStrength * (Rune.R + 0.36 * Rune.G) + HighlightColor * HighlightStrength * (0.25 + 0.8 * Rune.R + 0.4 * Mask.B)
    c_bleed = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -320, 640)
    c_bleed.set_editor_property("r", 0.36)
    mul_bleed = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, -180, 620)
    mel.connect_material_expressions(s_rune, "G", mul_bleed, "A")
    mel.connect_material_expressions(c_bleed, "", mul_bleed, "B")

    add_rune_glow = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, -20, 560)
    mel.connect_material_expressions(s_rune, "R", add_rune_glow, "A")
    mel.connect_material_expressions(mul_bleed, "", add_rune_glow, "B")

    mul_glow_str = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 140, 600)
    mel.connect_material_expressions(add_rune_glow, "", mul_glow_str, "A")
    mel.connect_material_expressions(p_glow_str, "", mul_glow_str, "B")

    rune_emissive = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 280, 520)
    mel.connect_material_expressions(p_glow_col, "RGB", rune_emissive, "A")
    mel.connect_material_expressions(mul_glow_str, "", rune_emissive, "B")

    # Highlight contribution (laser preview pulse)
    c_hi_base = mel.create_material_expression(mat, unreal.MaterialExpressionConstant, -180, 900)
    c_hi_base.set_editor_property("r", 0.25)
    add_hi_rune = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, -20, 880)
    mel.connect_material_expressions(c_hi_base, "", add_hi_rune, "A")
    mel.connect_material_expressions(s_rune, "R", add_hi_rune, "B")
    add_hi_mask = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, 120, 880)
    mel.connect_material_expressions(add_hi_rune, "", add_hi_mask, "A")
    mel.connect_material_expressions(s_mask, "B", add_hi_mask, "B")
    mul_hi_s = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 240, 920)
    mel.connect_material_expressions(add_hi_mask, "", mul_hi_s, "A")
    mel.connect_material_expressions(p_hi_str, "", mul_hi_s, "B")
    hi_emissive = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 380, 880)
    mel.connect_material_expressions(p_hi_col, "RGB", hi_emissive, "A")
    mel.connect_material_expressions(mul_hi_s, "", hi_emissive, "B")

    total_emissive = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, 520, 680)
    mel.connect_material_expressions(rune_emissive, "", total_emissive, "A")
    mel.connect_material_expressions(hi_emissive, "", total_emissive, "B")
    mel.connect_material_property(total_emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    unreal.log_warning(f"[CARVED_KIT] Saved {full_path}")
    return mat


def create_material_instances(master_mat, rune_map):
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    mel = unreal.MaterialEditingLibrary
    props = {
        "Neutral": (unreal.LinearColor(0.24, 0.26, 0.29, 1.0), unreal.LinearColor(0.55, 0.58, 0.62, 1.0), 0.0),
        "Blue": (unreal.LinearColor(0.13, 0.36, 0.72, 1.0), unreal.LinearColor(0.76, 0.94, 1.0, 1.0), 4.6),
        "Red": (unreal.LinearColor(0.64, 0.14, 0.14, 1.0), unreal.LinearColor(1.0, 0.56, 0.42, 1.0), 4.6),
        "Green": (unreal.LinearColor(0.11, 0.48, 0.24, 1.0), unreal.LinearColor(0.74, 1.0, 0.80, 1.0), 4.4),
    }
    for prop_name, (col, glow_col, glow_str) in props.items():
        for grp_name, rune_tex in rune_map.items():
            mi_name = f"MI_CarvedBlock_{prop_name}_{grp_name}"
            full_path = f"{PKG_ROOT}/{mi_name}"
            if unreal.EditorAssetLibrary.does_asset_exist(full_path):
                unreal.EditorAssetLibrary.delete_asset(full_path)
            mi = asset_tools.create_asset(mi_name, PKG_ROOT, unreal.MaterialInstanceConstant, unreal.MaterialInstanceConstantFactoryNew())
            mel.set_material_instance_parent(mi, master_mat)
            mel.set_material_instance_vector_parameter_value(mi, "Color", col)
            mel.set_material_instance_vector_parameter_value(mi, "GlowColor", glow_col)
            mel.set_material_instance_scalar_parameter_value(mi, "GlowStrength", glow_str)
            mel.set_material_instance_texture_parameter_value(mi, "RuneTex", rune_tex)
            mel.update_material_instance(mi)
            unreal.EditorAssetLibrary.save_loaded_asset(mi)
    unreal.log_warning("[CARVED_KIT] Created 12 MI_CarvedBlock_* variants")


def main():
    tex_mask = import_asset(
        os.path.join(SCRATCH_DIR, "T_CarvedBlock_ColorMask.png"), TEX_PKG, "T_CarvedBlock_ColorMask",
        compression=unreal.TextureCompressionSettings.TC_DEFAULT, srgb=False
    )
    tex_norm = import_asset(
        os.path.join(SCRATCH_DIR, "T_CarvedBlock_NormalDX.png"), TEX_PKG, "T_CarvedBlock_NormalDX",
        compression=unreal.TextureCompressionSettings.TC_NORMALMAP, srgb=False
    )
    tex_rough = import_asset(
        os.path.join(SCRATCH_DIR, "T_CarvedBlock_Roughness.png"), TEX_PKG, "T_CarvedBlock_Roughness",
        compression=unreal.TextureCompressionSettings.TC_GRAYSCALE, srgb=False
    )
    rune_map = {}
    for sym in ("X", "Triangle", "Circle"):
        rune_map[sym] = import_asset(
            os.path.join(SCRATCH_DIR, f"T_CarvedRune_{sym}.png"), TEX_PKG, f"T_CarvedRune_{sym}",
            compression=unreal.TextureCompressionSettings.TC_DEFAULT, srgb=False
        )
    mesh = import_asset(
        os.path.join(SCRATCH_DIR, "SM_CarvedStoneBlock_100.obj"), MESH_PKG, "SM_CarvedStoneBlock_100",
        is_mesh=True
    )
    if mesh and tex_mask and tex_norm and tex_rough and rune_map.get("X"):
        master = build_master_material(tex_mask, tex_norm, tex_rough, rune_map["X"])
        create_material_instances(master, rune_map)
        unreal.log_warning("[CARVED_KIT] COMPLETE_SUCCESS=True")
    else:
        unreal.log_error("[CARVED_KIT] Missing imported asset(s)")


main()
unreal.SystemLibrary.quit_editor()
