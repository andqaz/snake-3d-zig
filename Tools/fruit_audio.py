"""Импорт стереомиксов из Saved/Audio/Fruit в банк FruitAudio.cpp.
Запускается редактором Unreal после mix_fruit.py. Проверяет полноту каталога до импорта.
"""
from pathlib import Path
import re
import unreal as u

root = Path(u.Paths.project_dir()).resolve()
catalog = (root / "Source/Snake/FruitCatalog.h").read_text(encoding="utf8")
kinds = set(re.findall(r"Kind::(\w+)", catalog))
folder = root / "Saved/Audio/Fruit"
names = sorted(name + variant for name in kinds for variant in ("Dry", "Wet"))
if not names or any(not (folder / (key + ".wav")).is_file() for key in names):
    raise RuntimeError("Не хватает звуков для каталога плодов")
tasks = []
for key in names:
    task = u.AssetImportTask()
    task.filename = str(folder / (key + ".wav"))
    task.destination_path = "/Game/Sounds/Fruit"
    task.destination_name = key
    task.automated = task.replace_existing = task.save = True
    tasks.append(task)
u.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for key in names:
    clip = u.load_asset("/Game/Sounds/Fruit/" + key)
    if not clip:
        raise RuntimeError(key)
    clip.set_editor_property("looping", False)
    u.EditorAssetLibrary.save_loaded_asset(clip)
u.log(f"Imported {len(names)} fruit effects")
