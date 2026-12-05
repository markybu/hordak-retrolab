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

This section is the target design. Only Phase 1 exists in code today.

## Current state (Phase 1)

```
Hordak-RetroLab/
├── CMakeLists.txt               juce_add_plugin target (VST3 + Standalone), JUCE 9.0.5
├── .gitignore
├── Source/
│   ├── PluginProcessor.h/.cpp   AudioProcessor; owns the APVTS; stereo pass-through
│   └── PluginEditor.h/.cpp      placeholder editor (title only)
├── Scripts/
│   └── backup.sh                zip backup of the repository, including .git
├── Tests/                       empty (unit and host tests, Phase 6)
├── Docs/                        empty (user documentation, Phase 7)
├── ThirdParty/JUCE/             optional JUCE checkout (git-ignored)
└── build/                       build output (git-ignored, left out of backups)
```

Planned folders, created when their code exists: `Source/DSP/`, `Source/UI/`, `Source/Presets/`.

## Threading and real-time rules

- `processBlock` does not allocate, take blocking mutexes, or do file I/O.
- Parameters are read through `AudioProcessorValueTreeState` raw pointers or atomic caches,
  and smoothed on the audio thread.
- `prepareToPlay` is the only place for allocation and buffer sizing.
- Denormals are suppressed with `juce::ScopedNoDenormals` in every `processBlock`.

## Parameters and state

- Phase 1: `createParameterLayout()` returns an empty layout. Phase 2 registers the documented
  parameters there. The parameter IDs and ranges must match the earlier design so saved
  sessions can be restored. See [NEXT_STEPS.md](NEXT_STEPS.md).
- State is saved as XML from `apvts.copyState()` (`copyXmlToBinary`) and restored with
  `getXmlFromBinary` and `replaceState`. Preset versioning comes with the preset system.

## Planned processing components (not yet implemented)

| Component | Files (planned) | Phase |
|---|---|---|
| Input/output stages, metering | `Source/PluginProcessor.cpp` | 2 |
| Noise generator | `Source/DSP/NoiseEngine.*` | 2 |
| Saturation (8 types, oversampled) | `Source/DSP/Saturation.*` | 2 |
| Digital degradation | `Source/DSP/DigitalDegradation.*` | 2 |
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
