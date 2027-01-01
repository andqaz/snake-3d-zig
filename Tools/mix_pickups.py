"""Готовит звуки предметов для пяти банков WorldAudio и импорта в Unreal.
Двойной пульс, звон, шорох фитиля и хлопок бумаги зависят от материала мира.
"""

import wave
from pathlib import Path

import numpy as np
from mix_fireworks import RATE, band, burst, rng

OUTPUT = Path(__file__).resolve().parents[1] / "Saved/Audio/Pickups"


def render_world(world, tone, decay, texture):
    """Синтезирует четыре неповторяющихся эффекта в стерео PCM16 для одного мира."""
    t = np.arange(RATE) / RATE
    ring = np.sin(2 * np.pi * tone * t) + 0.42 * np.sin(2 * np.pi * 2.46 * tone * t)
    pulse = np.sin(2 * np.pi * (78 * t + 3 * (1 - np.exp(-40 * t)))) * np.exp(-19 * t)
    heart = pulse + 0.72 * np.roll(pulse, RATE // 6) + 0.45 * ring * np.exp(-decay * t)
    pickup = (ring + np.sin(2 * np.pi * tone * (0.5 * t + 0.92 * t**2))) * np.exp(
        -decay * 0.62 * t
    )
    tick = band(len(t), 260, texture) * np.exp(-55 * t)
    fuse = (
        tick
        + 0.68 * np.roll(tick, RATE // 8)
        + band(len(t), 1700, 7600) * np.exp(-8 * t) * 0.4
    )
    pop = burst(tone / 9, 82)
    for _ in range(44):
        n = rng.integers(0, RATE)
        rustle = band(RATE // 8, 680, texture) * np.hanning(RATE // 8)
        pop[n : n + len(rustle), rng.integers(2)] += rustle * 0.11
    for name, signal, level in (
        ("Pulse", heart, 0.52),
        ("Heart", pickup, 0.58),
        ("Fuse", fuse, 0.42),
        ("Paper", pop, 0.79),
    ):
        if signal.ndim == 1:
            signal = np.column_stack((signal, signal))
        signal[:72] *= np.linspace(0, 1, 72)[:, None]
        signal[-1440:] *= np.linspace(1, 0, 1440)[:, None]
        signal *= level / np.max(np.abs(signal))
        with wave.open(str(OUTPUT / (world + name + ".wav")), "wb") as wav:
            wav.setparams((2, 2, RATE, 0, "NONE", ""))
            wav.writeframes(np.rint(signal * 32767).astype("<i2").tobytes())


if __name__ == "__main__":
    OUTPUT.mkdir(parents=True, exist_ok=True)
    for params in (
        ("Grove", 560, 9, 4600),
        ("Canyon", 423, 5, 3100),
        ("North", 875, 4.5, 9300),
        ("Dunes", 375, 12, 2300),
        ("Steppe", 660, 7, 6200),
    ):
        render_world(*params)
