# Perkkari

Percussion plugin for Logic Pro. Audio Unit instrument, macOS 13 or later, Apple silicon. It
follows the song, plays simple pop parts by itself and synthesizes every sound.

![Perkkari](docs/ui-mockup.png)

The picture is the plan for the window. The plugin makes no sound yet: Phase 1 of [PLAN.md](PLAN.md)
builds the first three sounds, congas, egg shaker and tambourine, for a listening test.

## Install

Every push builds and checks an installer on a GitHub Mac.

1. On GitHub, open *Actions*, the latest green *Build Perkkari* run, and download *installer*.
2. Unzip it and run the `.pkg`. macOS blocks it the first time: *System Settings → Privacy &
   Security → Open Anyway*.
3. Restart Logic. Choose *AU Instruments → Perkkari → Perkkari* in an instrument slot.

Remove: `sudo rm -r /Library/Audio/Plug-Ins/Components/Perkkari.component`

## Build

Needs Xcode Command Line Tools, CMake and Python 3 with NumPy (`python3 -m pip install numpy`).

```bash
git clone --recurse-submodules https://github.com/sisipaatonen/Perkkari.git && cd Perkkari
make build      # builds the plugin and installs it for your user
make test       # unit tests and the library checker
make listen     # renders the sounds and builds the listening page
make validate   # auval, a multi-output check and pluginval
make pkg        # builds the installer into dist/
```

On Linux, `make build` and `make test` cover the code that does not need a Mac.

Built with [JUCE](https://github.com/juce-framework/JUCE). Perkkari is free software under the
[GNU AGPLv3](LICENSE). Licences of the parts it uses: [THIRD_PARTY.md](THIRD_PARTY.md).
