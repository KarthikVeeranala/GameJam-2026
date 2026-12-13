"""Update placed ARoomCameraActor Overview bounds across L_Level00..07 and create UE MediaSource/Material assets."""
import json
from pathlib import Path
import unreal

PROJECT_DIR = Path(r"C:\GAMEJAM_2026\Projects\JamStarter_Presentation")
asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
mat_lib = unreal.MaterialEditingLibrary

# 1. Update placed ARoomCameraActor properties cleanly inside L_Level00..07 (zero geometry regeneration)
for idx in range(8):
    map_pkg = f"/Game/Maps/L_Level{idx:02d}"
    cfg_path = PROJECT_DIR / "Campaign" / f"L_Level{idx:02d}.json"
    with open(cfg_path, "r", encoding="utf-8") as f:
        cfg = json.load(f)
    cam_cfg = cfg.get("camera", {})
    ov_min = float(cam_cfg.get("overview_min_x", -900.0))
    ov_max = float(cam_cfg.get("overview_max_x", 900.0))

    unreal.EditorLoadingAndSavingUtils.load_map(map_pkg)
    world = unreal.EditorLevelLibrary.get_editor_world()
    updated = 0
    for actor in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.Actor):
        if "RoomCameraActor" in actor.get_class().get_name():
            actor.set_editor_property("overview_min_x", ov_min)
            actor.set_editor_property("overview_max_x", ov_max)
            actor.set_editor_property("overview_pan_step", 340.0)
            updated += 1
    unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True, False)
    unreal.log(f"[CAM_UPDATE] {map_pkg}: updated={updated} ov=[{ov_min}, {ov_max}]")

# 2. Build M_TutorialVideo (UserInterface Unlit material for crisp UMediaTexture rendering)
ui_dir = "/Game/UI/Assets"
mat_path = f"{ui_dir}/M_TutorialVideo"
if asset_sub.does_asset_exist(mat_path):
    mat = asset_sub.load_asset(mat_path)
else:
    mat_factory = unreal.MaterialFactoryNew()
    mat = asset_tools.create_asset("M_TutorialVideo", ui_dir, unreal.Material, mat_factory)

mat.set_editor_property("material_domain", unreal.MaterialDomain.MD_UI)
mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
mat_lib.delete_all_material_expressions(mat)

tex_param = mat_lib.create_material_expression(mat, unreal.MaterialExpressionTextureSampleParameter2D, -320, 0)
tex_param.set_editor_property("parameter_name", "VideoTex")
tex_param.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_EXTERNAL)
# Fall back / default placeholder texture so shader compiles cleanly
default_tex = asset_sub.load_asset("/Game/UI/Assets/TutorialDemos/T_Demo_BlueSupport")
if default_tex:
    tex_param.set_editor_property("texture", default_tex)
    tex_param.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)

mat_lib.connect_material_property(tex_param, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
mat_lib.recompile_material(mat)
asset_sub.save_asset(mat_path, only_if_is_dirty=False)
unreal.log(f"[MEDIA] Saved {mat_path}")

# 3. Create UFileMediaSource assets pointing cleanly to ./Movies/Tut_*.mp4
demo_dir = "/Game/UI/Assets/TutorialDemos"
clips = [
    ("MS_BlueSupport", "./Movies/Tut_BlueSupport.mp4"),
    ("MS_RedDestruct", "./Movies/Tut_RedDestruct.mp4"),
    ("MS_GreenPushPull", "./Movies/Tut_GreenPushPull.mp4"),
    ("MS_PropertyLocking", "./Movies/Tut_PropertyLocking.mp4"),
    ("MS_PlatesAndGates", "./Movies/Tut_PlatesAndGates.mp4"),
    ("MS_OverviewMode", "./Movies/Tut_OverviewMode.mp4"),
]
fms_factory = unreal.FileMediaSourceFactoryNew()
for asset_name, rel_movie in clips:
    pkg_path = f"{demo_dir}/{asset_name}"
    if asset_sub.does_asset_exist(pkg_path):
        ms = asset_sub.load_asset(pkg_path)
    else:
        ms = asset_tools.create_asset(asset_name, demo_dir, unreal.FileMediaSource, fms_factory)
    ms.set_editor_property("file_path", rel_movie)
    asset_sub.save_asset(pkg_path, only_if_is_dirty=False)
    unreal.log(f"[MEDIA] Saved FileMediaSource {pkg_path} -> {rel_movie}")
