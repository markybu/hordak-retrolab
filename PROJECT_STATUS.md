# HORDAK RETROLAB — Project Status

Last updated: 2026-12-05.

## Current phase

**Phase 1 — Project foundation: complete on Linux x86_64.** The commit "Phase 1: project foundation"
is the verified checkpoint.

## What this repository is

A reconstruction of HORDAK RETROLAB, a VST3 and Standalone audio effect built on JUCE 9.0.5.

The earlier repository (phases 1 to 5, up to increment 8) was lost when its working container was
replaced on 2026-12-04. It had no commits, no remote, and no copy outside that container. This tree
is rebuilt from the master specification and the project documents the owner kept. It does not
reproduce the earlier code, so the sound will differ from the approved renders. The renders are a
listening reference only.

## Verified

| Check | Result |
|---|---|
| Toolchain | GCC 13.3.0, Clang 18.1.3, CMake 3.28.3, Ninja 1.11.1, Ubuntu 24.04 (x86_64) |
| JUCE | 9.0.5 (tag, commit `d60b7a7`), C++17 |
| Configure | Passes (GCC 13.3 and Clang 18.1 builds) |
| Release build, GCC 13.3 | Passes: 0 errors, 0 warnings |
| Release build, Clang 18.1 | Passes: 66 of 66 steps, 0 errors, 0 warnings |
| VST3 entry points | `GetPluginFactory`, `ModuleEntry`, `ModuleExit` exported (both builds) |
| Standalone libraries | `libasound.so.2`, fontconfig and freetype linked (both builds); `ldd` shows no missing libraries |
| Standalone run | Under Xvfb: GCC build running at 8 s and 12 s, Clang build at 10 s, no crash. Placeholder window shown in a screenshot. The ALSA message about `/dev/snd/seq` is expected: this machine has no MIDI device |
| Backups | `Scripts/backup.sh`: zip includes `.git`, `unzip -t` passes, SHA-256 written |

## Not yet verified

- **Windows 10/11 build:** not built. This environment is Linux only.
- **macOS Intel and Apple Silicon builds:** not built.
- **Steinberg VST3 validator and pluginval:** not run. `pluginval` is not installed here. Planned for Phase 6.
- **Ableton Live 11 and 12 loading:** not tested. Requires those DAWs.
- **Audio processing:** none yet. The plugin passes audio through unchanged.
- **Parameter list:** not restored. See [NEXT_STEPS.md](NEXT_STEPS.md).

## Owner decisions still open

1. **Project licence:** AGPLv3 or a commercial JUCE licence. See [LICENSES.md](LICENSES.md).
2. **Off-site copy (optional):** a private, empty GitHub repository. Not set up.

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
