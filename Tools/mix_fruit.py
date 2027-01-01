"""Собирает короткие стереосэмплы по рецептам плодов из локальных WAV Sound.
Исходные дубли остаются в Saved/Audio. Результат читает импортёр fruit_audio.py.
"""

import wave
from pathlib import Path
import numpy as np
from fruit_recipes import RECIPES, SAND, GRASS

ROOT = Path(__file__).resolve().parents[1] / "Saved" / "Audio"
RATE = 48000


def source(name):
    """Читает исходный стереодубль 48 кГц и сводит его в моно перед панорамированием."""
    with wave.open(str(ROOT / name)) as wav:
        if (wav.getframerate(), wav.getnchannels(), wav.getsampwidth()) != (RATE, 2, 2):
            raise ValueError(name)
        return np.frombuffer(wav.readframes(wav.getnframes()), "<i2").reshape(-1, 2).mean(1)


def bank():
    """Нарезает атаки, текстуры и капли по меткам записанных дублей."""
    f = source("music-24s-dfbc90163c8d.wav")
    c = source("music-3.6s-a69a7a63d2c3.wav")
    s = source("music-3.6s-681911e4b0b7.wav")
    cuts = {
        "crisp": (c, .337, .595), "grain": (c, .647, .964),
        "snap": (f, .193, .276), "seeds": (f, 10.501, 10.807),
        "soft": (f, 1.551, 1.906), "tear": (f, 4.724, 5.131),
        "pop": (f, 16.671, 16.846), "pull": (f, 1.825, 2.137),
        "burst": (s, 1.277, 1.575), "pulp": (f, 9.02, 9.453),
        "spray": (s, .182, .636), "mist": (s, .347, .773),
        "drip": (s, 1.395, 1.513), "drop": (f, 19.49, 19.665),
        "pool": (f, 6.025, 6.262), "stone": (f, 21.668, 21.843),
    }
    samples = {}
    for name, (data, start, end) in cuts.items():
        x = data[int(start * RATE):int(end * RATE)].copy()
        x -= x.mean()
        x = x[max(0, np.flatnonzero(abs(x) > abs(x).max() * .075)[0] - 96):]
        x[:60] *= np.linspace(0, 1, 60)
        x[-900:] *= np.linspace(1, 0, 900)
        samples[name] = np.tanh(x / (np.std(x) * 4))
    return samples


def render(samples, name, wet):
    """Возвращает PCM одного укуса с индивидуальным веером и затуханием на поверхности."""
    skin, flesh, tone, juice, count, spread = RECIPES[name]
    rng = np.random.default_rng(list(RECIPES).index(name))
    mix = np.zeros((int(.78 * RATE), 2))

    def add(key, delay, gain, pitch=1., pan=0.):
        x = samples[key]
        offset = round(delay * RATE)
        indices = np.arange(0, len(x) - 1, pitch)[:len(mix) - offset]
        sound = np.interp(indices, np.arange(len(x)), x)
        sound[-240:] *= np.linspace(1., 0., 240)
        mix[offset:offset + len(sound)] += sound[:, None] * gain * np.sqrt([1 - pan, 1 + pan])

    add(skin, 0, .85, tone)
    add(flesh, .022 / tone, .71, tone * 1.17)
    add("spray", .041, .43 * juice, tone * 1.2, -.23)
    add("mist", .072, .28 * juice, tone * 1.16, .32)
    # К моменту падения веер расходится по стереобазе. Мягкий грунт гасит удар.
    surface = .38 if name in SAND else .65 if name in GRASS else 1.
    for i in range(count):
        t = rng.uniform(.20, .20 + spread * .001)
        side = (-1 if i % 2 else 1) * rng.uniform(.18, .85)
        pitch = tone * rng.uniform(1.22, 2.14)
        volume = juice * rng.uniform(.15, .3) / np.sqrt(count / 6)
        key = ("drop" if i % 3 else "pool") if wet else ("stone" if i % 3 else "drip")
        add(key, t, volume * (.81 if wet else surface), pitch, side)
    if not wet:
        add("pop", .284, .27 * surface * juice, tone * 1.48, .34)
        add("drip", .342 + spread * .00035, .28 * surface * juice, tone * 1.64, -.46)
    if wet:
        add("pool", .32, .19 * juice, tone * 1.25)
    mix[-1920:] *= np.linspace(1, 0, 1920)[:, None]
    mix = np.tanh(mix * min(2.1, .135 / np.std(mix)))
    return np.rint(mix * 27800).astype("<i2")


if __name__ == "__main__":
    output = ROOT / "Fruit"
    output.mkdir(exist_ok=True)
    samples = bank()
    for name in RECIPES:
        for wet in (False, True):
            data = render(samples, name, wet)
            key = name + ("Wet" if wet else "Dry")
            with wave.open(str(output / (key + ".wav")), "wb") as wav:
                wav.setparams((2, 2, RATE, 0, "NONE", ""))
                wav.writeframes(data.tobytes())
