"""Импортирует оригинальные записи и настраивает циклическое воспроизведение музыки в Unreal."""

from pathlib import Path

import unreal as u

folder = Path(u.Paths.project_saved_dir()).resolve() / "Audio"
for name, length in {
    "Canopy": 80,
    "Bite": 0.7,
    "Fall": 1.5,
    "Record": 2.4,
    "Click": 0.3,
    "Rain": 28,
}.items():
    if name != "Rain" and u.EditorAssetLibrary.does_asset_exist("/Game/Sounds/" + name):
        continue
    task = u.AssetImportTask()
    task.filename = str(
        folder / "Rain.wav"
        if name == "Rain"
        else next(folder.glob(f"music-{length}s-*.wav"))
    )
    task.destination_path = "/Game/Sounds"
    task.destination_name = name
    task.automated = task.replace_existing = task.save = True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    clip = u.load_asset("/Game/Sounds/" + name)
    clip.set_editor_property("looping", name in ("Canopy", "Rain"))
    u.EditorAssetLibrary.save_loaded_asset(clip)
