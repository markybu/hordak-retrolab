# Development Log

## 2026-12-06 — Phase 2a: signal chain, input and output gain

- Built `ModuleBase` (the module contract), `GainStage`, `SignalChain`, the parameter layout and
  `ParameterCache`, and the `HordakTests` unit tests.
- Review before the first build: `SmoothedValue::setTargetValue` was called every block, which could
  restart the ramp. It is now called only when the target changes. The module ON flag became
  `std::atomic<bool>`, because the audio thread reads it while the message thread writes it.
- Build failure: `reference to 'dsp' is ambiguous`. `JuceHeader.h` has `using namespace juce;`, so a
  bare `dsp` clashes with `juce::dsp`. Fixed by naming the code `hordak::dsp` and `hordak::params`.
  `DONT_SET_USING_JUCE_NAMESPACE` would also have fixed it, but it forces a full JUCE rebuild and
  changes every JUCE include, so it was not used.
- `-Wfloat-equal` on exact float comparisons. The comparisons in `GainStage` and in the tests are
  exact on purpose, so they use `juce::exactlyEqual`, which says so.
- Warning from JUCE itself: `juce_LookAndFeel_V2.cpp:413` triggers GCC 13's `-Wdangling-reference`.
  It is switched off for GCC only, in both targets (`HORDAK_JUCE_GCC_FLAGS` in CMakeLists.txt). Clang
  has no such warning. The flag change rebuilt every JUCE object.
- GCC 13.3 Release: 54 of 54 steps, 0 errors, 0 warnings. `HordakTests`: 27 suites, 0 failures.
  `ctest`: 1 of 1 passed. VST3 exports `GetPluginFactory`, `ModuleEntry` and `ModuleExit`.
  Standalone under Xvfb still running at 12 s, no crash.
- Parameters: the MODULES and TAPE screenshots show 107 parameters including global bypass, the same
  count as the earlier architecture document. Names, types, shown values and phase are in
  `Docs/PARAMETERS.md`. Ranges and IDs are proposed; the earlier IDs are not available.
- The spec and the screenshots differ in several places (Wow & Flutter Rate, Stereo modulation,
  CODEC, the choice lists). They are listed in `Docs/PARAMETERS.md` for the owner to decide. The
  spec-only controls are not registered yet.

## 2026-12-04 — Earlier repository lost; rebuild authorised

- The working container was replaced. The earlier repository (phases 1 to 5, increment 8
  uncommitted) was not in the new container. It had no commits, no remote and no archive.
- The owner has no copy and authorised a rebuild from the master specification and the project
  documents.
- Plan: rebuild in verified, committed increments. Every checkpoint is a zip with `.git`, sent to
  the owner.

## 2026-12-04 — Phase 1: environment and first build

- Environment: Ubuntu 24.04, Linux x86_64, 2 vCPU. GCC 13.3.0, Clang 18.1.3, CMake 3.28.3,
  Ninja 1.11.1.
- JUCE 9.0.5 is fetched by tag through `FetchContent` (shallow). Commit `d60b7a7`.
- Licence check: JUCE is dual-licensed (AGPLv3 or commercial). The VST3 SDK inside JUCE is MIT.
  Recorded in [LICENSES.md](LICENSES.md).
- The first Release build failed on missing X11 extension headers (`X11/extensions/Xrandr.h`,
  then `XInput2.h`). Installed the X11 development packages (`libx11-dev`, `libxrandr-dev`,
  `libxinerama-dev`, `libxcursor-dev`, `libxext-dev`, `libxi-dev`, `libxrender-dev`, `libxtst-dev`).
- `-Wshadow` warning in `PluginEditor.cpp`: the constructor parameter `processor` hid the
  base-class member. Renamed the parameter to `audioProcessor`.

## 2026-12-05 — Standalone link failure: stale pkg-config cache

- Symptom: the Standalone link failed with about 230 undefined `snd_*` references (ALSA). The
  project sources had no warnings.
- Cause: the CMake configure ran at 2026-12-04 20:21:25. `libasound2-dev` was installed at
  20:21:56 (dpkg log). CMake's `FindPkgConfig` caches its results. The cache recorded ALSA as not
  found, and the build did not configure again. JUCE therefore never added `libasound.so` to the
  link.
- Fix: run the configure step again. `juce_audio_devices_LINUX_DEPS_FOUND` became 1, and
  `libasound.so` appeared on the link lines of both targets. The VST3 binary does not end up with
  an ALSA dependency, because nothing in it refers to ALSA (`--as-needed`). The Standalone does.
- Rule: configure again after installing system packages, or delete the build folder.

## 2026-12-05 — Verification: GCC 13.3, Release

- Build log: 0 errors, 0 warnings.
- Standalone: `readelf -d` lists `libasound.so.2`, `libfontconfig.so.1` and `libfreetype.so.6`.
  `ldd` reports no missing libraries.
- VST3 (`HORDAK RETROLAB.so`): exports `GetPluginFactory`, `ModuleEntry` and `ModuleExit`.
- Standalone under Xvfb at 1280×800: still running at 8 s and 12 s, no crash. The test stopped it.
  The only log line is `ALSA lib seq_hw.c ... /dev/snd/seq`, expected on a machine without MIDI.
- Screenshot: the placeholder window, with the title and a centred label on the background colour.
  JUCE's Standalone shows the banner "Audio input is muted to avoid feedback loop" by default
  when the plugin has audio inputs. That is standard JUCE behaviour.

## 2026-12-05 — Verification: Clang 18.1, Release

- Build: 66 of 66 steps, 0 errors, 0 warnings. Compiler `clang++-18` (18.1.3).
- Standalone: `readelf -d` lists `libasound.so.2`, `libfontconfig.so.1`, `libfreetype.so.6` and
  `libatomic.so.1`. `ldd` reports no missing libraries.
- VST3: exports `GetPluginFactory`, `ModuleEntry` and `ModuleExit`. Unlike the GCC build, this
  binary lists `libasound.so.2` as needed, because the linker keeps it. ALSA is installed on
  standard Linux desktops, so this is harmless, but it is a runtime dependency to know about.
- Standalone under Xvfb: still running at 10 s, no crash. Same ALSA message as the GCC build.

## 2026-12-05 — Backups

- `Scripts/backup.sh` is in place. It zips the repository with `.git` (build output and the JUCE
  checkout excluded), tests the archive with `unzip -t`, and writes a SHA-256 file next to it.
- Checkpoint zips go to the owner. The first (uncommitted, before the link fix) was sent on
  2026-12-05. The committed Phase 1 state is the second checkpoint.

## Not verified and not claimed

- Windows and macOS builds: not performed. This environment is Linux only.
- pluginval and the Steinberg VST3 validator: not run. `pluginval` is not installed here. Planned
  for Phase 6.
- Ableton Live 11 and 12: not tested.
- Audio processing: none. Phase 1 is a pass-through by design.
