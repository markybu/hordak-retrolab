# Architecture

## Signal chain (target design)

```
INPUT → PREAMP → NOISE → TAPE MECHANICS → WOW/FLUTTER → DISTORT → DIGITAL
      → MAGNETIC/LOSS → SPACE → FILTER → OUTPUT
```

Global sections wrap the chain: MAGNITUDE, DRY/WET, input and output gain, stereo width,
global drive, analog drift, global tone, and master low and high cut. TAPE STOP and TAPE WEAR
are dedicated tape-section processors. Each module has its own ON/OFF, amount control and
processor.

Modules are independent processors behind one interface. The chain order is stored as data,
so reordering later does not require rewriting the DSP engine.

This section is the target design. In code today (Phase 3a), these run in one fixed order:

```
INPUT GAIN → PREAMP → NOISE (Pre) → MECHANICS → WEAR → SATURATION → DIGITAL → CODEC → OUTPUT GAIN → NOISE (Post)
```

The noise sits before the mechanics and the output gain (Routing Pre), or after the output gain (Routing Post).
Wow and flutter (phase 3b) goes between the mechanics and the wear. Tape stop (phase 3c) goes before the
saturation. The other modules join in the order of the target design.

## Current state (Phase 3a)

```
Hordak-RetroLab/
├── CMakeLists.txt                  plugin (juce_add_plugin: VST3 + Standalone) and HordakTests
├── Source/
│   ├── PluginProcessor.h/.cpp      AudioProcessor; owns the APVTS, the cache and the SignalChain
│   ├── PluginEditor.h/.cpp         placeholder editor (title only)
│   ├── DSP/
│   │   ├── DspCommon.h             Rng, one-pole filters, RBJ biquad, SampleDelay (hordak::dsp)
│   │   ├── ModuleBase.h/.cpp       module contract: prepare, process, reset, latency, ON/OFF crossfade
│   │   ├── ModulationEngine.h/.cpp SmoothRandom: smooth random values for the tape modules
│   │   ├── GainStage.h             linear gain with a 20 ms ramp
│   │   ├── NoiseEngine.h/.cpp      noise generator: nine types, generated internally (a ModuleBase)
│   │   ├── TapePreamp.h/.cpp       tape preamp: soft curve, Tone, Saturation, Noise (a ModuleBase)
│   │   ├── TapeMechanics.h/.cpp    motor rumble and clicks (a ModuleBase)
│   │   ├── TapeWear.h/.cpp         level wander, dropouts, frequency loss, tape age (a ModuleBase)
│   │   ├── Saturation.h/.cpp       saturation: eight curves at 4× oversampling (a ModuleBase)
│   │   ├── DigitalDegradation.h/.cpp  sample-rate reduction, bit depth, jitter, hiss (a ModuleBase)
│   │   ├── Codec.h/.cpp            bandwidth lowpass and allpass smear (a ModuleBase)
│   │   └── SignalChain.h/.cpp      the chain, in the order above
│   └── Parameters/
│       ├── ParameterIDs.h          parameter ID strings (hordak::params::id)
│       ├── ParameterLayout.h/.cpp  createLayout(): the APVTS parameter list
│       └── ParameterCache.h/.cpp   atomic reads of parameter values for processBlock
├── Tests/
│   ├── DSPTests.cpp                HordakTests: DSP infrastructure, the chain and the parameter wiring
│   ├── NoiseTests.cpp              HordakTests: the noise engine
│   ├── SaturationTests.cpp         HordakTests: the saturation module
│   ├── DigitalTests.cpp            HordakTests: the digital degradation module and the codec
│   └── TapeTests.cpp               HordakTests: the random source, the preamp, mechanics, wear and the chain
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
- `prepareToPlay` is the only place for allocation and buffer sizing.
- Denormals are suppressed with `juce::ScopedNoDenormals` in every `processBlock`.
- A module that is off is not processed. Its output is the dry signal, delayed by the module's
  latency, so the dry and wet paths stay aligned when the module switches on.

## Parameters and state

- Phase 3a: `createLayout()` registers `inputGain`, `outputGain`, the twelve noise parameters, the ten
  saturation parameters, the eleven digital degradation parameters, the five codec parameters and the
  eighteen tape preamp, wear and mechanics parameters (58 of 107, see [Docs/PARAMETERS.md](Docs/PARAMETERS.md)).
  The other parameters are registered as their modules are added.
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
| Wow/flutter | `Source/DSP/WowFlutter.*` | 3b |
| Stereo width | `Source/DSP/StereoWidth.*` | 3b |
| Tape stop (buffered) | `Source/DSP/TapeStop.*` | 3c |
| Space / reverb | `Source/DSP/SpaceEngine.*` | 4 |
| Magnetic / loss | `Source/DSP/MagneticLoss.*` | 4 |
| Tape filter | `Source/DSP/FilterEngine.*` | 4 |
| UI | `Source/UI/*` | 5 |
| Presets | `Source/Presets/*` | not yet scheduled |

The file layout follows the master specification. It is adjusted when a reason is recorded in
[DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md).
