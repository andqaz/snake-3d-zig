"""Импортирует синтезированные звуки салюта и предметов в банк эффектов Unreal.
Имена совпадают с таблицей залпов HUD. Циклическое воспроизведение отключено.
"""

from pathlib import Path

import unreal as u

root = Path(u.Paths.project_saved_dir()).resolve() / "Audio"
clips = list((root / "Pickups").glob("*.wav"))
if len(clips) != 20:
    raise ValueError("Сначала запустите mix_pickups.py")
clips.extend(
    root / "Fireworks" / f"Salvo{s}.wav" for s in ("Rise", "Pop", "Bloom", "Finale")
)
for path in clips:
    name = path.stem
    task = u.AssetImportTask()
    task.filename = str(path)
    task.destination_path = "/Game/Sounds"
    task.destination_name = name
    task.automated = task.replace_existing = task.save = True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    clip = u.load_asset("/Game/Sounds/" + name)
    if not clip:
        raise RuntimeError(name)
    clip.set_editor_property("looping", False)
    u.EditorAssetLibrary.save_loaded_asset(clip)
