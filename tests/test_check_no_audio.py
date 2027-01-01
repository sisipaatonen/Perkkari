"""The no-recordings check has to find audio, and has to leave everything else alone."""
import io
import subprocess
import sys
import tempfile
import unittest
import wave
from pathlib import Path

CHECK = Path(__file__).resolve().parent.parent / "tools/lint/check_no_audio.py"


def wav():
    data = io.BytesIO()
    with wave.open(data, "wb") as file:
        file.setnchannels(1)
        file.setsampwidth(2)
        file.setframerate(48000)
        file.writeframes(bytes(960))
    return data.getvalue()


class CheckNoAudio(unittest.TestCase):
    def check(self, name, content):
        with tempfile.TemporaryDirectory() as folder:
            file = Path(folder, "Perkkari.component/Contents", name)
            file.parent.mkdir(parents=True)
            file.write_bytes(content)
            return subprocess.run([sys.executable, CHECK, folder], capture_output=True).returncode

    def test_audio_file(self):
        self.assertEqual(self.check("conga.aif", b""), 1)

    def test_audio_inside_the_program(self):
        self.assertEqual(self.check("Perkkari", bytes(5000) + wav() + bytes(5000)), 1)

    def test_audio_under_another_name(self):
        self.assertEqual(self.check("conga.bin", b"fLaC\x00\x00\x00\x22" + bytes(200)), 1)

    def test_program_that_can_read_audio(self):
        self.assertEqual(self.check("Perkkari", b"\x00RIFF\x00WAVE\x00fmt \x00FORM\x00AIFF\x00OggS\x00"), 0)

    def test_missing_plugin(self):
        self.assertEqual(subprocess.run([sys.executable, CHECK, "/nowhere"], capture_output=True).returncode, 1)


if __name__ == "__main__":
    unittest.main()
