"""Enable instanced rendering on the existing presentation material parents."""
import unreal

ROOTS = [
    "/Game/Core/Materials/M_PuzzleBlock_Base",
    "/Game/Art/PuzzleBlocks/M_PuzzleBlock_Styled",
    "/Game/Art/Materials/M_Stone_Master",
]

seen = set()
for path in ROOTS:
    asset = unreal.EditorAssetLibrary.load_asset(path)
    if not asset:
        raise RuntimeError(f"Missing required material: {path}")
    material = asset
    while isinstance(material, unreal.MaterialInstance):
        material = material.get_editor_property("parent")
    if not isinstance(material, unreal.Material):
        raise RuntimeError(f"No Material parent found for {path}: {material}")
    package = material.get_package().get_name()
    if package in seen:
        continue
    seen.add(package)
    material.set_editor_property("used_with_instanced_static_meshes", True)
    if not unreal.EditorAssetLibrary.save_loaded_asset(material):
        raise RuntimeError(f"Could not save {package}")
    unreal.log(f"JamStone: enabled instanced static meshes and saved {package}")
