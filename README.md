# HORDAK RETROLAB

Lo-fi and tape-coloration multi-effect VST3 plugin, built with JUCE 9.0.5 and CMake.

**Status: Phase 5 (interface, vinyl and usability).** The plugin builds as a VST3 and as a Standalone app, with all 120 parameters registered. The window has three tabs (MODULES, TAPE and VINYL). The vinyl section and the envelope follower are new in this phase, and Magnitude does not scale the vinyl section. Every module runs through the signal chain: input gain, the tape preamp, mechanics and wear, the noise generator, wow and flutter, the stereo module, the saturation, digital degradation and codec modules, the tape stop, the magnetic loss, the space, the tape filter and the master section. Output gain, analog drift and the global stereo width come after them. Dry/Wet, output protection and Bypass come last, and Magnitude scales the module intensities. See [PROJECT_STATUS.md](PROJECT_STATUS.md). The parameter reference is in [Docs/PARAMETERS.md](Docs/PARAMETERS.md). The 107 earlier parameters come from the earlier plugin's screenshots; the 13 added in Phase 5 do not.

This tree was rebuilt from the master specification and the screenshots after the earlier repository was lost (see [DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md)). It does not reproduce that earlier code, so its sound and parameters will differ from the earlier plugin. The MODULES and TAPE screenshots are the reference for names and values.

## Requirements

- CMake 3.22 or newer (tested with 3.28.3)
- C++17 compiler:
  - Linux: GCC 13.3 and Clang 18.1 (both tested).
  - Windows: Visual Studio 2019 or newer (not tested yet)
  - macOS: Xcode, the version JUCE 9 needs (not tested yet)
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

The unit tests are a console app, `HordakTests`. It covers the DSP infrastructure, the noise engine, the saturation module, the digital degradation module, the codec, the tape preamp, mechanics and wear, wow and flutter, the stereo module, the global stereo width, analog drift, the tape stop, the magnetic loss, the space reverb, the tape filter, the master section, output protection, Dry/Wet, Bypass and Magnitude, the parameter wiring, the vinyl engine, the envelope follower, the state and presets, and the tab layout. It builds with the plugin and runs without a window:

```bash
build/gcc/HordakTests_artefacts/Release/HordakTests
```

The exit code is 0 when every test passes. `ctest --test-dir build/gcc` runs the same binary.

## Backups

`Scripts/backup.sh [output_dir]` zips the whole repository, including `.git`, into a `backups` folder beside the repository, then checks the archive and writes a SHA-256 file next to it. Build output and the JUCE checkout are left out.

## Build (Windows, macOS)

Not built or tested yet. Build scripts and CI runners are planned for Phase 7. Do not use Linux output on other platforms.

## Licence

See [LICENSES.md](LICENSES.md). JUCE is dual-licensed (AGPLv3 or a commercial JUCE licence). The project's own licence has not been chosen yet. JUCE 9's terms, checked on 2026-12-12, give a free Starter tier up to USD 20,000 of revenue or funding in 12 months, and plugin sales count towards it. Read LICENSES.md before the plugin is sold.
