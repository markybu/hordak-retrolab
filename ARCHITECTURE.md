# Architecture

## Signal chain (target design)

```
INPUT → PREAMP → NOISE → TAPE MECHANICS → WOW/FLUTTER → DISTORT → DIGITAL
      → MAGNETIC/LOSS → SPACE → FILTER → OUTPUT
```

Global sections wrap the chain: MAGNITUDE, DRY/WET, input and output gain, stereo width, global drive, analog drift, global tone, and master low and high cut. TAPE STOP and TAPE WEAR are dedicated tape-section processors. Each module has its own ON/OFF, amount control and processor.

Modules are independent processors behind one interface. The chain order is stored as data, so reordering later does not require rewriting the DSP engine.

This section is the target design. In code today (Phase 4c), these run in one fixed order:

```
INPUT GAIN → PREAMP → NOISE (Pre) → MECHANICS → WOW/FLUTTER → STEREO → WEAR → TAPE STOP → SATURATION → DIGITAL → CODEC
           → MAGNETIC LOSS → SPACE → TAPE FILTER → MASTER (drive, tone, low cut, high cut) → OUTPUT GAIN → NOISE (Post)
           → ANALOG DRIFT → GLOBAL STEREO WIDTH → DRY/WET MIX → OUTPUT PROTECTION → BYPASS
```

The noise sits before the mechanics and the output gain (routing Pre), or after the output gain (routing Post).
The tape stop (phase 3c) sits after the tape wear and before the saturation. The magnetic loss (phase 4a) sits after the codec, then space (phase 4b), then the tape filter (phase 4a).
The master section (phase 4c) sits after the tape filter and before the output gain. Output protection (phase 4c) comes after
the Dry/Wet mix, and Bypass is last. The Dry/Wet dry signal is copied after the input gain and takes the output gain. Bypass
plays the raw input, with neither gain. Magnitude changes a copy of the settings before the modules see them.

## Current state (Phase 4c)

```
Hordak-RetroLab/
├── CMakeLists.txt                  plugin (juce_add_plugin: VST3 + Standalone) and HordakTests
├── Source/
│   ├── PluginProcessor.h/.cpp      AudioProcessor; owns the APVTS, the cache and the SignalChain; reads the host tempo
│   ├── PluginEditor.h/.cpp         placeholder editor (title only)
│   ├── DSP/
│   │   ├── DspCommon.h             Rng, one-pole filters, RBJ biquad, SampleDelay (hordak::dsp)
│   │   ├── ModuleBase.h/.cpp       module contract: prepare, process, reset, latency, ON/OFF crossfade
│   │   ├── ModulationEngine.h/.cpp SmoothRandom: smooth random values for the tape modules
│   │   ├── GainStage.h             linear gain with a 20 ms ramp
│   │   ├── NoiseEngine.h/.cpp      noise generator: nine types, generated internally (a ModuleBase)
│   │   ├── TapePreamp.h/.cpp       tape preamp: soft curve, Tone, Saturation, Noise (a ModuleBase)
│   │   ├── TapeMechanics.h/.cpp    motor rumble and clicks (a ModuleBase)
│   │   ├── WowFlutter.h/.cpp       wow and flutter: a swinging delay line, synced to the tempo (a ModuleBase)
│   │   ├── StereoWidth.h/.cpp      mid/side width (a ModuleBase), and StereoImage, the same without an ON switch
│   │   ├── TapeWear.h/.cpp         level wander, dropouts, frequency loss, tape age (a ModuleBase)
│   │   ├── TapeStop.h/.cpp         the tape stop: a ring buffer read at the tape speed (not a ModuleBase)
│   │   ├── Saturation.h/.cpp       saturation: eight curves at 4× oversampling (a ModuleBase)
│   │   ├── DigitalDegradation.h/.cpp  sample-rate reduction, bit depth, jitter, hiss (a ModuleBase)
│   │   ├── Codec.h/.cpp            bandwidth lowpass and allpass smear (a ModuleBase)
│   │   ├── MagneticLoss.h/.cpp     magnetic loss: head gap, level loss, print-through, HF loss, wander, dropouts (a ModuleBase)
│   │   ├── SpaceReverb.h/.cpp      space: a Freeverb-style reverberator with seven types (a ModuleBase)
│   │   ├── TapeFilter.h/.cpp       high pass and low pass with resonance, and a tilt (a ModuleBase)
│   │   ├── AnalogDrift.h/.cpp      slow level and tone drift, with no ON switch (not a ModuleBase)
│   │   ├── MasterSection.h/.cpp    master: drive, tone, low and high cut (not a ModuleBase: no ON switch)
│   │   ├── OutputProtection.h/.cpp stereo-linked lookahead limiter at 0 dBFS (not a ModuleBase: no ON switch)
│   │   └── SignalChain.h/.cpp      the chain, in the order above, with Dry/Wet, Bypass and Magnitude
│   └── Parameters/
│       ├── ParameterIDs.h          parameter ID strings (hordak::params::id)
│       ├── ParameterLayout.h/.cpp  createLayout(): the APVTS parameter list
│       └── ParameterCache.h/.cpp   atomic reads of parameter values for processBlock
├── Tests/
│   ├── DSPTests.cpp                HordakTests: DSP infrastructure, the chain and the parameter wiring
│   ├── NoiseTests.cpp              HordakTests: the noise engine
│   ├── SaturationTests.cpp         HordakTests: the saturation module
│   ├── DigitalTests.cpp            HordakTests: the digital degradation module and the codec
│   ├── TapeTests.cpp               HordakTests: the random source, the preamp, mechanics, wear and the chain
│   ├── TapeStopTests.cpp           HordakTests: the tape stop
│   ├── MagneticLossTests.cpp       HordakTests: the magnetic loss
│   ├── TapeFilterTests.cpp         HordakTests: the tape filter
│   ├── SpaceReverbTests.cpp        HordakTests: the space reverb
│   ├── MasterTests.cpp             HordakTests: the master section and output protection
│   ├── GlobalControlsTests.cpp     HordakTests: Dry/Wet, Bypass, Magnitude and protection in the whole chain
│   └── PlaybackTests.cpp           HordakTests: wow and flutter, the stereo module, the global width, analog drift
├── Scripts/
│   └── backup.sh                   zip backup of the repository, including .git
├── Docs/
│   ├── PARAMETERS.md               parameter reference: 107 parameters, proposed IDs and ranges
│   └── reference/                  the earlier plugin's MODULES and TAPE screenshots
├── ThirdParty/JUCE/                optional JUCE checkout (git-ignored)
└── build/                          build output (git-ignored, left out of backups)
```

Planned folders, created when their code exists: `Source/UI/`, `Source/Presets/`.

Namespaces: the code is in `hordak::dsp` and `hordak::params`. The generated `JuceHeader.h` has
`using namespace juce;`, so a bare `dsp` would clash with `juce::dsp`.

## Threading and real-time rules

- `processBlock` does not allocate, take blocking mutexes, or do file I/O.
- Parameters are read through `AudioProcessorValueTreeState` raw pointers or atomic caches,
  and smoothed by the modules that use them (GainStage ramps over 20 ms).
- The host tempo is read in `processBlock` from `AudioPlayHead` and passed to the chain as a plain value.
  Without one, Sync uses its own Tempo parameter.
- `prepareToPlay` is the only place for allocation and buffer sizing.
- Denormals are suppressed with `juce::ScopedNoDenormals` in every `processBlock`.
- A module that is off is not processed. Its output is the dry signal, delayed by the module's
  latency, so the dry and wet paths stay aligned when the module switches on.

## Parameters and state

- Phase 3b: `createLayout()` registers `inputGain`, `outputGain`, the twelve noise parameters, the ten
  saturation parameters, the eleven digital degradation parameters, the five codec parameters, the eighteen
  tape preamp, wear and mechanics parameters, and the thirteen wow and flutter, stereo and global parameters
  (71 of 107, see [Docs/PARAMETERS.md](Docs/PARAMETERS.md)). Phase 3c adds the two tape stop parameters (73), and phase 4a
  adds the nine magnetic loss and five tape filter parameters (87 of 107), and phase 4b adds the twelve space parameters (99 of 107).
Phase 4c adds the eight master, protection, dry/wet, bypass and magnitude parameters (107 of 107).
- The earlier parameter IDs are not available, so the IDs are new. Sessions saved with the earlier
  version need a mapping from the earlier IDs before they restore (see [NEXT_STEPS.md](NEXT_STEPS.md)).
- State is saved as XML from `apvts.copyState()` (`copyXmlToBinary`) and restored with
  `getXmlFromBinary` and `replaceState`. Preset versioning comes with the preset system.

## Processing components

| Component | Files | Phase |
|---|---|---|
| Input and output gain | `Source/DSP/GainStage.h`, `Source/DSP/SignalChain.*` | 2a (done) |
| Noise generator | `Source/DSP/NoiseEngine.*` | 2b (done) |
| Saturation (8 types, oversampled) | `Source/DSP/Saturation.*` | 2c (done) |
| IN/OUT metering | `Source/UI/MeterComponent.*` (planned) | 5, not started |
| Digital degradation and Codec | `Source/DSP/DigitalDegradation.*`, `Source/DSP/Codec.*` | 2d (done) |
| Modulation/randomness source (SmoothRandom) | `Source/DSP/ModulationEngine.*` | 3a (done) |
| Tape preamp | `Source/DSP/TapePreamp.*` | 3a (done) |
| Tape mechanics | `Source/DSP/TapeMechanics.*` | 3a (done) |
| Tape wear | `Source/DSP/TapeWear.*` | 3a (done) |
| Wow/flutter | `Source/DSP/WowFlutter.*` | 3b (done) |
| Stereo width (module and global) | `Source/DSP/StereoWidth.*` | 3b (done) |
| Analog drift | `Source/DSP/AnalogDrift.*` | 3b (done) |
| Tape stop (buffered) | `Source/DSP/TapeStop.*` | 3c (done) |
| Space (reverb) | `Source/DSP/SpaceReverb.*` | 4b (done) |
| Magnetic / loss | `Source/DSP/MagneticLoss.*` | 4a (done) |
| Tape filter | `Source/DSP/TapeFilter.*` | 4a (done) |
| Master section (drive, tone, cuts) | `Source/DSP/MasterSection.*` | 4c (done) |
| Output protection | `Source/DSP/OutputProtection.*` | 4c (done) |
| Dry/Wet, Bypass, Magnitude | `Source/DSP/SignalChain.*` | 4c (done) |
| UI | `Source/UI/*` | 5 |
| Presets | `Source/Presets/*` | not yet scheduled |

The tape stop is not a `ModuleBase`. Its switch restarts the tape instead of bypassing it, so the module runs whether the switch is on or off. The master section and output protection are not `ModuleBase`s either, because they have no ON switch.

The file layout follows the master specification. It is adjusted when a reason is recorded in
[DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md).
