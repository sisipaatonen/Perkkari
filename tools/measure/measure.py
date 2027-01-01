#!/usr/bin/env python3
"""Measures the rendered sounds and compares them with the recipe tables. Needs NumPy.

    python3 tools/measure/measure.py --render build/perkkari-render     check the recipes
    python3 tools/measure/measure.py file.wav ...                       measure recordings

For every stroke in content/recipes.json that has "measured" values, it renders a
few takes and compares the average. Pitch has to be within 1%, and decay, centroid
and the time to the peak within 15%. Exits with code 1 if anything is outside.
"""
import argparse
import json
import os
import subprocess
import sys
import tempfile
import wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")   # the sounds already run in parallel
import numpy as np  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
LIMITS = {"pitch": 0.01, "decay": 0.15, "centroid": 0.15, "rise": 0.15}
UNITS = {"pitch": "Hz", "decay": "ms", "centroid": "Hz", "rise": "ms"}
PHASE_1 = ["conga.pair", "shaker.egg", "tamb.bright"]
TAKES = 48             # one shaker stroke peaks up to 5 ms earlier or later than the next


def read_wav(path):
    """Returns the samples as one row per channel, and the sample rate."""
    with wave.open(str(path)) as file:
        width, channels, rate = file.getsampwidth(), file.getnchannels(), file.getframerate()
        raw = np.frombuffer(file.readframes(file.getnframes()), dtype=np.uint8)
    if width not in (2, 3):
        raise ValueError(f"{path}: use 16 or 24 bit WAV files")
    padded = np.zeros((len(raw) // width, 4), dtype=np.uint8)
    padded[:, 4 - width:] = raw.reshape(-1, width)
    samples = padded.view("<i4")[:, 0] / 2.0 ** 31
    return samples.reshape(-1, channels).T, rate


def envelope(mono, rate):
    """The outline of a sound, smoothed over 2 ms."""
    spectrum = np.fft.fft(mono)
    half = len(mono) // 2
    spectrum[1:half] *= 2
    spectrum[half + 1:] = 0
    size = max(1, int(rate * 0.002))
    return np.convolve(np.abs(np.fft.ifft(spectrum)), np.ones(size) / size, "same")


def find_pitch(mono, rate, near=None):
    """The pitch of the strongest decaying sine, or of the strongest one near a frequency.

    A matrix pencil finds the sines themselves. A spectrum would be too coarse for
    a drum that a hand mutes within 50 ms.
    """
    start = int(np.argmax(np.abs(mono)))
    top = 4.0 * near if near else 4000.0
    step = max(1, int(rate / (2.5 * top)))
    spectrum = np.fft.rfft(mono)
    spectrum[np.fft.rfftfreq(len(mono), 1 / rate) > top] = 0
    part = np.fft.irfft(spectrum, len(mono))[start::step][:int(0.06 * rate / step)]
    size = len(part) // 2
    grid = np.lib.stride_tricks.sliding_window_view(part, size + 1)
    _, weights, right = np.linalg.svd(grid, full_matrices=False)
    order = max(2, min(16, int(np.sum(weights > weights[0] * 0.003))))
    basis = right[:order].T
    roots = np.linalg.eigvals(np.linalg.pinv(basis[:-1]) @ basis[1:])
    hertz = np.angle(roots) * rate / step / (2 * np.pi)
    sizes = np.abs(np.linalg.lstsq(roots[None, :] ** np.arange(len(part))[:, None], part.astype(complex), rcond=None)[0])
    allowed = hertz > 20
    if near:
        allowed &= np.abs(hertz / near - 1) < 0.25
    return float(hertz[allowed][np.argmax(sizes[allowed])]) if allowed.any() else float("nan")


def loudness(channels, rate):
    """Loudness of the loudest 400 ms in LUFS, as in ITU-R BS.1770."""
    size = channels.shape[1]
    w = np.exp(-2j * np.pi * np.fft.rfftfreq(size, 1 / rate) / 48000)
    shelf = (1.53512485958697 - 2.69169618940638 * w + 1.19839281085285 * w ** 2) / (1 - 1.69065929318241 * w + 0.73248077421585 * w ** 2)
    high = (1 - 2 * w + w ** 2) / (1 - 1.99004745483398 * w + 0.99007225036621 * w ** 2)
    weighted = np.fft.irfft(np.fft.rfft(channels) * shelf * high, size)
    power = np.sum(weighted ** 2, axis=0) * (2 if len(channels) == 1 else 1)
    window = min(size, int(0.4 * rate))
    total = np.cumsum(np.concatenate([[0.0], power]))
    return float(-0.691 + 10 * np.log10(np.max(total[window:] - total[:-window]) / (0.4 * rate) + 1e-20))


def measure(channels, rate, near=None):
    mono = channels.mean(axis=0)
    outline = envelope(mono, rate)
    peak = int(np.argmax(outline))
    audible = int(np.argmax(outline > 0.1 * outline[peak]))
    left = np.cumsum(mono[peak:][::-1] ** 2)[::-1]
    fall = 10 * np.log10(left / left[0] + 1e-12)
    power = np.abs(np.fft.rfft(mono, 1 << 17)) ** 2
    hertz = np.fft.rfftfreq(1 << 17, 1 / rate)
    return {
        "pitch": find_pitch(mono, rate, near),
        "decay": (np.argmax(fall < -25) - np.argmax(fall < -5)) / rate * 3000,
        "centroid": float((hertz * power).sum() / power.sum()),
        "rise": (peak - audible) / rate * 1000,
        "peak": float(20 * np.log10(np.abs(channels).max() + 1e-12)),
        "loudness": loudness(channels, rate),
    }


def render(renderer, instrument, strokes, path, *options):
    """Renders strokes, given as lines of second, letter, force and length."""
    result = subprocess.run([renderer, ROOT / "content/recipes.json", instrument, path, *map(str, options)],
                            input=strokes, text=True, capture_output=True)
    if result.returncode:
        raise RuntimeError(result.stderr.strip())
    return float(result.stdout)


def check(renderer, instruments, rate):
    recipes = json.loads((ROOT / "content/recipes.json").read_text())["instruments"]
    jobs = [(name, stroke) for name in instruments for stroke in recipes[name]["strokes"]]

    def run(job):
        name, stroke = job
        with tempfile.TemporaryDirectory() as folder:
            takes = []
            for seed in range(1, TAKES + 1):
                path = Path(folder, f"{seed}.wav")
                render(renderer, name, f"0 {stroke['letter']} 1\n", path, "--seed", seed, "--rate", rate)
                takes.append(measure(*read_wav(path), stroke.get("measured", {}).get("pitch")))
        return {key: float(np.mean([take[key] for take in takes])) for key in takes[0]}

    with ThreadPoolExecutor() as pool:
        results = list(pool.map(run, jobs))

    failed = 0
    print(f"{'sound':38}" + "".join(f"{key + ', ' + UNITS[key]:>25}" for key in LIMITS) + f"{'peak, dBFS':>12}{'LUFS':>8}")
    for (name, stroke), got in zip(jobs, results):
        cells = ""
        for key, limit in LIMITS.items():
            target = stroke.get("measured", {}).get(key)
            if target is None:
                cells += " " * 25
                continue
            off = got[key] / target - 1
            fine = abs(off) <= limit
            failed += not fine
            cells += f"{got[key]:>10.1f} {off * 100:>+6.1f}% {'ok  ' if fine else 'FAIL'}" + "  "
        print(f"{name + ' ' + stroke['letter'] + ', ' + stroke['name']:38}{cells}{got['peak']:>12.1f}{got['loudness']:>8.1f}")
    print("all within the limits" if not failed else f"{failed} outside the limits")
    return 1 if failed else 0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("files", nargs="*", type=Path)
    parser.add_argument("--render", type=Path, help="the perkkari-render program")
    parser.add_argument("--rate", type=int, default=48000)
    parser.add_argument("--instruments", nargs="+", default=PHASE_1)
    options = parser.parse_args()
    for path in options.files:
        print(path, {key: round(value, 1) for key, value in measure(*read_wav(path)).items()})
    if options.render:
        return check(options.render, options.instruments, options.rate)
    return 0


if __name__ == "__main__":
    sys.exit(main())
