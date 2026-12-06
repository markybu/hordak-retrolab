# Changelog

## [Unreleased] — Phase 2b, 2026-12-06

### Added
- `hordak::dsp::NoiseEngine`: nine noise types generated internally (Vinyl Crackle, Vinyl Surface Noise,
  Cassette Hiss, VHS Noise, Analog Tape Hiss, Electrical Hum, Studio Room Noise, Static Noise, Dust and
  Random Transient Crackles). No samples are loaded.
- Twelve noise parameters: module ON (off by default), Type, Routing (Pre or Post), Amount, Tone, High Cut,
  Low Cut, Stereo, Follow, Ducking, Texture and Random. Percent controls run 0 to 100 %; cutoffs run 20 Hz
  to 20 kHz.
- Pre/Post routing in `SignalChain`: Pre noise passes through the output gain; Post noise does not.
- Unit tests for the noise engine (level, silence at amount 0, stereo, High Cut, Tone, the 60 Hz hum,
  Follow, Ducking, routing, bit-exact off state, determinism, mono buffers) and for the noise parameters.

### Changed
- `HordakTests`: 44 suites, all passing on GCC 13.3 and Clang 18.1.
- The continuous noise types are level-matched at full amount (0.06 RMS). See DEVELOPMENT_LOG.md.

### Known limitations
- The noise levels were set by measurement. Nobody has listened to the balance yet.
- The noise sits at the input or output of the chain, not at its target position. It moves in Phase 3.
- The 60 Hz hum has no 50 Hz setting yet.
- Parameter IDs for the noise module are new, like the rest.

## [Unreleased] — Phase 2a, 2026-12-06

### Added
- `hordak::dsp::ModuleBase`: the module contract (prepare, process, reset, latency). Each module has
  an ON/OFF switch that crossfades over 20 ms.
- `hordak::dsp::GainStage` (linear gain with a 20 ms ramp) and `hordak::dsp::SignalChain`, which runs
  input gain and output gain in `processBlock`.
- Parameters `inputGain` and `outputGain`, −24 to +24 dB, default 0 dB. `ParameterCache` reads them on
  the audio thread without locks.
- DSP helpers: random generator, one-pole filters, RBJ biquads and a sample delay line.
- `HordakTests` console app: 27 suites, all passing on GCC 13.3, registered with `ctest`.
- `Docs/PARAMETERS.md`: the 107-parameter reference rebuilt from the earlier plugin's screenshots
  (`Docs/reference/`).

### Changed
- `HordakRetroLabProcessor` runs the signal chain instead of a plain pass-through.
- CMake: the plugin and the tests share the DSP and parameter sources. JUCE's
  `-Wdangling-reference` warning is switched off for GCC only.

### Known limitations
- Parameter IDs are new. Sessions saved with the earlier version do not restore their values.
- Only input and output gain process audio. The other modules are specified but not implemented.
- Phase 2a was built and tested with GCC 13.3 and Clang 18.1 (see DEVELOPMENT_LOG.md).

## [0.2.0] — 2026-12-05

Rebuilt from the master specification after the earlier repository was lost. The earlier commit
history is not available.

### Added
- CMake project with a `juce_add_plugin` target (VST3 and Standalone), JUCE 9.0.5. JUCE is fetched
  by tag when no checkout is present.
- `HordakRetroLabProcessor`: `AudioProcessorValueTreeState` with no parameters yet, and stereo
  pass-through audio.
- `HordakRetroLabEditor`: placeholder window (resizable, title only).
- `Scripts/backup.sh`: zip backup of the repository, including `.git`, with a zip test and a
  SHA-256 file.
- Project documents: README, ARCHITECTURE, LICENSES, PROJECT_STATUS, DEVELOPMENT_LOG,
  NEXT_STEPS, CHANGELOG.

### Known limitations
- No audio processing yet. Audio passes through unchanged.
- Built and run on Linux x86_64 only.
