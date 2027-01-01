#!/usr/bin/env python3
"""Renders the clips of clips.json and builds the listening page. Needs NumPy.

    python3 tools/listen/build_page.py --render build/perkkari-render --out listening/phase-1.html

The page is one HTML file with the sounds inside, so it also works offline.
"""
import argparse
import base64
import io
import json
import sys
import tempfile
import wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / "tools/measure"))
from measure import loudness, read_wav, render  # noqa: E402

RATE = 48000
BARS = 72               # in the picture of each sound
CEILING = 10 ** (-1 / 20)


def read_patterns():
    patterns = {}
    for line in (ROOT / "content/patterns.txt").read_text().splitlines():
        words = line.split()
        if words and not line.startswith("#"):
            patterns[words[0]] = (int(words[1]), int(words[2]), words[3], words[4])
    return patterns


def strokes_of(clip, tempo, patterns):
    """Lines of second, letter, force and length for the renderer."""
    beat = 60 / tempo
    length = clip.get("length", 0.25)
    if "pattern" in clip:
        grid, bars, letters, levels = patterns[clip["pattern"]]
        step = 4 * beat / grid
        times = clip["bars"] // bars
        letters, levels = letters * times, levels * times
    elif "repeat" in clip:
        letters, levels, step = clip["repeat"] * clip["count"], "9" * clip["count"], beat / 2
    elif "ramp" in clip:
        letters, levels, step = clip["ramp"] * 9, "123456789", beat / 2
    elif "line" in clip:
        letters, levels, step = clip["line"], clip["levels"], beat / 4
    else:
        letters, levels, step = clip["single"], "9", 0
    return "".join(f"{i * step:.6f} {letter} {int(level) / 9:.4f} {length}\n"
                   for i, (letter, level) in enumerate(zip(letters, levels)) if letter != ".")


def trim(samples):
    """Cuts the silence at the end, and fades out the last 10 ms."""
    loud = np.flatnonzero(np.abs(samples).max(axis=0) > 1e-4)
    end = min(samples.shape[1], int(loud[-1]) + RATE // 20)
    fade = RATE // 100
    samples = samples[:, :end].copy()
    samples[:, -fade:] *= np.linspace(1, 0, fade)
    return samples


def to_wav(samples):
    data = io.BytesIO()
    with wave.open(data, "wb") as file:
        file.setnchannels(len(samples))
        file.setsampwidth(2)
        file.setframerate(RATE)
        file.writeframes(np.round(samples.T * 32767).astype("<i2").tobytes())
    return base64.b64encode(data.getvalue()).decode()


def outline(samples):
    """The height of each bar in the picture, from 0 to 100."""
    parts = np.array_split(np.abs(samples).max(axis=0), BARS)
    peaks = np.array([part.max() for part in parts])
    return np.round(100 * np.sqrt(peaks / max(peaks.max(), 1e-9))).astype(int).tolist()


def build(renderer, page):
    plan = json.loads((HERE / "clips.json").read_text())
    patterns = read_patterns()

    def run(job):
        instrument, clip = job
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder, "clip.wav")
            render(renderer, instrument["id"], strokes_of(clip, plan["tempo"], patterns), path, "--rate", RATE)
            return trim(read_wav(path)[0])

    jobs = [(instrument, clip) for instrument in plan["instruments"] for clip in instrument["clips"]]
    with ThreadPoolExecutor() as pool:
        sounds = dict(zip([(i["id"], c["id"]) for i, c in jobs], pool.map(run, jobs)))

    content = {"phase": plan["phase"], "instruments": []}
    for instrument in plan["instruments"]:
        # One gain for the whole instrument keeps the balance between its strokes.
        mine = {c["id"]: sounds[instrument["id"], c["id"]] for c in instrument["clips"]}
        gain = CEILING / max(np.abs(sound).max() for sound in mine.values())
        clips = []
        for clip in instrument["clips"]:
            sound = mine[clip["id"]] * gain
            clips.append({"id": clip["id"], "name": clip["name"], "seconds": round(sound.shape[1] / RATE, 2),
                          "outline": outline(sound), "wav": to_wav(sound)})
            print(f"{instrument['name']:26}{clip['name']:26}{sound.shape[1] / RATE:6.2f} s"
                  f"{20 * np.log10(np.abs(sound).max()):8.1f} dBFS{loudness(sound, RATE):8.1f} LUFS")
        content["instruments"].append({key: instrument[key] for key in ("id", "name", "listen")} | {"clips": clips})

    html = (HERE / "page.html").read_text()
    for name, file in (("GEIST", "Geist-Medium"), ("GEIST_BOLD", "Geist-Bold")):
        html = html.replace("{{" + name + "}}", base64.b64encode((ROOT / f"resources/fonts/{file}.ttf").read_bytes()).decode())
    html = html.replace("{{CONTENT}}", json.dumps(content).replace("<", "\\u003c"))
    page.parent.mkdir(parents=True, exist_ok=True)
    page.write_text(html)
    print(f"\n{page.resolve()}, {page.stat().st_size / 1e6:.1f} MB")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--render", type=Path, required=True, help="the perkkari-render program")
    parser.add_argument("--out", type=Path, default=ROOT / "listening/phase-1.html")
    options = parser.parse_args()
    build(options.render.resolve(), options.out)
