"""Рельеф и освещение объёмных элементов Unreal Canvas.
По контуру строит скруглённый профиль с фаской, отражением и тенью.
"""

import math

import numpy as np
from PIL import Image, ImageDraw, ImageFilter


def color(hex_code):
    """Возвращает компоненты цвета в шкале sRGB."""
    return np.array(list(bytes.fromhex(hex_code)), dtype="f")


class Relief:
    """Послойная поверхность с общим источником света слева сверху."""

    def __init__(self, size=(128, 128)):
        self.image = Image.new("RGBA", size)
        self.y, self.x = np.indices(size[::-1], dtype="f")

    def paint(self, shape, top, bottom, radius=5, depth=4, metallic=False):
        """Добавляет слой с заданными контуром, шириной скругления и толщиной."""
        mask = Image.new("L", self.image.size)
        shape(ImageDraw.Draw(mask))
        x, y, r, b = mask.getbbox()
        height = (
            np.asarray(mask.filter(ImageFilter.GaussianBlur(radius)), dtype="f") / 255
        )
        ny, nx = np.gradient(-height * radius * 3.7)
        norm = np.sqrt(1 + nx * nx + ny * ny)
        diffuse = ((0.77 - 0.42 * nx - 0.49 * ny) / norm).clip(0, 1)
        spec = ((0.924 - 0.25 * nx - 0.28 * ny) / norm).clip(0, 1) ** 12
        t = ((self.y - y) / (b - y)).clip(0, 1)
        blend = t + 0.06 * np.sin((self.x - x) * 6 / (r - x))
        base = color(top) + (color(bottom) - color(top)) * blend[:, :, None]
        rgb = base * (0.45 + 0.66 * diffuse[:, :, None]) + spec[:, :, None] * 96
        if metallic:
            rgb += np.maximum(0, np.cos(13 * t + self.x * 0.022))[:, :, None] ** 4 * 28
        if depth:
            shadow = mask.filter(ImageFilter.GaussianBlur(depth * 0.65 + 1))
            self.image.paste((6, 10, 20, 195), (1, depth + 2), shadow)
            edge = tuple(np.uint8(color(bottom) * 0.52)) + (255,)
            for j in range(depth, 0, -1):
                self.image.paste(edge, (0, j), mask)
        layer = Image.fromarray(np.uint8(rgb.clip(0, 255)))
        self.image.paste(layer, (0, 0), mask)

    def oval(self, rect, top, bottom, **kw):
        """Выпуклая эллиптическая вставка."""
        self.paint(lambda d: d.ellipse(rect, 255), top, bottom, **kw)

    def box(self, rect, rounding, top, bottom, **kw):
        """Плашка со скруглёнными краями."""
        self.paint(
            lambda d: d.rounded_rectangle(rect, rounding, 255), top, bottom, **kw
        )

    def poly(self, points, top, bottom, **kw):
        """Фаска по контуру многоугольника."""
        self.paint(lambda d: d.polygon(points, 255), top, bottom, **kw)


def polar(x, y, r, a):
    """Координата зубца или деления циферблата."""
    return (x + r * math.cos(a), y + r * math.sin(a))
