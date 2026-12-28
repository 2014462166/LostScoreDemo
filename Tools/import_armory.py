"""Import just the two weapon atlases in the LostScore editor commandlet."""
import os
import unreal as u

root = u.Paths.convert_relative_path_to_full(u.Paths.project_dir())
assert u.Paths.get_project_file_path().endswith("LostScore.uproject")
for name in ("T_ArmoryRig", "T_Reliquary"):
    task = u.AssetImportTask()
    path = os.path.abspath(os.path.join(root, "../../source_art/Phoebe", name + ".png"))
    dest = "/Game/LostScore/Art/Interface"
    assert os.path.isfile(path)
    for key, val in dict(filename=path, destination_path=dest, replace_existing=True, automated=True, save=True).items():
        task.set_editor_property(key, val)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = u.EditorAssetLibrary.load_asset(dest + "/" + name)
    assert tex and task.get_editor_property("imported_object_paths")
    tex.set_editor_property("filter", u.TextureFilter.TF_NEAREST)
    tex.set_editor_property("mip_gen_settings", u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("compression_settings", u.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("never_stream", True)
    u.EditorAssetLibrary.save_loaded_asset(tex, False)
    u.log("ArmoryImported " + name)
