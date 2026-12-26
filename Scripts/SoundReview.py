"""Record the real mix of the game in chosen scenes, measure it and draw it.

  python Scripts/SoundReview.py [Scripts/SoundReview.json] [--only beach,ride] [--out Saved/Sound]

The scenes are shots of the reel (see IslandReel.cpp) with "sound": seconds. The engine renders its master mix with
-DeterministicAudio, step by step with the picture: nothing comes out of the speakers and every run gives the same file.
For every scene the output folder gets <name>.wav, <name>.png (the picture), <name>.spectrum.png, and report.json with peak,
RMS, loudness, the longest silence, clipped samples and vertical lines in the spectrogram, plus what the mixer logged.
"""
from pathlib import Path
import argparse, json, re, subprocess, sys, wave
import numpy as np
from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
SWARM = ROOT.parents[1]
STOPS = np.array([[0, 0, 4], [28, 16, 68], [79, 18, 123], [129, 37, 129], [181, 54, 122], [229, 80, 100], [251, 135, 97], [254, 194, 135], [252, 253, 191]], float)


def db(x):
    return 20 * np.log10(np.maximum(x, 1e-9))


def read(path):
    with wave.open(str(path)) as w:
        rate, wide = w.getframerate(), w.getnchannels()
        return np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, wide).astype(np.float64) / 32768, rate


def loudness(x, rate):
    """K-weighted mean of both sides, as in ITU-R BS.1770 but without the gate."""
    z = np.exp(-2j * np.pi * np.fft.rfftfreq(len(x), 1 / rate) / 48000)
    a = (1.53512485958697 - 2.69169618940638 * z + 1.19839281085285 * z ** 2) / (1 - 1.69065929318241 * z + .73248077421585 * z ** 2)
    b = (1 - 2 * z + z ** 2) / (1 - 1.99004745483398 * z + .99007225036621 * z ** 2)
    y = np.fft.irfft(np.fft.rfft(x, axis=0) * np.abs(a * b)[:, None], len(x), axis=0)
    return 10 * np.log10((y ** 2).sum(axis=1).mean() + 1e-12) - .691


def spectrum(x, rate, columns, n=2048):
    hop, win, pad = max(1, len(x) / columns), np.hanning(n), np.concatenate((np.zeros(n // 2), x, np.zeros(n)))
    many, out = max(1, int(np.ceil(hop / (n // 2)))), np.zeros((columns, n // 2 + 1))
    for c in range(columns):
        for m in range(many):
            at = int(c * hop + m * hop / many)
            out[c] = np.maximum(out[c], np.abs(np.fft.rfft(pad[at:at + n] * win)))
    return db(out / (n / 4))


def lines(x, rate):
    """Clicks: single samples that leave the line their neighbours are on by far more than anything around them."""
    d = np.abs(np.diff(x.mean(axis=1), 2))
    block = rate // 50
    k = len(d) // block
    top, usual = d[:k * block].reshape(k, block).max(axis=1), np.sort(d[:k * block].reshape(k, block), axis=1)[:, block * 98 // 100]
    return [round(float(i) * block / rate, 2) for i in np.flatnonzero((top > usual * 9 + 1e-4) & (top > .004))]


def picture(path, x, rate, title, note, diary):
    W, SH, EH = 1500, 330, 60
    im = Image.new("RGB", (W + 60, SH + EH + 74), (24, 26, 32))
    d = ImageDraw.Draw(im)
    S, freqs = spectrum(x.mean(axis=1), rate, W), np.fft.rfftfreq(2048, 1 / rate)
    ys = np.geomspace(20000, 40, SH)
    i = np.clip(np.searchsorted(freqs, ys), 1, len(freqs) - 1)
    t = ((ys - freqs[i - 1]) / (freqs[i] - freqs[i - 1])).clip(0, 1)
    G = np.clip(((S[:, i - 1] * (1 - t) + S[:, i] * t).T + 105) / 90, 0, 1) * (len(STOPS) - 1)
    j = np.minimum(G.astype(int), len(STOPS) - 2)
    im.paste(Image.fromarray((STOPS[j] * (1 - (G - j)[..., None]) + STOPS[j + 1] * (G - j)[..., None]).astype(np.uint8)), (50, 40))
    for f, name in ((100, "100"), (1000, "1k"), (10000, "10k")):
        y = 40 + int(np.argmin(np.abs(ys - f)))
        d.line((44, y, 50, y), fill=(200, 200, 200))
        d.text((8, y - 6), name, fill=(190, 190, 190))
    long, base = len(x) / rate, 40 + SH + EH
    for side, color in ((0, (96, 200, 180)), (1, (240, 170, 90))):   # left green, right orange
        edges = np.linspace(0, len(x), W + 1).astype(int)
        e = np.array([np.sqrt(np.mean(x[a:max(a + 1, b), side] ** 2)) for a, b in zip(edges[:-1], edges[1:])])
        h = np.clip((db(e) + 70) / 70, 0, 1) * (EH - 4)
        d.line([(50 + c, base - h[c]) for c in range(W)], fill=color)
    for s in range(int(long) + 1):
        d.line((50 + s / long * W, base, 50 + s / long * W, base + 4), fill=(200, 200, 200))
        d.text((46 + s / long * W, base + 6), str(s), fill=(160, 160, 160))
    for i, (t, name, gain) in enumerate(diary):   # what the game asked for, at the moment it did
        at = 50 + t / long * W
        if 50 <= at < W + 50:
            d.line((at, 40, at, 46 + 11 * (i % 6) + 10), fill=(120, 255, 210))
            d.text((at + 2, 44 + 11 * (i % 6)), f"{name} {gain:.2f}", fill=(190, 255, 235))
    d.text((8, 4), title, fill=(255, 236, 150))
    d.text((8, 20), note, fill=(170, 190, 200))
    im.save(path)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("spec", nargs="?", default=str(ROOT / "Scripts" / "SoundReview.json"))
    parser.add_argument("--only", default="")
    parser.add_argument("--out", default=str(ROOT / "Saved" / "Sound"))
    parser.add_argument("--res", default="640x360")
    parser.add_argument("--measure", action="store_true", help="only measure what is already there")
    args = parser.parse_args()
    shots = [s for s in json.loads(Path(args.spec).read_text("utf-8"))["shots"] if not args.only or s["name"] in args.only.split(",")]
    out, log = Path(args.out).resolve(), ROOT / "Saved" / "Logs" / "sound_review.log"
    out.mkdir(parents=True, exist_ok=True)
    if not args.measure:
        for s in shots:
            for f in (f"{s['name']}.wav", f"{s['name']}.png", f"{s['name']}.spectrum.png"):
                (out / f).unlink(missing_ok=True)
        (out / "_spec.json").write_text(json.dumps({"shots": shots}, ensure_ascii=False), "utf-8")
        log.unlink(missing_ok=True)
        sys.path.insert(0, str(SWARM))
        import tide   # the harness of the team: engine path, and the slots that keep more than two games from running at once
        call = [str(tide.EDITOR), str(ROOT / "TideIsland.uproject"), *[a for a in tide.game_args(ROOT, log, args.res) if a != "-nosound"], f"-TideReel={out / '_spec.json'}", f"-TideReelOut={out}",
                "-UseFixedTimeStep", "-FPS=30", "-TideAudioReview", "-DeterministicAudio", "-ExecCmds=au.DisableAppVolume 1"]
        with tide.Slot("gpu", tide.GPU_SLOTS, 3.2):
            code = tide.run(call, 1500)
        print("game ended with", code)
    text = log.read_text("utf-8", errors="replace") if log.exists() else ""
    for line in re.findall(r"LogTideIsland: Error.*|Fatal error.*|Sound missing.*|LogAudio\w*: Error.*", text)[:12]:
        print("!", line[:220])
    report = {}
    for s in shots:
        name, path = s["name"], out / f"{s['name']}.wav"
        if not path.exists():
            print(f"! {name}: nothing was recorded")
            continue
        x, rate = read(path)
        frame = rate // 20
        level = np.sqrt((x[:len(x) // frame * frame].reshape(-1, frame, 2) ** 2).mean(axis=(1, 2)))
        quiet, run = 0, 0
        for v in level:
            run = run + 1 if v < 10 ** (-66 / 20) else 0
            quiet = max(quiet, run)
        began = re.search(rf"SOUND {re.escape(name)} starts at ([\d.]+)", text)
        diary = [(float(t) - float(began.group(1)), clip, float(gain)) for t, clip, gain in re.findall(rf"SOUND {re.escape(name)} diary ([\d.]+) (?!loops)(\w+) ([\d.]+)", text)] if began else []
        beds = re.findall(rf"SOUND {re.escape(name)} diary [\d.]+ loops (.*)", text)
        said = re.search(rf"SOUND {re.escape(name)} (voices .*)", text)
        r = report[name] = {"seconds": round(len(x) / rate, 2), "rate": rate, "peak_db": round(float(db(np.abs(x).max())), 1), "rms_db": round(float(db(np.sqrt((x ** 2).mean()))), 1), "loudness": round(float(loudness(x, rate)), 1),
                            "left_right_db": round(float(db(np.sqrt((x[:, 0] ** 2).mean())) - db(np.sqrt((x[:, 1] ** 2).mean()))), 1), "clipped": int((np.abs(x) >= .9999).sum()), "silence_s": round(quiet * .05, 2),
                            "clicks_at": lines(x, rate), "sounds": len(diary), "beds": beds[-1].strip() if beds else "", "desk": said.group(1) if said else ""}
        note = f"{r['seconds']} s  peak {r['peak_db']} dB  rms {r['rms_db']}  loudness {r['loudness']}  L-R {r['left_right_db']}  clipped {r['clipped']}  silence {r['silence_s']} s  clicks {r['clicks_at'][:8]}  |  {r['desk']}"
        picture(out / f"{name}.spectrum.png", x, rate, f"{name}   {s.get('about', '')}   {r['beds']}", note, diary)
        print(f"{name:14s} {note}\n{'':14s} {r['beds']}\n{'':14s} {', '.join(f'{t:.1f} {c} {g:.2f}' for t, c, g in diary)}")
    old = json.loads((out / "report.json").read_text("utf-8")) if (out / "report.json").exists() else {}
    (out / "report.json").write_text(json.dumps({**old, **report}, ensure_ascii=False, indent=1), "utf-8")


if __name__ == "__main__":
    main()
