# Development Log

## 2026-12-06 — Phase 2b: noise generator

- Built `NoiseEngine` (`Source/DSP/NoiseEngine.*`) as a `ModuleBase`, so it has the same ON/OFF
  crossfade and the same bit-exact off state as the other modules.
- Placement: `SignalChain` runs input gain, then the noise if Routing is Pre, then output gain, then the
  noise if Routing is Post. Pre noise is scaled by the output gain; Post noise is not. This is an interim
  placement; the target design puts the noise between the preamp and the tape mechanics (Phase 3).
- Nine types, all generated:
  - Vinyl Crackle: pink noise at 0.2 plus random clicks.
  - Vinyl Surface Noise: pink noise.
  - Cassette Hiss and Analog Tape Hiss: white noise band-limited to 1 to 19 kHz and 0.8 to 12 kHz.
  - VHS Noise: white noise band-limited to 1.5 to 8 kHz, with a slow 0.7 Hz level wobble.
  - Electrical Hum: 60 Hz with its first four harmonics. Both channels hear the same mains.
  - Studio Room Noise: brown noise.
  - Static Noise: white noise whose level jumps between random targets.
  - Dust and Random Transient Crackles: clicks only.
- Behaviour of the other controls:
  - Stereo mixes an independent noise source into the right channel and keeps the power constant.
  - Follow and Ducking read the dry input level before the noise is added (attack 5 ms, release 100 ms,
    full effect at a peak of 0.25).
  - Tone below the middle darkens with a one-pole lowpass (800 Hz at 0 to 20 kHz at 50 %). Above the middle
    it adds high-frequency tilt.
  - High Cut and Low Cut filter the noise only, never the signal.
  - Texture sets the crackle density and the VHS wobble depth. Randomness sets the spread of the crackle
    levels and the static bursts.
- Level calibration. The first Release run measured RMS at 100 % amount from 0.0097 (Dust crackle) to 0.21
  (Static). The crackle types keep their own level, because they are sparse clicks; a higher RMS would make
  them too loud. The seven continuous types were trimmed to 0.06 RMS (`typeTrim` in NoiseEngine.cpp). This
  is a measured match, not a listening test. The owner needs to listen to it.
- Parameters: twelve IDs (`noiseOn` to `noiseRandom`), registered after the 2a group with the screenshot
  defaults. Ranges are proposed. The choice lists follow the spec; routing is "Pre" and "Post". 14 of 107
  are registered now.
- Tests: `Tests/NoiseTests.cpp` (14 checks) and two parameter checks in `Tests/DSPTests.cpp`. The first run
  used a wide level band and logged the RMS of each type. The band was then narrowed and a level-matching
  check was added.

## 2026-12-06 — Verification: Clang 18.1, Phases 2a and 2b

- Phase 2a, Release: 51 of 51 steps, 0 errors, 0 warnings. `HordakTests`: 27 suites, 0 failures. `ctest`:
  1 of 1 passed. This closes the Clang gap recorded for Phase 2a.
- Phase 2b, Release, incremental: 17 steps, 0 errors, 0 warnings. `HordakTests`: 44 suites, 0 failures.
  `ctest`: 1 of 1 passed.
- Phase 2b, GCC 13.3, Release, incremental: 17 steps, then 8 after the calibration change. 0 errors, 0 warnings.
  `HordakTests`: 44 suites, 0 failures.
- Standalone under Xvfb (GCC build, Phase 2b): still running at 15 s, no crash. Noise is off by default, so
  this run covers the pass-through path only. The ALSA message about `/dev/snd/seq` is expected.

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
