# Next Steps

Resume from the last verified checkpoint: **Phase 4c** (master, output protection, dry/wet, bypass and magnitude), committed as
"Phase 4c: master section, output protection, dry/wet, bypass, magnitude". The previous checkpoint is
Phase 4b (`ddd9336`).

## Parameter list

Partly resolved. [Docs/PARAMETERS.md](Docs/PARAMETERS.md) lists the 107 parameters from the earlier
plugin's MODULES and TAPE screenshots, with names, types, shown values and phase. Still open:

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

## Phase 5 — Interface

- The MODULES and TAPE tabs as in the screenshots, with the A/B buttons, bypass and the IN/OUT meters.

## Phase 6 — Tests and validation

- pluginval, the Steinberg VST3 validator, and DAW loading (Ableton Live 11 and 12).

## Phase 7 — Release

- Windows and macOS builds, CI runners, and packaging.

## Open items

- **Licence decision** (AGPLv3 or commercial JUCE) before any public release.
- **Windows and macOS builds** need those machines, or CI runners (Phase 7).
- **pluginval and the VST3 validator:** Phase 6.
- **Ableton Live 11 and 12 testing:** needs those DAWs installed on Windows or macOS.
- **Noise balance:** the owner listens (see PROJECT_STATUS.md, decision 4).
- **Saturation readings and ranges:** the owner listens and confirms (see PROJECT_STATUS.md, decision 7).
- **Tape preamp, mechanics and wear:** the owner listens and confirms (see PROJECT_STATUS.md, decision 9).
- **Wow and flutter, stereo and analog drift:** the owner listens and confirms (see PROJECT_STATUS.md, decision 10).
- **Tape stop:** the owner listens and confirms (see PROJECT_STATUS.md, decision 11).
- **Magnetic loss and tape filter:** the owner listens and confirms (see PROJECT_STATUS.md, decision 12).
- **Space:** the owner listens and confirms (see PROJECT_STATUS.md, decision 13).
- **Master, protection, Dry/Wet, Bypass and Magnitude:** the owner listens and confirms (see PROJECT_STATUS.md, decision 14).
- **Off-site copy (push):** blocked. The owner asked for a push on 2026-12-07, so the code is not lost again. This session has no
  access to `markybu/hordak-retrolab`: `add_repo` reports it as not found or not accessible, and `list_repos` shows no repository
  matching "hordak". To finish: the owner connects GitHub in claude.ai Settings → Connectors and grants access to that repository
  (an empty private repository is fine). Then Claude retries with push access, adds the remote as `origin` and pushes `main`.
  If the remote already has commits, Claude fetches and inspects them first, and never force-pushes.
