#!/usr/bin/env python3
"""Checks content/patterns.txt and content/presets.csv against the rules in PLAN.md.

Usage: python3 tools/lint/check_library.py [content-folder]
Exits with code 1 if anything breaks a rule.
"""
import csv
import sys
from pathlib import Path

WEIGHTS = {
    16: [0, -4, -3, -4, -2, -4, -3, -4, -1, -4, -3, -4, -2, -4, -3, -4],
    12: [0, -3, -3, -2, -3, -3, -1, -3, -3, -2, -3, -3],
}
STROKES = {
    "pulse": "FbHR", "back": "XxFbHR", "hands": "OLSBMhtHfKRg",
    "colour": "XxHLGg", "fill": "FbRXxOLHSBKGg",
}
TAMBS = ["tamb.bright", "tamb.brass", "tamb.dry", "tamb.half", "tamb.headed"]
INSTRUMENTS = {
    "pulse": ["shaker.egg", "shaker.tube", "shaker.maraca", "shaker.cabasa",
              "shaker.caxixi", "shaker.shekere", "shaker.machine"] + TAMBS,
    "back": TAMBS + ["clap.small", "clap.group", "clap.machine", "snap.finger"],
    "hands": ["conga.pair", "conga.machine", "bongo.pair", "cajon.box", "timbale.pair"],
    "colour": ["claves.wood", "claves.machine", "block.pair", "bell.large", "bell.small",
               "bell.machine", "agogo.pair", "guiro.gourd"],
}
FEELS = {"straight", "laidback", "push"}
MAX_SIMPLE_HITS = 8       # per bar, one pattern, tier 1 (12-step pulse patterns excepted)
MAX_SYNC_SIMPLE = 7
MAX_SYNC_FULL = 9
MAX_PRESET_HITS = 20      # per bar, all lanes, tier 1


def read_patterns(path):
    patterns, errors = {}, []
    for number, line in enumerate(Path(path).read_text().splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        fields = line.split()
        if len(fields) != 6:
            errors.append(f"line {number}: expected 6 fields, found {len(fields)}")
            continue
        name, grid, bars, strokes, levels, tiers = fields
        if name in patterns:
            errors.append(f"{name}: defined twice")
        patterns[name] = dict(grid=int(grid), bars=int(bars), strokes=strokes,
                              levels=levels, tiers=tiers)
    return patterns, errors


def hits(p, tier):
    return [i for i, t in enumerate(p["tiers"]) if t != "." and int(t) <= tier]


def syncopation(p, tier):
    """Average per bar of how far each accent sits below the heaviest rest that follows it."""
    weights = WEIGHTS[p["grid"]] * p["bars"]
    size = len(weights)
    accents = {i for i in hits(p, tier) if int(p["levels"][i]) >= 5}
    total = 0
    for start in accents:
        heaviest, i = None, (start + 1) % size
        while i not in accents:
            if weights[i] > weights[start] and (heaviest is None or weights[i] > heaviest):
                heaviest = weights[i]
            i = (i + 1) % size
        if heaviest is not None:
            total += heaviest - weights[start]
    return total / p["bars"]


def check_pattern(name, p):
    errors, lane = [], name.split(".")[0]
    if lane not in STROKES:
        return [f"{name}: unknown lane {lane}"]
    expected = p["grid"] * p["bars"]
    if not len(p["strokes"]) == len(p["levels"]) == len(p["tiers"]) == expected:
        return [f"{name}: every string needs {expected} steps"]
    for i, (s, l, t) in enumerate(zip(p["strokes"], p["levels"], p["tiers"])):
        if len({s == ".", l == ".", t == "."}) != 1:
            errors.append(f"{name}: rests do not line up at step {i}")
        elif s != ".":
            if s not in STROKES[lane]:
                errors.append(f"{name}: illegal stroke {s} at step {i}")
            if l not in "123456789":
                errors.append(f"{name}: illegal level {l} at step {i}")
            if t not in "123":
                errors.append(f"{name}: illegal tier {t} at step {i}")
    if errors or lane == "fill":
        return errors
    simple = len(hits(p, 1)) / p["bars"]
    if simple > MAX_SIMPLE_HITS and not (lane == "pulse" and p["grid"] == 12):
        errors.append(f"{name}: {simple:g} simple hits per bar, limit {MAX_SIMPLE_HITS}")
    for tier, limit in ((1, MAX_SYNC_SIMPLE), (3, MAX_SYNC_FULL)):
        score = syncopation(p, tier)
        if score > limit:
            errors.append(f"{name}: syncopation {score:g} at tier {tier}, limit {limit}")
    return errors


def check_preset(row, patterns):
    name, errors, grids, sixteenths, simple = row["name"], [], set(), 0, 0
    busy = int(row["busy"])
    tier = 1 if busy <= 33 else 2 if busy <= 66 else 3
    if row["feel"] not in FEELS:
        errors.append(f"{name}: unknown feel {row['feel']}")
    if not 50 <= int(row["swing"]) <= 66:
        errors.append(f"{name}: swing outside 50 to 66")
    for lane in INSTRUMENTS:
        if not row[lane]:
            continue
        instrument, pattern = row[lane].split("/")
        if instrument not in INSTRUMENTS[lane]:
            errors.append(f"{name}: {instrument} cannot play in {lane}")
        if pattern not in patterns or not pattern.startswith(lane + "."):
            errors.append(f"{name}: {pattern} is not a {lane} pattern")
            continue
        p = patterns[pattern]
        simple += len(hits(p, 1)) / p["bars"]
        sixteenths += len(hits(p, tier)) / p["bars"] >= 15
        if p["grid"] == 12:
            grids.add(12)
        elif any(i % 4 for i in hits(p, 3)):
            grids.add(16)
    if len(grids) > 1:
        errors.append(f"{name}: 12-step and 16-step patterns clash")
    if sixteenths > 1:
        errors.append(f"{name}: two lanes play continuous sixteenths")
    if simple > MAX_PRESET_HITS:
        errors.append(f"{name}: {simple:g} simple hits per bar, limit {MAX_PRESET_HITS}")
    return errors


def main():
    content = Path(sys.argv[1] if len(sys.argv) > 1 else "content")
    patterns, errors = read_patterns(content / "patterns.txt")
    for name, p in patterns.items():
        errors += check_pattern(name, p)
    presets = list(csv.DictReader(open(content / "presets.csv", encoding="utf-8")))
    names = [row["name"] for row in presets]
    errors += [f"{n}: preset name used twice" for n in sorted({n for n in names if names.count(n) > 1})]
    for row in presets:
        errors += check_preset(row, patterns)
    fills = sum(n.startswith("fill.") for n in patterns)
    print(f"{len(patterns) - fills} patterns, {fills} fills, {len(presets)} presets, {len(errors)} errors")
    print("\n".join(errors))
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
