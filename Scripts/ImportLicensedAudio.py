"""Cut Tide Island's sound bank from existing CC0 recordings.

Nothing is synthesized here. The script decodes recordings, takes excerpts, filters rumble, sets levels, fades the ends and
closes loops with a crossfade. There is no oscillator, no noise source, no melody and no speech in it.

  python -I Scripts/ImportLicensedAudio.py --cache <folder for downloads> --older <folder with the OpenGameArt files>

--cache     fsd50k_clips/<id>/<id>.wav, one folder per clip. A missing clip is fetched from the public copy of FSD50K.
            Every file must match size, CRC32 and SHA-256 in Content/Audio/Licenses/FSD50K_clips.json.
--metadata  FSD50K.metadata.zip and --directory (member, size, CRC32 of the official archives): only needed after a clip
            was added to the table, to copy its entry word for word into FSD50K_clips.json.
"""
from pathlib import Path
import argparse, hashlib, json, subprocess, time, urllib.request, wave, zipfile, zlib
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "Content" / "Audio"
RATE = 44100
CC0 = "http://creativecommons.org/publicdomain/zero/1.0/"
MIRROR = "https://huggingface.co/datasets/Fhrozen/FSD50k/resolve/main/clips/{part}/{id}.wav"
DATASET = {
    "title": "FSD50K 1.0", "authors": ["Eduardo Fonseca", "Xavier Favory", "Jordi Pons", "Frederic Font", "Xavier Serra"],
    "publisher": "Music Technology Group, Universitat Pompeu Fabra, Barcelona", "page": "https://zenodo.org/records/4060432",
    "doi": "10.5281/zenodo.4060432", "paper": "https://arxiv.org/abs/2010.00475", "collection_license": "CC BY 4.0",
    "clip_license": "Clip by clip in dev_clips_info_FSD50K.json and eval_clips_info_FSD50K.json. Only clips whose own entry says CC0 1.0 are used here.",
    "metadata_archive": {"file": "FSD50K.metadata.zip", "md5_on_the_record_page": "b9ea0c829a411c1d42adb9da539ed237", "sha256": "9a738e032546f9a2c6e3d04566928d04a65fb79b422cc9d78bb781723537bd19"},
    "evidence": ["Licenses/FSD50K_zenodo_record.html", "Licenses/FSD50K_README.md", "Licenses/FSD50K_clips.json"], "read_utc": "2026-12-25",
}
OLDER = {
    "rain": {"creator": "Ylmir", "title": "Rain (loopable)", "page": "https://opengameart.org/content/rain-loopable", "evidence": "Licenses/opengameart_org_content_rain_loopable.html",
             "download": "https://opengameart.org/sites/default/files/Rain%20OGG.zip", "archive": "ylmir_rain.zip", "archive_sha256": "e68f3e1c77493cf43bec84cebff5043bff6be9ce16d59b24caa988cd460aa75b", "file": "ylmir_rain/3.ogg"},
    "thunder": {"creator": "WuxiaScrub", "title": "Rain + Long Thunder", "page": "https://opengameart.org/content/rain-long-thunder", "evidence": "Licenses/oga_rain-long-thunder.html",
                "download": "https://opengameart.org/sites/default/files/rain-thunder.ogg", "archive": "wuxiascrub_thunder.ogg", "archive_sha256": "9499fd1aefa3b5d8ba3764ea46d15c00ab449be7e19c029290a1f52228f1434c", "file": "wuxiascrub_thunder.ogg"},
}

# Loops. Two ranges are the left and the right side, taken from different stretches of one recording. One range with turn=True
# plays the same loop half a turn later on the right. join is the length of the crossfade that closes the loop, in seconds.
LOOPS = {
    "sea_beach": dict(src=276535, parts=[(.2, 14.), (14., 27.8)], join=1.4),
    "sea_far": dict(src=372020, parts=[(1.2, 14.), (14., 26.8)], join=1.6),
    "sea_quay": dict(src=364694, parts=[(.2, 10.8), (10.8, 21.4)], join=1.2, hp=70),
    "wind_high": dict(src=392663, parts=[(.2, 9.7), (9.7, 19.2)], join=1.2, hp=50),
    "wind_storm": dict(src=344887, parts=[(.2, 9.9), (9.9, 19.6)], join=1.4, hp=60),
    "rain": dict(src="rain", parts=[(2., 17.)], join=1.),
    "rain_hard": dict(src=382582, parts=[(.1, 9.9)], join=.7, turn=True, hp=70),
    "night": dict(src=344118, parts=[(.3, 12.2)], join=.6, turn=True, hp=260),
    "cicadas": dict(src=321590, parts=[(.15, 9.55)], join=.7, turn=True, hp=900),
    "birds": dict(src=223127, parts=[(.2, 13.7), (13.7, 27.2)], join=.9, hp=1100),
    "leaves": dict(src=347557, parts=[(.4, 9.5), (9.5, 18.6)], join=1., hp=150),
    "murmur": dict(src=360702, parts=[(.1, 11.3)], join=.9, turn=True, hp=110),
    "crowd": dict(src=174229, parts=[(.2, 9.4), (9.4, 18.6)], join=.8, hp=90),
    "children": dict(src=84359, parts=[(.3, 11.), (11., 21.7)], join=1., hp=750),
    "sizzle": dict(src=188234, parts=[(.3, 9.8), (9.8, 19.3)], join=.7, hp=160),
    "fountain": dict(src=156969, parts=[(.4, 14.4), (14.4, 28.4)], join=.9, hp=220),
    "fire": dict(src=325179, parts=[(.05, 9.85)], join=.6, turn=True, hp=130),
    "cloth": dict(src=371717, parts=[(1.2, 12.9)], join=.9, turn=True, hp=260),
    "motor": dict(src=327900, parts=[(1.3, 7.4)], join=.5, hp=300),
    "ferry": dict(src=398416, parts=[(2., 11.)], join=.6, hp=40),
}

# One-shots: recording, first and last second. hp and lp are the filters in Hz, start and out the fades in seconds.
SHOTS = {
    # interface
    "ui_press_0": dict(src=181257, cut=(2.755, 2.875), hp=140, out=.03),
    "ui_press_1": dict(src=181257, cut=(8.342, 8.475), hp=140, out=.03),
    "ui_press_2": dict(src=181257, cut=(8.608, 8.748), hp=140, out=.03),
    "ui_tab": dict(src=181257, cut=(1.830, 1.940), hp=180, out=.03),
    "ui_tick": dict(src=181257, cut=(16.668, 16.705), hp=300, out=.012),
    "ui_switch": dict(src=202909, cut=(2.17, 2.42), hp=120, out=.03),
    "ui_open": dict(src=211246, cut=(1.16, 1.62), hp=260, out=.10),
    "ui_close": dict(src=211246, cut=(.43, .76), hp=260, out=.12),
    "ui_deny": dict(src=146977, cut=(.11, .50), hp=130, lp=1800, out=.12),
    "ui_count": dict(src=154410, cut=(.25, .47), hp=500, out=.08),
    "pencil": dict(src=134059, cut=(.68, 3.70), hp=240, out=.12),
    "buzz": dict(src=83704, cut=(.38, .88), hp=80, out=.06),
    "shutter": dict(src=61059, cut=(.02, .44), hp=120, out=.05),
    # money
    "coins_in_0": dict(src=162192, cut=(1.05, 1.52), hp=250, out=.06),
    "coins_in_1": dict(src=162192, cut=(1.60, 2.12), hp=250, out=.06),
    "coins_in_2": dict(src=162192, cut=(3.62, 4.18), hp=250, out=.06),
    "coins_out": dict(src=119441, cut=(.06, .76), hp=130, out=.10),
    "till": dict(src=202531, cut=(.03, .52), hp=90, out=.10),
    "receipt": dict(src=202531, cut=(.92, 2.2), hp=200, out=.10),
    # bells, hands and voices without words
    "bell_desk": dict(src=221515, cut=(.26, 2.5), hp=300, out=.8),
    "bell_ready": dict(src=394625, cut=(.08, 2.2), hp=300, out=.7),
    "chime": dict(src=118978, cut=(.30, 2.9), hp=400, out=1.2),
    "clap_few": dict(src=138113, cut=(.1, 5.2), hp=150, out=1.6, start=.03),
    "clap_many": dict(src=40719, cut=(.1, 7.0), hp=120, out=2.6, start=.08),
    "cheer_0": dict(src=139972, cut=(.08, 4.5), hp=150, out=1.4, start=.02),
    "cheer_1": dict(src=82800, cut=(.25, 5.5), hp=150, out=1.8, start=.03),
    "ooh_0": dict(src=324890, cut=(.55, 5.0), hp=140, out=1.4, start=.05),
    "ooh_1": dict(src=324890, cut=(6.05, 10.3), hp=140, out=1.4, start=.05),
    "kids_wow": dict(src=397317, cut=(.42, 2.25), hp=250, out=.25, start=.02),
    "kids_laugh": dict(src=371342, cut=(.05, 3.05), hp=250, out=.4, start=.03),
    # steps
    "step_road_0": dict(src=431902, cut=(1.11, 1.33), hp=70, out=.05),
    "step_road_1": dict(src=431902, cut=(1.66, 1.89), hp=70, out=.05),
    "step_road_2": dict(src=431902, cut=(2.75, 2.97), hp=70, out=.05),
    "step_grass_0": dict(src=429802, cut=(1.18, 1.60), hp=110, out=.10, start=.01),
    "step_grass_1": dict(src=429802, cut=(1.90, 2.32), hp=110, out=.10, start=.01),
    "step_grass_2": dict(src=429802, cut=(3.31, 3.72), hp=110, out=.10, start=.01),
    "step_wood_0": dict(src=405114, cut=(.04, .42), hp=60, out=.08),
    "step_wood_1": dict(src=405114, cut=(.95, 1.42), hp=60, out=.08),
    "step_wood_2": dict(src=405114, cut=(2.34, 2.80), hp=60, out=.08),
    "step_sand_0": dict(src=244591, cut=(6.86, 7.08), hp=350, lp=6500, out=.07, start=.012),
    "step_sand_1": dict(src=244591, cut=(10.39, 10.66), hp=350, lp=6500, out=.07, start=.012),
    "step_sand_2": dict(src=244591, cut=(13.16, 13.36), hp=350, lp=6500, out=.07, start=.012),
    # field and forest
    "soil_0": dict(src=386007, cut=(.62, .96), hp=70, out=.10),
    "soil_1": dict(src=386007, cut=(3.86, 4.18), hp=70, out=.10),
    "pour": dict(src=319639, cut=(.13, 1.50), hp=260, out=.20),
    "rustle_0": dict(src=178615, cut=(.0, .75), hp=330, out=.25, start=.03),
    "rustle_1": dict(src=106130, cut=(.06, .80), hp=250, out=.25, start=.03),
    "snap": dict(src=174941, cut=(.10, .42), hp=120, out=.10),
    "chop": dict(src=177045, cut=(.04, 1.10), hp=70, out=.15),
    "stone": dict(src=389692, cut=(2.905, 3.10), hp=350, out=.06),
    # building and storm
    "hammer_0": dict(src=204946, cut=(.24, 1.05), hp=90, out=.12),
    "hammer_1": dict(src=328762, cut=(.16, .70), hp=90, out=.12),
    "hammer_2": dict(src=154465, cut=(.09, .70), hp=90, out=.12),
    "drill_0": dict(src=179725, cut=(.16, .74), hp=110, out=.06),
    "drill_1": dict(src=179725, cut=(.84, 2.27), hp=110, out=.08),
    "saw": dict(src=413155, cut=(.35, 2.75), hp=170, out=.12, start=.03),
    "crash": dict(src=104003, cut=(.22, 2.6), hp=60, out=.6),
    "rattle_0": dict(src=340574, cut=(.28, 2.2), hp=90, out=.5),
    "rattle_1": dict(src=340504, cut=(.03, .90), hp=150, out=.08),
    "shutter_up": dict(src=403546, cut=(.32, 2.42), hp=70, out=.12, start=.02),
    "shutter_down": dict(src=403546, cut=(3.02, 5.70), hp=70, out=.15, start=.02),
    "rigging": dict(src=179906, cut=(.1, 5.9), hp=160, out=.8, start=.2),
    "thunder_0": dict(src="thunder", cut=(20., 33.5), hp=32, out=3.5, start=.05),
    "thunder_1": dict(src=17057, cut=(2.9, 12.5), hp=32, out=3.5, start=.05),
    "thunder_2": dict(src=21733, cut=(.9, 10.9), hp=32, out=2.5, start=.05),
    # kitchen, counter, shops
    "hiss": dict(src=181490, cut=(.0, 1.9), hp=200, out=.45),
    "plate_0": dict(src=418523, cut=(2.15, 2.64), hp=160, out=.12),
    "plate_1": dict(src=377044, cut=(.98, 1.9), hp=160, out=.20),
    "dishes": dict(src=193060, cut=(.05, 1.30), hp=220, out=.30),
    "cup_0": dict(src=181716, cut=(1.68, 2.37), hp=250, out=.12),
    "cup_1": dict(src=181716, cut=(5.53, 6.88), hp=250, out=.20),
    "cutlery": dict(src=406441, cut=(.01, .5), hp=200, out=.10),
    "froth": dict(src=218285, cut=(5.55, 9.8), hp=130, out=.5, start=.03),
    "ice": dict(src=95741, cut=(.42, 2.2), hp=250, out=.25),
    "blender": dict(src=31632, cut=(.38, 1.05), hp=110, out=.10),
    "sewing": dict(src=133048, cut=(15.45, 19.3), hp=110, out=.35, start=.02),
    "vending": dict(src=112813, cut=(.0, 1.6), hp=110, out=.15),
    "clink": dict(src=382982, cut=(1.10, 2.02), hp=400, out=.35),
    "squeak": dict(src=201285, cut=(1.78, 2.28), hp=500, out=.06),
    "ball": dict(src=13957, cut=(.0, .34), hp=55, out=.10),
    "pop_table": dict(src=343091, cut=(7.78, 8.26), hp=80, out=.12),
    "pop_cork": dict(src=434143, cut=(.70, 1.25), hp=70, out=.15),
    "pop_balloon": dict(src=82117, cut=(.05, .90), hp=80, out=.25),
    # road and water traffic
    "car_0": dict(src=237339, cut=(5.83, 11.0), hp=130, out=1.4, start=.8, snap=False),
    "car_1": dict(src=233465, cut=(1.53, 7.0), hp=130, out=1.4, start=.8, snap=False),
    "car_2": dict(src=170421, cut=(4.10, 9.3), hp=130, out=1.4, start=.8, snap=False),
    "car_horn": dict(src=164625, cut=(.35, .82), hp=200, out=.12),
    "bike_bell": dict(src=417076, cut=(1.38, 2.47), hp=500, out=.35),
    "horn_two": dict(src=394221, cut=(3.24, 5.2), hp=90, out=.7),
    "horn_long": dict(src=394221, cut=(1.60, 3.24), hp=90, out=.30),
    # animals
    "dog_0": dict(src=235913, cut=(.38, 1.15), hp=160, out=.10),
    "dog_1": dict(src=170015, cut=(1.19, 1.85), hp=200, out=.20),
    "cat_0": dict(src=110011, cut=(.12, 1.26), hp=350, out=.15),
    "cat_1": dict(src=138044, cut=(.05, 1.04), hp=500, out=.12),
    "hens": dict(src=197103, cut=(3.2, 6.6), hp=420, out=.5, start=.08),
    "hen": dict(src=233095, cut=(.28, 1.30), hp=150, out=.10),
    "rooster": dict(src=233160, cut=(.27, 2.0), hp=350, out=.15),
    "cow": dict(src=233128, cut=(.20, 1.78), hp=70, out=.20),
    "gull_0": dict(src=207131, cut=(16.9, 19.95), hp=450, out=.35, start=.03),
    "gull_1": dict(src=207131, cut=(20.4, 21.7), hp=450, out=.30, start=.03),
    "gull_2": dict(src=174896, cut=(1.52, 2.20), hp=650, out=.12, start=.03),
    "bird_0": dict(src=148155, cut=(.25, 2.95), hp=1300, out=.4, start=.04),
    "bird_1": dict(src=148155, cut=(5.0, 7.3), hp=1300, out=.4, start=.04),
    "bird_2": dict(src=164483, cut=(1.88, 4.05), hp=1500, out=.25),
    "bird_3": dict(src=245704, cut=(2.75, 5.65), hp=2600, out=.4, start=.05),
    # fireworks, most of them from one public show
    "rise_0": dict(src=349818, cut=(.03, 1.0), hp=150, out=.40, start=.04),
    "rise_1": dict(src=140725, cut=(.06, 1.42), hp=200, out=.30, start=.05),
    "lift": dict(src=325668, cut=(.04, .90), hp=40, out=.35),
    "burst_0": dict(src=198338, cut=(.0, 2.95), hp=35, out=1.0),
    "burst_1": dict(src=198349, cut=(.0, 3.3), hp=35, out=1.2),
    "burst_2": dict(src=198335, cut=(.0, 3.55), hp=35, out=1.4),
    "burst_3": dict(src=376658, cut=(1.84, 4.6), hp=35, out=1.3),
    "salute_0": dict(src=198343, cut=(.0, 2.55), hp=35, out=.8),
    "salute_1": dict(src=198327, cut=(.0, 3.9), hp=35, out=1.2),
    "sparks": dict(src=198345, cut=(.0, 2.3), hp=35, out=.7),
    "crackle": dict(src=140717, cut=(.0, .90), hp=400, out=.15),
    "bangers": dict(src=140710, cut=(4.52, 11.0), hp=60, out=1.6),
    # rod and water
    "whip_0": dict(src=254871, cut=(.99, 1.18), hp=200, out=.04, start=.012),
    "whip_1": dict(src=254871, cut=(2.56, 2.76), hp=200, out=.04, start=.012),
    "swish": dict(src=75543, cut=(.03, .30), hp=300, out=.08, start=.02),
    "plop_0": dict(src=164591, cut=(.83, 1.42), hp=90, out=.15),
    "plop_1": dict(src=164593, cut=(.09, .76), hp=90, out=.15),
    "splash_0": dict(src=164595, cut=(.87, 1.66), hp=90, out=.20),
    "splash_1": dict(src=148317, cut=(.04, 1.15), hp=70, out=.35),
    "reel": dict(src=156996, cut=(1.685, 1.725), hp=700, out=.02),
    "creak_0": dict(src=159645, cut=(.68, 1.04), hp=180, out=.06),
    "creak_1": dict(src=159645, cut=(4.18, 4.60), hp=180, out=.06),
    "crack": dict(src=319231, cut=(.67, .80), hp=90, out=.05),
    # parcels
    "tape_0": dict(src=119094, cut=(.49, .92), hp=250, out=.05),
    "tape_1": dict(src=245198, cut=(.0, .32), hp=200, out=.04),
    "box_0": dict(src=215472, cut=(.80, 1.36), hp=50, out=.12),
    "box_1": dict(src=215472, cut=(1.80, 2.36), hp=50, out=.12),
    "box_2": dict(src=215472, cut=(2.40, 3.1), hp=50, out=.15),
    "box_heavy": dict(src=149899, cut=(.28, 1.32), hp=50, out=.25),
    "keys": dict(src=157916, cut=(12.62, 13.62), hp=300, out=.20),
    # planes, sirens, big ships and the stadium
    "jet_in": dict(src=251962, cut=(7.3, 18.0), hp=40, out=4.5, start=.9, snap=False),
    "jet_out": dict(src=431206, cut=(3.6, 14.6), hp=40, out=4.5, start=1.4, snap=False),
    "prop": dict(src=403316, cut=(.30, 11.6), hp=60, out=4.5, start=1.6, snap=False),
    "rocket": dict(src=215447, cut=(1.4, 13.0), hp=30, lp=6000, out=6., start=.5, snap=False),
    "siren": dict(src=159753, cut=(4.46, 14.02), hp=300, out=1.2, start=.25, snap=False),
    "ambulance": dict(src=184623, cut=(1.0, 9.2), hp=350, out=1.6, start=.3, snap=False),
    "fog_horn": dict(src=99630, cut=(.02, 6.2), hp=50, out=1.8, start=.05),
    "stadium": dict(src=410868, cut=(.05, 3.58), hp=120, out=1.1, start=.12, snap=False),
    "splash_big": dict(src=243519, cut=(1.0, 3.35), hp=45, out=.7),
    "log_drum": dict(src=375696, cut=(.02, .42), hp=60, out=.12),
}


def decode_older(path):
    raw = subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(path), "-f", "f32le", "-ac", "2", "-ar", str(RATE), "pipe:1"])
    return np.frombuffer(raw, "<f4").reshape(-1, 2).astype(np.float64)


def decode_clip(path):
    with wave.open(str(path)) as w:
        if (w.getnchannels(), w.getsampwidth(), w.getframerate()) != (1, 2, RATE):
            raise ValueError(f"{path} is not mono 44.1 kHz PCM16")
        return np.frombuffer(w.readframes(w.getnframes()), "<i2").astype(np.float64)[:, None] / 32768


def stuck(x):
    """Longest run of samples at the very top, before any filter: more than two is a clipped recording."""
    top = np.abs(x).max()
    if top < .985:
        return 0
    flat = (np.abs(x[:, 0]) >= top - 1.5 / 32768).astype(int)
    edges = np.flatnonzero(np.diff(np.concatenate(([0], flat, [0]))))
    return int((edges[1::2] - edges[::2]).max())


def filtered(x, hp=0, lp=0, order=3):
    """Zero phase, so nothing is smeared in time. The ends are mirrored first."""
    pad = min(len(x) - 2, RATE // 2)
    y = np.concatenate((x[pad:0:-1], x, x[-2:-pad - 2:-1]))
    f = np.fft.rfftfreq(len(y), 1 / RATE)
    shape = np.ones(len(f))
    if hp:
        shape[0] = 0
        shape[1:] /= np.sqrt(1 + (hp / f[1:]) ** (2 * order))
    if lp:
        shape /= np.sqrt(1 + (f / lp) ** (2 * order))
    return np.fft.irfft(np.fft.rfft(y, axis=0) * shape[:, None], len(y), axis=0)[pad:pad + len(x)]


def weigh(x):
    """The K curve of ITU-R BS.1770: rumble counts little, presence counts more."""
    z = np.exp(-2j * np.pi * np.fft.rfftfreq(len(x), 1 / RATE) / 48000)
    a = (1.53512485958697 - 2.69169618940638 * z + 1.19839281085285 * z ** 2) / (1 - 1.69065929318241 * z + .73248077421585 * z ** 2)
    b = (1 - 2 * z + z ** 2) / (1 - 1.99004745483398 * z + .99007225036621 * z ** 2)
    return np.fft.irfft(np.fft.rfft(x, axis=0) * np.abs(a * b)[:, None], len(x), axis=0)


def loudness(x, whole):
    """dB of the whole loop, or of the loudest tenth of a second of a one-shot. Mean of both sides."""
    y = np.mean(weigh(x) ** 2, axis=1)
    if whole:
        return 10 * np.log10(y.mean() + 1e-12)
    n = min(len(y), RATE // 10)
    total = np.cumsum(np.concatenate(([0.], y)))
    return 10 * np.log10((total[n:] - total[:-n]).max() / (RATE // 10) + 1e-12)


def envelope(x):
    e = np.sqrt(np.convolve(np.mean(x ** 2, axis=1), np.ones(88) / 88, "same"))
    return e / e.max()


def ramp(n):
    return .5 - .5 * np.cos(np.linspace(0, np.pi, n))[:, None]


def closed(x, join):
    """The end runs into the beginning. Equal power, because the two stretches have nothing in common."""
    n = round(join * RATE)
    t = np.linspace(0, np.pi / 2, n)[:, None]
    return np.concatenate((x[n:-n], x[-n:] * np.cos(t) + x[:n] * np.sin(t)))


def seam(x):
    """Step across the loop point against the large steps inside: up to 1 is ordinary."""
    inside = np.percentile(np.abs(np.diff(x, axis=0)), 99, axis=0)
    return float((np.abs(x[0] - x[-1]) / np.maximum(inside, 1e-6)).max())


def pinned(args, wanted, path):
    """The entries of the clips in use, word for word, with size and check sum from the official archives."""
    if not args.metadata:
        return json.loads(path.read_text("utf-8"))["clips"]
    if hashlib.sha256(args.metadata.read_bytes()).hexdigest() != DATASET["metadata_archive"]["sha256"]:
        raise ValueError("This is not the metadata archive of the record page")
    archive, listing, pins = zipfile.ZipFile(args.metadata), json.loads(args.directory.read_text("utf-8")), {}
    for part in ("dev", "eval"):
        member = f"FSD50K.metadata/{part}_clips_info_FSD50K.json"
        entries = json.loads(archive.read(member).decode("utf-8"))
        for k in wanted:
            if k in entries:
                pins[k] = {"entry": entries[k], "listed_in": member, "part": part, "size": listing[k]["size"], "crc32": listing[k]["crc"], "official_member": listing[k]["name"]}
    return pins


def recordings(args, wanted, pins):
    raw = {}
    for k in wanted:
        pin, path = pins[k], args.cache / "fsd50k_clips" / k / f"{k}.wav"
        if pin["entry"]["license"] != CC0:
            raise ValueError(f"{k} is not CC0")
        if not path.exists():
            path.parent.mkdir(parents=True, exist_ok=True)
            request = urllib.request.Request(MIRROR.format(part=pin["part"], id=k), headers={"User-Agent": "audio-fetch/1.0"})
            path.write_bytes(urllib.request.urlopen(request, timeout=120).read())
            time.sleep(.3)
        data = path.read_bytes()
        digest = hashlib.sha256(data).hexdigest()
        if len(data) != pin["size"] or f"{zlib.crc32(data):08x}" != pin["crc32"] or pin.setdefault("sha256", digest) != digest:
            raise ValueError(f"{k} differs from the official archive")
        raw[k] = decode_clip(path)
    for k, source in OLDER.items():
        if hashlib.sha256((args.older / source["archive"]).read_bytes()).hexdigest() != source["archive_sha256"]:
            raise ValueError(f"{source['archive']} differs from the pinned download")
        page = (OUT / source["evidence"]).read_text("utf-8")
        if "CC0" not in page or "creativecommons.org/publicdomain/zero/1.0" not in page:
            raise ValueError(f"No CC0 statement in the evidence for {k}")
        raw[k] = decode_older(args.older / source["file"])
    return raw


def make_loop(x, c):
    x = filtered(x - x.mean(axis=0), c.get("hp", 40), c.get("lp", 0))
    sides = [closed(x[round(a * RATE):None if b is None else round(b * RATE)], c["join"]) for a, b in c["parts"]]
    how = " and ".join(f"{a:g} to {'end' if b is None else format(b, 'g')} s" for a, b in c["parts"])
    if len(sides) == 2:
        n = min(map(len, sides))
        even = 10 ** ((loudness(sides[0], True) - loudness(sides[1], True)) / 20)
        sides, how = [np.concatenate((sides[0][:n], sides[1][:n] * even), axis=1)], how + " as left and right side"
    elif c.get("turn"):
        sides, how = [np.concatenate((sides[0], np.roll(sides[0], len(sides[0]) // 2, axis=0)), axis=1)], how + ", right side half a turn later"
    return sides[0], f"{how}, high-pass {c.get('hp', 40)} Hz, loop closed with a {c['join']:g} s equal-power crossfade"


def make_shot(x, c):
    x = filtered(x.mean(axis=1, keepdims=True) - x.mean(), c.get("hp", 40), c.get("lp", 0))
    a, b = c["cut"]
    x, start, trim = x[round(a * RATE):round(b * RATE)], c.get("start", .0015), c.get("snap", True)
    if trim:   # the attack sits right at the beginning, so a press is heard when it happens
        e = envelope(x)
        first = max(0, int(np.argmax(e > .06)) - round((start + .001) * RATE))
        x = x[first:len(e) - int(np.argmax(e[::-1] > .0018))]
    out = min(c.get("out", .05), len(x) / RATE * .6)
    n, m, x = max(2, round(start * RATE)), max(2, round(out * RATE)), x.copy()
    x[:n] *= ramp(n)
    x[-m:] *= ramp(m)[::-1]
    low = f", low-pass {c['lp']} Hz" if c.get("lp") else ""
    return x, f"{a:g} to {b:g} s, high-pass {c.get('hp', 40)} Hz{low}{', silence trimmed' if trim else ''}, fades {start * 1000:g} and {out * 1000:.0f} ms"


def store(name, x, whole, source, edits, flat):
    x = x - x.mean(axis=0)
    gain = min(10 ** (((-23 if whole else -18) - loudness(x, whole)) / 20), .84 / np.abs(x).max())
    pcm = np.round(x * gain * 32767).astype("<i2")
    with wave.open(str(OUT / f"{name}.wav"), "wb") as w:
        w.setnchannels(pcm.shape[1])
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(pcm.tobytes())
    y, data, db = pcm / 32768, (OUT / f"{name}.wav").read_bytes(), 20 * np.log10(gain)
    row = {"file": f"{name}.wav", "sha256": hashlib.sha256(data).hexdigest(), "sha1": hashlib.sha1(data).hexdigest(), "bytes": len(data), "channels": pcm.shape[1], "loop": whole, "duration": round(len(pcm) / RATE, 4),
           "peak": round(float(np.abs(y).max()), 4), "rms": round(float(np.sqrt(np.mean(y ** 2))), 5), "loudness_db": round(float(loudness(y, whole)), 1), "dc": round(float(np.abs(y.mean(axis=0)).max()), 6),
           **({"seam": round(seam(y), 2)} if whole else {}), "source": f"fsd50k:{source}" if isinstance(source, int) else source, "edits": f"{edits}, gain {db:+.1f} dB"}
    print(f"{name:13s} {row['duration']:6.2f} s  {row['channels']} ch  peak {row['peak']:.2f}  loud {row['loudness_db']:6.1f}  gain {db:+5.1f} dB" + (f"  seam {row['seam']:.2f}" if whole else "") + (f"  CLIPPED RUN {flat}" if flat > 2 else ""), flush=True)
    return row


def index(bank, sources):
    """The list at the end of the README: every file, the recording it was cut from, who made it, where it was published, its licence."""
    clean = lambda text: " ".join(str(text).replace("|", "/").split())
    rows = ["| File | Recording | Made by | Published in | Licence |", "| --- | --- | --- | --- | --- |"]
    for b in bank:
        q = sources[b["source"]]
        rows.append(f"| {b['file']} | {clean(q['title'])} | {clean(q['creator'])} | {'FSD50K, clip ' + q['id'].split(':')[1] if ':' in q['id'] else 'OpenGameArt'} | CC0 1.0 |")
    page = OUT / "README.md"
    page.write_text(page.read_text(encoding="utf-8").split("## Every file")[0] + "## Every file\n\nWritten by `Scripts/ImportLicensedAudio.py`.\n\n" + "\n".join(rows) + "\n", encoding="utf-8", newline="\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--cache", required=True, type=Path)
    parser.add_argument("--older", required=True, type=Path)
    parser.add_argument("--metadata", type=Path)
    parser.add_argument("--directory", type=Path)
    args = parser.parse_args()
    listed = OUT / "Licenses" / "FSD50K_clips.json"
    wanted = sorted({str(c["src"]) for c in [*LOOPS.values(), *SHOTS.values()] if isinstance(c["src"], int)}, key=int)
    pins = pinned(args, wanted, listed)
    raw = recordings(args, wanted, pins)
    listed.write_text(json.dumps({"dataset": DATASET, "clips": {k: pins[k] for k in wanted}}, ensure_ascii=False, indent=1), encoding="utf-8", newline="\n")
    bank = []
    for name, c in LOOPS.items():
        x = raw[str(c["src"])]
        cut = np.concatenate([x[round(a * RATE):None if b is None else round(b * RATE)] for a, b in c["parts"]])
        bank.append(store(name, *(lambda y, how: (y, True, c["src"], how, stuck(cut)))(*make_loop(x, c))))
    for name, c in SHOTS.items():
        x = raw[str(c["src"])]
        cut = x[round(c["cut"][0] * RATE):round(c["cut"][1] * RATE)]
        bank.append(store(name, *(lambda y, how: (y, False, c["src"], how, stuck(cut)))(*make_shot(x, c))))
    sources = [{"id": f"fsd50k:{k}", "title": pins[k]["entry"]["title"], "creator": pins[k]["entry"]["uploader"], "license": "CC0-1.0", "license_url": CC0, "listed_in": pins[k]["listed_in"], "page": DATASET["page"],
                "recording": f"https://freesound.org/s/{k}/ (address given by the dataset, page not opened)", "official_member": pins[k]["official_member"], "bytes": pins[k]["size"], "crc32": pins[k]["crc32"], "sha256": pins[k]["sha256"]} for k in wanted]
    sources += [{"id": k, **v, "license": "CC0-1.0", "license_url": "https://creativecommons.org/publicdomain/zero/1.0/", "evidence_sha256": hashlib.sha256((OUT / v["evidence"]).read_bytes()).hexdigest()} for k, v in OLDER.items()]
    manifest = {"audio_kind": "existing CC0 recordings, edited", "generated_audio": False, "music": False, "format": "44100 Hz signed PCM16 WAV, one-shots mono, loops stereo unless they are one machine",
                "dataset": DATASET, "sources": sources, "runtime_files": bank}
    (OUT / "Provenance.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=1), encoding="utf-8", newline="\n")
    index(bank, {q["id"]: q for q in sources})
    known = {b["file"] for b in bank}
    print(f"{len(LOOPS)} loops and {len(SHOTS)} one-shots from {len(sources)} recordings, {sum(b['bytes'] for b in bank) / 1048576:.1f} MB. Not in the table any more: {sorted(p.name for p in OUT.glob('*.wav') if p.name not in known)}")


if __name__ == "__main__":
    main()
