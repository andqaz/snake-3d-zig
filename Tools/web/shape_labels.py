"""Готовит контуры слов для Slate на Wasm без ICU и HarfBuzz.
Запуск после изменения languages.tsv: python Tools/web/shape_labels.py <Engine>.
Требуются fonttools и uharfbuzz только при пересборке словаря.
"""

import csv
import re
import sys
from pathlib import Path

import uharfbuzz as hb
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont

ROOT = Path(__file__).resolve().parents[2] / "Content/Interface"
EM = 1000
FIRST = 0xE000


def outline(face, word):
    """Собирает одно слово из позиций HarfBuzz, сохраняя лигатуры и смещения огласовок."""
    font, shaper = face
    buffer = hb.Buffer()
    buffer.add_str(word)
    buffer.guess_segment_properties()
    hb.shape(shaper, buffer)
    glyphs = font.getGlyphSet()
    pen = TTGlyphPen(None)
    scale = EM / font["head"].unitsPerEm
    x = 0
    for info, pos in zip(buffer.glyph_infos, buffer.glyph_positions):
        if info.codepoint == 0:
            raise ValueError(f"Missing glyph in {word!r}")
        shape = DecomposingRecordingPen(glyphs)
        glyphs[font.getGlyphName(info.codepoint)].draw(shape)
        shape.replay(TransformPen(pen, (scale, 0, 0, scale, (x + pos.x_offset)*scale, pos.y_offset*scale)))
        x += pos.x_advance
    return pen.glyph(), round(x * scale)


def build(engine):
    """Пишет web-шрифт, таблицу подстановок и лицензию исходных гарнитур Noto."""
    arabic = engine / "Content/Slate/Fonts/NotoNaskhArabicUI-Regular.ttf"
    faces = {}
    for code, path in {
        "ar": arabic, "ur": arabic,
        "hi": ROOT / "notosansdevanagari.ttf", "bn": ROOT / "notosansbengali.ttf",
    }.items():
        font = TTFont(path)
        faces[code] = (font, hb.Font(hb.Face(path.read_bytes())))
    glyphs = {".notdef": TTGlyphPen(None).glyph()}
    widths = {".notdef": 500}
    codes = {}
    labels = {}
    with (ROOT / "languages.tsv").open(encoding="utf-8") as src:
        rows = csv.reader(src, delimiter="\t")
        languages = next(rows)
        for row in rows:
            for lang, face in faces.items():
                value = row[languages.index(lang)]
                if value.isascii():
                    continue
                # В каталоге латинские обозначения клавиш отделены пробелами.
                tokens = re.findall(r"[\u0600-\u06ff\u0900-\u09ff]+|[a-zA-Z0-9]+|\s+|.", value)
                if lang in ("ar", "ur"):
                    tokens = [t.translate(str.maketrans("()", ")(")) for t in reversed(tokens)]
                for i, token in enumerate(tokens):
                    if not re.match(r"[\u0600-\u06ff\u0900-\u09ff]", token):
                        continue
                    if token not in codes:
                        code = FIRST + len(codes)
                        if code > 0xF8FF:
                            raise ValueError("Private glyph range exhausted")
                        name = f"uni{code:04X}"
                        glyphs[name], widths[name] = outline(face, token)
                        codes[token] = code
                    tokens[i] = chr(codes[token])
                labels[value] = "".join(tokens)
    builder = FontBuilder(EM, isTTF=True)
    builder.setupGlyphOrder(list(glyphs))
    builder.setupCharacterMap({code: f"uni{code:04X}" for code in codes.values()})
    builder.setupGlyf(glyphs)
    metrics = {k: (widths[k], getattr(g, "xMin", 0)) for k, g in glyphs.items()}
    builder.setupHorizontalMetrics(metrics)
    builder.setupHorizontalHeader(ascent=1000, descent=-450)
    copyrights = "Copyright 2013 Google Inc. All Rights Reserved.\nCopyright 2022 The Noto Project Authors"
    builder.setupNameTable({"familyName": "Zig Labels", "styleName": "Regular",
                            "fullName": "Zig Labels Regular", "psName": "ZigLabels-Regular",
                            "copyright": copyrights, "licenseDescription": "SIL Open Font License 1.1"})
    builder.setupOS2(sTypoAscender=1000, sTypoDescender=-450, usWinAscent=1100, usWinDescent=550)
    builder.setupPost()
    builder.setupMaxp()
    builder.font.recalcTimestamp = False
    builder.font["head"].created = builder.font["head"].modified = 2082844800
    builder.save(ROOT / "ziglabels.ttf")
    license_text = (ROOT / "notosans-OFL.txt").read_text(encoding="utf8").split("\n", 1)[1]
    license_text = "\n".join(line.rstrip() for line in license_text.splitlines()) + "\n"
    (ROOT / "ziglabels-OFL.txt").write_text(copyrights + "\n" + license_text, encoding="utf8")
    (ROOT / "ziglabels.tsv").write_text(
        "".join(f"{key}\t{value}\n" for key, value in labels.items()), encoding="utf8")
    print(len(labels), "labels,", len(codes), "shaped words")


if __name__ == "__main__":
    build(Path(sys.argv[1]))
