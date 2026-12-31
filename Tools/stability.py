"""Оценивает скачки яркости соседних кадров правой части окна, исключая меню."""

import sys
from pathlib import Path

import numpy as np
from PIL import Image

for directory in sys.argv[1:]:
    for start, end in ((44, 60), (190, 201)):
        values = []
        for i in range(start, end):
            frame = next(Path(directory).rglob(f"Series{i:03}.png"))
            with Image.open(frame) as img:
                view = img.convert("L").crop((img.width // 2, 0, img.width, img.height))
                values.append(np.asarray(view.resize((240, 160)), dtype="f"))
        delta = np.abs(np.diff(values, axis=0))
        print(
            directory,
            start,
            "mean abs delta",
            delta.mean().round(3),
            "max frame mean",
            delta.mean((1, 2)).max().round(3),
            "peak fraction >20",
            (delta > 20).mean((1, 2)).max().round(4),
        )
