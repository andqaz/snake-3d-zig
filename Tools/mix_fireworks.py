"""Синтезирует стереоэффекты салюта для импорта в Unreal через firework_audio.py.
Шум, свист и короткие отражения генерируются с фиксированным зерном без записей.
"""

import wave
from pathlib import Path

import numpy as np

RATE = 48000
OUTPUT = Path(__file__).resolve().parents[1] / "Saved/Audio/Fireworks"
rng = np.random.default_rng(2307)


def band(size, low, high):
    """Возвращает шум единичной мощности в заданной полосе частот в герцах."""
    hz = np.fft.rfftfreq(size, 1 / RATE)
    shape = (1 - np.exp(-((hz / low) ** 2))) * np.exp(-((hz / high) ** 2))
    noise = np.fft.irfft(np.fft.rfft(rng.normal(size=size)) * shape, size)
    return noise / noise.std()


def launch():
    """Создаёт свист ракеты с воздушным шлейфом до момента вспышки."""
    t = np.arange(int(RATE * 0.52)) / RATE
    pitch = 720 + 1350 * t + 20 * np.sin(43 * t) + 9 * band(len(t), 6, 36)
    whistle = np.sin(2 * np.pi * np.cumsum(pitch) / RATE)
    air = band(len(t), 470, 4100)
    env = np.sin(np.pi * t / 0.52) ** 0.68
    return np.column_stack(
        [
            env * (0.52 * whistle + air + 0.24 * band(len(t), 900, 6200))
            for _ in range(2)
        ]
    )


def burst(bass, sparks):
    """Формирует низкий удар с падающей частотой, стереоэхо и россыпью искр."""
    t = np.arange(int(RATE * 1.6)) / RATE
    thump = np.sin(2 * np.pi * (bass * t + 5 * (1 - np.exp(-32 * t))))
    core = (1.3 * thump + band(len(t), 44, 215)) * np.exp(-10 * t)
    core += band(len(t), 270, 6800) * np.exp(-61 * t)
    core *= 1 - np.exp(-1700 * t)
    stereo = np.column_stack([core, core])
    for side in range(2):
        stereo[:, side] += 0.38 * band(len(t), 100, 1500) * t * 23 * np.exp(-7 * t)
        for delay in (0.067, 0.125, 0.221, 0.337):
            n = int((delay + rng.uniform(0, 0.014)) * RATE)
            stereo[n:, side] += 0.21 * np.exp(-5 * delay) * core[:-n]
    for _ in range(sparks):
        delay = rng.uniform(0.075, 1.29)
        n = int(delay * RATE)
        u = t[: int(RATE * rng.uniform(0.012, 0.056))]
        tick = band(len(u), 1700, 9500) * np.exp(-6 * u / u[-1])
        pan = rng.uniform(0.12, 0.88)
        stereo[n : n + len(u)] += np.outer(
            tick * rng.uniform(0.2, 0.8) * np.exp(-delay), [pan, 1 - pan]
        )
    return np.tanh(stereo * 0.65)


def save(name, samples, peak):
    """Записывает стерео PCM16 с запасом для наложения соседних залпов."""
    samples[-960:] *= np.linspace(1, 0, 960)[:, None]
    samples *= peak / np.max(np.abs(samples))
    with wave.open(str(OUTPUT / (name + ".wav")), "wb") as wav:
        wav.setparams((2, 2, RATE, 0, "NONE", ""))
        wav.writeframes(np.rint(samples * 32767).astype("<i2").tobytes())


if __name__ == "__main__":
    OUTPUT.mkdir(parents=True, exist_ok=True)
    save("SalvoRise", launch(), 0.24)
    for name, bass, sparks in (("Pop", 95, 36), ("Bloom", 69, 68), ("Finale", 48, 134)):
        save("Salvo" + name, burst(bass, sparks), 0.64)
