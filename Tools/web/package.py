"""Проверяет Shipping-сборку средствами UE 5.9 и упаковывает публичные файлы для Pages.
Принимает путь к Engine и каталог Wasm, созданный BuildCookRun.
"""

import argparse
import hashlib
import json
import subprocess
import sys
import tempfile
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile


def package(engine: Path, stage: Path, target: Path) -> None:
    """Создаёт архив только по проверенному плану UE. При ошибке проверки останавливает выпуск."""
    tools = engine / "Platforms/Wasm/Build/Tools/deploy"
    with tempfile.TemporaryDirectory() as folder:
        plan = Path(folder) / "deploy"
        subprocess.run(
            [sys.executable, str(tools / "check_stage.py"), str(stage)], check=True
        )
        subprocess.run(
            [
                sys.executable,
                str(tools / "deploy.py"),
                "--stage",
                str(stage),
                "--host",
                "zip",
                "--prefix",
                "play",
                "--out",
                str(plan),
            ],
            check=True,
        )
        manifest = json.loads((plan / "deploy-plan.json").read_text(encoding="utf8"))
        if manifest["blocked"]:
            raise ValueError("Unreal deployment blocked")
        with ZipFile(target, "x", ZIP_DEFLATED, compresslevel=5) as archive:
            for item in manifest["objects"]:
                relative = Path(item["key"]).relative_to("play")
                source = (stage / relative).resolve()
                if (
                    not source.is_relative_to(stage.resolve())
                    or source.stat().st_size != item["size"]
                ):
                    raise ValueError(relative)
                archive.write(source, relative)
    with target.open("rb") as data:
        digest = hashlib.sha256()
        for chunk in iter(lambda: data.read(1024 * 1024), b""):
            digest.update(chunk)
        print(digest.hexdigest(), target.name)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("engine", type=Path)
    parser.add_argument("stage", type=Path)
    parser.add_argument("target", type=Path)
    args = parser.parse_args()
    package(args.engine, args.stage, args.target)
