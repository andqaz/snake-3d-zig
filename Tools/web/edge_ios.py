"""Готовит проверяемые блоки игры на iOS при развёртывании GitHub Pages.

Дорабатывает только распакованный загрузчик Unreal. Исходные бинарники
и архив релиза остаются неизменными.
"""

import gzip
import hashlib
import json
import sys
from pathlib import Path

BLOCK_BYTES = 4 * 1024 * 1024


def replace_once(source: str, old: str, new: str) -> str:
    """Прерывает публикацию, если шаблон Unreal изменился."""
    if source.count(old) != 1:
        raise ValueError(f"Unexpected Unreal loader structure: {old}")
    return source.replace(old, new)


def pack(root: Path, module: dict) -> dict:
    """Разбивает файл на части и сверяет итог с манифестом Unreal."""
    binary = root / module["url"]
    target = root / "edge"
    target.mkdir(exist_ok=True)
    blocks = []
    checksum = hashlib.sha1()
    with binary.open("rb") as stream:
        while block := stream.read(BLOCK_BYTES):
            checksum.update(block)
            digest = hashlib.sha256(block).hexdigest()
            packed = gzip.compress(block, compresslevel=5, mtime=0)
            (target / f"{digest}.bin").write_bytes(packed)
            blocks.append(
                {"length": len(block), "digest": digest, "packed": len(packed)}
            )
    if (
        checksum.hexdigest() != module["sha1"]
        or binary.stat().st_size != module["size"]
    ):
        raise ValueError("Module does not match the Unreal manifest")
    return {**module, "blocks": blocks}


def prepare(root: Path) -> None:
    """Готовит обработчик данных и загрузчик для одной и той же сборки."""
    files = json.loads((root / "wasm-cache.json").read_text(encoding="utf8"))
    (module,) = [item for item in files if item["url"].endswith(".wasm")]
    manifest = pack(root, module)
    assets = [pack(root, item) for item in files if item is not module]
    source = Path(__file__).parent
    common = (source / "edge-block.js").read_text(encoding="utf-8-sig") + "\n"
    worker = common + (source / "edge-worker.js").read_text(encoding="utf-8-sig")
    worker = replace_once(worker, "__ZIG_ASSETS__", json.dumps(assets)).encode()
    worker_name = "zig-ios-sw-" + hashlib.sha256(worker).hexdigest()[:16] + ".js"
    (root / worker_name).write_bytes(worker)
    helper = common + (source / "edge-ios.js").read_text(encoding="utf-8-sig")
    helper = replace_once(helper, "__ZIG_PARTS__", json.dumps(manifest))
    loader = (root / "wasm-loader.js").read_text(encoding="utf8")
    loader = replace_once(
        loader,
        "function swUrl() {",
        "function swUrl() {\n  if (zigIOS()) return '" + worker_name + "?isolate=1';",
    )
    loader = replace_once(
        loader,
        "swScope = registration.scope;",
        "swScope = registration.scope;\n        if (zigIOS()) await zigWaitForWorker(registration);",
    )
    loader = replace_once(
        loader,
        "const splitFiles = files.filter(",
        "const edgeModule = zigEdgeModule(files);\n  const splitFiles = files.filter(",
    )
    loader = replace_once(
        loader,
        "{ type: 'bind', files }",
        "{ type: 'bind', files: edgeModule ? files.filter(f => f !== edgeModule) : files }",
    )
    loader = replace_once(
        loader,
        "const earlyModule = earlyListed &&",
        """let edgeProgress;
  const earlyModule = edgeModule ? zigCompile(signal, bytes => edgeProgress?.(bytes)) : earlyListed &&""",
    )
    loader = replace_once(
        loader,
        "const wire = f => f.br || f.size;",
        """const wire = f => f === edgeModule ? zigParts.blocks.reduce((a,b) => a + b.packed, 0) : f.br || f.size;""",
    )
    loader = replace_once(
        loader,
        "if (data.type !== 'progress') return;",
        """if (data.type === 'progress') reportProgress(data);
    });
    if (edgeModule) edgeProgress = loaded => reportProgress({
      url: new URL(edgeModule.url, location.href).href, loaded
    });
    function reportProgress(data) {
      zigProgress?.();""",
    )
    loader = replace_once(
        loader, "    });\n  }\n  progress(cached ?", "    }\n  }\n  progress(cached ?"
    )
    loader = replace_once(
        loader,
        "let earlyFrom = 'data cache';",
        "let earlyFrom = edgeModule ? 'verified gzip blocks' : 'data cache';",
    )
    script = (helper + "\n" + loader).encode()
    name = "zig-loader-" + hashlib.sha256(script).hexdigest()[:16] + ".js"
    (root / name).write_bytes(script)
    page = root / "index.html"
    html = replace_once(
        page.read_text(encoding="utf8"), 'src="wasm-loader.js"', f'src="{name}"'
    )
    page.write_text(html, encoding="utf8")
    print(name, worker_name, len(assets))


if __name__ == "__main__":
    prepare(Path(sys.argv[1]))
