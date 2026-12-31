"""Импортирует исходные атласы знаков и анимации Snake в Unreal без потери альфа-канала."""

from pathlib import Path

import unreal as u

source = Path(u.Paths.project_dir()).resolve() / "Saved" / "Hud"
for name in ("Relief", "Coil0", "Coil1", "Coil2", "Coil3", "Coil4"):
    task = u.AssetImportTask()
    task.filename = str(source / f"{name}.png")
    task.destination_path = "/Game/UI"
    task.automated = task.replace_existing = task.save = True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    texture = u.load_asset("/Game/UI/" + name)
    if not texture:
        raise RuntimeError(name)
    texture.set_editor_property(
        "compression_settings", u.TextureCompressionSettings.TC_EDITOR_ICON
    )
    texture.set_editor_property("lod_group", u.TextureGroup.TEXTUREGROUP_UI)
    texture.set_editor_property("srgb", True)
    texture.set_editor_property("never_stream", True)
    texture.set_editor_property("filter", u.TextureFilter.TF_TRILINEAR)
    texture.set_editor_property(
        "mip_gen_settings", u.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE
    )
    u.EditorAssetLibrary.save_loaded_asset(texture)
