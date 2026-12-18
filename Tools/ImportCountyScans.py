"""Import only the pinned CC0 texture maps. Run inside UE after FetchCountyScans.ps1."""
import hashlib
from pathlib import Path
import unreal as u

scans = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "CountyScans"
root = "/Game/County/Scans"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
for line in Path(__file__).with_name("CountyScans.sha256").read_text().splitlines():
    file, digest = line.split()
    src = scans / file
    if hashlib.sha256(src.read_bytes()).hexdigest() != digest:
        raise ValueError(file)
    name = src.stem
    key = root + "/" + name
    if assets.does_asset_exist(key):
        continue
    task = u.AssetImportTask()
    task.set_editor_property("filename", src.as_posix())
    task.set_editor_property("destination_path", root)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", False)
    tools.import_asset_tasks([task])
    tex = assets.load_asset(key)
    if not tex:
        raise RuntimeError(key)
    normal = "_nor_dx_" in name
    tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_NORMALMAP if normal
                            else u.TextureCompressionSettings.TC_DEFAULT)
    tex.set_editor_property("srgb", "_diff_" in name)
    tex.set_editor_property("flip_green_channel", False)
    if not assets.save_loaded_asset(tex, False):
        raise RuntimeError(key)
u.log("County scans ready")
