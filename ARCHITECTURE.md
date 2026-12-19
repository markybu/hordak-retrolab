# Architecture

## Signal chain (target design)

```
INPUT → PREAMP → NOISE → TAPE MECHANICS → WOW/FLUTTER → DISTORT → DIGITAL
      → MAGNETIC/LOSS → DELAY → SPACE → FILTER → COMPRESSOR → OUTPUT
```

Global sections wrap the chain: MAGNITUDE, DRY/WET, input and output gain, stereo width, global drive, analog drift, global tone, and master low and high cut. TAPE STOP and TAPE WEAR are dedicated tape-section processors. Each module has its own ON/OFF, amount control and processor.

Modules are independent processors behind one interface. The chain order is stored as data, so reordering later does not require rewriting the DSP engine.

This section is the target design. In code today, these run in one fixed order:

```
INPUT GAIN → VINYL → PREAMP → NOISE (Pre) → MECHANICS → WOW/FLUTTER → STEREO → WEAR → TAPE STOP → SATURATION → DIGITAL → CODEC
           → MAGNETIC LOSS → DELAY → SPACE → TAPE FILTER → COMPRESSOR → MASTER (drive, tone, low cut, high cut) → OUTPUT GAIN → NOISE (Post)
           → ANALOG DRIFT → GLOBAL STEREO WIDTH → DRY/WET MIX → OUTPUT PROTECTION → BYPASS
```

- The noise sits before the mechanics and the output gain (routing Pre), or after the output gain (routing Post).
- The vinyl section (phase 5) sits after the input gain and before the preamp, on the wet path only. The dry signal of Dry/Wet is
  taken after the input gain, before the vinyl section, and delayed by the whole pre-mix latency, so the two stay aligned. The
  vinyl gains change only the wet level.
- The tape stop (phase 3c) sits after the tape wear and before the saturation. The magnetic loss (phase 4a) sits after the codec,
  then the delay (phase 4d), then space (phase 4b), then the tape filter (phase 4a).
- The tape compressor (phase 4e) sits after the tape filter and before the master section. It adds no latency.
- The master section (phase 4c) sits after the compressor and before the output gain. Output protection (phase 4c) comes after the
  Dry/Wet mix, and Bypass is last. The Dry/Wet dry signal is copied after the input gain and takes the output gain. Bypass plays the
  raw input, with neither gain. Magnitude changes a copy of the settings before the modules see them. It also scales the vinyl section's noise, wear, dust, scratch, warp and stereo amounts.
- The envelope follower (phase 5) reads the input level, with an attack of 5 ms and a release of 200 ms. It ducks the wet share of
  the Dry/Wet mix and the noise amount by (1 − depth × envelope). At depth 0 nothing changes.

## Current state (Phase 7)

```
Hordak-RetroLab/
├── CMakeLists.txt                  plugin (juce_add_plugin: VST3 + Standalone) and HordakTests
├── Source/
│   ├── PluginProcessor.h/.cpp      AudioProcessor: owns the APVTS, the cache, the SignalChain, the MIDI learn and the snapshots
│   │                               (both in Parameters/); reads the host tempo; reports the meter peaks and modulation rates
│   ├── PluginEditor.h/.cpp         the window: arranges the top bar, meters, pages, global bar and footer; the 30 Hz timer;
│   │                               MIDI learn forwarding; zoom; the Standalone window icon
│   ├── DSP/
│   │   ├── DspCommon.h             Rng, one-pole filters, RBJ biquad, SampleDelay (hordak::dsp)
│   │   ├── ModuleBase.h/.cpp       module contract: prepare, process, reset, latency, ON/OFF crossfade
│   │   ├── ModulationEngine.h/.cpp SmoothRandom: smooth random values for the tape modules; EnvelopeFollower (phase 5)
│   │   ├── GainStage.h             linear gain with a 20 ms ramp
│   │   ├── NoiseEngine.h/.cpp      noise generator: nine types, generated internally (a ModuleBase); the vinyl crackle and surface types
│   │   ├── VinylEngine.h/.cpp      the vinyl section: surface, crackle, hum, warp, spin-down, year and RPM bandwidth, groove
│   │   │                           crosstalk, gains (phase 5; not a ModuleBase)
│   │   ├── VinylSettings.h         the vinyl settings as plain values, with their defaults, the RPM choices and the Spin Down stop (`vinylSpinLengthIndex`, `vinylSpinTempoBpm`, `vinylSpinTrigger`)
│   │   ├── TapePreamp.h/.cpp       tape preamp: soft curve, Tone, Saturation, Noise (a ModuleBase)
│   │   ├── TapeMechanics.h/.cpp    motor rumble and clicks (a ModuleBase)
│   │   ├── WowFlutter.h/.cpp       wow and flutter: a swinging delay line, synced to the tempo (a ModuleBase)
│   │   ├── StereoWidth.h/.cpp      mid/side width (a ModuleBase), and StereoImage, the same without an ON switch
│   │   ├── TapeWear.h/.cpp         level wander, dropouts, frequency loss, tape age (a ModuleBase)
│   │   ├── TapeStop.h/.cpp         the tape stop: a ring buffer read at the tape speed (not a ModuleBase); `tapeStopSeconds` and `tapeStopRestartSeconds`, which the machine shares
│   │   ├── Saturation.h/.cpp       saturation: eight curves at 4× oversampling (a ModuleBase)
│   │   ├── DigitalDegradation.h/.cpp  sample-rate reduction, bit depth, jitter, hiss (a ModuleBase)
│   │   ├── Codec.h/.cpp            bandwidth lowpass and allpass smear (a ModuleBase)
│   │   ├── MagneticLoss.h/.cpp     magnetic loss: head gap, level loss, print-through, HF loss, wander, dropouts (a ModuleBase)
│   │   ├── SpaceReverb.h/.cpp      space: a Freeverb-style reverberator with seven types (a ModuleBase)
│   │   ├── TapeDelay.h/.cpp        tape delay: three voices (60s, 70s, Dub), tempo sync, the repeats fed back (a ModuleBase)
│   │   ├── TapeFilter.h/.cpp       high pass and low pass with resonance, and a tilt (a ModuleBase)
│   │   ├── TapeCompressor.h/.cpp   tape compressor: RMS or peak detector, soft knee, makeup, tape drive and mix (a ModuleBase)
│   │   ├── StageLevels.h/.cpp      the output level of each metered stage, averaged over about 30 ms, for the VU meters (not a ModuleBase)
│   │   ├── StereoCorrelation.h/.cpp  the stereo correlation of the output, from -1 to +1, averaged over about 0.3 s (not a ModuleBase)
│   │   ├── AnalogDrift.h/.cpp      slow level and tone drift, with no ON switch (not a ModuleBase)
│   │   ├── MasterSection.h/.cpp    master: drive, tone, low and high cut (not a ModuleBase: no ON switch)
│   │   ├── OutputProtection.h/.cpp stereo-linked lookahead limiter at 0 dBFS (not a ModuleBase: no ON switch)
│   │   └── SignalChain.h/.cpp      the chain, in the order above, with the vinyl section, the envelope follower, Dry/Wet,
│   │                               Bypass and Magnitude
│   ├── Parameters/
│   │   ├── ParameterIDs.h          parameter ID strings (hordak::params::id)
│   │   ├── ParameterLayout.h/.cpp  createLayout(): the APVTS parameter list (140 parameters)
│   │   ├── ParameterCache.h/.cpp   atomic reads of parameter values for processBlock
│   │   ├── PresetFile.h/.cpp       the user presets in a file: the sound parameters as XML, without the performance controls (presetFile)
│   │   ├── PluginState.h/.cpp      the saved state (hordak::state): parameters, the A and B snapshots, the active slot, the MIDI
│   │   │                           assignments; morphParameters
│   │   ├── MidiLearn.h/.cpp        the MIDI learn (hordak::midi): the controller of each parameter; handle() runs on the audio thread
│   │   └── SnapshotController.h/.cpp  the A and B snapshots and the morph (hordak::state), on the message thread
│   └── UI/                         the interface (hordak::ui; phase 5, plugin only where noted)
│       ├── HordakLookAndFeel.h/.cpp  the palette (copper for MODULES and TAPE, sepia for VINYL), knobs, buttons, tabs, combo boxes
│       ├── CustomKnob.h/.cpp       a knob with its tooltip, the pulsing modulation ring and the MIDI learn menu;
│       │                           MidiLearnTarget, the interface the knobs talk to
│       ├── HardwareSwitch.h/.cpp   the ON, TAPE and VINYL push-buttons: a steel bezel around a dark well, and a cap that sinks and lights when on (a Button)
│       ├── ControlLayout.h/.cpp    what each page shows: its modules, each with its controls in one row (data only)
│       ├── ControlFormat.h/.cpp    the text shown for each value
│       ├── ModuleCard.h/.cpp       one module, a rack unit: its name and ON switch at the left, its controls in one row, and on MODULES a VU meter at the right end (with a valve beside it on the three tube modules)
│       ├── VuMeter.h/.cpp           the VU meter of a MODULES unit: a cream face and a needle with 65 ms ballistics (a Component)
│       ├── ValveLamp.h/.cpp         the valve beside the VU meter of a tube module (SATURATION, PREAMP, COMPRESSOR): an exposed glass valve that warms up and cools down (a Component)
│       ├── PanelBase.h/.cpp        a page: its eight units (the modules, then blank panels, or a component that fills the units left over), dimmed when bypassed, the page background
│       ├── RackFaceplate.h/.cpp    the rack look of the units, the global bar and the blank panels: the metal, the brushed texture, the ears and screws, for one unit or a block of units
│       ├── RackLayout.h            the rack's sizes, from the window width: a unit's height (1.75 inch), the meters, the tabs, the window height (header only)
│       ├── ModulesPanel.h          the MODULES page (a PanelBase)
│       ├── TapePanel.h             the TAPE page (a PanelBase)
│       ├── VinylPanel.h            the VINYL page (a PanelBase), with the machine in its six lower units
│       ├── MachinePanel.h/.cpp     the VINYL machine: the tape deck (reels, head, counter) and the turntable (platter, tonearm)
│       ├── MachineMotion.h         the machine's motion, apart from the painting (header only)
│       ├── ControlPages.h/.cpp     the three pages in a juce::TabbedComponent
│       ├── MeterComponent.h/.cpp   the IN and OUT meters; MeterBallistics.h, the fall of the peaks
│       ├── CorrelationMeter.h/.cpp  the stereo correlation bar under the OUT meter (a Component)
│       ├── GlobalBar.h/.cpp        the seven global knobs
│       ├── TopBar.h/.cpp           the top bar (plugin only): the Hordak Records logo, the title, the factory presets, SAVE and OPEN for preset files, A, B and BYPASS
│       ├── PresetBrowser.h/.cpp    the A and B buttons (plugin only; they use the processor's snapshots)
│       ├── FactoryPresetBrowser.h/.cpp  the factory preset list, with previous and next arrows (takes the parameters, so the tests build it too)
│       ├── FooterBar.h/.cpp        copy A → B and B → A, the morph slider, Clear MIDI Map, zoom and fit (plugin only)
│       └── SnapshotSlots.h         the A and B slot logic, as a template with no JUCE dependency, so it is testable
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
│   ├── TapeDelayTests.cpp          HordakTests: the tape delay
│   ├── CompressorTests.cpp         HordakTests: the tape compressor
│   ├── MeterTests.cpp              HordakTests: the stage levels, the VU meter and the valve lamp
│   ├── MasterTests.cpp             HordakTests: the master section and output protection
│   ├── GlobalControlsTests.cpp     HordakTests: Dry/Wet, Bypass, Magnitude and protection in the whole chain
│   ├── PlaybackTests.cpp           HordakTests: wow and flutter, the stereo module, the global width, analog drift
│   ├── VinylTests.cpp              HordakTests: the vinyl engine and the envelope follower (phase 5)
│   ├── ParameterTests.cpp          HordakTests: the vinyl parameters, preset compatibility, the morph and the state (phase 5)
│   ├── PresetTests.cpp             HordakTests: the factory presets (phase 7)
│   ├── MidiLearnTests.cpp          HordakTests: the MIDI learn (phase 6)
│   ├── SnapshotControllerTests.cpp HordakTests: the A and B snapshots and the morph (phase 6)
│   └── UiTests.cpp                 HordakTests: the controls, the pages, the tabs at four scales, the snapshot slots (phase 5)
├── Resources/                      the Hordak Records logo (compiled into the plugin by juce_add_binary_data), and its icon sizes, 1024 and 256 px (ICON_BIG and ICON_SMALL)
├── Scripts/
│   └── backup.sh                   zip backup of the repository, including .git
├── Docs/
│   ├── PARAMETERS.md               parameter reference: 140 parameters, proposed IDs and ranges
│   └── reference/                  the earlier plugin's MODULES and TAPE screenshots
├── .github/workflows/build.yml     GitHub Actions: Windows build on each push to main, macOS on demand; unit tests; plugin kept as a download
├── ThirdParty/JUCE/                optional JUCE checkout (git-ignored)
└── build/                          build output (git-ignored, left out of backups)
```

`Source/Presets/` holds the factory presets (phase 7): `FactoryPresets.h/.cpp`, with the eighteen presets (Clean / Default first, then the groups Master, Instruments, Analog tape, Lo-fi and Delay; Cola de fita is the last of the Analog tape group) and `applyPreset`, which loads one.

Namespaces: the code is in `hordak::dsp`, `hordak::params`, `hordak::state` and `hordak::ui`. The generated `JuceHeader.h` has
`using namespace juce;`, so a bare `dsp` would clash with `juce::dsp`.

## Interface (phase 5)

- `PluginEditor` sets the LookAndFeel on the window, so every child inherits it. It creates the tooltip window, the top bar, the
  IN and OUT meters, the three pages, the global bar and the footer. It arranges them from the window's width (`RackLayout.h`): the top
  bar 6 % of the width high, the footer 2.1 %, and the meters 5.5 % of the width each, at the sides. The rack is the width between
  the meters. The global unit, one rack unit high, sits under the rack, and the pages take the rest above it. The window's height is
  the one the rack needs at its width: 1043 px at the 1200 px design width.
- In the Standalone app only, the timer also gives the window its icon (the 256 px logo) once the window exists. A plugin inside a
  host leaves the host's window alone.
- A timer at 30 Hz pushes the meter peaks into the meters, moves the VU needles and valves of the MODULES page from the stage levels, sets the dim state of the pages from BYPASS, refreshes the top bar, the
  footer and the knobs' tooltips, and gives each modulated knob its pulse rate from the DSP.
- Each page is a `PanelBase` of eight rack units. A unit is 1.75 inch (44.45 mm) high over the 19-inch (482.6 mm) width of the rack,
  so its height follows the rack's width. A module fills one unit, the units left over are blank panels, and a module's controls
  share the unit's width by their weights. The only fixed sizes are the minimum text heights and the knob cap, and both scale with
  the window width (1200 px is the design width).
- The window keeps free resizing. The zoom buttons (100 %, 125 %, 150 %) set the size; "Ajustar à janela" keeps the width and sets
  the height from the layout's proportions.
- The VINYL page's six units under SURFACE and RECORD are one machine (`MachinePanel`): a tape deck at the left (60 % of the width between the ears) and a turntable at the right. It shows motion only. On each tick it reads the RECORD's RPM and Spin Down, the TAPE STOP switch and its length, and the host tempo. It turns its parts on the DSP's curves and times: the platter's brake takes the Spin Down stop (`vinylSpinLengthIndex` at `vinylSpinTempoBpm`, 4 s), the restart takes `tapeStopRestartSeconds` (0.5 s), and the reels stop over `tapeStopSeconds` at the host tempo (120 BPM when none). The tonearm moves with a time constant of 0.3 s. The counter counts the tape's travel, and a click on it sets it to zero. The motion is in `MachineMotion.h`, apart from the painting, so the tests can check it. The machine keeps its time while its page is hidden.

## Threading and real-time rules

- `processBlock` does not allocate, take blocking mutexes, or do file I/O.
- Parameters are read through `AudioProcessorValueTreeState` raw pointers or atomic caches, and smoothed by the modules that use
  them (GainStage ramps over 20 ms).
- The host tempo is read in `processBlock` from `AudioPlayHead` and passed to the chain as a plain value.
  Without one, Sync uses its own Tempo parameter.
- `prepareToPlay` is the only place for allocation and buffer sizing. The vinyl engine follows the same rule: `prepare()`
  allocates, and `setSettings()` and `process()` do not.
- Denormals are suppressed with `juce::ScopedNoDenormals` in every `processBlock`, and in the vinyl engine's `process()`.
- A module that is off is not processed. Its output is the dry signal, delayed by the module's latency, so the dry and wet paths
  stay aligned when the module switches on.
- The host tempo is also published as an atomic (`hostTempoBpm`, read by `getHostTempoBpm()`) for the machine's picture. Nothing on the audio thread reads it.
- MIDI learn and the meters talk to the interface through atomics. `MidiLearn::handle` (called from `processBlock`) writes `learningIndex` and `controllerTargets` (one
  slot per controller). `processBlock` writes `inputPeak`, `outputPeak`, the output's correlation (`StereoCorrelation`) and `modulationRates`, and the editor's timer reads them. A controller message
  sets its parameter with `setValueNotifyingHost`. The parameters it can reach are fixed in an array at construction.
- The stage levels of the VU meters are atomics too: the chain writes one per metered stage in each block (`StageLevels`), and the editor's timer reads them through `getStageMeanSquare()`.
- The morph and the snapshot copies run on the message thread. They write the parameters from the stored snapshots. The audio
  thread reads only the parameters, never the snapshots.

## Parameters and state

- Phase 3b: `createLayout()` registers `inputGain`, `outputGain`, the twelve noise parameters, the ten saturation parameters, the
  eleven digital degradation parameters, the five codec parameters, the eighteen tape preamp, wear and mechanics parameters, and the
  thirteen wow and flutter, stereo and global parameters (71 of 107, see [Docs/PARAMETERS.md](Docs/PARAMETERS.md)). Phase 3c adds
  the two tape stop parameters (73), phase 4a adds the nine magnetic loss and five tape filter parameters (87), phase 4b adds the
  twelve space parameters (99), and phase 4c adds the eight master, protection, dry/wet, bypass and magnitude parameters (107).
- Phase 4d adds the ten tape delay parameters (117).
- Phase 5 adds the twelve vinyl parameters and the envelope follower amount: 130 in all.
- Phase 4e adds the ten tape compressor parameters: 140 in all.
- The state is written as XML and read back from it. The root is `HORDAK_STATE`. It holds `PARAMETERS` (the APVTS state), two
  `SNAPSHOT` elements for A and B (each with its own `PARAMETERS`), the active slot, and `MIDI_CC` with one `ASSIGN` element per
  controller assignment. A file whose root is `PARAMETERS`, the form used before Phase 5, is read as parameters only. The new
  parameters take their defaults, and both snapshots hold the loaded settings.
- Restoring a snapshot, or the state, copies the tree before it is given to `replaceState`, so the stored snapshots never share
  nodes with the live parameters.
- `hordak::state::morphParameters` sets each parameter to the linear interpolation between the two snapshots. Discrete parameters
  are rounded. The bypass is left out.
- The earlier parameter IDs are not available, so the IDs are new. Sessions saved with the earlier version need a mapping from the
  earlier IDs before they restore (see [NEXT_STEPS.md](NEXT_STEPS.md)).

## Processing components

| Component | Files | Phase |
|---|---|---|
| Input and output gain | `Source/DSP/GainStage.h`, `Source/DSP/SignalChain.*` | 2a (done) |
| Noise generator | `Source/DSP/NoiseEngine.*` | 2b (done) |
| Saturation (8 types, oversampled) | `Source/DSP/Saturation.*` | 2c (done) |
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
| Tape delay (60s, 70s, Dub; tempo sync) | `Source/DSP/TapeDelay.*` | 4d (done) |
| Tape compressor (RMS or peak detector, soft knee) | `Source/DSP/TapeCompressor.*` | 4e (done) |
| VU meters, valves and stage levels | `Source/DSP/StageLevels.*`, `Source/UI/VuMeter.*`, `Source/UI/ValveLamp.*` | 4e (done) |
| Stereo correlation meter | `Source/DSP/StereoCorrelation.*`, `Source/UI/CorrelationMeter.*` | 2026-12-18 (done) |
| User presets in a file | `Source/Parameters/PresetFile.*`, `Source/UI/TopBar.*` | 2026-12-18 (done) |
| Magnetic / loss | `Source/DSP/MagneticLoss.*` | 4a (done) |
| Tape filter | `Source/DSP/TapeFilter.*` | 4a (done) |
| Master section (drive, tone, cuts) | `Source/DSP/MasterSection.*` | 4c (done) |
| Output protection | `Source/DSP/OutputProtection.*` | 4c (done) |
| Dry/Wet, Bypass, Magnitude | `Source/DSP/SignalChain.*` | 4c (done) |
| Vinyl section | `Source/DSP/VinylEngine.*`, `Source/DSP/VinylSettings.h` | 5 (done) |
| Envelope follower | `Source/DSP/ModulationEngine.*` | 5 (done) |
| Interface (tabs, pages, meters, bars, footer) | `Source/UI/*`, `Source/PluginEditor.*`, `Source/PluginProcessor.*` | 5 (done) |
| Snapshots, morph and MIDI learn | `Source/Parameters/PluginState.*`, `Source/Parameters/SnapshotController.*`, `Source/Parameters/MidiLearn.*`, `Source/UI/SnapshotSlots.h`, `Source/PluginProcessor.*` | 5 (done); moved out of the processor in 6 |
| Factory presets and their browser | `Source/Presets/FactoryPresets.*`, `Source/UI/FactoryPresetBrowser.*` | 7 (done) |
| Rack units (1U modules, blank panels, global unit) | `Source/UI/RackLayout.h`, `Source/UI/RackFaceplate.*`, `Source/UI/ModuleCard.*`, `Source/UI/PanelBase.*`, `Source/UI/GlobalBar.*` | 7 (done) |
| VINYL machine (tape deck, turntable) | `Source/UI/MachinePanel.*`, `Source/UI/MachineMotion.h` | 7 (done) |
| Presets saved to files | (none yet) | not yet scheduled |

The tape stop is not a `ModuleBase`. Its switch restarts the tape instead of bypassing it, so the module runs whether the switch is on or off. The master section and output protection are not `ModuleBase`s either, because they have no ON switch. The vinyl engine is not a `ModuleBase` for the same reason: it is a section with its own settings and a fixed latency, and it has no ON switch. Its latency is 336 samples at 48 kHz (the wow and flutter's 240 plus the tape stop's 96), the same whatever the settings.

The file layout follows the master specification. It is adjusted when a reason is recorded in
[DEVELOPMENT_LOG.md](DEVELOPMENT_LOG.md).
