import os
import unreal

SRC_DIR = r"C:\GAMEJAM_2026\Projects\JamStarter_Presentation\Saved\SourceDownloads\BackgroundRuins"
DEST_ROOT = "/Game/Art/Environment/BackgroundRuins"

asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
ar = unreal.AssetRegistryHelpers.get_asset_registry()
interchange_mgr = unreal.InterchangeManager.get_interchange_manager_scripted()

if asset_sub.does_directory_exist(DEST_ROOT):
    asset_sub.delete_directory(DEST_ROOT)

specs = [
    ("SM_Bg_TempleOfProphecy.glb", f"{DEST_ROOT}/TempleOfProphecy", True),
    ("SM_Bg_GreekTemple.glb", f"{DEST_ROOT}/GreekTemple", True),
    ("SM_Bg_RuinsArch.glb", f"{DEST_ROOT}/RuinsArch", True),
    ("SM_Bg_RoundColumn.glb", f"{DEST_ROOT}/RoundColumn", True),
    ("SM_Bg_ModularRuins.glb", f"{DEST_ROOT}/ModularRuins", False),
]

for filename, dest_path, combine in specs:
    src = os.path.join(SRC_DIR, filename)
    if not os.path.exists(src):
        unreal.log_warning(f"Missing GLB: {src}")
        continue
    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.mesh_pipeline.set_editor_property("combine_static_meshes", combine)
    import_params = unreal.ImportAssetParameters()
    import_params.is_automated = True
    import_params.override_pipelines.append(unreal.SoftObjectPath(pipeline.get_path_name()))
    source_data = unreal.InterchangeManager.create_source_data(src)
    ok = interchange_mgr.import_asset(dest_path, source_data, import_params)
    unreal.log(f"[RUINS] {filename} -> {dest_path} combine={combine} ok={ok}")

report = []
for asset_path in sorted(asset_sub.list_assets(DEST_ROOT, recursive=True, include_folder=False)):
    obj = asset_sub.load_asset(asset_path)
    if not obj:
        continue
    if isinstance(obj, unreal.StaticMesh):
        for mat_slot in obj.static_materials:
            mat = mat_slot.material_interface
            base_mat = mat.get_base_material() if isinstance(mat, unreal.MaterialInstance) else (mat if isinstance(mat, unreal.Material) else None)
            if base_mat and not base_mat.get_editor_property("used_with_instanced_static_meshes"):
                base_mat.set_editor_property("used_with_instanced_static_meshes", True)
                asset_sub.save_loaded_asset(base_mat)
        bounds = obj.get_bounds()
        ext = bounds.box_extent * 2.0
        report.append(f"{asset_path} | size=({ext.x:.1f}, {ext.y:.1f}, {ext.z:.1f}) | origin=({bounds.origin.x:.1f}, {bounds.origin.y:.1f}, {bounds.origin.z:.1f})")
    asset_sub.save_asset(asset_path, only_if_is_dirty=False)

out_txt = r"C:\Users\bhupa\.gemini\antigravity\brain\bffdfd1d-a9f2-4d7f-803f-9606ea7e588d\scratch\imported_ruins_report.txt"
with open(out_txt, "w") as f:
    f.write("\n".join(report))
unreal.log(f"[RUINS] IMPORTED_RUINS_COUNT={len(report)}")
