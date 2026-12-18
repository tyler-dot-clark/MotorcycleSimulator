"""Import the game-ready branch sheet from BuildCountyBotany.ps1."""
from pathlib import Path
import unreal as u

assets = u.EditorAssetLibrary
folder = "/Game/County"
for name in (["CountyTwigs"] if "-CountyFineOnly" in u.SystemLibrary.get_command_line() else ["CountyBoughs", "CountyTwigs"]):
    path = folder + "/" + name
    src = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())) / "CountyScans" / (name + ".png")
    if not src.is_file():
        raise RuntimeError(str(src))
    if not assets.does_asset_exist(path):
        task = u.AssetImportTask()
        task.set_editor_property("filename", src.as_posix())
        task.set_editor_property("destination_path", folder)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", False)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = assets.load_asset(path)
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_DEFAULT)
    tex.set_editor_property("compression_no_alpha", False)
    tex.set_editor_property("do_scale_mips_for_alpha_coverage", True)
    tex.set_editor_property("alpha_coverage_thresholds", u.Vector4(0, 0, 0, .37))
    if not assets.save_loaded_asset(tex, False):
        raise RuntimeError(path)
    u.log("County branch atlas ready " + name)
