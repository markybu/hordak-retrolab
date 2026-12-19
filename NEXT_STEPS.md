# Next Steps

Resume from the last verified checkpoint: **the tape delay and the factory presets** (the DELAY module after the magnetic loss, and seventeen presets with Clean / Default), on top of **the VINYL machine** (the six units under SURFACE and RECORD as a tape deck and a turntable,
moving with the RECORD and TAPE STOP switches). It is on top of the literal 1U layout (the modules as rack units, eight to a page,
with the meters at the sides and the global controls as a fixed unit), the rack faceplates, the preset browser's tests, the factory
presets, the owner's Windows test fixes, Phase 7 part 1 (the GitHub Actions builds for Windows and macOS), and the Windows installer
with its updater, and the AGPL-3.0 licence (see CHANGELOG.md). Since that checkpoint, **the tape compressor** (the COMPRESSOR unit after DELAY, phase 4e), the VU meter on each MODULES unit, and the preset Cola de fita (eighteen presets now) are committed in `c5c1fde`, which passed CI on Windows. The owner's correction, the valve beside the VU meter on the three tube modules and the hardware-style ON switches, is the checkpoint after it. The compressor, the valves and the meters have not been run in a DAW yet. The checkpoint after that moves the MIDI learn and the A and B snapshots out of the processor into their own classes, with 20 unit tests. That closes the processor-logic item of Phase 6 (see DEVELOPMENT_LOG.md, 2026-12-17).
The DAW check is still open: the owner has started testing in Ableton Live 12 (notes of 2026-12-16, in DEVELOPMENT_LOG.md), and Live 11 is still to do. It needs a Windows or macOS machine with the DAW.
The owner should also look at the VINYL machine on Windows. pluginval runs on the Windows build in CI (item 2 below), and it passed
there on 2026-12-15 (see DEVELOPMENT_LOG.md).

Open for the owner, not done: whether the window's height is acceptable. At 100 % it is 1043 px, which needs a screen about 1080 px
high with no taskbar; the 125 % and 150 % zooms do not fit a 1080p screen. A 75 % zoom would need the minimum width (1100 px) lowered.
Also open: the VINYL machine's look on Windows (its titles, reels, tonearm and counter), and the 60 / 40 split between its tape deck
and turntable. Also open: tick marks around the knobs (the knob cells are too small for them yet). The blank panel under DELAY is gone: the COMPRESSOR unit fills it (PROJECT_STATUS.md, item 21).

## Parameter list

Partly resolved. [Docs/PARAMETERS.md](Docs/PARAMETERS.md) lists the 141 parameters: 107 from the earlier
plugin's MODULES and TAPE screenshots, 10 added in phase 4d (the DELAY module), 13 added in Phase 5 (the VINYL tab and the envelope follower), and 10 added in phase 4e (the COMPRESSOR module), and 1 added on 2026-12-18 (Spin Length, phase 5b), with names, types,
shown values and phase. Still open:

- **Ranges:** not visible in the screenshots. The file proposes them.
- **IDs:** the earlier IDs are not available, so new ones are proposed. Sessions saved with the
  earlier version do not restore until the owner sends the earlier architecture document, or
  confirms the new IDs.
- **Spec and screenshots:** where they differ, the owner decides (see the file).

## Phase 2 — DSP foundation

1. **2a (done):** `ModuleBase`, `GainStage`, `SignalChain`, the parameter layout and cache, input and
   output gain, unit tests.
2. **2b (done):** `NoiseEngine`, 12 parameters, Pre/Post routing in `SignalChain`, unit tests.
   - Nine noise types, generated internally: filtered noise, coloured noise and random transient
     crackles. No external samples.
   - Controls: type, Amount, Tone, High Cut, Low Cut, Stereo, Follow, Ducking, Texture, Random, Pre/Post
     routing, and module ON.
   - Open: the owner listens to the balance between the types, and confirms the IDs and ranges.
   - Placement: Pre noise sits before the tape mechanics and the output gain; Post noise sits after the output gain.
     The Pre position follows the preamp since Phase 3a, as in the target design.
3. **2c (done):** `Saturation`, 10 parameters, unit tests.
   - Eight types at 4× oversampling (`juce::dsp::Oversampling`), placed after the tape wear and before
     the output gain.
   - Controls: Drive, Amount, Tone, Bias, Harmonics, Mix, Output, the Boost button, type and module ON.
   - Open: the owner listens to the saturation, and confirms the readings of Amount, Tone, Harmonics and
     Boost, and the Drive and Bias ranges (PROJECT_STATUS.md, decision 7). Aliasing at 4× is reduced, not
     removed: decide whether an 8× mode is needed.
   - Placement: after the tape wear. Wow and flutter (3b) goes before it, as in the target design.
4. **2d (done):** `DigitalDegradation` and `Codec`, 16 parameters, unit tests.
   - Digital: sample-rate reduction with Hold or Linear, bit depth with Crush, jitter, artifacts, digital noise
     and Tone.
   - Codec: Bandwidth and Smear. It is a proposal: the spec has no Codec module, only "Lo-Fi Codec-inspired
     degradation" as a feature of Digital.
   - Open: the owner listens to both and confirms the readings, the ranges and the Linear option (PROJECT_STATUS.md,
     decision 8). Aliasing from the rate reduction is kept, with no anti-alias filter; the owner decides whether that stays.
5. After each step: build with GCC and Clang, run `HordakTests`, and run a Standalone pass-through
   test under Xvfb.

## Phase 3 — Tape engine (33 parameters)

- **3a (done): tape preamp (7), mechanics (5), wear (6), and the SmoothRandom source.** 18 parameters and unit tests.
  The noise is at its target position, between the preamp and the mechanics. Open: the owner listens to the three
  modules and confirms the readings and ranges (PROJECT_STATUS.md, decision 9).
- **3b (done): wow and flutter (8), stereo (3), global stereo width (1), analog drift (1).** 13 parameters and unit tests
  (`Tests/PlaybackTests.cpp`). Wow and flutter use interpolated delay lines and report a latency of 240 samples at 48 kHz.
  The stereo correlation sets how much the two sides' wow and flutter move together. Open: the spec's Wow Rate is not built as
  a control (the wow runs at 0.8 Hz without Sync), the Length options and the Tempo fallback are proposals, and the owner
  listens and confirms the readings (PROJECT_STATUS.md, decision 10).
- **3c (done): tape stop (2).** A ring buffer read at the tape speed. The switch starts a cosine stop over the length (8 to 1/4
  bars of the host tempo, 120 BPM when the host gives none). Switching it off restarts the tape over 0.5 s, with a 20 ms
  catch-up. The output is faded only below 10 % speed, where the tape has effectively stopped; above that the effect is speed
  and pitch alone. The latency is 96 samples (2 ms). The readings are open: the owner listens and confirms them
  (PROJECT_STATUS.md, decision 11).

## Phase 4 — Space, magnetic loss, filter, master (34 parameters)

- **4a (done): magnetic loss (9) and tape filter (5).** The magnetic loss sits after the codec, and the tape filter after it,
  before the output gain. The readings are open: the owner listens and confirms them (PROJECT_STATUS.md, decision 12).
- **4b (done): space (12).** A `SpaceReverb` between the magnetic loss and the tape filter: a Freeverb-style reverberator
  with seven types, pre-delay, tone, width, ducking, and dry and wet. The readings are the author's and open: the owner listens
  and confirms them (PROJECT_STATUS.md, decision 13).
- **4c (done): master (5), and the global magnitude, dry/wet and bypass (3).** The master section (drive, tone, low and high
  cut) sits after the tape filter, before the output gain. Output protection (a stereo-linked limiter at 0 dBFS with 1 ms of
  lookahead) comes after the Dry/Wet mix, and Bypass is the last stage. Magnitude scales the intensities listed in
  Docs/PARAMETERS.md, not the gains, the widths or the global controls. The readings are open: the owner listens and confirms
  them (PROJECT_STATUS.md, decision 14).
- **4e (done): tape compressor (10), with a VU meter on each MODULES unit, and a valve beside the VU meter of the three tube modules.** The compressor sits after the tape filter and before the master section, with no latency. Its defaults and the preset Cola de fita are the author's, and the VU reference (0 VU at −18 dBFS) is open: the owner listens and confirms them (PROJECT_STATUS.md, decisions 22 to 27).

## Phase 5 — Interface, vinyl section and usability (done, one commit)

- **Done:** the three tabs (MODULES, TAPE, VINYL) on `juce::TabbedComponent`, each a `PanelBase` subclass in its own header.
  The 12 vinyl parameters and the envelope follower amount, saved and restored. `VinylEngine` in the chain after the input gain.
  The UI split into `Source/UI/`, with the LookAndFeel and its vinyl palette, `CustomKnob`, `PanelBase`, `ModulesPanel`,
  `TapePanel`, `VinylPanel`, `MeterComponent`, `GlobalBar`, `FooterBar`, `PresetBrowser` and `TopBar`. `PluginEditor` only arranges
  them. Tooltips, zoom, the pulsing rings, MIDI learn, A and B with a morph, and the envelope follower.
- **Not met as the brief asked, and why:**
  - *Panels registered from the first commit:* the VINYL tab is added in this commit. The history has no earlier commit to add it to,
    so this cannot be met retroactively.
  - *Five checkpoint commits:* one commit. The changes depend on each other (the tabs need the vinyl panel, the panels need the
    parameters, the tests need both), so the intermediate commits would not compile. The zip backup is the rollback.
  - *No CPU cost when bypassed at the defaults:* not literally. At the neutral settings the section does no DSP, but it still runs
    its 336-sample delay, so the cost is small and constant. Removing it would mean skipping the section, which changes the latency
    when a control moves, so a crossfade would be needed. An owner decision (PROJECT_STATUS.md, decision 15).
  - *Warp LFO of 0.1 to 0.5 Hz:* the rate is fixed at 0.4 Hz and has no control.
  - *HiDPI from 100 % to 200 %:* the tab layout is tested at 100, 125, 150 and 200 % scale, with no overlap. Not checked on a real
    HiDPI display.
  - *MIDI learn and morph logic:* not in `HordakTests`, because the processor is not linked into it. Checked by review and by the
    Standalone run. No MIDI device is here.
- **Not run:** AddressSanitizer and UBSan on the vinyl code (see Open items).

## Phase 6 — Tests and validation (partly done)

- **Done on Linux:** pluginval at strictness 5 and 10, and the Steinberg VST3 validator (default and `-e`). All pass. The
  validator's one finding, the program name, is fixed (see DEVELOPMENT_LOG.md, 2026-12-12).
- **Open:** DAW loading in Ableton Live 11 and 12. It needs a Windows or macOS machine with the DAW. The Windows build from
  Phase 7 is ready for it. The plugin has not been opened in Ableton yet.
- **Not built:** pluginval's embedded VST3 validator. The Steinberg validator was run on its own instead.

## Phase 7 — Release (started)

- **Done (part 2):** the fixes from the owner's Windows test. The flutter knob's ring no longer blinks, and the digital and codec
  modules have defaults that make them heard (Crush 100 %, Bandwidth 60 %). Also the factory preset browser, with eight presets.
  See CHANGELOG.md.
- **Done (part 1):** the GitHub Actions workflow (`.github/workflows/build.yml`). Windows builds on every push to `main` that
  changes code, and macOS builds on demand. Both build Release, run the unit tests and keep the plugin as a download. See
  DEVELOPMENT_LOG.md (2026-12-12, Phase 7).
- **Next, in this order:**
  1. The DAW check. Install the Windows build on a Windows machine with Ableton Live 11 or 12, and check that the plugin loads,
     its window opens and its controls respond. Record the result here.
  2. pluginval on the Windows and macOS builds: done for commit `3352a13`. Phase 6 ran pluginval on Linux only. The Windows job
     runs it (strictness 10, GUI tests included, pinned to `v2.0.0-beta3`). It passed in CI on 2026-12-15 (run 49450285101) and on
     the push of `3352a13` (run 50224774325). The macOS job has the same step. It ran by hand on 2026-12-18 (run 50225936489) and
     passed; its `pluginval-logs-macos` artifact was uploaded but not downloaded in this session (see DEVELOPMENT_LOG.md, 2026-12-18).
     The macOS job still runs only by hand (PROJECT_STATUS.md, decision 16).
  3. Packaging: a Windows installer, built and silently tested in the CI (`Installer/HordakRetroLab.iss`, see DEVELOPMENT_LOG.md,
     2026-12-15), and a signed and notarised macOS build. Signing needs certificates the project does not have yet. Automatic updates
     are built for the owner's token (`Installer/HordakUpdate.ps1`, DEVELOPMENT_LOG.md, 2026-12-15). The owner sets the token on the PC
     and checks one real update.
  4. Decide whether macOS should also build on every push (PROJECT_STATUS.md, decision 16).

## Open items

- **Tape compressor, valves and VU meters:** the owner tests them in a DAW on Windows or macOS: the compressor's sound, the valves lighting with the ON switches of SATURATION, PREAMP and COMPRESSOR, the look of the switches, and the needles' motion. Then the choices in PROJECT_STATUS.md, decisions 22 to 27, are confirmed or changed. A closer copy of the switch needs the model the owner had in mind (decision 27).
- **VINYL machine:** the owner looks at it on Windows and in a DAW. It was checked in screenshots at 100 % zoom only.
- **Licence:** decided on 2026-12-15, AGPL-3.0 (version 3; see `LICENSE`). Publishing builds is a separate decision.
- **Automatic updates from GitHub:** built for the owner's token, not yet run on the owner's PC. Create the fine-grained token (see
  Installer/README.md) and save it with "Configurar token de atualizacao". Updates install by themselves (the owner's choice, 2026-12-18). Open:
  and the token's expiry date. A public installer channel waits for the owner's go-ahead; the licence is decided. See DEVELOPMENT_LOG.md, 2026-12-15.
- **Windows and macOS builds:** built on GitHub Actions (Phase 7). Not yet run on those machines.
- **pluginval and the VST3 validator:** done on Linux in Phase 6 (see above), and in the Windows CI on 2026-12-15, where the VST3
  validator test also passed. The DAW check is still open.
- **Ableton Live 11 and 12 testing:** needs those DAWs installed on Windows or macOS. The Windows build is ready for it.
- **Noise balance:** the owner listens (see PROJECT_STATUS.md, decision 4).
- **Saturation readings and ranges:** the owner listens and confirms (see PROJECT_STATUS.md, decision 7).
- **Tape preamp, mechanics and wear:** the owner listens and confirms (see PROJECT_STATUS.md, decision 9).
- **Wow and flutter, stereo and analog drift:** the owner listens and confirms (see PROJECT_STATUS.md, decision 10).
- **Tape stop:** the owner listens and confirms (see PROJECT_STATUS.md, decision 11).
- **Magnetic loss and tape filter:** the owner listens and confirms (see PROJECT_STATUS.md, decision 12).
- **Space:** the owner listens and confirms (see PROJECT_STATUS.md, decision 13).
- **Master, protection, Dry/Wet, Bypass and Magnitude:** the owner listens and confirms (see PROJECT_STATUS.md, decision 14).
- **Factory presets:** the owner listens and tunes the values in `Source/Presets/FactoryPresets.cpp`. They are starting points
  (see PROJECT_STATUS.md, decision 17).
- **Off-site copy:** done at the Phase 5 checkpoint: `main` is pushed to `origin` (`markybu/hordak-retrolab`), fast-forward only.
  Each checkpoint zip also goes to the owner as a file.
- **Vinyl, envelope follower and morph:** the owner listens and confirms (see PROJECT_STATUS.md, decision 15).
- **Latency of 732 samples:** decide whether the vinyl section is skipped at its neutral settings (PROJECT_STATUS.md, decision 15).
- **Icons:** the logo is the icon now (`ICON_BIG` and `ICON_SMALL`, and the Standalone window at run time). Not checked: the window icon
  on screen. The Windows and macOS icon files are made by the CI builds (checked in the logs, not opened). Whether the icon has a solid background is the owner's decision
  (PROJECT_STATUS.md, decision 15).
- **Sanitizer run for Phase 5:** done on 2026-12-14, with the VINYL machine: AddressSanitizer and UBSan on the test binary, which includes `VinylEngine` and the vinyl mode of `NoiseEngine` (see DEVELOPMENT_LOG.md).
- **MIDI learn on a real device:** learn a knob on a MIDI device, and check that the assignment survives a save and a reload. This
  needs a machine with a MIDI device, so it is not done here.
- **Processor logic tests:** done in Phase 6. The MIDI learn is `hordak::midi::MidiLearn`, and the snapshots with their morph are
  `hordak::state::SnapshotController` (both in `Source/Parameters/`). The processor forwards to them. The tests are
  `Tests/MidiLearnTests.cpp` and `Tests/SnapshotControllerTests.cpp` (20 sections in all).
- **Licence:** AGPL-3.0 chosen on 2026-12-15. Before a closed-source or sold version, read the JUCE 9 terms in LICENSES.md:
  that version would likely need the commercial JUCE licence.
