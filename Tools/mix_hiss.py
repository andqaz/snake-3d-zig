"""Подготавливает четыре коротких шипения для змей из локальной записи Sound.
Применяет разную окраску дыхания и плавные края перед импортом в Unreal.
"""
from pathlib import Path
import wave
import numpy as np

folder = Path(__file__).resolve().parents[1] / "Saved/Audio"
with wave.open(str(folder / "music-10s-a54d1bc664e0.wav")) as source:
    rate = source.getframerate()
    if source.getsampwidth() != 2 or source.getnchannels() != 2:
        raise ValueError("Ожидается стерео PCM16")
    audio = np.frombuffer(source.readframes(source.getnframes()), "<i2").reshape(-1, 2).mean(1)

output = folder / "Hiss"
output.mkdir(exist_ok=True)
for name, start, end, speed, cutoff in (
    ("Grove", .08, 1.27, .88, 9500),
    ("Canyon", 2.48, 4.38, .81, 7600),
    ("North", 7.54, 8.45, .92, 8300),
    ("Steppe", 7.53, 9.31, 1.05, 9000),
):
    take = audio[int(start * rate):int(end * rate)]
    signal = np.interp(np.arange(0, len(take) - 1, speed), np.arange(len(take)), take)
    frequencies = np.fft.rfftfreq(len(signal), 1 / rate)
    signal = np.fft.irfft(np.fft.rfft(signal) / (1 + (frequencies / cutoff) ** 4), len(signal))
    signal[:rate // 20] *= np.linspace(0, 1, rate // 20)
    signal[-rate // 5:] *= np.linspace(1, 0, rate // 5)
    signal *= min(21500 / np.max(abs(signal)), 2350 / np.std(signal))
    with wave.open(str(output / (name + "Hiss.wav")), "wb") as dest:
        dest.setparams((1, 2, rate, 0, "NONE", ""))
        dest.writeframes(np.rint(signal).astype("<i2").tobytes())
