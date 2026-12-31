"""Геометрия эмблемы Snake для Blender. Строит тело по длине позвоночника,
чешую, голову и язык в одной системе координат для покадровой съёмки.
"""

import math

import numpy as np


def interpolate(points, t):
    """Вычисляет кубический сплайн по узлам с касательными на концах."""
    points = np.asarray(points, dtype=float)
    tangent = np.gradient(points, axis=0)
    i = np.minimum(t.astype(int), len(points) - 2)
    f = (t - i)[..., None]
    a, b = points[i], points[i + 1]
    m, n = tangent[i], tangent[i + 1]
    return a + f * (m + f * (3 * (b - a) - 2 * m - n + f * (2 * (a - b) + m + n)))


def backbone(t):
    """Возвращает точки равного шага и локальные оси для посадки чешуи."""
    nodes = np.array(
        [
            (16, 174),
            (42, 197),
            (85, 209),
            (139, 203),
            (166, 181),
            (161, 155),
            (123, 137),
            (79, 123),
            (51, 102),
            (49, 75),
            (70, 52),
            (105, 40),
            (139, 40),
            (165, 49),
        ],
        float,
    )
    u = np.linspace(0, 1, len(nodes))
    nodes[:, 0] += (3 + 7 * (1 - u) ** 6) * np.sin(t - 7 * u)
    nodes[:, 1] += (
        3 * np.cos(t - 5 * u) + 6 * (1 - u) ** 6 * np.sin(2 * t) + 6 * u**7 * np.sin(t)
    )
    nodes[-2] = nodes[-1] - 27 * np.array(
        [math.cos(0.39 + 0.11 * math.sin(t)), math.sin(0.39 + 0.11 * math.sin(t))]
    )
    curve = interpolate(nodes, np.linspace(0, len(nodes) - 1, 1000))
    d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(curve, axis=0), axis=1))]
    path = np.stack(
        [np.interp(np.linspace(0, d[-1], 601), d, v) for v in curve.T], axis=1
    )
    forward = np.gradient(path, axis=0)
    forward /= np.linalg.norm(forward, axis=1)[:, None]
    return path, forward


def grid(rows, cols, loop=True):
    """Соединяет ряды вершин, замыкая окружности поперечного сечения."""
    return [
        (
            i * cols + j,
            i * cols + (j + 1) % cols,
            (i + 1) * cols + (j + 1) % cols,
            (i + 1) * cols + j,
        )
        for i in range(rows - 1)
        for j in range(cols - int(not loop))
    ]


def body(path, forward):
    """Строит сплошную основу и выпуклые ромбические щитки в шахматном порядке."""

    def surface(u, a, h):
        f = u.clip(0, 1) * 600
        i = np.minimum(f.astype(int), 599)
        w = (f - i)[..., None]
        p = path[i] + w * (path[i + 1] - path[i])
        v = forward[i] + w * (forward[i + 1] - forward[i])
        r = (
            0.18
            + 19.8 * np.sin(np.minimum(u * 1.72, 1) * np.pi / 2) ** 0.85
            - 5.5 * np.maximum((u - 0.72) / 0.28, 0) ** 2
        )
        r += h * np.minimum(1, r / 10)
        lateral = np.sin(a) * r
        return np.stack(
            [
                p[..., 0] - v[..., 1] * lateral,
                p[..., 1] + v[..., 0] * lateral,
                np.cos(a) * r,
            ],
            axis=-1,
        )

    u, a = np.meshgrid(
        np.linspace(0, 1, 260), np.arange(48) * math.tau / 48, indexing="ij"
    )
    yield "Skin", surface(u, a, 0).reshape(-1, 3), grid(260, 48), ["Pine"] * (259 * 48)
    # Расстояние между рядами уменьшается к концу хвоста.
    row, col = np.mgrid[0:86, 0:26].reshape(2, -1)
    center = (row + 0.5 * (col % 2) + 0.6) / 86
    angle = col * math.tau / 26
    theta = np.arange(12) * math.tau / 12
    x = np.r_[0, 0.68 * np.cos(theta), np.cos(theta)]
    y = np.r_[0, 0.68 * np.sin(theta), np.sin(theta)]
    h = np.r_[1.12, np.full(12, 0.84), np.full(12, -0.22)] - 0.32 * x
    u = np.clip(
        (center[:, None] + x * 0.94 / 86) ** 2 * 0.39
        + (center[:, None] + x * 0.94 / 86) * 0.61,
        0,
        1,
    )
    xyz = surface(u, angle[:, None] + y * 0.246 * (1 + 0.22 * x), h)
    faces = [(0, 1 + j, 1 + (j + 1) % 12) for j in range(12)] + [
        tuple(k + 1 for k in face) for face in grid(2, 12)
    ]
    colors = []
    for i, j in zip(row, col):
        side = min(j, 26 - j)
        band = abs((i + (0.5 if j % 2 else 0) + 0.73 * side) % 13 - 6.5)
        color = (
            "Honey"
            if j in (5, 6, 7, 8, 9)
            else "Lime"
            if j == 4
            else "Pine"
            if band < 1.55
            else "Mint"
            if band < 2.4
            else "Jade"
            if side >= 2
            else "Leaf"
        )
        colors.extend([color] * len(faces))
    yield (
        "Scales",
        xyz.reshape(-1, 3),
        [tuple(k + 25 * n for k in face) for n in range(len(center)) for face in faces],
        colors,
    )


def skull():
    """Формирует скулу, надглазничную дугу и нижнюю челюсть по профилям."""
    # Продольная позиция, верх, линия губ, низ, полуширина.
    profile = [
        (-12, -9, 6, 11, 10),
        (-5, -14, 6, 14, 14.8),
        (3, -18, 5, 17, 18),
        (13, -23, 6, 20, 21),
        (23, -24, 9, 21, 22),
        (33, -21, 11, 20, 20),
        (41, -16, 11, 18, 17),
        (51, -12, 10, 16, 14),
        (58, -9, 8, 13, 11),
        (62, -5, 6, 10, 8),
        (64, 0, 5, 7, 4),
        (64.6, 4, 4.5, 5, 0.25),
    ]
    x, top, lip, base, width = interpolate(
        profile, np.linspace(0, len(profile) - 1, 240)
    ).T[:, :, None]
    a = np.arange(192) * math.tau / 192
    v = np.sin(a)
    for upper in (True, False):
        lo, hi = (top, lip) if upper else (lip + 0.65, base)
        y = lo + (hi - lo) * (0.5 + 0.5 * v)
        z = width * np.sign(np.cos(a)) * abs(np.cos(a)) ** 0.72 * (1 if upper else 0.93)
        if upper:
            z += np.exp(-(((x - 32) / 12) ** 2) - ((y + 13) / 6) ** 2) * np.sign(z) * 3
        xyz = np.stack([x + 0 * y, y, z], axis=-1)
        colors = np.where(
            y > lip - 3.6,
            "Honey",
            np.where(
                (y > -4 - 0.18 * x) & (y < 2 - 0.08 * x) & (x < 31),
                "Pine",
                np.where(y < -14 - 0.10 * x, "Leaf", "Jade"),
            ),
        )
        yield (
            "Crown" if upper else "Jaw",
            xyz.reshape(-1, 3),
            grid(len(x), 192),
            colors[:-1].ravel().tolist(),
        )

    inside = np.stack(
        [x + 0 * v, lip + 0.25 + 1.3 * v, 0.67 * width * np.cos(a)], axis=-1
    )
    yield (
        "Mouth",
        inside.reshape(-1, 3),
        grid(len(x), 192),
        ["Ink"] * ((len(x) - 1) * 192),
    )
    # Щитки на виске и темени заходят под глазницу и сглаживают стык с шеей.
    for side in (-1, 1):
        row, col = np.mgrid[0:8, -4:2].reshape(2, -1)
        theta = np.arange(12) * math.tau / 12
        dx = np.r_[0, 0.7 * np.cos(theta), np.cos(theta)]
        dy = np.r_[0, 0.7 * np.sin(theta), np.sin(theta)]
        cx = -5 + (row + 0.5 * (col % 2)) * 5
        ax = cx[:, None] + dx * 4.3
        param = np.interp(ax, np.array(profile)[:, 0], np.arange(len(profile)))
        px, pt, pl, _, pw = np.moveaxis(interpolate(profile, param), -1, 0)
        angle = col[:, None] * 0.301 + 0.275 * dy
        py = pt + (pl - pt) * (0.5 + 0.5 * np.sin(angle))
        pz = pw * abs(np.cos(angle)) ** 0.72 + 3 * np.exp(
            -(((px - 32) / 12) ** 2) - ((py + 13) / 6) ** 2
        )
        relief = np.r_[1, np.full(12, 0.72), np.full(12, -0.31)] - 0.16 * dx
        py += relief * np.sin(angle)
        pz += relief * np.cos(angle)
        xyz = np.stack([px, py, side * pz], axis=-1)
        faces = [(0, 1 + j, 1 + (j + 1) % 12) for j in range(12)] + [
            tuple(k + 1 for k in face) for face in grid(2, 12)
        ]
        colors = []
        for i, j in zip(row, col):
            color = (
                "Leaf"
                if j <= -2
                else "Jade"
                if j == -1 and i < 3
                else "Pine"
                if j <= 0
                else "Jade"
            )
            colors.extend([color] * len(faces))
        yield (
            "Temple" + str(side),
            xyz.reshape(-1, 3),
            [tuple(k + 25 * n for k in face) for n in range(len(cx)) for face in faces],
            colors,
        )


def tongue(t):
    """Изгибает вилки языка в фазе короткого выброса."""
    strength = max(0, math.cos(2 * t - 2)) ** 6
    for side in (-1, 1):
        u = np.linspace(0, 1, 26)[:, None]
        a = np.arange(12) * math.tau / 12
        r = (1 - u**3) * 1.48 + 0.02
        x = 55 + u * (6 + 23 * strength)
        y = (
            5
            + 5 * strength * np.sin(u * 4)
            + side * 6 * np.maximum(0, (u - 0.57) / 0.43) ** 1.4
            + r * np.sin(a)
        )
        yield (
            "Tongue" + str(side),
            np.stack([x + 0 * y, y, r * np.cos(a)], axis=-1).reshape(-1, 3),
            grid(len(u), 12),
            ["Ruby"] * (25 * 12),
        )
