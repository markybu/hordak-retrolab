# Next Steps

Resume from the last verified checkpoint: **Phase 2d** (digital degradation and codec), committed as
"Phase 2d: digital degradation and codec, 16 parameters, unit tests". The previous checkpoint is the commit
"Phase 2c: saturation module, 10 parameters, unit tests" (`8c8cb70`).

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
   - Interim placement: the noise sits before the saturation and the output gain (Pre) or after them
     (Post). The target design puts it between the preamp and the tape mechanics; that position comes with Phase 3.
3. **2c (done):** `Saturation`, 10 parameters, unit tests.
   - Eight types at 4× oversampling (`juce::dsp::Oversampling`), placed after the Pre noise and before
     the output gain.
   - Controls: Drive, Amount, Tone, Bias, Harmonics, Mix, Output, the Boost button, type and module ON.
   - Open: the owner listens to the saturation, and confirms the readings of Amount, Tone, Harmonics and
     Boost, and the Drive and Bias ranges (PROJECT_STATUS.md, decision 7). Aliasing at 4× is reduced, not
     removed: decide whether an 8× mode is needed.
   - Interim placement: the target design puts DISTORT after the tape mechanics and wow and flutter. That
     position comes with Phase 3.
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

- Preamp (7), wow and flutter with interpolated delay lines (8), wear (6), mechanics (5), tape stop
  (2), stereo width (3), and the global stereo width and analog drift (2).
- Tape stop: buffered and crossfaded. It must report latency through `setLatencySamples` and must
  not fade the volume to fake the effect.
- The noise module moves to its target position between the preamp and the tape mechanics.
- The saturation moves to its target position, after the tape mechanics and wow and flutter.

## Phase 4 — Space, magnetic loss, filter, master (34 parameters)

- Space (12), magnetic loss (9), tape filter (5), master (5), and the global magnitude, dry/wet and
  bypass (3).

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
- **Off-site copy:** the owner asked for a push on 2026-12-07, so the code is not lost again. It needs GitHub
  connected to this session (claude.ai Settings → Connectors) and an empty private repository. Then the remote is
  added as `origin` and `main` is pushed. Not done yet.
