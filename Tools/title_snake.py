"""Собирает атласы Coil для Unreal из рендеров Blender (coil_studio.py --all).
Меняет оттенок чешуи по сцене, сохраняя цвет глаз, языка и брюшка.
"""

from pathlib import Path

from PIL import Image, ImageFilter

FOLDER = Path(__file__).resolve().parents[1] / "Saved" / "Hud"
SIZE = 256
SIDE = 8
# Диапазон тонов от светлых щитков до тёмных поперечных полос (HSV 0..255).
PALETTES = (None, (33, 0), (134, 162), (40, 11), (34, 19))


def variations(frame):
    """Возвращает варианты одного ракурса с общей полупрозрачной тенью."""
    frame = frame.resize((SIZE, SIZE), Image.Resampling.LANCZOS)
    alpha = frame.getchannel("A")
    shadow = Image.new("RGBA", frame.size)
    shadow.paste(
        (2, 9, 9, 180),
        (1, 5, SIZE + 1, SIZE + 5),
        alpha.filter(ImageFilter.GaussianBlur(2.6)),
    )
    hue, sat, value = frame.convert("HSV").split()
    for palette in PALETTES:
        layer = frame
        if palette:
            low, high = palette
            ramp = [
                round(low + (high - low) * min(1, max(0, (h - 47) / 72)))
                if 42 <= h <= 133
                else h
                for h in range(256)
            ]
            layer = Image.merge(
                "HSV",
                (
                    hue.point(ramp),
                    sat.point(lambda c: c * 0.57) if palette == PALETTES[-1] else sat,
                    value,
                ),
            ).convert("RGBA")
            layer.putalpha(alpha)
        yield Image.alpha_composite(shadow, layer)


if __name__ == "__main__":
    sheets = [Image.new("RGBA", (SIDE * SIZE, SIDE * SIZE)) for _ in PALETTES]
    for index in range(SIDE**2):
        with Image.open(FOLDER / "Studio" / f"{index:02}.png") as frame:
            x, y, right, bottom = frame.getchannel("A").getbbox()
            if min(x, y, frame.width - right, frame.height - bottom) < 6:
                raise ValueError(f"Край кадра {index} слишком близко к модели")
            for sheet, sprite in zip(sheets, variations(frame), strict=True):
                sheet.paste(sprite, (index % SIDE * SIZE, index // SIDE * SIZE))
    for i, sheet in enumerate(sheets):
        sheet.save(FOLDER / f"Coil{i}.png", compress_level=2)
