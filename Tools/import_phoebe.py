import os
import unreal as u

# Execute in the LostScore editor with PIE stopped. The Knight assets are
# templates only. Only save assets under Characters/Phoebe.
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert u.Paths.get_project_file_path().endswith('LostScore.uproject')
assert not editor.get_game_world(), 'Stop PIE before importing'
lib = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
characters = '/Game/LostScore/Characters/'
root = characters + 'Phoebe/'
source = os.path.abspath(os.path.join(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()), '../../source_art/Phoebe'))
clips = {'Idle': 24, 'Run': 16, 'Rise': 8, 'Fall': 8, 'Nap': 48, 'Hat': 48, 'Polish': 48}


def template(relative):
    path = root + relative
    if lib.does_asset_exist(path):
        return lib.load_asset(path)
    return lib.duplicate_asset(characters + 'Knight/' + relative, path)


def import_clip(action):
    count = clips[action]
    name = 'T_Phoebe_' + action
    dest = root + action
    filename = os.path.join(source, name + '.png')
    assert os.path.isfile(filename), filename
    task = u.AssetImportTask()
    for prop, val in dict(filename=filename, destination_path=dest, replace_existing=True,
                          automated=True, save=True).items():
        task.set_editor_property(prop, val)
    tools.import_asset_tasks([task])
    paths = task.get_editor_property('imported_object_paths')
    assert paths and paths[0].startswith(dest + '/' + name + '.'), str(paths)
    texture = lib.load_asset(dest + '/' + name)
    texture.set_editor_property('filter', u.TextureFilter.TF_NEAREST)
    texture.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    fb = template('FB_' + action)
    keys = list(fb.get_editor_property('key_frames'))
    assert len(keys) == count
    for i in range(count):
        sprite = template(f'{action}/S_{action}_{i:02d}')
        uv = u.Vector2D(i % 8 * 352, i // 8 * 240)
        sprite.set_editor_property('source_texture', texture)
        # Paper2D uses the imported atlas dimensions to rescale sprites on reload.
        sprite.set_editor_property('source_texture_dimension', u.Vector2D(2816, 240 * (count // 8)))
        sprite.set_editor_property('source_uv', uv)
        sprite.set_editor_property('source_dimension', u.Vector2D(352, 240))
        sprite.set_editor_property('pixels_per_unreal_unit', 92 / 90)
        geometry = sprite.get_editor_property('render_geometry')
        geometry.set_editor_property('geometry_type', u.SpritePolygonMode.SOURCE_BOUNDING_BOX)
        sprite.set_editor_property('render_geometry', geometry)
        assert sprite.get_editor_property('source_texture') == texture
        assert sprite.get_editor_property('source_uv') == uv
        assert sprite.get_editor_property('source_dimension') == u.Vector2D(352, 240)
        keys[i].set_editor_property('sprite', sprite)
    fb.set_editor_property('key_frames', keys)
    assert fb.get_sprite_at_frame(count - 1) == sprite
    if not lib.save_directory(dest, True, True) or not lib.save_loaded_asset(fb, True):
        raise RuntimeError('Could not save ' + action)
    return fb.get_path_name()


if __name__ == '__main__':
    for clip in clips:
        u.log(import_clip(clip))
