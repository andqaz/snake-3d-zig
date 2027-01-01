"""Готовит проверяемые блоки Wasm для Edge на iOS при развёртывании GitHub Pages.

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


def prepare(root: Path) -> None:
    """Проверяет модуль и добавляет в шаблон отдельный путь его загрузки на iOS."""
    files = json.loads((root / "wasm-cache.json").read_text(encoding="utf8"))
    (module,) = [item for item in files if item["url"].endswith(".wasm")]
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
    manifest = {"sha1": module["sha1"], "size": module["size"], "blocks": blocks}
    helper = Path(__file__).with_name("edge-ios.js").read_text(encoding="utf8")
    helper = replace_once(helper, "__ZIG_PARTS__", json.dumps(manifest))
    loader = (root / "wasm-loader.js").read_text(encoding="utf8")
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
    function reportProgress(data) {""",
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
    print(name, len(blocks), sum(b["packed"] for b in blocks))


if __name__ == "__main__":
    prepare(Path(sys.argv[1]))
