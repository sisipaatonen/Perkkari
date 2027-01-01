#!/usr/bin/env python3
"""Fails when a finished plugin contains an audio recording.

Looks at every file of a built plugin for audio file names and for the headers
of common audio formats, also inside the program itself, where embedded
resources end up.

Usage: python3 tools/lint/check_no_audio.py <plugin bundle or file>...
"""
import re
import sys
from pathlib import Path

SUFFIXES = {".wav", ".wave", ".aif", ".aiff", ".aifc", ".caf", ".flac", ".ogg", ".opus",
            ".mp3", ".m4a", ".aac", ".w64", ".rf64", ".sf2", ".sfz", ".exs", ".rx2"}
HEADERS = re.compile(
    rb"(?P<WAV>(?:RIFF|RF64)....WAVE(?:fmt |JUNK|bext|ds64))"
    rb"|(?P<AIFF>FORM....AIF[FC](?:COMM|FVER))"
    rb"|(?P<CAF>caff\x00\x01\x00\x00desc)"
    rb"|(?P<FLAC>fLaC[\x00\x80]\x00\x00\x22)"
    rb"|(?P<Ogg>OggS\x00\x02.{20,24}(?:\x01vorbis|OpusHead))"
    rb"|(?P<MP3>ID3[\x02-\x04]\x00[\x00-\xe0][\x00-\x7f]{4}T[A-Z0-9]{2,3}\x00)"
    rb"|(?P<MP4>ftypM4A )", re.DOTALL)


def find_audio(path):
    files = [path] if path.is_file() else sorted(p for p in path.rglob("*") if p.is_file())
    if not files:
        return [f"{path}: nothing to check"]
    found = []
    for file in files:
        if file.suffix.lower() in SUFFIXES:
            found.append(f"{file}: audio file")
        else:
            found += [f"{file}: {match.lastgroup} data at byte {match.start()}"
                      for match in HEADERS.finditer(file.read_bytes())]
    return found


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    found = [line for name in sys.argv[1:] for line in find_audio(Path(name))]
    for line in found:
        print(f"error: {line}. Perkkari ships without recordings.", file=sys.stderr)
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
