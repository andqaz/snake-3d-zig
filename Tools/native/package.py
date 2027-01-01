"""Упаковка настольных Shipping-сборок ZIG из staging-каталогов Unreal.
Проверяет архитектуру игрового процесса и архив, не включает профиль игрока
или служебные манифесты. Результат публикуется в Release только после проверки.
"""

import argparse
import hashlib
import struct
import tarfile
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
STAGING = ROOT / "Saved/Native59"
OUTPUT = ROOT / "Release/Native"
MACHINES = {"WinARM64": 0xAA64, "Win64": 0x8664}


def pe_machine(path: Path) -> int:
    """Читает Machine из PE-заголовка EXE или DLL без загрузки библиотеки."""
    with path.open("rb") as stream:
        if stream.read(2) != b"MZ":
            raise ValueError(path)
        stream.seek(60)
        stream.seek(struct.unpack("<I", stream.read(4))[0])
        if stream.read(4) != b"PE\x00\x00":
            raise ValueError(path)
        return struct.unpack("<H", stream.read(2))[0]


def collect(target: str) -> dict[Path, Path]:
    """Находит единственную сборку нужной архитектуры, проверяет данные игры."""
    stage = STAGING / ("Stage-" + target)
    candidates = list(stage.glob("*/Snake/Binaries/*/Snake*Shipping*"))
    games = [
        p
        for p in candidates
        if p.suffix.lower() == ("" if target.startswith("Linux") else ".exe")
    ]
    if len(games) != 1:
        raise ValueError(f"Неоднозначный выбор игры: {candidates}")
    game = games[0]
    root = game.parents[3]
    if not list((root / "Snake/Content/Paks").glob("*.pak")):
        raise ValueError("Отсутствует пакет ресурсов")
    if target.startswith("Linux"):
        with game.open("rb") as stream:
            header = stream.read(20)
        if header[:6] != b"\x7fELF\x02\x01" or int.from_bytes(
            header[18:], "little"
        ) != (183 if target == "LinuxArm64" else 62):
            raise ValueError(f"Неверный ELF для {target}")
    elif pe_machine(game) != MACHINES[target]:
        raise ValueError(f"Неверная архитектура {game}")
    files = {}
    for path in sorted(root.rglob("*")):
        rel = path.relative_to(root)
        if not path.is_file() or path.name.startswith("Manifest_"):
            continue
        if "Saved" in rel.parts or path.suffix.lower() in {
            ".log",
            ".sav",
            ".pdb",
            ".debug",
            ".sym",
        }:
            continue
        if target.startswith("Linux") and ".so" in path.suffixes:
            with path.open("rb") as stream:
                elf = stream.read(20)
            machine = int.from_bytes(elf[18:], "little")
            # В комплекте UE резервный загрузчик Vulkan только для x64.
            # На ARM64 движок сначала открывает системную libvulkan.so.1.
            if target == "LinuxArm64" and path.name == "libvulkan.so" and machine == 62:
                continue
            # В комплекте MsQuic имя без версии — скрипт линковщика GNU.
            # Целевую библиотеку .so.2 проверяем обычным путём при обходе.
            if (
                path.name == "libmsquic.so"
                and path.read_bytes().strip() == b"INPUT (libmsquic.so.2)"
                and path.with_name("libmsquic.so.2").is_file()
            ):
                files[rel] = path
                continue
            if elf[:4] != b"\x7fELF" or machine != (
                183 if target == "LinuxArm64" else 62
            ):
                raise ValueError(f"Неверная архитектура {rel}")
        files[rel] = path
    files[Path("LICENSE.md")] = ROOT / "LICENSE.md"
    print(target, game.relative_to(root), len(files), flush=True)
    return files


def windows(target: str, files: dict[Path, Path], dest: Path) -> None:
    """Добавляет соответствующий Visual C++ Runtime и проверяет CRC ZIP."""
    arch = "arm64" if target == "WinARM64" else "x64"
    if target == "WinARM64":
        if Path("Snake/Binaries/Win64/Snake-Win64-Shippingarm64.exe") not in files:
            raise ValueError("Имя файла игры отличается от ожидаемого загрузчиком")
        files[Path("Snake.exe")] = STAGING / "Snake.exe"
    vs = Path("C:/Program Files/Microsoft Visual Studio")
    runtime = max(
        vs.glob(f"*/*/VC/Redist/MSVC/*/{arch}/Microsoft.VC*.CRT"),
        key=lambda p: tuple(map(int, p.parents[1].name.split("."))),
    )
    for dll in runtime.glob("*.dll"):
        if pe_machine(dll) == MACHINES[target]:
            files.setdefault(Path("Snake/Binaries/Win64") / dll.name, dll)
    for rel, src in files.items():
        if (
            rel.suffix.lower() in {".exe", ".dll"}
            and pe_machine(src) != MACHINES[target]
        ):
            raise ValueError(f"Архитектура {rel} не соответствует {arch}")
    with zipfile.ZipFile(dest, "w", zipfile.ZIP_DEFLATED, compresslevel=5) as archive:
        for name, path in files.items():
            archive.write(path, name)
    with zipfile.ZipFile(dest) as archive:
        if archive.testzip() or "Snake.exe" not in archive.namelist():
            raise ValueError("Проверка Windows ZIP не пройдена")


def linux(files: dict[Path, Path], dest: Path) -> None:
    """Назначает права Unix при упаковке файлов, собранных на Windows."""
    if Path("Snake-Arm64.sh") in files:
        files[Path("Snake.sh")] = files.pop(Path("Snake-Arm64.sh"))
    if Path("Snake.sh") not in files:
        raise ValueError("Не найден стартовый скрипт")
    files[Path("Snake.sh")] = Path(__file__).with_name("Snake.sh")
    with tarfile.open(dest, "w:gz", compresslevel=5) as archive:
        for rel, path in files.items():
            info = archive.gettarinfo(str(path), "ZIG/" + rel.as_posix())
            info.mode = (
                0o755
                if rel.suffix == ".sh" or ("Binaries" in rel.parts and not rel.suffix)
                else 0o644
            )
            with path.open("rb") as stream:
                archive.addfile(info, stream)
    with tarfile.open(dest) as archive:
        if (
            len(archive.getmembers()) != len(files)
            or archive.getmember("ZIG/Snake.sh").mode != 0o755
        ):
            raise ValueError("Проверка Linux tar.gz не пройдена")


def package(target: str) -> None:
    """Создаёт архив и контрольную сумму для выбранной платформы."""
    files = collect(target)
    OUTPUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=STAGING) as temp:
        archive = Path(temp) / (
            "ZIG-Linux-aarch64.tar.gz"
            if target == "LinuxArm64"
            else "ZIG-Linux-x86_64.tar.gz"
            if target.startswith("Linux")
            else f"ZIG-{target}.zip"
        )
        if target.startswith("Linux"):
            linux(files, archive)
        else:
            windows(target, files, archive)
        digest = hashlib.sha256()
        with archive.open("rb") as stream:
            for block in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(block)
        result = archive.replace(OUTPUT / archive.name)
        (OUTPUT / (result.name + ".sha256")).write_text(
            f"{digest.hexdigest()}  {result.name}\n", encoding="ascii"
        )
        print(result, result.stat().st_size, digest.hexdigest())


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", choices=["Linux", "LinuxArm64", *MACHINES])
    package(parser.parse_args().target)
