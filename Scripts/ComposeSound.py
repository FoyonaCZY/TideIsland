"""Compose Tide Island's original stereo score, ambience, and tactile effects.

All oscillators, filtered noise, melodies, harmony, envelopes, and room responses
are generated here. No samples or third-party recordings are used. Run with the
project's Python environment containing NumPy and SciPy.
"""
from pathlib import Path
import math
import wave
import numpy as np
from scipy import signal

RATE = 44100
ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Content" / "Audio"
OUT.mkdir(parents=True, exist_ok=True)
RNG = np.random.default_rng(1730626)
STATS = []


def hz(midi):
    return 440.0 * 2 ** ((midi - 69) / 12)


def filtered_noise(seconds, low=100, high=6000):
    count = round(seconds * RATE)
    noise = RNG.normal(0, 1, count)
    sos = signal.butter(3, (low, high), "bandpass", fs=RATE, output="sos")
    result = signal.sosfilt(sos, noise)
    return result / max(1e-9, np.sqrt(np.mean(result ** 2)))


def periodic_noise(seconds, low, high, slope=0.5):
    count = round(seconds * RATE)
    freqs = np.fft.rfftfreq(count, 1 / RATE)
    shape = 1 / np.maximum(freqs, low) ** slope
    shape *= (1 - np.exp(-(freqs / low) ** 4)) * np.exp(-(freqs / high) ** 4)
    spectrum = shape * np.exp(2j * np.pi * RNG.random(len(freqs)))
    spectrum[0] = 0
    result = np.fft.irfft(spectrum, count)
    return result / max(1e-9, np.sqrt(np.mean(result ** 2)))


def shape(seconds, attack=0.01, release=0.06):
    t = np.arange(round(seconds * RATE)) / RATE
    return np.minimum(1, t / attack) ** 1.5 * np.minimum(1, (seconds - t) / release) ** 1.5


def acoustic(midi, seconds=2.5, kind="guitar"):
    f = hz(midi)
    t = np.arange(round(seconds * RATE)) / RATE
    result = np.zeros(len(t))
    if kind == "glass":
        for partial, strength, decay in [(1, 1, 2.8), (2.756, .22, 1.6), (5.404, .055, .7), (8.933, .016, .3)]:
            result += strength * np.sin(2 * np.pi * f * partial * t) * np.exp(-t / decay)
        result *= 1 - np.exp(-t / .004)
    else:
        for partial in range(1, 11):
            if f * partial > 11000:
                break
            strength = partial ** (-1.75 if kind == "guitar" else -1.9)
            decay = (1.45 if kind == "guitar" else 2.7) * (220 / f) ** .28 / (1 + .20 * (partial - 1))
            phase = RNG.uniform(-.12, .12)
            bend = .0018 * np.exp(-t / .035)
            result += strength * np.sin(2 * np.pi * f * partial * t + phase + bend * np.sin(2 * np.pi * f * t)) * np.exp(-t / decay)
            if kind == "piano":
                result += .20 * strength * np.sin(2 * np.pi * f * 1.0012 * partial * t - phase) * np.exp(-t / (decay * .84))
        result *= 1 - np.exp(-t / (.0035 if kind == "guitar" else .008))
        pick = filtered_noise(seconds, 500, 4200)
        result += (.025 if kind == "guitar" else .012) * pick * np.exp(-t / .012)
    result *= np.minimum(1, (seconds - t) / .14)
    return result * .48


def pan(mono, position=0):
    position = np.clip(position, -.92, .92)
    angle = (position + 1) * np.pi / 4
    return np.column_stack((mono * np.cos(angle), mono * np.sin(angle)))


def add(target, mono, at, gain=1, position=0, loop=False):
    clip = pan(mono, position) * gain if mono.ndim == 1 else mono * gain
    start = round(at * RATE)
    if loop:
        indices = (np.arange(len(clip)) + start) % len(target)
        np.add.at(target, indices, clip)
    else:
        if start >= len(target):
            return
        length = min(len(clip), len(target) - start)
        target[start:start + length] += clip[:length]


def room(stereo, wet=.18, circular=False):
    result = stereo.copy()
    for k, (delay, gain) in enumerate([(.023, .19), (.037, .15), (.113, .16), (.179, .12), (.281, .085), (.389, .057), (.523, .035), (.719, .018)]):
        shift = round(delay * RATE)
        reflected = np.roll(stereo[:, ::-1] if k % 2 else stereo, shift, axis=0)
        if not circular:
            reflected[:shift] = 0
        result += reflected * gain * wet / .18
    return result


def save(name, samples, rms=.12, peak=.73, loop=False):
    if samples.ndim == 1:
        samples = pan(samples)
    samples = np.asarray(samples, dtype=np.float64)
    samples -= samples.mean(axis=0)
    lowpass = signal.butter(2, 11000, fs=RATE, output="sos")
    if loop:
        samples = signal.sosfilt(lowpass, np.concatenate((samples[-RATE:], samples)), axis=0)[RATE:]
    else:
        samples = signal.sosfilt(lowpass, samples, axis=0)
    samples *= rms / max(1e-10, np.sqrt(np.mean(samples ** 2)))
    samples = np.tanh(samples * 1.12) / 1.12
    samples *= min(1, peak / max(1e-10, np.max(np.abs(samples))))
    if not loop:
        samples *= shape(len(samples) / RATE, .003, .025)[:, None]
    quantized = np.round(np.clip(samples, -.98, .98) * 32767).astype("<i2")
    with wave.open(str(OUT / f"{name}.wav"), "wb") as stream:
        stream.setnchannels(2)
        stream.setsampwidth(2)
        stream.setframerate(RATE)
        stream.writeframes(quantized.tobytes())
    actual_rms = float(np.sqrt(np.mean((quantized.astype(float) / 32768) ** 2)))
    actual_peak = float(np.max(np.abs(quantized.astype(float))) / 32768)
    seam = float(np.max(np.abs(samples[0] - samples[-1])))
    STATS.append((name, len(samples) / RATE, actual_rms, actual_peak, seam))
    print(f"{name:18s} {len(samples) / RATE:6.2f}s  RMS {actual_rms:.4f}  peak {actual_peak:.4f}  seam {seam:.5f}", flush=True)


def score(evening=False):
    seconds, beat = 48, .75
    target = np.zeros((round(seconds * RATE), 2))
    # Sixteen bars in G major, with suspended and added-note voicings.
    chords = [[55, 62, 66, 69, 71], [52, 59, 62, 66, 67], [48, 55, 59, 62, 64], [50, 57, 62, 64, 69],
              [47, 54, 57, 62, 66], [52, 59, 62, 66, 67], [45, 52, 55, 59, 62], [50, 57, 60, 64, 69]]
    melody = [[(0, 74, 1), (1.5, 71, .9), (3, 69, .65)], [(1, 67, .9), (2.5, 66, .65)],
              [(.5, 67, .9), (2, 71, 1)], [(0, 69, .9), (2.5, 66, .8)],
              [(.5, 66, .85), (2, 62, .85)], [(1, 64, .9), (3, 67, .8)],
              [(0, 69, .8), (1.5, 67, .8), (3, 64, .65)], [(.5, 66, .9), (2, 62, .8), (3.5, 69, .6)]]
    for bar in range(16):
        chord = chords[bar % 8]
        at = bar * 4 * beat
        bass = chord[0] - 12
        add(target, acoustic(bass, 3.5, "piano"), at, .37 if evening else .42, -.12, True)
        if not evening:
            for step, chord_index in enumerate([0, 2, 1, 3, 2, 4]):
                note_at = at + [0, .75, 1.5, 2.25, 2.75, 3.5][step] * beat
                add(target, acoustic(chord[chord_index] + 12, 2.6), note_at + RNG.uniform(-.006, .006), .24 + .035 * (step % 2), -.37 if step % 2 else .31, True)
        else:
            for j, note in enumerate(chord[1:]):
                add(target, acoustic(note + (12 if j > 1 else 0), 4.0, "piano"), at + .024 * j, .19 if j < 2 else .12, -.4 + .25 * j, True)
        for offset, note, velocity in melody[bar % 8]:
            if evening and bar % 2 == 1 and offset > 2:
                continue
            if bar >= 8 and bar % 4 == 2:
                note += 2 if note == 67 else 0
            add(target, acoustic(note, 3.0 if evening else 2.6, "piano" if evening else "guitar"), at + offset * beat, velocity * (.31 if evening else .37), .11, True)
        if bar in ([2, 6, 10, 14] if evening else [3, 7, 11, 15]):
            add(target, acoustic(chord[-1] + 12, 3.5, "glass"), at + 2.5 * beat, .095 if evening else .08, .58, True)
    target = room(target, .19 if evening else .145, True)
    save("music_evening" if evening else "music_day", target, .125 if evening else .135, .64, True)


def ambience():
    seconds = 24
    t = np.arange(round(seconds * RATE)) / RATE
    ocean = np.zeros((len(t), 2))
    wind = np.zeros_like(ocean)
    rain = np.zeros_like(ocean)
    night = np.zeros_like(ocean)
    for channel in range(2):
        swells = .23 + .55 * (.5 + .5 * np.sin(2 * np.pi * t / 8 + channel * .23)) ** 2
        swells += .15 * (.5 + .5 * np.sin(2 * np.pi * t / 6 + 1.7))
        ocean[:, channel] = periodic_noise(seconds, 140, 4400, .58) * swells + .22 * periodic_noise(seconds, 45, 310, .72)
        gust = .52 + .20 * np.sin(2 * np.pi * t / 12 + .8) + .12 * np.sin(2 * np.pi * t / 8 + channel * .38)
        wind[:, channel] = periodic_noise(seconds, 90, 1700, .76) * gust
        rain[:, channel] = periodic_noise(seconds, 650, 7300, .18) * (.76 + .1 * np.sin(2 * np.pi * t / 12))
        night[:, channel] = periodic_noise(seconds, 400, 2200, .7) * .07
        insects = periodic_noise(seconds, 2650, 4400, .2)
        phrase = (.5 + .5 * np.sin(2 * np.pi * t / 4.8 + channel * 1.1)) ** 7
        trill = .28 + .72 * (.5 + .5 * np.sin(2 * np.pi * t * 17)) ** 3
        night[:, channel] += insects * phrase * trill * .16
    save("ocean", ocean, .145, .56, True)
    save("wind", wind, .13, .53, True)
    save("rain", rain, .12, .55, True)
    save("night", night, .055, .41, True)


def wood(seconds=.26, weight=1):
    t = np.arange(round(seconds * RATE)) / RATE
    body = sum(g * np.sin(2 * np.pi * f * t) * np.exp(-t / decay) for f, g, decay in [(184, .6, .065), (337, .38, .043), (713, .13, .026)])
    impact = filtered_noise(seconds, 600, 5300) * np.exp(-t / .009) * .24
    return (body * weight + impact) * (1 - np.exp(-t / .0008))


def water(seconds=.95):
    t = np.arange(round(seconds * RATE)) / RATE
    wash = filtered_noise(seconds, 250, 4700) * (.36 + .08 * np.sin(t * 29)) * shape(seconds, .06, .25)
    target = pan(wash, -.06)
    for at in [.07, .15, .24, .36, .48, .63, .74]:
        length = .14
        times = np.arange(round(length * RATE)) / RATE
        freq = RNG.uniform(470, 1100)
        bubble = np.sin(2 * np.pi * (freq * times + 260 * times ** 2)) * np.exp(-times / .035) * shape(length, .002, .03)
        add(target, bubble, at, .12, RNG.uniform(-.6, .6))
    return target


def effects():
    for road in [False, True]:
        for variant in range(3):
            seconds = .22 if road else .25
            t = np.arange(round(seconds * RATE)) / RATE
            low = filtered_noise(seconds, 75, 620) * np.exp(-t / .042)
            scuff = filtered_noise(seconds, 800 if road else 1500, 3600 if road else 6500) * np.exp(-((t - .052) / .046) ** 2)
            result = .38 * low + (.055 if road else .12) * scuff
            result += (.24 if road else .10) * np.sin(2 * np.pi * (158 + variant * 9) * t) * np.exp(-t / .032)
            save(f"step_{'road' if road else 'grass'}_{variant}", result * shape(seconds, .002, .03), .105, .52)
    save("click", wood(.115, .6), .10, .47)
    t = np.arange(round(.36 * RATE)) / RATE
    dirt = filtered_noise(.36, 130, 2900) * np.exp(-t / .07) * shape(.36, .006, .04)
    save("plant", dirt, .105, .53)
    save("chop", wood(.34), .15, .68)
    harvest = np.zeros((round(.74 * RATE), 2))
    add(harvest, filtered_noise(.35, 1700, 6500) * shape(.35, .035, .18), 0, .055, -.2)
    add(harvest, acoustic(79, .68), .035, .35, .15)
    add(harvest, acoustic(83, .56), .13, .21, .3)
    save("harvest", room(harvest, .1), .105, .58)
    for name, notes, seconds in [("save", [67, 71, 74], 1.35), ("start", [55, 62, 67, 71, 74], 2.9), ("reward", [67, 71, 74, 79, 83], 3.4)]:
        target = np.zeros((round(seconds * RATE), 2))
        for j, note in enumerate(notes):
            add(target, acoustic(note, min(seconds - j * .15, 2.8), "piano"), j * (.115 if name == "save" else .15), .48, -.35 + j * .13)
        if name != "save":
            add(target, acoustic(86, seconds - .6, "glass"), .6, .14, .45)
        save(name, room(target, .21), .13 if name != "save" else .10, .65)
    error = np.zeros((round(.58 * RATE), 2))
    add(error, acoustic(58, .5, "piano"), 0, .5, -.15)
    add(error, acoustic(55, .43, "piano"), .11, .35, .1)
    save("error", error, .11, .49)
    save("water", water(), .12, .58)
    coin = np.zeros((round(.68 * RATE), 2))
    add(coin, acoustic(88, .6, "glass"), 0, .21, -.18)
    add(coin, acoustic(91, .5, "glass"), .09, .15, .21)
    save("coin", coin, .095, .53)
    seconds = .46
    t = np.arange(round(seconds * RATE)) / RATE
    fundamental = 155 + 18 * np.sin(np.pi * t / seconds)
    phase = 2 * np.pi * np.cumsum(fundamental) / RATE
    voice = np.zeros(len(t))
    for partial in range(1, 15):
        freq = 162 * partial
        formant = np.exp(-((freq - 530) / 230) ** 2) + .45 * np.exp(-((freq - 1160) / 330) ** 2)
        voice += np.sin(phase * partial) * formant / partial
    voice *= np.sin(np.pi * t / seconds) ** 1.8 * (.8 + .2 * np.cos(t * 9))
    save("talk", voice, .085, .44)
    seconds = 2.6
    t = np.arange(round(seconds * RATE)) / RATE
    horn = (.62 * np.sin(2 * np.pi * 174.6 * t) + .21 * np.sin(2 * np.pi * 261.9 * t) + .07 * np.sin(2 * np.pi * 349.2 * t)) * shape(seconds, .36, .9)
    horn *= .72 + .06 * np.sin(t * 3.3)
    boat = pan(horn * .25, -.18)
    add(boat, water(.95), 1.2, .12)
    save("boat", room(boat, .13), .12, .52)
    build = np.zeros((round(.83 * RATE), 2))
    for j, at in enumerate([0, .17, .37]):
        add(build, wood(.32) * (1 - .12 * j), at, .64, -.15 + .15 * j)
    save("build", build, .135, .64)
    fish = water(.95)
    t = np.arange(round(.32 * RATE)) / RATE
    swoop = np.sin(2 * np.pi * (640 * t + 790 * t ** 2)) * np.exp(-t / .085) * shape(.32, .008, .12)
    add(fish, swoop, .015, .045, .3)
    save("fish", fish, .115, .57)
    birds = np.zeros((round(2.8 * RATE), 2))
    for j, at in enumerate([.09, .31, .70, 1.28, 1.49, 1.82]):
        seconds = [.14, .2, .17][j % 3]
        t = np.arange(round(seconds * RATE)) / RATE
        freq = 1750 + 420 * np.sin(np.pi * t / seconds) + 150 * np.sin(2 * np.pi * t * 23)
        phase = 2 * np.pi * np.cumsum(freq) / RATE
        chirp = (np.sin(phase) + .09 * np.sin(2 * phase)) * np.sin(np.pi * t / seconds) ** 2
        add(birds, chirp, at, .15, -.5 + .13 * j)
    save("birds", room(birds, .16), .065, .38)
    gull = np.zeros((round(2.5 * RATE), 2))
    for j, at in enumerate([.12, .75, 1.4]):
        seconds = .62
        t = np.arange(round(seconds * RATE)) / RATE
        freq = 830 + 130 * np.sin(np.pi * t / seconds) - 240 * t / seconds + 24 * np.sin(t * 49)
        phase = 2 * np.pi * np.cumsum(freq) / RATE
        call = (np.sin(phase) + .23 * np.sin(phase * 2) + .065 * np.sin(phase * 3)) * np.sin(np.pi * t / seconds) ** 1.8
        add(gull, call, at, .09 - j * .018, .5 - .15 * j)
    save("gull", room(gull, .3), .06, .38)
    seconds = 5.2
    t = np.arange(round(seconds * RATE)) / RATE
    thunder = filtered_noise(seconds, 32, 380) * np.sin(np.pi * t / seconds) ** 1.7
    thunder *= .6 + .18 * np.sin(t * 5.6) + .11 * np.sin(t * 13.7)
    save("thunder", pan(thunder, -.17), .105, .45)


def main():
    score(False)
    score(True)
    ambience()
    effects()
    size = sum(path.stat().st_size for path in OUT.glob("*.wav"))
    print(f"Original audio complete. {len(STATS)} clips, {size / 1048576:.2f} MiB PCM.", flush=True)


if __name__ == "__main__":
    main()
