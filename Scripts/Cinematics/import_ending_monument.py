import unreal


def main():
    asset_sub = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    dest_path = "/Game/Art/Environment/EndingMonument"
    if asset_sub.does_directory_exist(dest_path):
        asset_sub.delete_directory(dest_path)

    glb_path = r"C:\GAMEJAM_2026\Projects\JamStarter_Cinematics\Saved\TempImport\MayanTemple.glb"

    pipeline = unreal.InterchangeGenericAssetsPipeline()
    pipeline.mesh_pipeline.set_editor_property("combine_static_meshes", True)

    import_params = unreal.ImportAssetParameters()
    import_params.is_automated = True
    import_params.override_pipelines.append(unreal.SoftObjectPath(pipeline.get_path_name()))

    source_data = unreal.InterchangeManager.create_source_data(glb_path)
    interchange_mgr = unreal.InterchangeManager.get_interchange_manager_scripted()
    ok = interchange_mgr.import_asset(dest_path, source_data, import_params)
    unreal.log(f"[MONUMENT] Interchange import_asset ok={ok}")

    assets = asset_sub.list_assets(dest_path, recursive=True, include_folder=False)
    unreal.log(f"[MONUMENT] Total imported assets: {len(assets)}")
    for asset_path in assets:
        obj = asset_sub.load_asset(asset_path)
        if isinstance(obj, unreal.StaticMesh):
            bounds = obj.get_bounds()
            unreal.log(f"[MONUMENT] StaticMesh: {asset_path} | Origin={bounds.origin} | BoxExtent={bounds.box_extent}")
            asset_sub.save_asset(asset_path, only_if_is_dirty=False)


if __name__ == "__main__":
    main()
