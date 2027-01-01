"""Импортирует подготовленные mix_hiss.py однократные звуки дыхания.
Имена ресурсов соответствуют банкам миров в WorldAudio.cpp.
"""
from pathlib import Path
import unreal as u

folder = Path(u.Paths.project_saved_dir()).resolve() / "Audio/Hiss"
for world in ("Grove", "Canyon", "North", "Steppe"):
    name = world + "Hiss"
    task = u.AssetImportTask()
    task.filename = str(folder / (name + ".wav"))
    task.destination_path = "/Game/Sounds"
    task.destination_name = name
    task.automated = task.replace_existing = task.save = True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    clip = u.load_asset("/Game/Sounds/" + name)
    if not clip:
        raise RuntimeError(name)
    clip.set_editor_property("looping", False)
    u.EditorAssetLibrary.save_loaded_asset(clip)
