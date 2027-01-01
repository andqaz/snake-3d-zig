"""Включает мобильный загрузчик Pages в архив WebGPU для самостоятельной установки.
Принимает проверенную поставку package.py и записывает отдельный архив релиза.
"""

import argparse
import tempfile
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

from edge_ios import prepare


def bundle(source: Path, target: Path) -> None:
    """Добавляет проверенные блоки iOS без изменений исходной поставки Unreal."""
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        with ZipFile(source) as original:
            original.extractall(root)
        prepare(root)
        with ZipFile(target, "x", ZIP_DEFLATED, compresslevel=5) as archive:
            for path in sorted(root.rglob("*")):
                if path.is_file():
                    archive.write(path, path.relative_to(root))
    with ZipFile(target) as archive:
        failure = archive.testzip()
        if failure:
            raise ValueError(f"Invalid ZIP entry {failure}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("target", type=Path)
    args = parser.parse_args()
    bundle(args.source, args.target)
