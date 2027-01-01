"""Отливает цветные значки и надпись NAKE в атлас. Порядок ячеек соответствует Emblems.cpp."""

import math
from itertools import pairwise
from pathlib import Path

from hud_relief import Relief, polar
from PIL import Image, ImageDraw

GOLD = ("fff38c", "ef810e")
ICE = ("f4ffff", "5496bc")
GREEN = ("d7ff50", "189846")
RED = ("ff7853", "c31534")
BLUE = ("74fcff", "1663de")
PURPLE = ("ecadff", "8437dd")
INK = ("384968", "112036")


def icon(i):
    """Рисует один предмет из каталога по его номеру в атласе."""
    m = Relief()
    if i == 0:
        m.poly(
            [(23, 13), (36, 12), (111, 55), (111, 68), (36, 111), (23, 109)],
            "e6ff85",
            "0a9039",
            radius=10,
            depth=8,
        )
    elif i == 1:
        m.poly(
            [(17, 93), (22, 52), (41, 28), (111, 10), (103, 69), (82, 95), (49, 104)],
            *GREEN,
            radius=12,
        )
        m.poly(
            [(8, 111), (14, 103), (98, 26), (51, 79), (85, 69), (46, 86), (16, 117)],
            "fffa9c",
            "76c731",
            depth=1,
        )
    elif i == 2:
        m.oval((67, 12, 101, 46), *GOLD)
        m.poly(
            [(7, 104), (29, 28), (54, 26), (72, 100), (81, 51), (103, 52), (120, 104)],
            "ffbb56",
            "a73925",
            radius=6,
        )
        m.poly([(22, 57), (60, 55), (62, 69), (19, 71)], "ffdf8f", "ed783e", depth=2)
    elif i == 3:

        def frost(d):
            for j in range(6):
                a = j * math.pi / 3
                d.line([(64, 64), polar(64, 64, 55, a)], 255, 11)
                for side in [-1, 1]:
                    d.line(
                        [polar(64, 64, 26, a), polar(64, 64, 44, a + side * 0.39)],
                        255,
                        9,
                    )

        m.paint(frost, *BLUE, radius=3)
        m.oval((51, 51, 77, 77), *ICE)
    elif i == 4:
        m.oval((48, 10, 96, 58), *GOLD)
        m.poly(
            [(7, 73), (43, 40), (65, 40), (115, 91), (111, 107), (9, 107)],
            "ffcf5b",
            "bd5216",
        )
        m.poly(
            [(9, 97), (51, 80), (95, 54), (119, 59), (119, 100), (103, 107), (10, 107)],
            "fff393",
            "ec981e",
        )
    elif i in (5, 6, 7, 8):
        if i in (5, 6):
            for j in range(8):
                a = j * math.pi / 4
                x, y = polar(64, 60, 47, a)
                m.oval((x - 6, y - 6, x + 6, y + 6), *GOLD, radius=3, depth=2)
            m.oval((28, 24, 100, 96), *GOLD, radius=14)
        if i != 5:

            def cloud(d):
                for rect in ((14, 46, 63, 88), (37, 25, 93, 85), (72, 46, 115, 88)):
                    d.ellipse(rect, 255)
                d.rectangle((34, 59, 96, 88), 255)

            m.paint(cloud, *ICE, radius=10)
            if i in (6, 8):
                for x in (34, 63, 92):
                    m.poly(
                        [
                            (x - 10, 106),
                            (x + 3, 91),
                            (x + 7, 108),
                            (x + 1, 115),
                            (x - 8, 114),
                        ],
                        *BLUE,
                        depth=1,
                    )
            if i == 7:
                for y in (83, 102):
                    m.box((11, y, 116, y + 10), 5, *ICE, depth=2)
    elif i == 9:
        for x, c in ((10, GOLD), (56, ("ff9b3b", "e53c1b"))):
            m.poly(
                [
                    (x, 20),
                    (x + 27, 20),
                    (x + 60, 63),
                    (x + 27, 106),
                    (x, 106),
                    (x + 29, 63),
                ],
                *c,
            )
    elif i == 10:
        for j in range(3):
            edges = (9, 43, 84, 119) if j == 1 else (9, 64, 119)
            for x, r in pairwise(edges):
                y = 18 + 31 * j
                m.box((x, y, r - 4, y + 26), 5, "ffb673", "c2482a", radius=4)
    elif i == 11:
        m.paint(
            lambda d: d.rounded_rectangle((8, 24, 120, 69), 17, outline=255, width=10),
            *GOLD,
        )
        m.box((56, 65, 72, 103), 5, *GOLD)
        m.box((31, 95, 97, 111), 6, *GOLD)
        m.paint(
            lambda d: d.rounded_rectangle((29, 15, 99, 78), 29, 255),
            *GOLD,
            radius=13,
            metallic=True,
        )
        m.box((24, 13, 104, 26), 6, *GOLD, depth=1)
        m.poly(
            [
                polar(64, 45, 20 if j % 2 == 0 else 10, j * math.pi / 5 - math.pi / 2)
                for j in range(10)
            ],
            "fffed1",
            "ffdf4e",
            depth=2,
        )
    elif i == 12:

        def gear(d):
            d.polygon(
                [
                    polar(64, 62, (54, 54, 43, 43)[j % 4], j * math.pi / 16)
                    for j in range(32)
                ],
                255,
            )
            d.ellipse((43, 41, 85, 83), 0)

        m.paint(gear, *ICE, metallic=True, depth=7)
        m.oval((43, 41, 85, 83), *BLUE, radius=9)
    elif i in (13, 14):
        if i == 13:
            m.box((13, 14, 69, 107), 8, *ICE)
            m.box((24, 24, 61, 97), 3, *INK, depth=0)
        m.poly(
            [(34, 50), (78, 50), (78, 25), (117, 62), (78, 99), (78, 75), (34, 75)],
            *(RED if i == 13 else BLUE),
        )
        if i == 14:
            m.image = m.image.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    elif i == 15:
        m.box((24, 51, 105, 108), 5, *GOLD)
        m.box((53, 69, 76, 108), 4, *INK)
        m.poly([(6, 55), (64, 8), (122, 55), (109, 69), (64, 33), (18, 69)], *RED)
    elif i == 16:
        m.box((38, 86, 90, 108), 5, *ICE)
        m.box((9, 18, 119, 93), 9, *ICE)
        m.box((17, 26, 111, 80), 6, *BLUE)
    elif i in (17, 18):
        for j, h in enumerate((23, 36, 50, 28, 39)):
            m.box(
                (10 + j * 23, 62 - h, 25 + j * 23, 62 + h),
                7,
                *(PURPLE if i == 17 else GOLD),
            )
    elif i == 19:
        m.box((6, 25, 122, 99), 9, *ICE)
        for j in range(5):
            for k in range(2):
                m.box(
                    (15 + j * 20, 35 + k * 18, 31 + j * 20, 48 + k * 18),
                    3,
                    *INK,
                    depth=2,
                )
        m.box((29, 74, 99, 87), 4, *BLUE, depth=2)
    elif i == 20:
        m.oval((11, 9, 117, 115), *BLUE, radius=20)

        def globe(d):
            d.ellipse((39, 11, 89, 112), outline=255, width=7)
            for y in (44, 76):
                d.line((22, y, 106, y), 255, 7)

        m.paint(globe, *ICE, depth=1)
    elif i == 21:
        m.box((54, 10, 65, 49), 5, "c68038", "70361a")
        m.oval((64, 6, 105, 32), *GREEN)

        def fruit(d):
            d.ellipse((11, 30, 76, 105), 255)
            d.ellipse((53, 30, 117, 105), 255)
            d.rounded_rectangle((22, 50, 105, 114), 29, 255)

        m.paint(fruit, "ff5642", "c70920", radius=14, depth=5)
        m.oval((29, 42, 43, 60), "ffead3", "ff9487", depth=0)
    elif i == 22:
        m.box((48, 5, 80, 18), 5, *GOLD, depth=2)
        m.box((90, 17, 107, 37), 6, *ICE)
        m.oval((15, 18, 113, 116), *GOLD, radius=8, metallic=True)
        m.oval((26, 29, 102, 105), "344a64", "122434", depth=0)
        d = ImageDraw.Draw(m.image)
        for j in range(12):
            a = j * math.pi / 6
            d.line([polar(64, 67, 28, a), polar(64, 67, 34, a)], "#fff0ac", 4)
    elif i == 23:
        m.poly(
            [
                (49, 86),
                (49, 20),
                (109, 9),
                (109, 82),
                (97, 82),
                (97, 32),
                (62, 40),
                (62, 89),
            ],
            *PURPLE,
        )
        for x, y in ((42, 90), (89, 82)):
            m.oval((x - 20, y - 17, x + 20, y + 17), *PURPLE)
    elif i == 25:
        m.poly([(19, 112), (28, 116), (93, 26), (88, 21)], *GREEN, depth=2)
        for j in range(4):
            x, y = 31 + j * 14, 87 - j * 18
            m.poly([(x, y), (x - 12, y - 17), (x - 7, y - 38), (x + 5, y - 23)], *GOLD)
            m.poly(
                [(x + 4, y + 4), (x + 24, y + 9), (x + 41, y - 4), (x + 21, y - 10)],
                *GOLD,
            )
        m.oval((82, 6, 101, 31), *GOLD)
    elif i == 24:
        m.poly(
            [(66, 6), (106, 68), (101, 93), (82, 111), (48, 111), (24, 92), (22, 69)],
            *BLUE,
            radius=13,
        )
    elif i == 26:
        def fuse(d):
            points = [(63, 38), (74, 18), (84, 15), (101, 26)]
            d.line(points, 255, 9, joint="curve")

        m.paint(fuse, *GOLD, radius=3)
        m.poly([(49, 40), (58, 22), (82, 34), (73, 52)], *GOLD, metallic=True)
        m.oval((10, 32, 96, 117), "92cafa", "121b39", radius=20, metallic=True)
        m.oval((14, 35, 92, 111), "546e96", "091025", radius=22, depth=1)
        m.oval((28, 46, 44, 57), "ffffff", "85cdff", depth=0)
        m.poly([(52, 58), (65, 58), (61, 82), (54, 82)], *GOLD, radius=3, depth=1)
        m.oval((51, 87, 63, 99), *GOLD, depth=1)
        rays = [polar(101, 26, 21 if j % 2 == 0 else 9, j * math.pi / 6) for j in range(12)]
        m.poly(rays, "ffda43", "ff4811", radius=2, depth=2)
        m.oval((95, 20, 107, 32), "ffffff", "fff16c", depth=0)
    return m.image


def letters(index):
    """Отдельные грани четырёх букв с наклоном и цветом выбранной сцены."""
    m = Relief((768, 256))

    def face(d):
        def polygon(points, fill=255):
            d.polygon([(x + 9 + 0.16 * (201 - y), y) for x, y in points], fill)

        polygon(
            [
                (0, 209),
                (0, 36),
                (48, 36),
                (117, 130),
                (117, 36),
                (165, 36),
                (165, 209),
                (116, 209),
                (48, 114),
                (48, 209),
            ]
        )
        polygon(
            [
                (173, 209),
                (239, 36),
                (306, 36),
                (371, 209),
                (315, 209),
                (305, 178),
                (235, 178),
                (224, 209),
            ]
        )
        polygon([(248, 140), (271, 76), (293, 140)], 0)
        polygon(
            [
                (381, 209),
                (381, 36),
                (434, 36),
                (434, 102),
                (494, 36),
                (560, 36),
                (483, 117),
                (563, 209),
                (493, 209),
                (448, 150),
                (434, 166),
                (434, 209),
            ]
        )
        polygon(
            [
                (567, 209),
                (567, 36),
                (712, 36),
                (712, 76),
                (619, 76),
                (619, 103),
                (698, 103),
                (698, 139),
                (619, 139),
                (619, 168),
                (713, 168),
                (713, 209),
            ]
        )

    palette = [
        ("faffcf", "a4e437"),
        ("fff1b8", "ff7841"),
        ("ecffff", "49c2f2"),
        ("fffad2", "ffb32c"),
        ("ffffde", "dcb74a"),
    ]
    m.paint(face, *palette[index], radius=6, depth=15, metallic=True)
    return m.image


if __name__ == "__main__":
    target = Path(__file__).resolve().parents[1] / "Saved" / "Hud"
    target.mkdir(parents=True, exist_ok=True)
    sheet = Image.new("RGBA", (1024, 2048))
    for i in range(27):
        sheet.paste(icon(i), (128 * (i % 8), 128 * (i // 8)))
    for i in range(5):
        sheet.paste(letters(i), (0, 512 + i * 256))
    sheet.save(target / "Relief.png")
