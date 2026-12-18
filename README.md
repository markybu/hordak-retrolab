# HORDAK RETROLAB

Lo-fi and tape-coloration multi-effect VST3 plugin, built with JUCE 9.0.5 and CMake.

**Status: Phase 7, part 2 (factory presets, the VINYL machine, and fixes from the owner's Windows test).** The plugin builds as a VST3 and as a Standalone app, with all 140 parameters registered. The Phase 6 checks (pluginval and the Steinberg VST3 validator) pass on Linux. The window has three tabs (MODULES, TAPE and VINYL). The six lower units of VINYL are a tape deck and a turntable that move with the RECORD and TAPE STOP switches; it is a picture only. The vinyl section and the envelope follower are new in this phase. Magnitude scales the vinyl section's Mech Noise, Elec Noise, Wear, Dust, Scratch, Warp and Stereo amounts. Every module runs through the signal chain: input gain, the tape preamp, mechanics and wear, the noise generator, wow and flutter, the stereo module, the saturation, digital degradation and codec modules, the tape stop, the magnetic loss, the tape delay, the space, the tape filter, the tape compressor and the master section. Output gain, analog drift and the global stereo width come after them. Dry/Wet, output protection and Bypass come last, and Magnitude scales the module intensities. See [PROJECT_STATUS.md](PROJECT_STATUS.md). The parameter reference is in [Docs/PARAMETERS.md](Docs/PARAMETERS.md). The 107 earlier parameters come from the earlier plugin's screenshots; the 33 added since (the delay, the vinyl section, the envelope follower and the compressor) do not. The top bar has a factory preset browser with eighteen starting points, in five groups: Master, Instruments, Analog tape, Lo-fi and Delay.

This tree was rebuilt from the master specification and the screenshots after the earlier repository was lost (see [DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md)). It does not reproduce that earlier code, so its sound and parameters will differ from the earlier plugin. The MODULES and TAPE screenshots are the reference for names and values.

## Requirements

- CMake 3.22 or newer (tested with 3.28.3)
- C++17 compiler:
  - Linux: GCC 13.3 and Clang 18.1 (both tested).
  - Windows: Visual Studio 2022, x64 (built on GitHub Actions; not run on a Windows machine yet)
  - macOS: Xcode 16.4 on macOS 15, universal (built on GitHub Actions; not run on a Mac yet)
- Linux packages (Ubuntu 24.04):

```bash
sudo apt-get install -y pkg-config libasound2-dev libfreetype-dev libfontconfig1-dev \
    libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev \
    libxrender-dev libxi-dev libxtst-dev libglu1-mesa-dev mesa-common-dev
```

## Get JUCE

Either clone JUCE 9.0.5 into `ThirdParty/JUCE`:

```bash
git clone --depth 1 --branch 9.0.5 https://github.com/juce-framework/JUCE.git ThirdParty/JUCE
```

or leave the folder out. CMake then fetches the same tag during configuration.
To use a checkout somewhere else, pass `-DHORDAK_JUCE_DIR=/path/to/JUCE`.

## Build (Linux)

GCC:

```bash
cmake -S . -B build/gcc -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build build/gcc --parallel 2
```

Clang 18:

```bash
cmake -S . -B build/clang -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER=clang-18 -DCMAKE_CXX_COMPILER=clang++-18
cmake --build build/clang --parallel 2
```

A full build on a 2-core machine takes a long time. Run it in the background or with a long timeout.

**Run the configure step again after installing system packages.** CMake caches its pkg-config results. A configure that ran before `libasound2-dev` was installed leaves ALSA out of the Standalone link. Re-running `cmake -S . -B build/gcc ...` fixes it, or delete the build folder. Details are in [DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md).

Outputs (GCC build):

- `build/gcc/HordakRetroLab_artefacts/Release/VST3/HORDAK RETROLAB.vst3`
- `build/gcc/HordakRetroLab_artefacts/Release/Standalone/HORDAK RETROLAB`

## Tests

The unit tests are a console app, `HordakTests`. It covers the DSP infrastructure, the noise engine, the saturation module, the digital degradation module, the codec, the tape preamp, mechanics and wear, wow and flutter, the stereo module, the global stereo width, analog drift, the tape stop, the magnetic loss, the space reverb, the tape filter, the master section, output protection, Dry/Wet, Bypass and Magnitude, the parameter wiring, the vinyl engine, the envelope follower, the state and presets, the MIDI learn, the A and B snapshots and their morph, the tab layout and the VINYL machine's motion. It builds with the plugin and runs without a window:

```bash
build/gcc/HordakTests_artefacts/Release/HordakTests
```

The exit code is 0 when every test passes. `ctest --test-dir build/gcc` runs the same binary.

## Backups

`Scripts/backup.sh [output_dir]` zips the whole repository, including `.git`, into a `backups` folder beside the repository, then checks the archive and writes a SHA-256 file next to it. Build output and the JUCE checkout are left out.

## Build (Windows, macOS)

`.github/workflows/build.yml` builds the plugin on GitHub's runners. Windows (Visual Studio 2022, x64) builds on every push to `main` that changes code. macOS (universal, Xcode 16.4) builds only when started by hand: on the Actions tab, choose "Build Windows and macOS" and press "Run workflow". Each run also runs the unit tests and keeps the plugin as a download, `HORDAK-RETROLAB-windows` or `HORDAK-RETROLAB-macos`, on the run's page under Artifacts.

To build on Windows on your own machine:

```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

The plugin is then in `build\HordakRetroLab_artefacts\Release\VST3`. Not checked yet: the plugin in a DAW on Windows or macOS.

## Licence

HORDAK RETROLAB is licensed under the GNU Affero General Public License, version 3 (AGPL-3.0). The full text is in [LICENSE](LICENSE). Copyright (C) 2026 Hordak Records.

JUCE is used under its AGPLv3 option, so the source of any build must stay available under AGPL-3.0 to the people who receive it. See [LICENSES.md](LICENSES.md) for the dependencies and the JUCE 9 terms (checked on 2026-12-12). A closed-source or sold version would likely need the commercial JUCE licence, so read those terms first.
