import os
import unreal

THUMB_DIR = os.environ.get("JAM_THUMB_DIR", "")

def main():
    if not THUMB_DIR or not os.path.isdir(THUMB_DIR):
        raise RuntimeError(f"Invalid JAM_THUMB_DIR: {THUMB_DIR}")
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    pkg = "/Game/UI/Assets/Thumbnails"
    if not asset_sub.does_directory_exist(pkg):
        asset_sub.make_directory(pkg)

    tasks = []
    for idx in range(8):
        name = f"T_Thumb_Chamber{idx:02d}"
        src = os.path.join(THUMB_DIR, f"{name}.png")
        if not os.path.isfile(src):
            raise RuntimeError(f"Missing thumbnail PNG: {src}")
        t = unreal.AssetImportTask()
        t.filename = src
        t.destination_path = pkg
        t.destination_name = name
        t.replace_existing = True
        t.replace_existing_settings = True
        t.automated = True
        t.save = True
        tasks.append(t)

    asset_tools.import_asset_tasks(tasks)
    for idx in range(8):
        asset_path = f"{pkg}/T_Thumb_Chamber{idx:02d}"
        tex = asset_sub.load_asset(asset_path)
        if tex:
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
            tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
            tex.set_editor_property("srgb", True)
            tex.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            asset_sub.save_asset(asset_path, only_if_is_dirty=False)
            unreal.log(f"[THUMBS] Imported & saved {asset_path}")

main()
