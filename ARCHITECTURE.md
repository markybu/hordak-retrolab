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

This section is the target design. In code today, only input and output gain run in the chain
(Phase 2a), in a fixed order.

## Current state (Phase 2a)

```
Hordak-RetroLab/
├── CMakeLists.txt                  plugin (juce_add_plugin: VST3 + Standalone) and HordakTests
├── Source/
│   ├── PluginProcessor.h/.cpp      AudioProcessor; owns the APVTS and the SignalChain
│   ├── PluginEditor.h/.cpp         placeholder editor (title only)
│   ├── DSP/
│   │   ├── DspCommon.h             Rng, one-pole filters, RBJ biquad, SampleDelay (hordak::dsp)
│   │   ├── ModuleBase.h/.cpp       module contract: prepare, process, reset, latency, ON/OFF crossfade
│   │   ├── GainStage.h             linear gain with a 20 ms ramp
│   │   └── SignalChain.h/.cpp      runs the stages; input and output gain
│   └── Parameters/
│       ├── ParameterIDs.h          parameter ID strings (hordak::params::id)
│       ├── ParameterLayout.h/.cpp  createLayout(): the APVTS parameter list
│       └── ParameterCache.h/.cpp   atomic reads of parameter values for processBlock
├── Tests/
│   └── DSPTests.cpp                HordakTests: 27 suites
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
  and smoothed on the audio thread.
- `prepareToPlay` is the only place for allocation and buffer sizing.
- Denormals are suppressed with `juce::ScopedNoDenormals` in every `processBlock`.
- A module that is off is not processed. Its output is the dry signal, delayed by the module's
  latency, so the dry and wet paths stay aligned when the module switches on.

## Parameters and state

- Phase 2a: `createParameterLayout()` registers `inputGain` and `outputGain`. The other parameters
  (107 in total, see [Docs/PARAMETERS.md](Docs/PARAMETERS.md)) are registered as their modules are
  added.
- The earlier parameter IDs are not available, so the IDs are new. Sessions saved with the earlier
  version need a mapping from the earlier IDs before they restore (see
  [NEXT_STEPS.md](NEXT_STEPS.md)).
- State is saved as XML from `apvts.copyState()` (`copyXmlToBinary`) and restored with
  `getXmlFromBinary` and `replaceState`. Preset versioning comes with the preset system.

## Processing components

| Component | Files | Phase |
|---|---|---|
| Input and output gain | `Source/DSP/GainStage.h`, `Source/DSP/SignalChain.*` | 2a (done) |
| IN/OUT metering | `Source/PluginProcessor.cpp` (planned) | 2, not started |
| Noise generator | `Source/DSP/NoiseEngine.*` | 2b |
| Saturation (8 types, oversampled) | `Source/DSP/Saturation.*` | 2c |
| Digital degradation and Codec | `Source/DSP/DigitalDegradation.*` | 2d |
| Tape preamp, mechanics, wear | `Source/DSP/TapeEngine.*` | 3 |
| Wow/flutter | `Source/DSP/WowFlutter.*` | 3 |
| Tape stop (buffered) | `Source/DSP/TapeStop.*` | 3 |
| Stereo width | `Source/DSP/TapeEngine.*` | 3 |
| Modulation/randomness engine | `Source/DSP/ModulationEngine.*` | 3 |
| Space / reverb | `Source/DSP/SpaceEngine.*` | 4 |
| Magnetic / loss | `Source/DSP/MagneticLoss.*` | 4 |
| Tape filter | `Source/DSP/FilterEngine.*` | 4 |
| UI | `Source/UI/*` | 5 |
| Presets | `Source/Presets/*` | 5/8 |

The file layout follows the master specification. It is adjusted when a reason is recorded in
[DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md).
