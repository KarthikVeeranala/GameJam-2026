"""Create matte world-aligned limestone material (M_Stone_MatteLimestone) and UI flipbook material (M_TutorialFlipbook)."""
import unreal


def build_matte_limestone(asset_tools, mel):
    pkg = "/Game/Art/Materials"
    name = "M_Stone_MatteLimestone"
    full = f"{pkg}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(full):
        unreal.EditorAssetLibrary.delete_asset(full)

    mat = asset_tools.create_asset(name, pkg, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("used_with_instanced_static_meshes", True)

    world_pos = mel.create_material_expression(mat, unreal.MaterialExpressionWorldPosition, -1100, -100)
    world_norm = mel.create_material_expression(mat, unreal.MaterialExpressionVertexNormalWS, -1100, 180)

    mask_xz = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -880, -140)
    mask_xz.set_editor_property("r", True)
    mask_xz.set_editor_property("g", False)
    mask_xz.set_editor_property("b", True)
    mask_xz.set_editor_property("a", False)
    mel.connect_material_expressions(world_pos, "", mask_xz, "")

    mask_xy = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -880, 0)
    mask_xy.set_editor_property("r", True)
    mask_xy.set_editor_property("g", True)
    mask_xy.set_editor_property("b", False)
    mask_xy.set_editor_property("a", False)
    mel.connect_material_expressions(world_pos, "", mask_xy, "")

    mask_nz = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -880, 180)
    mask_nz.set_editor_property("r", False)
    mask_nz.set_editor_property("g", False)
    mask_nz.set_editor_property("b", True)
    mask_nz.set_editor_property("a", False)
    mel.connect_material_expressions(world_norm, "", mask_nz, "")

    abs_nz = mel.create_material_expression(mat, unreal.MaterialExpressionAbs, -680, 180)
    mel.connect_material_expressions(mask_nz, "", abs_nz, "")

    uv_lerp = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, -560, -60)
    mel.connect_material_expressions(mask_xz, "", uv_lerp, "A")
    mel.connect_material_expressions(mask_xy, "", uv_lerp, "B")
    mel.connect_material_expressions(abs_nz, "", uv_lerp, "Alpha")

    tile_cm = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -560, 80)
    tile_cm.set_editor_property("parameter_name", "WorldTileSize")
    tile_cm.set_editor_property("default_value", 240.0)

    uv_div = mel.create_material_expression(mat, unreal.MaterialExpressionDivide, -360, -20)
    mel.connect_material_expressions(uv_lerp, "", uv_div, "A")
    mel.connect_material_expressions(tile_cm, "", uv_div, "B")

    tex_albedo = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -160, -160)
    tex_albedo.set_editor_property("parameter_name", "AlbedoTex")
    tiles_tex = unreal.EditorAssetLibrary.load_asset("/Game/Art/Environment/Textures/T_Tiles144_Color")
    if tiles_tex:
        tex_albedo.set_editor_property("texture", tiles_tex)
    mel.connect_material_expressions(uv_div, "", tex_albedo, "UVs")

    # Soften texture grain: lerp 72% flat pure alabaster with 28% sampled tile variation
    pure_stone = mel.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -160, 40)
    pure_stone.set_editor_property("constant", unreal.LinearColor(0.95, 0.94, 0.91, 1.0))

    grain_weight = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -160, 140)
    grain_weight.set_editor_property("parameter_name", "GrainStrength")
    grain_weight.set_editor_property("default_value", 0.24)

    soft_stone = mel.create_material_expression(mat, unreal.MaterialExpressionLinearInterpolate, 60, -80)
    mel.connect_material_expressions(pure_stone, "", soft_stone, "A")
    mel.connect_material_expressions(tex_albedo, "RGB", soft_stone, "B")
    mel.connect_material_expressions(grain_weight, "", soft_stone, "Alpha")

    tint = mel.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, 60, 100)
    tint.set_editor_property("parameter_name", "Tint")
    tint.set_editor_property("default_value", unreal.LinearColor(0.93, 0.91, 0.87, 1.0))

    final_color = mel.create_material_expression(mat, unreal.MaterialExpressionMultiply, 260, -20)
    mel.connect_material_expressions(soft_stone, "", final_color, "A")
    mel.connect_material_expressions(tint, "RGB", final_color, "B")
    mel.connect_material_property(final_color, "", unreal.MaterialProperty.MP_BASE_COLOR)

    rough = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, 260, 120)
    rough.set_editor_property("parameter_name", "RoughnessVal")
    rough.set_editor_property("default_value", 0.89)
    mel.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)

    spec = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, 260, 210)
    spec.set_editor_property("parameter_name", "SpecularVal")
    spec.set_editor_property("default_value", 0.15)
    mel.connect_material_property(spec, "", unreal.MaterialProperty.MP_SPECULAR)

    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    unreal.log(f"[MATERIALS] Built and saved {full}")


def build_tutorial_flipbook(asset_tools, mel):
    pkg = "/Game/UI/Assets"
    name = "M_TutorialFlipbook"
    full = f"{pkg}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(full):
        unreal.EditorAssetLibrary.delete_asset(full)

    mat = asset_tools.create_asset(name, pkg, unreal.Material, unreal.MaterialFactoryNew())
    mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)

    tex_coord = mel.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate, -920, -120)
    cols = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -920, 40)
    cols.set_editor_property("parameter_name", "Columns")
    cols.set_editor_property("default_value", 3.0)

    rows = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -920, 130)
    rows.set_editor_property("parameter_name", "Rows")
    rows.set_editor_property("default_value", 2.0)

    frame_idx = mel.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -920, 220)
    frame_idx.set_editor_property("parameter_name", "FrameIndex")
    frame_idx.set_editor_property("default_value", 0.0)

    # Cell U = (UV.x + (FrameIndex % Columns)) / Columns ; Cell V = (UV.y + floor(FrameIndex / Columns)) / Rows
    mask_u = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -720, -160)
    mask_u.set_editor_property("r", True)
    mask_u.set_editor_property("g", False)
    mel.connect_material_expressions(tex_coord, "", mask_u, "")

    mask_v = mel.create_material_expression(mat, unreal.MaterialExpressionComponentMask, -720, -60)
    mask_v.set_editor_property("r", False)
    mask_v.set_editor_property("g", True)
    mel.connect_material_expressions(tex_coord, "", mask_v, "")

    col_idx = mel.create_material_expression(mat, unreal.MaterialExpressionFmod, -720, 60)
    mel.connect_material_expressions(frame_idx, "", col_idx, "A")
    mel.connect_material_expressions(cols, "", col_idx, "B")

    row_div = mel.create_material_expression(mat, unreal.MaterialExpressionDivide, -720, 180)
    mel.connect_material_expressions(frame_idx, "", row_div, "A")
    mel.connect_material_expressions(cols, "", row_div, "B")

    row_idx = mel.create_material_expression(mat, unreal.MaterialExpressionFloor, -560, 180)
    mel.connect_material_expressions(row_div, "", row_idx, "")

    u_add = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, -420, -80)
    mel.connect_material_expressions(mask_u, "", u_add, "A")
    mel.connect_material_expressions(col_idx, "", u_add, "B")

    u_norm = mel.create_material_expression(mat, unreal.MaterialExpressionDivide, -260, -80)
    mel.connect_material_expressions(u_add, "", u_norm, "A")
    mel.connect_material_expressions(cols, "", u_norm, "B")

    v_add = mel.create_material_expression(mat, unreal.MaterialExpressionAdd, -420, 80)
    mel.connect_material_expressions(mask_v, "", v_add, "A")
    mel.connect_material_expressions(row_idx, "", v_add, "B")

    v_norm = mel.create_material_expression(mat, unreal.MaterialExpressionDivide, -260, 80)
    mel.connect_material_expressions(v_add, "", v_norm, "A")
    mel.connect_material_expressions(rows, "", v_norm, "B")

    append_uv = mel.create_material_expression(mat, unreal.MaterialExpressionAppendVector, -100, -20)
    mel.connect_material_expressions(u_norm, "", append_uv, "A")
    mel.connect_material_expressions(v_norm, "", append_uv, "B")

    tex_param = mel.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, 100, -20)
    tex_param.set_editor_property("parameter_name", "Frames")
    fallback_tex = unreal.EditorAssetLibrary.load_asset("/Game/UI/Assets/Thumbnails/T_Thumb_Chamber00")
    if fallback_tex:
        tex_param.set_editor_property("texture", fallback_tex)
    mel.connect_material_expressions(append_uv, "", tex_param, "UVs")
    mel.connect_material_property(tex_param, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    mel.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    unreal.log(f"[MATERIALS] Built and saved {full}")


def main():
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    mel = unreal.MaterialEditingLibrary
    build_matte_limestone(asset_tools, mel)
    build_tutorial_flipbook(asset_tools, mel)


if __name__ == "__main__":
    main()
