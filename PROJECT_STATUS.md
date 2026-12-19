# HORDAK RETROLAB — Project Status

Last updated: 2026-12-18.

## Current phase

**Phase 7 — Windows and macOS builds: started.** The plugin builds on GitHub's runners for Windows (Visual Studio 2022, x64) and for macOS (universal, Xcode 16.4), and the unit tests pass on both. Both builds make the icon files. On 2026-12-18 a manual run of both builds on commit `3352a13` passed, and pluginval has now passed in CI on both platforms. The Phase 6 checks (pluginval and the Steinberg VST3 validator) pass on Linux with GCC 13.3 and Clang 18.1, and the validator's one finding, the program name, is fixed. DAW loading in Ableton Live 11 and 12 is not done: the plugin has not been opened in a DAW yet. Part 2 answers the owner's first test on Windows: the flutter knob's ring no longer blinks, the digital and codec defaults are changed so that they are heard (Crush 100 %, Bandwidth 60 %), and a factory preset browser with eight presets is in the top bar. The modules are now literal 1U rack units: each page is a rack of eight units, each 1.75 inch high over the rack's width, with the meters at the sides, the global controls as a fixed unit at the bottom, and blank panels for the units a page leaves empty. The six lower units of VINYL are now one machine: a tape deck with its reels and a tape counter, and a turntable whose platter, tonearm and speed follow the RECORD and TAPE STOP switches. It is a picture only; the sound is unchanged. Part 3 answers the owner's test in Ableton Live 12 (notes of 2026-12-16): the module switches are lit push-buttons in the style of studio outboard gear; Spin Down and TAPE STOP both stop and restart the platter and the reels; a tape delay, the DELAY module with its 60s, 70s and Dub voices and tempo sync, sits after the magnetic loss; and the preset browser lists seventeen presets, Clean / Default among them. The delay and the presets are new sound, and nobody has listened to them yet. Part 4 adds the tape compressor (the COMPRESSOR module after DELAY, phase 4e), a VU meter on each MODULES unit, and the preset Cola de fita, so the browser lists eighteen presets; it is committed as `c5c1fde` and passed CI on Windows. Part 5 is the owner's correction to it: the valve is an exposed glass valve beside the VU meter, on the three tube modules only (SATURATION, PREAMP and COMPRESSOR), and the ON switches look like hardware. Nobody has listened to the compressor, or seen the valves and meters in a DAW. Part 6 moves the MIDI learn and the A and B snapshots out of the processor into their own classes, with 20 unit tests. It changes no sound and no look, and it closes the processor-logic item of Phase 6.

The interface is Phase 5: all 141 parameters are registered (the ten of the tape delay, phase 4d, and the ten of the tape compressor, phase 4e, among them), the window has three tabs (MODULES, TAPE, VINYL), a top bar, the IN and OUT meters, a global bar and a footer, with tooltips, zoom, the pulsing rings, MIDI learn, the A and B snapshots with a morph, and the envelope follower.

The tape compressor, the VU meters and the valves (2026-12-17) are in `c5c1fde`, and the owner's correction to them (the valve beside the VU meter, and the hardware-style switches) is in the checkpoint after it. The checkpoints before that are `f1d0bd9` (the lit switches, and the machine following both stop switches) and the tape delay and presets checkpoint of 2026-12-16, whose verification record is in DEVELOPMENT_LOG.md. Before them, `ed572f3` makes the installer's test exit 0 when it finishes; its CI run passed. `a00c645` is the one before it: it adds automatic updates to the Windows installer, `Installer/HordakUpdate.ps1`, which two scheduled tasks run (see DEVELOPMENT_LOG.md, 2026-12-15). Before those, `96a1f4e` adds the installer, `c9e2f36` records that pluginval passed in CI, `1a7601d` fixes the pluginval step (its first run, `49448198104`, failed on how the exit code was read), and `78a85aa` adds that step. Before those, `23c6012` makes the VINYL page's six lower units a machine, with its verification record in `8df0714`. `32501ba` makes the modules literal 1U units, `fb21b58` gives the module cards and the global bar the rack faceplates, `0eeaa86` lets the unit tests build the preset browser, and `7a9a818` holds the fixes from the owner's Windows test and the factory presets. Nothing on the pages changes.

Phase 5 is one commit, not the five checkpoints the brief planned. The changes depend on each other: the tabs need the vinyl panel, the panels need the new parameters, and the tests need both. Each intermediate state would fail to compile. The backup zip is the rollback point.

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
| Release build, GCC 13.3, Phase 3b | First build: 23 steps, with 1 warning: `-Wshadow`, a local named `playHead` in `PluginProcessor.cpp` shadowed a member. Fixed by renaming it `hostPlayHead`. Rebuild: 5 steps, 0 errors, 0 warnings |
| Unit tests, GCC 13.3, Phase 3b | `HordakTests`: 126 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, Clang 18.1, Phase 3b | Passes: 23 steps. 0 errors, 0 warnings |
| Unit tests, Clang 18.1, Phase 3b | `HordakTests`: 126 suites, 0 failures. `ctest`: 1 of 1 passed |
| Standalone run, GCC, Phase 3b | Under Xvfb: still running when the timeout ended (exit 124), no crash. The ALSA message about `/dev/snd/seq` is expected (no MIDI device). The modules are off by default, so this run covers the pass-through path |
| Release build, GCC 13.3, Phase 3c | First build: 19 steps, 0 errors, 0 warnings. After the regression check, the rebuild with the fix restored: 7 steps, 0 errors, 0 warnings |
| Unit tests, GCC 13.3, Phase 3c | `HordakTests`: 141 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, Clang 18.1, Phase 3c | Passes: 19 steps. 0 errors, 0 warnings |
| Unit tests, Clang 18.1, Phase 3c | `HordakTests`: 141 suites, 0 failures. `ctest`: 1 of 1 passed |
| Regression check, Phase 3c | With the old relocation rule the restart test fails ("the read point was moved back while the restart was audible"). With the fix it passes |
| Standalone run, GCC, Phase 3c | Under Xvfb: still running at 15 s (exit 124), no crash. The ALSA message about `/dev/snd/seq` is expected. The tape stop is off by default, so this run covers the pass-through path |
| Release build, GCC 13.3, Phase 4a | First build: 52 steps, 0 errors, 0 warnings. Later incremental builds: 0 warnings |
| Unit tests, GCC 13.3, Phase 4a | `HordakTests`: 168 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, Clang 18.1, Phase 4a | First build: 52 steps, 0 warnings. Later incremental builds: 0 warnings |
| Unit tests, Clang 18.1, Phase 4a | `HordakTests`: 168 suites, 0 failures. `ctest`: 1 of 1 passed |
| Mutation check, Phase 4a | With the two switch-on resets removed, the two switch-on tests fail. With them restored, they pass |
| Standalone run, GCC, Phase 4a | Under Xvfb: still running at 15 s (exit 124), no crash. The ALSA message about `/dev/snd/seq` is expected. The magnetic loss and the filter are off by default |
| Release build, GCC 13.3, Phase 4b | First build: 19 steps, with 1 warning: `-Wfloat-equal` in a test helper. Fixed. Later builds: 0 warnings. Full build of all targets at the checkpoint: 0 errors, 0 warnings |
| Unit tests, GCC 13.3, Phase 4b | `HordakTests`: 184 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, Clang 18.1, Phase 4b | Full build of all targets: 10 steps, 0 errors, 0 warnings |
| Unit tests, Clang 18.1, Phase 4b | `HordakTests`: 184 suites, 0 failures. `ctest`: 1 of 1 passed |
| Sanitizers, GCC 13.3, Phase 4b | AddressSanitizer and UBSan on all 29 DSP, parameter and test translation units: 184 suites, 0 failures, no sanitizer report. A narrower run had found a read one sample past the end of a delay line (fixed) |
| Mutation check, Phase 4b | With the switch-on reset removed, "the reverb rang with audio from before the switch-off" fails. With it restored, all pass |
| Standalone run, GCC, Phase 4b | Under Xvfb: still running at 15 s (exit 124), no crash. The ALSA message about `/dev/snd/seq` is expected. The space is off by default, so this run covers the pass-through path; the reverb is covered by the unit tests and the sanitizer run |
| Release build, GCC 13.3, Phase 4c | Full build of all targets: 22 steps, 0 errors, 0 warnings |
| Unit tests, GCC 13.3, Phase 4c | `HordakTests`: 207 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, Clang 18.1, Phase 4c | Full build of all targets: 22 steps, 0 errors, 0 warnings |
| Unit tests, Clang 18.1, Phase 4c | `HordakTests`: 207 suites, 0 failures. `ctest`: 1 of 1 passed |
| Sanitizers, GCC 13.3, Phase 4c | AddressSanitizer and UBSan on all 33 DSP, parameter and test translation units, linked into the test binary: 207 suites, 0 failures, no sanitizer report, exit 0 |
| Standalone run, GCC, Phase 4c | Under Xvfb: still running at 15 s (exit 124), no crash. The ALSA message about `/dev/snd/seq` is expected. Output protection is on by default, so this run covers it. The other master controls are at their neutral values |
| Release build, GCC 13.3, Phase 5 | Full build of all targets after the last change: 14 steps, 0 errors, 0 warnings |
| Unit tests, GCC 13.3, Phase 5 | `HordakTests`: 227 suites, 0 failures, exit 0. Includes the six tests the brief asks for: TestVinylEngine_SpinDown, TestVinylEngine_Warp, TestVinylEngine_Crackles, TestAPVTS_VinylParams, TestAPVTS_PresetCompatibility and TestTabbedComponent_Switch. `ctest`: 1 of 1 passed |
| Standalone run, GCC, Phase 5 | Final binary, `xvfb-run -a timeout 15`: still running at 15 s (exit 124), no crash. The ALSA message about `/dev/snd/seq` is expected. Window captured after the last layout change (MODULES page): top bar, tabs, cards, meters, global bar and footer in place |
| Release build, Clang 18.1, Phase 5 | Full build of all targets after the last change: 14 steps, 0 errors, 0 warnings. The first Clang build reported two warnings, an unused private field in `ModuleCard`, which was removed |
| Unit tests, Clang 18.1, Phase 5 | `HordakTests`: 227 suites, 0 failures, exit 0. `ctest`: 1 of 1 passed |
| Logo, Phase 5 follow-up | `Resources/hordak_records_logo.png` is byte-identical to the file the owner sent (SHA-256 `d44bbf44…90eb`). It is compiled in with `juce_add_binary_data` and drawn in the top bar, which the window capture shows |
| Release build, GCC 13.3, logo follow-up | Full build of all targets after the change: 104 steps, 0 errors, 0 warnings. `HordakTests`: 227 suites, 0 failures. `ctest`: 1 of 1 passed |
| Release build, Clang 18.1, logo follow-up | Full build of all targets after the change: 104 steps, 0 errors, 0 warnings. `HordakTests`: 227 suites, 0 failures. `ctest`: 1 of 1 passed |
| Standalone run, GCC, logo follow-up | Final binary, `xvfb-run -a timeout 15`: still running at 15 s (exit 124), no crash |
| Icons, build | `Resources/hordak_records_icon_1024.png` (ICON_BIG) and `hordak_records_icon_256.png` (ICON_SMALL): the logo scaled, transparent background kept. Release build, GCC 13.3 and Clang 18.1: 44 steps each, 0 errors, 0 warnings. `HordakTests`: 227 suites, 0 failures on both. `ctest`: 1 of 1 passed on both |
| Icons, Standalone run | GCC and Clang Standalone, `xvfb-run -a timeout 15`: still running at 15 s (exit 124), no crash, only the ALSA message |
| Backups | `Scripts/backup.sh`: zip includes `.git`, `unzip -t` passes, SHA-256 written |
| Release build, GCC 13.3, Phase 6 | After the `getProgramName` change: 9 steps, then 1 step at the checkpoint. 0 errors, 0 warnings. Incremental, since only one header changed |
| Release build, Clang 18.1, Phase 6 | After the change: 9 steps. 0 errors, 0 warnings. Incremental |
| Unit tests, GCC 13.3 and Clang 18.1, Phase 6 | `HordakTests`: 227 suites, 0 failures on both. `ctest`: 1 of 1 passed on both |
| Standalone run, GCC and Clang, Phase 6 | `xvfb-run -a timeout 15`: still running at 15 s (exit 124) on both, no crash. Only the ALSA message |
| Steinberg VST3 validator, Phase 6 | Self-test: 51 tests, 0 failed. On the plugin, default run: 46 passed and 1 failed before the fix (`Programlist 000->Program 000: has no name!!!`), then 47 passed, 0 failed after it. Extensive run (`-e`): 537 passed, 0 failed |
| pluginval 2.0.0, strictness 5, Phase 6 | 21 of 21 passed, 0 failed, 0 errors, GUI tests included, under Xvfb. Built from source against JUCE 9.0.4 (see DEVELOPMENT_LOG.md). Skipped: "vst3 validator", because this build leaves out the embedded validator |
| pluginval 2.0.0, strictness 10, Phase 6 | 31 of 31 passed, 0 failed, 0 errors. Skipped: "vst3 validator" (as above), and "Process called with a larger than prepared block size", which pluginval skips for VST3 by design |
| GitHub Actions, Windows (Visual Studio 2022, x64), Phase 7 | Release build passes with 0 compiler warnings and 0 errors, in runs `49008500594` (commit `192055f`) and `49010396205` (commit `65b4af9`). `ctest`: 1 of 1 passed on both. About 17 minutes (run `49008500594`) |
| GitHub Actions, macOS (universal, Xcode 16.4), Phase 7 | Release build passes for `arm64` and `x86_64`, with 0 warnings and 0 errors, in run `49008500594` (commit `192055f`). `ctest`: 1 of 1 passed. About 3 minutes. The first macOS run (`49007136959`) failed on a `size_t` call in the tests, fixed in `192055f` |
| GitHub Actions, Windows (Visual Studio 2022, x64), Phase 7 part 2 | Release build passes with 0 compiler warnings and 0 errors in run `49134506900` (commit `0eeaa86`). `ctest`: 1 of 1 passed. About 17 minutes. The macOS job was skipped on this push, because it runs only when started by hand. The artifact `HORDAK-RETROLAB-windows` (9.6 MB) was not downloaded here: the proxy blocks the file host |
| Icon files, Phase 7 | Windows: the file listing in run `49010396205` shows `Plugin.ico` (64,458 bytes) and `desktop.ini` in the VST3 bundle. macOS: `AppIcon.icns` is copied into the VST3 bundle and the Standalone app (run `49008500594`) |
| Local checkpoint, Phase 7 | GCC 13.3 and Clang 18.1 on Linux: builds up to date with no errors. HordakTests 227 suites, 0 failures on both. `ctest` 1 of 1 on both. Standalone app runs under Xvfb on both (still running after 15 seconds) |
| Local checkpoint, Phase 7 part 2 | GCC 13.3 and Clang 18.1, Release: every target builds with 0 errors and 0 warnings. `HordakTests` 234 suites, 0 failures on both. `ctest` 1 of 1 on both. Standalone app runs under Xvfb on both (still running at 15 seconds, exit 124). The top bar, with the preset browser, was checked in a screenshot |
| pluginval, Phase 7 part 2 | pluginval 2.0.0 at strictness 5 on the GCC build: 21 test cases, 0 failures, GUI tests included (the same count as in Phase 6) |
| Local checkpoint, Phase 7 part 2, browser tests | GCC 13.3 and Clang 18.1, Release: 11 steps each, 0 errors, 0 warnings. `HordakTests` 235 suites, 0 failures on both, the browser's test among them. `ctest` 1 of 1 on both. Standalone app runs under Xvfb on both (still running at 15 seconds, exit 124) |
| Sanitizers, Phase 7 part 2, final code | AddressSanitizer and UBSan (`-fsanitize=address,undefined`, no recovery) on all 50 project translation units of `HordakTests`, linked into the test binary: 235 suites, 0 failures, no sanitizer report, exit 0. LeakSanitizer used the suppression file for libfontconfig and libexpat (JUCE's font list), as in the earlier run |
| Local checkpoint, rack faceplates | GCC 13.3 and Clang 18.1, Release: 0 errors, 0 warnings. `HordakTests` 235 suites, 0 failures on both. `ctest` 1 of 1 on both. Standalone app runs under Xvfb on both (still running at 15 seconds, exit 124). The MODULES and TAPE pages were checked in screenshots under Xvfb, at 100 % zoom |
| Local checkpoint, literal 1U | GCC 13.3 and Clang 18.1, Release, all targets: 0 errors, 0 warnings. `HordakTests` 237 suites, 0 failures on both. `ctest` 1 of 1 on both. Standalone app under Xvfb on both (still running at 15 seconds, exit 124). MODULES, TAPE and VINYL checked in screenshots at 100 % zoom, on a 1400 × 1150 virtual screen |
| Artifacts, Phase 7 | `HORDAK-RETROLAB-windows` (9.6 MB) and `HORDAK-RETROLAB-macos` (22.7 MB), kept 30 days, on the run page. Not downloaded here: this session's proxy blocks the file host |
| Local checkpoint, VINYL machine | GCC 13.3 and Clang 18.1, Release, all targets: 0 errors, 0 warnings. `HordakTests` 241 suites, 0 failures on both. `ctest` 1 of 1 on both. Standalone app under Xvfb on both (exit 124 at 15 seconds). VINYL checked in screenshots at 100 % zoom, at rest and with Spin Down on |
| Sanitizers, VINYL machine | AddressSanitizer and UBSan on all 52 project translation units of `HordakTests`, `MachinePanel.cpp` among them, linked into the test binary: 241 suites, 0 failures, exit 0, with `lsan_p7b.supp` (the libfontconfig leak, as before). The plugin-only files are not covered |
| pluginval 2.0.0, strictness 5, VINYL machine | 21 of 21 test cases completed, SUCCESS. GUI tests included, under Xvfb, on the GCC VST3 build |
| pluginval 2.0.0, strictness 10, VINYL machine | 31 of 31 completed, exit 0. Two tests skipped, as in Phase 6 |
| pluginval v2.0.0-beta3, strictness 10, Windows CI (commit `1a7601d`, run 49450285101) | SUCCESS, GUI tests included, on the VST3 the CI builds. 32 test groups completed, 1 skipped (the plugin-format test, as on Linux), 0 failed. The VST3 validator test ran here and exited 0; on Linux it was skipped |
| Windows CI, commit `1a7601d` | Run 49450285101: success. 0 `warning C` and 0 `error C` in the log. `ctest` 1 of 1 passed |
| Windows installer, commit `96a1f4e` | Run 49452330658: success. The installer built, and the silent install, the file and Installed apps checks, and the silent uninstall all passed |
| Local checkpoint, updater | GCC 13.3 and Clang 18.1: `ninja` had no work to do (the C++ is unchanged since the last full build, which had 0 warnings and 0 errors). `ctest` 1 of 1 on both. Standalone under Xvfb on both (exit 124). The workflow file parses as YAML, and the updater script has no non-ASCII bytes and balanced brackets (`pwsh` is not installed here, so the script is not run) |
| Windows CI with the updater, commit `ed572f3`, run 49506258359 | Success. 0 `warning C` and 0 `error C` in the log. `ctest` 1 of 1 passed. pluginval passed. The installer built as `HORDAK-RETROLAB-0.2.0.15-setup.exe`. Silent install: the files, the shortcuts and the Installed apps entry are in place, and both scheduled tasks exist. Self-test: 11 of 11 checks, `failures: 0`, including a dry run on this run's artifact (unpacked, 8,721,453 bytes, not installed). Silent uninstall: everything is gone, both tasks included |
| Windows CI, licence commit `f6d4e2b`, run 49623962240 | Success. 0 `warning C` and 0 `error C` in the log. The installer built as `HORDAK-RETROLAB-0.2.0.16-setup.exe`, and the silent install found `LICENSE.txt` in the install folder. GitHub reads the repository as `AGPL-3.0` |
| Windows CI, macOS pluginval commit `8faf482`, run 49731971292 | Success. 0 `warning C` and 0 `error C` in the log. pluginval passed on the Windows VST3. The installer built as `HORDAK-RETROLAB-0.2.0.20-setup.exe`, and the silent install and uninstall passed with `LICENSE.txt` in the install folder |
| macOS job, runs `49628861099` and `49731971292` (commit `8faf482`) | Not run: GitHub assigned no macOS runner. Both runs were cancelled about 15 minutes after they started, with the note "The job was not acquired by Runner of type hosted even after multiple attempts". No macOS step ran, so the macOS build and its pluginval step are not verified at `8faf482`. The last macOS result is run `49008500594` (2026-12-12, success) |
| Local checkpoint, tape delay and presets | GCC 13.3 and Clang 18.1, Release, all targets: 0 errors, 0 warnings. `HordakTests` 248 suites, 0 failures on both. `ctest` 1 of 1 on both. Standalone app under Xvfb on both (still running at 15 seconds, exit 124). MODULES checked in a screenshot, with the DELAY unit in its rack unit |
| Windows CI, tape delay and presets (`f378060`) | Run `49923321457`: success. 0 compiler warnings and 0 errors in the Windows log. ctest, the installer, the silent install and uninstall, and the updater self-test passed. The macOS job does not run on a push |
| Checkpoint `c5c1fde`, tape compressor, VU meters and valves | GCC 13.3 and Clang 18.1, Release: both build with 0 warnings. `HordakTests` 267 suites, 0 failures. Standalone app under Xvfb: still running at 15 seconds (exit 124). CI, run `49973511574`: Windows success, 0 `warning C`, 0 `error C`, `ctest` 1 of 1, pluginval passed |
| Checkpoint after `c5c1fde`, valves beside the VU meters and hardware switches | GCC 13.3 and Clang 18.1, Release, all targets: 0 errors, 0 warnings. `HordakTests` 267 suites, 0 failures on both. `ctest` 1 of 1 on both. Standalone app under Xvfb on both (exit 124). Its Windows CI run is recorded in the next checkpoint |
| Local checkpoint, MIDI learn and snapshots in their own classes (Phase 6) | GCC 13.3 and Clang 18.1, Release, all targets: 0 errors, 0 warnings. `HordakTests` 287 suites, 0 failures on both. `ctest` 1 of 1 on both. Standalone app under Xvfb on both (still running at 15 seconds, exit 124). Mutation check: with one rule broken in each class, 3 MIDI tests and 4 snapshot tests failed. The originals were restored byte for byte, and the suites passed again |
| Windows CI, push of `3352a13`, run `50224774325` | Success. 0 `warning C` and 0 `error C` in the log. `ctest` 1 of 1 passed. pluginval passed (strictness 10, GUI tests included). The installer built, and its silent install and uninstall passed. The macOS job was skipped, as it runs only when started by hand |
| Sanitizers, Phase 6 (MIDI learn and snapshots), `3352a13` | AddressSanitizer and UBSan (`-fsanitize=address,undefined`, no recovery) on all 65 project translation units of `HordakTests` (`Source/DSP`, `Source/Parameters`, `Source/Presets`, `Source/UI` and `Tests`), `MidiLearn.cpp` and `SnapshotController.cpp` among them, linked into the test binary: 287 suites, 0 failures, no UBSan or AddressSanitizer report. LeakSanitizer found 128 allocations (8,839 bytes), all through libfontconfig (JUCE's font list), with no project frame. With `lsan_p7b.supp`, which lists libfontconfig and libexpat, the run exits 0 |
| GitHub Actions, manual run, Windows, `3352a13`, run `50225936489` | Success. 0 `warning C` and 0 `error C` in the log. `ctest` 1 of 1 passed in 7.31 s. The pluginval step passed (the VST3 validator exited with 0) |
| GitHub Actions, manual run, macOS (universal, Xcode 16.4), `3352a13`, run `50225936489` | Success. The job ran from 04:39 to 04:54 UTC. Build for `x86_64` and `arm64`: no compiler or linker warning and no error. `ctest` 1 of 1 passed in 5.76 s. pluginval at strictness 10: SUCCESS, the VST3 validator exited with 0, 31 test groups completed, and the plugin-format test skipped, as on Linux. The artifact `pluginval-logs-macos` (1,505 bytes) was uploaded, but not downloaded here: the proxy blocks the file host |
| Windows CI, copyright holder and updater record, commit `aaaf637`, run `50233489601` | Success. 0 `warning C` and 0 `error C`. `ctest` 1 of 1 passed. pluginval passed. The installer built as `HORDAK-RETROLAB-0.2.0.27-setup.exe`. The silent install and uninstall passed, and the updater self-test was 11 of 11, with a dry run on this run's artifact |

## Not yet verified

- **Tape compressor, valves and VU meters:** nobody has listened to the compressor, and nobody has seen the valves and meters in a DAW or on Windows. The choices are in decisions 22 to 27.
- **Vinyl sound:** nobody has listened to the VINYL section. Its readings (the year and RPM bandwidth, the Warp rate, the Spin Down
  time, the Stereo crosstalk and the 60 Hz hum) are the author's (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md), Vinyl).
- **Envelope follower:** not listened to. The 5 ms attack and 200 ms release are the author's.
- **MIDI learn and morph (processor logic):** unit-tested since the Phase 6 refactor (`Tests/MidiLearnTests.cpp` and
  `Tests/SnapshotControllerTests.cpp`). The tests send controller messages straight to the learn, so no real controller has been
  tested: there is no MIDI device here, and a test on a real device is still open (NEXT_STEPS.md, Phase 6).
- **HiDPI:** the tabs were checked by test at 100 %, 125 %, 150 % and 200 % scale, with no overlap. Nothing was checked on a real HiDPI display.
- **Sanitizers, plugin files:** the code in the test binary (the DSP, the parameters, including the MIDI learn and the snapshot controller, the shared interface and the preset browser)
  is covered by the sanitizer runs in Verified. The files built only into the plugin (`PluginProcessor.cpp`, `PluginEditor.cpp`,
  `PresetBrowser.cpp`, `TopBar.cpp`, `FooterBar.cpp`) have not been through AddressSanitizer or UBSan.
- **Rack faceplates:** checked in Xvfb screenshots at 100 % zoom only. The owner has not seen them yet on Windows or in a DAW.
- **Literal 1U layout:** checked in Xvfb screenshots at 100 % zoom only. At 100 % the window is 1043 px high, so it needs a screen about
  1080 px high with no taskbar. The 125 % (1304 px) and 150 % (1565 px) zooms do not fit a 1080p screen, and the minimum size
  (1100 × 958) does not fit a 768 px laptop screen. The owner has not seen it on Windows or in a DAW.
- **VINYL machine:** checked in Xvfb screenshots at 100 % zoom only, and by the layout tests at 125 % and 150 %. The reels stopped by TAPE STOP were checked by the motion test, not on screen. Nobody has seen it on Windows or in a DAW. It is a picture of the DSP's curves and does not change the sound.
- **Installer and updates:** the CI installs and uninstalls the installer, and runs the updater's self-test and a dry run on the artifact. Not verified: a real token typed on a Windows PC, a real update from an older build, the scheduled tasks firing on their triggers, an update while the DAW has the plugin open, the wizard run by hand, and signing (so Windows shows an unknown-publisher warning).
- **Icons:** the window icon is set in code (`ComponentPeer::setIcon`, Standalone only), but it has not been seen on screen. The check
  that reads the Linux window's icon property was refused by a safety rule and was not retried another way. The Windows and macOS
  icon files are now made by the CI builds (see Verified), but nobody has looked at them in Explorer or Finder. The icon inside the Standalone `.exe` is not inspected. On macOS, JUCE also shows the logo as a small document icon
  in the title bar.
- **Noise sound:** the levels were set by measurement (RMS at full amount), not by listening. The
  owner needs to listen to the balance between the types.
- **Saturation sound:** nobody has listened to it. The defaults, and the readings of Amount, Tone,
  Harmonics and Boost, are the author's (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md)).
- **Digital and codec sound:** nobody has listened to them. Their readings, ranges and the Linear option are
  the author's (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md)).
- **Tape preamp, mechanics and wear sound:** nobody has listened to them. Their readings and ranges are the author's
  (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md), Phase 3a notes).
- **Wow and flutter, stereo and analog drift sound:** nobody has listened to them. Their readings, ranges and defaults are the
  author's (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md), Phase 3b notes).
- **Tape stop sound:** nobody has listened to it. Its readings are the author's (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md), Phase 3c notes).
- **Magnetic loss and tape filter sound:** nobody has listened to them. Their readings are the author's (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md), Phase 4a notes).
- **Space sound:** nobody has listened to it. Its readings are the author's (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md), Phase 4b notes).
- **Windows build:** built on GitHub Actions (Visual Studio 2022). It has not been run on a Windows machine, nor in a DAW.
- **macOS build:** built on GitHub Actions as a universal binary (Intel and Apple Silicon), and its unit tests and pluginval ran there and passed (run `50225936489`, 2026-12-18). It has not been run on a Mac, nor in a DAW.
- **Ableton Live 11 and 12 loading:** not tested. Requires those DAWs on Windows or macOS.
- **pluginval's embedded VST3 validator:** not built in, so that test was skipped. The Steinberg validator was run on its own, and it passed (see the Verified table).
- **Audio processing:** input gain, output gain, the noise generator, the tape preamp, mechanics and wear, wow and flutter,
  the stereo module and the global stereo width, analog drift, saturation, digital degradation, the codec, the tape stop, the magnetic loss, the tape delay (phase 4d), the space, the tape filter, the tape compressor (phase 4e), the master section, output protection, Dry/Wet, Bypass and Magnitude (phase 4c), and the vinyl section and the envelope follower (phase 5).
- **Master, protection, Dry/Wet, Bypass and Magnitude sound:** nobody has listened to them. Their readings and ranges are the author's (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md), Phase 4c notes). Tone and the cut frequencies change at once, without smoothing, so a fast sweep may click.
- **Parameters:** 141 of 141 registered. The 2026-12-18 suggestions added the Spin Length choice. Phase 4d added the 10 tape delay controls, phase 5 added the 12 VINYL controls and the envelope follower amount, and phase 4e added the 10 tape compressor controls
  (see [Docs/PARAMETERS.md](Docs/PARAMETERS.md)). The IDs and the ranges are proposed. The earlier IDs are not available.

## Owner decisions still open

1. **Project licence: decided on 2026-12-15, AGPL-3.0, version 3.** See `LICENSE` and [LICENSES.md](LICENSES.md). JUCE is used under its AGPLv3 option. The copyright holder is Hordak Records (2026-12-18), as the README and the installer say.
2. **Parameter IDs and ranges:** the values in `Docs/PARAMETERS.md` are proposed. Confirm them, or
   send the earlier architecture document so the earlier IDs can be kept. Sessions saved with the
   earlier version do not restore their values until one of these happens.
3. **Spec or screenshot:** where they differ (Wow & Flutter, Stereo, CODEC, the choice lists), the
   owner chooses. The differences are listed in `Docs/PARAMETERS.md`.
4. **Noise levels and balance:** the continuous types are matched to 0.06 RMS at full amount, and the
   crackle types keep their own level. The owner should listen and say whether the balance is right.
5. **Hum frequency:** the hum is 60 Hz (Brazilian mains). A 50 Hz setting is not added unless the owner asks for one.
6. **Off-site copy:** done. `markybu/hordak-retrolab` is reachable from this session, and `main` is pushed there with the Phase 5
   checkpoint (fast-forward only, never forced). Each checkpoint zip is also sent to the owner as a file.
7. **Saturation:** confirm the readings of Amount, Tone, Harmonics and Boost, and the Drive (0 to 24 dB)
   and Bias (bipolar, −100 to 100 %) ranges. Also decide whether 4× oversampling is enough, or whether an
   8× mode (more CPU) is worth it. Aliasing is reduced, not removed.
8. **Digital and codec:** confirm the readings, the ranges and the Linear option after listening. Also decide
   whether the aliasing from the rate reduction stays. The digital module has no anti-alias filter yet, which keeps it.
   Phase 7 changed two defaults: Crush starts at 100 % (was 0 %) and Bandwidth at 60 % (was 100 %). Either can be put back.
9. **Tape preamp, mechanics and wear:** confirm the readings, the ranges (Preamp Drive 0 to 24 dB, Output ±24 dB) and
   the defaults after listening. The preamp has no oversampling, so some aliasing remains: decide whether that stays.
10. **Phase 3b readings and choices:** confirm after listening.
   - The spec lists Wow Rate and Flutter Rate. This build has only Flutter Rate (9 Hz shown). With Sync off, the wow runs
     at 0.8 Hz. Decide whether a Wow Rate control is wanted.
   - The Length options (1/2, 1, 2, 4, 8 beats, 1 beat shown) and the Tempo fallback (120 BPM) are proposals: the spec names
     neither, and gives no options for Length.
   - Stereo Correlation: at 100 % both sides' wow and flutter move together; at 0 % they move apart. Confirm the meaning and
     the 100 % default.
   - Analog drift: at full amount the level moves up to ±1.5 dB, and the tone moves up to halfway towards a 6 kHz lowpass,
     the same on both sides. Confirm the amounts.
   - The spec's wow and flutter controls also include Modulation Shape, Stereo Phase and Flux. They are not built. Decide
     whether they are wanted.
11. **Phase 3c tape stop readings and choices:** confirm after listening.
   - The Length choices (8, 4, 2, 1, 1/2 and 1/4 bars) are the spec's. The default, 1 bar, is a proposal.
   - The restart (0.5 s, or the stop's length when shorter), the 10 % point where the output fades, and the 20 ms
     crossfades are the author's readings.
   - The tempo limits (60 to 300 BPM) and the fallback (120 BPM with no host tempo) are proposals.
   - The switch's default, off, is a proposal: the screenshot shows its state as not clear.

12. **Phase 4a magnetic loss and tape filter readings and choices:** confirm after listening.
   - Dropout is the rate of the dropouts (up to three a second) and Intensity their depth. The split is the author's: the
     global Magnitude (phase 4c) is the overall scale, so Intensity was not made one.
   - The print-through (a copy 0.6 s later, dulled at 3 kHz, up to -34 dB), the head-gap dip (up to -4 dB at 2.5 kHz), the
     level loss (up to -6 dB), the volume wander (up to 1.5 dB at about 3 Hz) and the high-frequency loss (20 kHz towards 3 kHz).
   - The tape filter's tilt (up to 6 dB around 1 kHz, positive is brighter) and the Resonance range (Q from 0.71 to 4).
   - The ranges: the cutoffs (20 Hz to 20 kHz), the Tilt (-100 to +100) and the switches' default, off, are proposals.

13. **Phase 4b space readings and choices:** confirm after listening.
   - The seven types and their factors (size, damping, decay), the spring's higher allpass feedback, the tape echo's three
     echoes and the Lo-Fi and Dark Space lowpasses are the author's readings. The default, Vintage Plate, is the shown value.
   - At the shown Tone of 50 %, the wet is lowpassed at 4 kHz, so the default sound is darker than the dry signal. Decide
     whether the default should be brighter.
   - The Pre-Delay range (0 to 250 ms), the Width range (0 to 200 %), the ducking depth (18 dB at 100 %) and the switch's
     default, off, are proposals. The switch's state is not clear on the screenshot.

14. **Phase 4c master, protection, dry/wet, bypass and magnitude readings and choices:** confirm after listening.
   - The Drive curve (tanh, up to 12 dB of pre-gain, the level divided by the square root of the pre-gain, blended by the
     Drive amount) and the Tone shelves (up to ±6 dB at 1 kHz).
   - The cut ranges: Low Cut 20 Hz to 2 kHz and High Cut 1 kHz to 20 kHz, on a log scale. Both are proposals, taken from the
     earlier architecture, as recovered from the earlier conversation. Both are off at their defaults.
   - Output protection: on by default (proposed). A stereo-linked limiter with a 0 dBFS ceiling, 1 ms of lookahead and about
     100 ms of release. It reports the same 1 ms of latency whether it is on or off.
   - Magnitude: the list of intensities it scales (see Docs/PARAMETERS.md, Phase 4c notes) is the author's choice.
   - Bypass and the dry signal of Dry/Wet: the dry signal takes the input and output gains, but Bypass plays the raw input
     with neither. Decide whether Bypass should match.
   - Tone and the cut frequencies change at once, without smoothing. Listen for clicks on fast sweeps.
15. **Phase 5 choices:** confirm after listening and using.
   - The vinyl readings: the Year range (1920 to 2020) and its bandwidth curve, the RPM factors (they change the bandwidth only),
     the Warp rate (0.4 Hz, fixed), the Spin Down times (the Spin Length default, two bars, is a 4 s stop at 120 BPM, and a 0.5 s restart), the Stereo crosstalk (20 % at 100 %), the
     60 Hz hum (there is no 50 Hz setting), and the proposed ranges: percent for the 0 to 1 controls and ±24 dB for the gains.
   - Spin Down is a latching switch. Decide whether a hold-to-stop control is wanted.
   - MIDI learn: for a knob, the next controller message after "MIDI Learn" is assigned. For a switch (BYPASS, the module ON
     switches, TAPE and VINYL), the next note-on is assigned, and each later note-on of that note toggles the switch. One
     controller or note per parameter, saved in the state. A learn is cancelled from the menu (Cancel MIDI Learn).
     Decide whether a switch should also take a controller (a footswitch sends one), and whether a learn note should toggle
     the switch as well.
   - A and B: switching stores the live settings in the slot being left. A morph in progress is not saved; the file keeps the slot
     the morph started from. Decide whether a morph should be saved as a mix.
   - Envelope follower: the 5 ms attack and 200 ms release are fixed. Decide whether they should be controls.
   - Latency: the plugin now reports 732 samples at 48 kHz (about 15 ms). 336 of them come from the vinyl section, even when it is
     unused. Decide whether the section should be skipped at its neutral settings. That needs a crossfade when a control moves.
   - Logo and icons: the Hordak Records logo is in the top bar, unchanged (`Resources/hordak_records_logo.png`). The owner was asked
     whether it should also be the icon and replied "continue", which was taken as yes. It is now the icon of the Standalone window
     (256 px, set at run time) and of the application and plugin files on Windows and macOS (`ICON_BIG` 1024 px, `ICON_SMALL`
     256 px; transparent background kept). Decide whether the icon should have a solid background, as macOS icons usually do.
   - Layout: tabs in the order MODULES, TAPE, VINYL; the global bar and the footer below the pages. Confirm.
16. **CI and cost:** the Windows build runs on every push to `main`. The macOS build runs only when started by hand. The reason given was that a private repository counts macOS minutes at ten times the rate. The repository is public (checked over the GitHub API on 2026-12-17), and GitHub's Actions billing page (read on 2026-12-18) says standard GitHub-hosted runners are free in public repositories; it does not name macOS separately. So the owner should check that page before the rule changes. Decide whether macOS should also run on every push. The header comment of `.github/workflows/build.yml` still gives the private-repository reason; it changes with this decision, and editing that file starts a Windows build.

17. **Factory presets:** the eighteen presets (Clean / Default, Master, Guitarra, Violão, Baixo, Vocal, 50s, 60s and 70s analog tape, Cola de fita, the five Lo-fi presets and the three Delay presets: Eco 60s, Eco 70s and Dub) are starting
    points, chosen by the author and not yet heard, in `Source/Presets/FactoryPresets.cpp`. Listen, then say which values to change, and whether any preset
    should be kept, renamed or added. Loading a preset puts every other sound control back at its default, including Input
    Gain, Output Gain and the vinyl section, and leaves Bypass, Magnitude and Dry/Wet alone. Say if the gains should be kept.
18. **VINYL machine (tape deck and turntable):** confirm the look on Windows and in the DAW, and say what to change. Choices made, to confirm:
    - The tape deck takes 60 % of the width between the ears, and the turntable the rest. The proposal said about 64 %.
    - The deck has no transport buttons, and the counter resets on a click. Decide whether transport buttons are wanted.
    - The platter follows the RECORD's speed and Spin Down, with the DSP's times (the Spin Length, two bars by default, is 4 s at 120 BPM; a 0.5 s restart). The reels follow TAPE STOP at the host tempo. The motion shows the DSP's curves; it does not change the sound.
    - The counter keeps counting while the VINYL page is hidden, as the tape does.
19. **Automatic updates (Windows installer):** the owner chose option 1 on 2026-12-15, "por enquanto" (for now): a read-only GitHub token for the owner only, stored encrypted for the Windows user. The repository is public since 2026-12-17, but its builds are GitHub artifacts that need a login, so the token stays. On 2026-12-18 the owner chose that updates install by themselves, and the updater already does that: at logon and every 6 hours, with no question, and never while the plugin or the Standalone is open. Still open: the token's expiry date. A public installer channel waits for the owner's decision to publish builds. The licence itself is decided (item 1).
20. **Tape delay (DELAY module):** the voices (60s, 70s and Dub), their limits and the defaults are the author's, and nobody has listened to them. Listen, and say which to change. Choices to confirm: the delay sits after the magnetic loss and before the space; Division stays visible when Sync is off; the delay adds no latency.
21. **The empty unit under DELAY on MODULES: done.** The tape compressor fills it (the COMPRESSOR module, phase 4e, the eighth unit of MODULES). The radio band candidate was not built.
22. **VU meter reference and scale:** 0 VU is −18 dBFS RMS, and the scale runs from −20 to +6 VU, with a red zone from 0 to +6 VU. The reference is the author's choice. Decide whether it should be another level, and whether the scale should run wider.
23. **Valve placement and look:** the three tube modules (SATURATION, PREAMP and COMPRESSOR) each have an exposed glass valve beside their VU meter, lit by their ON switch. The valve is drawn after the valve of a mic preamp: the heater glows amber and the plate turns red-orange when the module is on, and the glass is cold and smoky when it is off. Confirm the place and the look, or say what to change.
24. **Tape compressor defaults and the preset Cola de fita:** the compressor starts off, with the RMS detector, a threshold of −18 dB, a ratio of 4:1, an attack of 10 ms, a release of 200 ms, a knee of 6 dB, no makeup, 20 % drive and 100 % mix. The preset Cola de fita (Analog tape group, after 70s analog tape) sets it to −20 dB, 3:1, 15 ms, 150 ms, 8 dB, 3 dB makeup, 25 % drive and 100 % mix. These values are the author's, and nobody has heard them. Listen, say which values to change, and say whether the preset should stay.
25. **VU ballistics: RMS or true peaks:** the VU follows the RMS level of each stage, averaged over about 30 ms, with a needle of 65 ms, so a short peak reads lower than it sounds. Decide whether the VU should follow true peaks instead.
26. **VU meters on the five units without a valve (NOISE, DIGITAL, CODEC, SPACE and DELAY):** the owner asked for the valve to be removed from the other MODULES units, and did not mention the VU meter. The meter therefore stays on all eight units. Decide whether it should stay on these five, or only on the tube modules.
27. **Switch look:** the ON switches, and the TAPE and VINYL switches, are drawn as steel push-buttons whose cap sinks and lights when on, in the style of outboard gear. The owner's reference was a tube compressor's button or an on/off switch of outboard gear, and the model was not named (the owner's word "album" was not identified), so the look is a generic illuminated push-button. Say which model to copy, if a closer copy is wanted.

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

## Build on Windows and macOS (GitHub Actions)

`.github/workflows/build.yml` builds the plugin on GitHub's runners. Each run builds Release, runs the unit tests through `ctest`, and keeps the plugin as a download:

- **Windows** (Visual Studio 2022, x64) runs on every push to `main` that changes code. Download `HORDAK-RETROLAB-windows`.
- **macOS** (universal, Xcode 16.4) runs only when started by hand: on the Actions tab, choose "Build Windows and macOS" and press "Run workflow". Download `HORDAK-RETROLAB-macos`. The job also runs pluginval. It passed on the manual run of 2026-12-18 (commit `3352a13`, run `50225936489`): see DEVELOPMENT_LOG.md, 2026-12-18.

The downloads are on the run's page, under Artifacts, and GitHub keeps them for 30 days. The run results are in DEVELOPMENT_LOG.md (2026-12-12, Phase 7).

## Backups

`Scripts/backup.sh [output_dir]` zips the whole repository, `.git` included, into a `backups` folder
beside the repository. Build output and the JUCE checkout are left out. Every checkpoint is also
sent to the owner as a file, so a copy exists outside the working container.

## Working rules from the owner

- Keep a backup zip with `.git` at every checkpoint, and send it to the owner.
- Make a checkpoint when the context limit is reached: both builds, both test runs, a Standalone pass-through run, a commit and a backup.
- "continue" means carry on without asking, and state the choices made.
