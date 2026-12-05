# Next Steps

Resume from the last verified checkpoint: **Phase 1 complete** (commit "Phase 1: project foundation").

## Before Phase 2: parameter list

The detailed architecture document from the earlier project (parameter IDs, ranges and count) is
not in the project folder. Phase 2 needs it so parameter IDs stay compatible with sessions saved
in the earlier version. Attach that document again, or confirm that new IDs are acceptable.

## Phase 2 — DSP foundation

1. Add `Source/DSP/` processors behind a shared base interface (prepare, process, reset, latency).
2. Register parameters in `createParameterLayout()`:
   - Per-module ON/OFF and amount.
   - Input and output gain, with smoothing.
3. Implement `NoiseEngine`:
   - Internal generators only: filtered noise, coloured noise, random transient crackles.
   - All noise types from the spec, plus Ducking and Stereo.
4. Implement `Saturation`:
   - Eight types, oversampled (`juce::dsp::Oversampling`).
   - Musical harmonic output, not gain only.
5. Implement `DigitalDegradation`:
   - Bit depth, sample-rate reduction with selectable interpolation, jitter, digital noise.
6. After each step, build and run a pass-through test under Xvfb.

## Phase 3 — Tape engine

- Preamp, wow and flutter (interpolated delay lines), wear, mechanics, tape stop (buffered and
  crossfaded), stereo width.
- Tape stop must report latency through `setLatencySamples` and must not fade the volume to fake
  the effect.

## Open items

- **Licence decision** (AGPLv3 or commercial JUCE) before any public release.
- **Windows and macOS builds** need those machines, or CI runners in `.github/workflows/` (Phase 7).
- **pluginval and the VST3 validator:** Phase 6.
- **Ableton Live 11 and 12 testing:** needs those DAWs installed on Windows or macOS.
- **Off-site copy:** optional. A private, empty GitHub repository would let backups be pushed off
  the working machine. Pushing needs the owner's instruction.
