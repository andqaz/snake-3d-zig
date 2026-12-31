"""Создаёт бесшовные карты цвета и нормалей для импорта материалов в Unreal."""

from pathlib import Path

import numpy as np
from PIL import Image

out = Path("Saved/Textures")
out.mkdir(parents=True, exist_ok=True)
rng = np.random.default_rng(91)
n = 1024
y, x = np.mgrid[:n, :n] / n


def noise(size):
    """Интерполирует периодическую решётку случайных значений."""
    v = rng.standard_normal((size, size))
    i, j = (x * size).astype(int), (y * size).astype(int)
    a, b = x * size - i, y * size - j
    a, b = a * a * (3 - 2 * a), b * b * (3 - 2 * b)
    return sum(
        v[(i + s) % size, (j + t) % size] * (a if s else 1 - a) * (b if t else 1 - b)
        for s in range(2)
        for t in range(2)
    )


def save(name, color, height):
    """Сохраняет линейный рельеф как касательные нормали DirectX и отдельный альбедо."""
    Image.fromarray(np.uint8(np.clip(color, 0, 255))).convert("RGB").save(
        out / (name + ".png")
    )
    dx, dy = [np.roll(height, 1, axis) - np.roll(height, -1, axis) for axis in [1, 0]]
    normal = np.stack([dx, dy, np.ones_like(dx)], 2)
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    Image.fromarray(np.uint8(127.5 * (normal + 1))).save(out / (name + "_N.png"))


grain = sum(noise(2**i) * 0.84**i for i in range(2, 11))
vein = np.exp(-abs(noise(5) + 0.28 * grain) * 13)
save("Slate", 202 + grain * 17 + vein * 26, grain * 0.31 + vein * 0.19)
u, v = x * 12, y * 16
r = np.minimum.reduce(
    [((u + s) % 1 - 0.5) ** 2 + ((v + s) % 1 - 0.5) ** 2 for s in (0, 0.5)]
)
scale = np.clip(1 - np.sqrt(r) * 2.8, 0, 1) ** 0.45
pattern = np.cos(x * 4 * np.pi + 1.27 * np.cos(y * 4 * np.pi) + 0.12 * grain)
base = np.where(pattern < -0.48, 82, np.where(pattern < -0.31, 245, 196))
save("Scales", base * (0.5 + 0.63 * scale) + grain * 6, scale * 3 + 0.04 * grain)

# Мелкая чешуя и песчаные гребни используют тот же периодический шум, что и камень.
a = 2 * np.pi
phase = a * (
    y * 15 + np.sin(a * x) * 0.47 + 0.25 * np.sin(a * (3 * x + 2 * y)) + 0.1 * noise(6)
)
ridge = np.sin(phase) + 0.27 * np.sin(2 * phase + 0.6)
grit = rng.standard_normal(x.shape)
save(
    "Dune",
    218 + grit * 15 + ridge * 4 + grain * 7,
    ridge * 0.54 + 0.11 * grit + 0.055 * grain,
)
u = x * 23
v = y * 34
row = np.floor(v)
edge = (v % 1 - 0.5) * 2
arc = (u + 0.5 * (row % 2) + 0.41 * edge**2) % 1
scute = np.minimum(np.minimum(arc, 1 - arc) * 7, (1 - abs(edge)) * 5)
relief = np.clip(scute, 0, 1) ** 0.53
save(
    "Dermis",
    175 + relief * 64 + grain * 7 + grit * 5,
    relief * 0.95 + 0.21 * np.cos(arc * a) + 0.027 * grain,
)

# Потрескавшийся хитин. Расстояния до двух ближайших центров задают нерегулярные швы пластинок.
warp = noise(6) * 0.21 + noise(28) * 0.065 + grain * 0.018
cx, cy = x * 18 + warp, y * 12 + 0.15 * noise(8) + grain * 0.019
ix, iy = np.floor(cx).astype(int), np.floor(cy).astype(int)
sites = rng.uniform(0.11, 0.89, (18, 12, 2))
first = np.full_like(x, 100.0)
second = first.copy()
for di in (-1, 0, 1):
    for dj in (-1, 0, 1):
        ox, oy = ix + di, iy + dj
        site = sites[ox % 18, oy % 12]
        dist = np.hypot(cx - ox - site[:, :, 0], cy - oy - site[:, :, 1])
        second = np.minimum(second, np.maximum(first, dist))
        first = np.minimum(first, dist)
cracks = np.exp(-18 * (second - first))
ridges = np.sin(a * (x * 35 + noise(6) * 0.68 + noise(24) * 0.1))
pores = np.maximum(0, grit - 1.37)
save(
    "Chitin",
    202 + grain * 16 - 59 * cracks + 9 * ridges + grit * 9,
    0.16 * grain - 0.66 * cracks + 0.34 * ridges - 0.23 * pores,
)
# Смещённые ряды килеватых чешуек с мягкой выпуклостью и небольшими неоднородностями окраски.
u, v = x * 27 + 0.018 * grain, y * 44 + 0.012 * grain
dy = v % 1 - 0.5
s = (u + 0.5 * (np.floor(v) % 2) + 1.52 * dy**2) % 1
plate = np.clip(np.minimum(np.minimum(s, 1 - s) * 10, (0.5 - abs(dy)) * 13), 0, 1)
keel = np.exp(-(dy**2) * 31) * np.sin(np.pi * s)
save(
    "Ophidian",
    182 + 47 * plate + grain * 9 + 9 * keel + grit * 5,
    0.61 * plate + 0.91 * keel - 0.6 * s + 0.035 * grain,
)

# Выветренная кожа подземного хищника с пятнами пигмента и поперечными складками.
hide = grain + 0.53 * noise(9) + 0.6 * noise(15)
fold = np.cos(a * (x * 7 + 0.19 * noise(4) + 0.043 * grain))
save(
    "Hide",
    191 + hide * 22 + grit * 10 + fold * 7,
    0.16 * grain + 0.06 * grit + 0.5 * fold - 0.18 * pores,
)
