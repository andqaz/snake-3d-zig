"""Готовит копии записей Sound для Unreal, выравнивает уровни и замыкает фоновые петли."""

import wave
from pathlib import Path

import numpy as np

folder = Path(__file__).resolve().parents[1] / "Saved" / "Audio"
out = folder / "Worlds"
out.mkdir(exist_ok=True)
sources = {
    "Steppe0": "music-54s-d77c1ef597b1.wav",
    "Steppe1": "music-54s-f06271a938a0.wav",
    "Steppe2": "music-54s-c2a9c2045fe3.wav",
    "SteppeAir": "music-24s-15af28e3cec6.wav",
    "SteppeBite": "music-0.8s-59684e3cba60.wav",
    "SteppeRise": "music-2.4s-2ce5fe56c6e1.wav",
    "SteppeSink": "music-2.4s-ad38149581a1.wav",
    "GroveBite": "music-0.8s-95c1da60ec3c.wav",
    "CanyonBite": "music-0.8s-12b424b7df0f.wav",
    "NorthBite": "music-0.8s-d307365f13b3.wav",
    "Grove0": "music-80s-c927f94e30fb.wav",
    "Grove1": "music-54s-e849ff9b7d0e.wav",
    "Grove2": "music-54s-fb5ed5f44108.wav",
    "Canyon0": "music-54s-b83a43198a36.wav",
    "Canyon1": "music-54s-869f65a8a66c.wav",
    "Canyon2": "music-54s-508b2767a34c.wav",
    "North0": "music-54s-d716fcdd2fef.wav",
    "North1": "music-54s-0ef0106f405c.wav",
    "North2": "music-54s-168f96c9f00b.wav",
    "Dunes0": "music-54s-2bd934dc4536.wav",
    "Dunes1": "music-54s-3e472a16e900.wav",
    "Dunes2": "music-54s-5c05139ee1c5.wav",
    "GroveAir": "music-24s-999e08cef83b.wav",
    "CanyonAir": "music-24s-973e60e5b57c.wav",
    "NorthAir": "music-24s-4d8840366a99.wav",
    "DunesAir": "music-24s-b8ccef84f36a.wav",
}


def prepare(name, filename):
    """Записывает стерео PCM16, сохраняя исходник и запас до перегрузки."""
    with wave.open(str(folder / filename)) as src:
        if src.getsampwidth() != 2 or src.getnchannels() != 2:
            raise ValueError(filename)
        rate = src.getframerate()
        data = (
            np.frombuffer(src.readframes(src.getnframes()), "<i2")
            .reshape(-1, 2)
            .astype(float)
        )
    data -= np.mean(data, axis=0)
    ambient = name.endswith("Air")
    if name.endswith(("Bite","Rise","Sink")):
        start = np.flatnonzero(abs(data).max(axis=1) > abs(data).max() * 0.06)[0]
        data = data[max(0, start - rate // 80) :]
        tail = min(len(data), rate // 16)
        data[-tail:] *= np.linspace(1, 0, tail)[:, None]
    elif ambient:
        overlap = rate * 2
        blend = np.linspace(0, np.pi / 2, overlap)[:, None]
        data[-overlap:] = data[-overlap:] * np.cos(blend) + data[:overlap] * np.sin(
            blend
        )
        data = data[overlap:]
    else:
        # Сохраняем естественное затухание, сокращаем только длинную паузу после него.
        active = np.flatnonzero(abs(data).max(axis=1) > abs(data).max() * 0.006)
        if not len(active):
            raise ValueError(filename)
        data = data[: active[-1] + rate // 2]
        fade = int(0.75 * rate)
        data[-fade:] *= np.linspace(1, 0, fade)[:, None]
        data[: rate // 15] *= np.linspace(0, 1, rate // 15)[:, None]
    rms = np.sqrt(np.mean(data**2))
    if rms < 1:
        raise ValueError(filename)
    data *= min(28000 / abs(data).max(), (1750 if ambient else 2600) / rms)
    print(
        name,
        round(len(data) / rate, 2),
        round(np.sqrt(np.mean(data**2))),
        round(abs(data).max()),
    )
    destination = folder / "Walls" if name.endswith(("Rise","Sink")) else out
    destination.mkdir(exist_ok=True)
    with wave.open(str(destination / (name + ".wav")), "wb") as dst:
        dst.setparams((2, 2, rate, 0, "NONE", ""))
        dst.writeframes(np.rint(data).astype("<i2").tobytes())


if __name__ == "__main__":
    for title, source in sources.items():
        prepare(title, source)
