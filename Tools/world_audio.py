"""Импортирует плейлисты и звуковое окружение миров из подготовленных миксов в Unreal."""

from pathlib import Path

import unreal as u

folder = Path(u.Paths.project_saved_dir()).resolve() / "Audio" / "Worlds"
for world in ("Grove", "Canyon", "North", "Dunes", "Steppe"):
    for suffix in ("0", "1", "2", "Air", "Bite", "Rise", "Sink"):
        if world == "Dunes" and suffix == "Bite":
            continue
        key = world + suffix
        wall = suffix in ("Rise", "Sink")
        if not wall and u.EditorAssetLibrary.does_asset_exist("/Game/Sounds/" + key):
            continue
        source = folder.parent / "Walls" if wall else folder
        task = u.AssetImportTask()
        task.filename = str(source / (key + ".wav"))
        task.destination_path = "/Game/Sounds"
        task.destination_name = key
        task.automated = task.replace_existing = task.save = True
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
        clip = u.load_asset("/Game/Sounds/" + key)
        if not clip:
            raise RuntimeError(key)
        clip.set_editor_property("looping", suffix == "Air")
        u.EditorAssetLibrary.save_loaded_asset(clip)
