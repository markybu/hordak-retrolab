# HORDAK RETROLAB — Project Status

Last updated: 2026-12-07.

## Current phase

**Phase 3a — tape preamp, mechanics and wear: built and tested on Linux x86_64 with GCC 13.3 and Clang 18.1.**
The previous checkpoint is the commit "Phase 2d: digital degradation and codec, 16 parameters, unit tests" (`e542f64`).

## What this repository is

A reconstruction of HORDAK RETROLAB, a VST3 and Standalone audio effect built on JUCE 9.0.5.

The earlier repository (phases 1 to 5, up to increment 8) was lost when its working container was
replaced on 2026-12-04. It had no commits, no remote, and no copy outside that container. This tree
is rebuilt from the master specification and the MODULES and TAPE screenshots the owner supplied. It does not
reproduce the earlier code, so the sound will differ from the earlier plugin. The screenshots are the
reference for names and values.

## Verified

| Check | Result |
|---|---|
| Toolchain | GCC 13.3.0, Clang 18.1.3, CMake 3.28.3, Ninja 1.11.1, Ubuntu 24.04 (x86_64) |
| JUCE | 9.0.5 (tag, commit `d60b7a7`), C++17 |
| Release build, GCC 13.3, Phase 2a | Passes: 54 of 54 steps, 0 errors, 0 warnings |
| Release build, GCC 13.3, Phase 2b | Passes: 17 steps, then 8 after one calibration change. 0 errors, 0 warnings. Incremental build |
| Unit tests, GCC 13.3, Phase 2b | `HordakTests`: 44 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, GCC 13.3, Phase 2c | Passes: 62 steps, then 3 after one test fix. 0 errors, 0 warnings |
| Unit tests, GCC 13.3, Phase 2c | `HordakTests`: 59 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, GCC 13.3, Phase 2d | Passes: 20 steps (incremental), then 3 after the test additions and 3 after one test fix. 0 errors, 0 warnings |
| Unit tests, GCC 13.3, Phase 2d | `HordakTests`: 81 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, Clang 18.1, Phase 2a | Passes: 51 of 51 steps, 0 errors, 0 warnings |
| Release build, Clang 18.1, Phase 2b | Passes: 17 steps, 0 errors, 0 warnings. Incremental build |
| Unit tests, Clang 18.1, Phase 2b | `HordakTests`: 44 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, Clang 18.1, Phase 2c | Passes: 62 steps, 0 errors, 0 warnings |
| Unit tests, Clang 18.1, Phase 2c | `HordakTests`: 59 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, Clang 18.1, Phase 2d | Passes: 20 steps (incremental). 0 errors, 0 warnings |
| Unit tests, Clang 18.1, Phase 2d | `HordakTests`: 81 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, GCC 13.3, Phase 3a | Passes: 24 steps (the first build after the new files). 0 errors, 0 warnings |
| Unit tests, GCC 13.3, Phase 3a | `HordakTests`: 109 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, Clang 18.1, Phase 3a | Passes: 24 steps. 0 errors, 0 warnings |
| Unit tests, Clang 18.1, Phase 3a | `HordakTests`: 109 suites, 0 failures. `ctest`: 1 of 1 passed |
| Standalone run, GCC, Phase 3a | Under Xvfb: still running at 15 s (exit 124), no crash. The tape modules are off by default, so this run covers the pass-through path |
| Tape measurements, Release, Phase 3a | Preamp third harmonic at amplitude 0.2: 0.0033 at 0 dB drive, 0.154 at 24 dB. Hiss 0.0017 RMS at 100 %. Motor rumble 0.0042 RMS at 100 %. Tape Age level at 1 kHz 0.836 |
| Saturation measurements, Release | Third harmonic of a 1 kHz tape stage at amplitude 0.2: 0.0033 at 0 dB drive, 0.243 at 24 dB. Hard Clipping, 15 kHz input, 12 dB drive: the 3 kHz alias is 32 dB lower at 4× than at the base rate. Latency 6 samples |
| VST3 entry points, GCC, Phase 2a | `GetPluginFactory`, `ModuleEntry`, `ModuleExit` exported |
| Standalone libraries | `libasound.so.2`, fontconfig and freetype linked (Phase 1, both builds) |
| Standalone run, GCC, Phase 2b | Under Xvfb: still running at 15 s, no crash. The ALSA message about `/dev/snd/seq` is expected: this machine has no MIDI device |
| Standalone run, GCC, Phase 2c | Under Xvfb: still running at 15 s, no crash. Saturation is off by default, so this run covers the pass-through path |
| Standalone run, GCC, Phase 2d | Under Xvfb: still running at 15 s (exit 124), no crash. Digital and codec are off by default, so this run covers the pass-through path |
| Backups | `Scripts/backup.sh`: zip includes `.git`, `unzip -t` passes, SHA-256 written |

## Not yet verified

- **Noise sound:** the levels were set by measurement (RMS at full amount), not by listening. The
  owner needs to listen to the balance between the types.
- **Saturation sound:** nobody has listened to it. The defaults, and the readings of Amount, Tone,
  Harmonics and Boost, are the author's (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md)).
- **Digital and codec sound:** nobody has listened to them. Their readings, ranges and the Linear option are
  the author's (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md)).
- **Tape preamp, mechanics and wear sound:** nobody has listened to them. Their readings and ranges are the author's
  (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md), Phase 3a notes).
- **Windows 10/11 build:** not built. This environment is Linux only.
- **macOS Intel and Apple Silicon builds:** not built.
- **Steinberg VST3 validator and pluginval:** not run. `pluginval` is not installed here. Planned for Phase 6.
- **Ableton Live 11 and 12 loading:** not tested. Requires those DAWs.
- **Audio processing:** input gain, output gain, the noise generator, the tape preamp, mechanics and wear,
  saturation, digital degradation and the codec. Wow and flutter, tape stop, stereo, space, magnetic loss and the
  filter are not implemented yet.
- **Parameters:** 58 of 107 registered (`inputGain`, `outputGain`, the 12 noise parameters, the 10
  saturation parameters, the 16 digital and codec parameters and the 18 tape preamp, wear and mechanics
  parameters). The rest are listed in [Docs/PARAMETERS.md](Docs/PARAMETERS.md) with proposed
  IDs and ranges. The earlier IDs are not available.

## Owner decisions still open

1. **Project licence:** AGPLv3 or a commercial JUCE licence. See [LICENSES.md](LICENSES.md).
2. **Parameter IDs and ranges:** the values in `Docs/PARAMETERS.md` are proposed. Confirm them, or
   send the earlier architecture document so the earlier IDs can be kept. Sessions saved with the
   earlier version do not restore their values until one of these happens.
3. **Spec or screenshot:** where they differ (Wow & Flutter, Stereo, CODEC, the choice lists), the
   owner chooses. The differences are listed in `Docs/PARAMETERS.md`.
4. **Noise levels and balance:** the continuous types are matched to 0.06 RMS at full amount, and the
   crackle types keep their own level. The owner should listen and say whether the balance is right.
5. **Hum frequency:** the hum is 60 Hz (Brazilian mains). A 50 Hz setting is not added unless the owner asks for one.
6. **Off-site copy:** the owner asked for a push on 2026-12-07, so the code is not lost again. It needs GitHub
   connected to this session and an empty private repository. Not done yet (see NEXT_STEPS.md).
7. **Saturation:** confirm the readings of Amount, Tone, Harmonics and Boost, and the Drive (0 to 24 dB)
   and Bias (bipolar, −100 to 100 %) ranges. Also decide whether 4× oversampling is enough, or whether an
   8× mode (more CPU) is worth it. Aliasing is reduced, not removed.
8. **Digital and codec:** confirm the readings, the ranges and the Linear option after listening. Also decide
   whether the aliasing from the rate reduction stays. The digital module has no anti-alias filter yet, which keeps it.
9. **Tape preamp, mechanics and wear:** confirm the readings, the ranges (Preamp Drive 0 to 24 dB, Output ±24 dB) and
   the defaults after listening. The preamp has no oversampling, so some aliasing remains: decide whether that stays.

## Build on Linux (Ubuntu 24.04, x86_64)

System packages:

```bash
sudo apt-get install -y pkg-config libasound2-dev libfreetype-dev libfontconfig1-dev \
    libx11-dev libxcomposite-dev libxcursor-dev libxext-dev libxinerama-dev libxrandr-dev \
    libxrender-dev libxi-dev libxtst-dev libglu1-mesa-dev mesa-common-dev
```

GCC 13.3, Release:

```bash
cmake -S . -B build/gcc -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build build/gcc --parallel 2
```

Clang 18, Release:

```bash
cmake -S . -B build/clang -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER=clang-18 -DCMAKE_CXX_COMPILER=clang++-18
cmake --build build/clang --parallel 2
```

After installing system packages, run the configure step again (see DEVELOPMENT_LOG.md, 2026-12-05).

## Backups

`Scripts/backup.sh [output_dir]` zips the whole repository, `.git` included, into a `backups` folder
beside the repository. Build output and the JUCE checkout are left out. Every checkpoint is also
sent to the owner as a file, so a copy exists outside the working container.
