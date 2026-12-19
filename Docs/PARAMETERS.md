# Parameter reference

The parameter list of HORDAK RETROLAB, rebuilt from the two screenshots of the earlier plugin. They are kept in this repository:

- [`reference/ui-modules-tab.png`](reference/ui-modules-tab.png): MODULES tab
- [`reference/ui-tape-tab.png`](reference/ui-tape-tab.png): TAPE tab

The screenshots show each control, its label, and the value it displayed. They do not show parameter IDs, exact ranges, or full choice lists. Those are marked **proposed** below.

## Count

106 controls plus global bypass make **107 parameters**. The earlier architecture document also gave 107, including global bypass, so this list matches the earlier plugin.

Phase 4d adds the ten tape delay parameters, and phase 5 adds 13: the twelve VINYL controls and the envelope follower amount. Phase 4e adds the ten tape compressor parameters. With them the layout registered 140 parameters. On 2026-12-18 the Spin Length choice was added, so the layout registers **141 parameters**. The delay, the compressor and these 13 are not on the screenshots, which show only the MODULES and TAPE tabs.

The A and B buttons and the IN/OUT meters on the screenshots are not parameters and are not counted.

## Compatibility

The IDs below are new. The earlier IDs are not in the project folder or in the transcript. A session or preset saved with the earlier plugin will not restore its values until the IDs are mapped. If a session saved with the earlier plugin still exists, its saved state may contain the old IDs. Reading one would confirm them.

## Conventions

- **ID**: camel case with a module prefix. IDs are part of saved state. Do not rename one after a release.
- **Type**: `float`, `bool` (toggle, or module ON), `choice` (combo box).
- **Shown**: the value on the screenshot. These values are treated as the defaults; the owner should confirm them.
- **Range**: not visible in the screenshots. A range given here is **proposed**: percent is 0 to 100 %, and filter cutoffs run from 20 Hz to 20 kHz.
- **Phase**: the phase in which the control is registered in `ParameterLayout`. See [NEXT_STEPS.md](../NEXT_STEPS.md).
- **Module ON**: the LED at the top right of each module header. It is unlit in both screenshots, so the proposed default is off.

## Summary by phase

| Phase | Parameters | Contents |
|---|---|---|
| 2a | 2 | Input and output gain (registered now) |
| 2b | 12 | Noise (registered now) |
| 2c | 10 | Saturation (registered now) |
| 2d | 16 | Digital degradation (11) and Codec (5) |
| 3a | 18 | Preamp (7), Wear (6), Mechanics (5) |
| 3b | 13 | Wow & Flutter (8), Stereo (3), Stereo Width (global, 1), Analog Drift (1). Registered now |
| 3c | 2 | Tape Stop (2). Registered now |
| 4a | 14 | Magnetic/Loss (9), Tape Filter (5). Registered now |
| 4b | 12 | Space (12) |
| 4c | 8 | Master (5), Magnitude, Dry/Wet, Bypass (3) |
| 4d | 10 | Tape delay (10). Registered now |
| 4e | 10 | Tape compressor (10). Registered now |
| 5 | 13 | Vinyl (12), Envelope follower (1). Registered now |
| 5b | 1 | Vinyl Spin Length (1), added 2026-12-18. Registered now |
| **Total** | **141** | |

## Global

| Control (as shown) | ID | Type | Shown | Phase | Notes |
|---|---|---|---|---|---|
| Bypass (top bar) | `bypass` | bool | off (proposed) | 4c | Spec: global bypass. Last stage of the chain, 20 ms crossfade. See Phase 4c notes |
| Magnitude | `magnitude` | float, % | 100 % | 4c | Spec: MAGNITUDE, the global intensity. Scales the intensities listed in the Phase 4c notes |
| Dry/Wet | `dryWet` | float, % | 100 % | 4c | Spec: DRY/WET. See Phase 4c notes |
| Input | `inputGain` | float, dB | 0.0 dB | 2a | Registered in increment 2a, range ±24 dB (proposed) |
| Output | `outputGain` | float, dB | 0.0 dB | 2a | Registered in increment 2a, range ±24 dB (proposed) |
| Stereo Width (bottom bar) | `globalStereoWidth` | float, % | 100 % | 3b | Spec: STEREO WIDTH (global). Not the same control as the STEREO module's Width |
| Analog Drift | `analogDrift` | float, % | 0 % | 3b | Spec: ANALOG DRIFT (global control list) |
| Env Follow | `envFollowAmount` | float, % | 0 % | 5 | Not on the screenshots. Depth of the envelope follower. See the envelope follower section |

## Noise (phase 2b)

Spec: "Module 01, Noise generator". Registered in increment 2b. Defaults are the screenshot values. Percent controls run 0 to 100 % in steps of 0.1. Cutoffs run 20 Hz to 20 kHz (proposed), with the knob centred on 1 kHz.

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `noiseOn` | bool | not clear | |
| Type | `noiseType` | choice | Vinyl Crackle | 9 options, see [Choice options](#choice-options) |
| Routing | `noiseRouting` | choice | Pre | Spec: Pre/Post Routing |
| Amount | `noiseAmount` | float, % | 50 % | Spec: Noise Amount |
| Tone | `noiseTone` | float, % | 50 % | |
| High Cut | `noiseHighCut` | float, Hz | 20.0 kHz | Range 20 Hz to 20 kHz (proposed) |
| Low Cut | `noiseLowCut` | float, Hz | 20 Hz | Range 20 Hz to 20 kHz (proposed) |
| Stereo | `noiseStereo` | float, % | 100 % | |
| Follow | `noiseFollow` | float, % | 0 % | Spec: Noise Follow |
| Ducking | `noiseDucking` | float, % | 0 % | |
| Texture | `noiseTexture` | float, % | 50 % | |
| Random | `noiseRandom` | float, % | 50 % | Spec: Noise Randomness |

## Saturation (phase 2c)

Spec: "Module 03, Distortion / Saturation".

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `satOn` | bool | not clear | |
| Type | `satType` | choice | Tape | Spec: "Tape Saturation". 8 options, see [Choice options](#choice-options) |
| Boost (button) | `satBoost` | bool | off (grey) | Spec: "optional preamp boost mode" |
| Drive | `satDrive` | float, dB | 6.0 dB | |
| Amount | `satAmount` | float, % | 50 % | |
| Tone | `satTone` | float, % | 50 % | |
| Bias | `satBias` | float, % | 0 % | Registered as bipolar, −100 to 100 %. The screenshot is unclear on this, so it is to confirm |
| Harmonics | `satHarmonics` | float, % | 30 % | Meaning not given in the spec. Registered as a blend between the curve of the type (0) and hard clipping (1) |
| Mix | `satMix` | float, % | 100 % | |
| Output | `satOutput` | float, dB | 0.0 dB | Range ±24 dB (proposed). Applied to the processed signal, before Mix |

Phase 2c notes (registered in `ParameterLayout`, 10 parameters). The ranges are proposed: Drive 0 to 24 dB, Bias bipolar, Output ±24 dB. Module ON is off by default, as in the noise module. The spec names Amount, Tone, Harmonics and Bias but does not define them, and it describes Boost only as an "optional preamp boost mode". The readings used are:

- **Boost:** adds 6 dB of drive.
- **Amount:** blends the clean and the shaped signal. At 0 the shaped part is removed: with Tone at 50 % and Output at 0 dB, the output is then the clean input, delayed by the latency, and bit-exact.
- **Tone:** below 50 %, a lowpass whose cutoff falls on a log scale from 20 kHz at 50 % to 1.2 kHz at 0 %. Above 50 %, adds a copy of the content above about 1 kHz, up to a full copy at 100 %. 50 % is flat.
- **Harmonics:** see the table.
- **Bias:** a DC offset of up to ±0.3 into the curve. A 5 Hz highpass removes the DC it leaves behind.

Each curve is divided by the square root of the drive, so more drive saturates the signal without raising its peaks. Apart from Fuzz, the curves have a slope of 1 at the origin, so quiet signals rise by the square root of the drive. Fuzz has a slope of 3, so its quiet signals rise three times as much, as in a fuzz pedal. The module runs at 4× oversampling and reports 6 samples of latency.

## Digital degradation (phase 2d)

Spec: "Module 04, Digital Degradation". The spec's Codec feature belongs here.

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `digitalOn` | bool | not clear | |
| Interp | `digitalInterp` | choice | Hold | Spec: "adjustable interpolation". Two options, Hold and Linear. Linear is proposed |
| Amount | `digitalAmount` | float, % | 50 % | |
| Bits | `digitalBits` | float, bit | 16 bit | Spec: 16, 12, 8, 6 bit and lower. Range 1 to 16 bit (proposed) |
| Rate | `digitalRate` | float, kHz | 48.0 kHz | Spec: Sample Rate. Range 1 to 48 kHz (proposed) |
| Crush | `digitalCrush` | float, % | 100 % | Phase 7: was 0 %, see the Phase 7 notes |
| Jitter | `digitalJitter` | float, % | 0 % | |
| Noise | `digitalNoise` | float, % | 0 % | Spec: Digital Noise |
| Tone | `digitalTone` | float, % | 50 % | |
| Artifacts | `digitalArtifacts` | float, % | 0 % | Listed in the spec as a feature, not as a control |
| Mix | `digitalMix` | float, % | 100 % | |

Phase 2d notes (registered in `ParameterLayout`, 11 digital parameters and 5 codec parameters). The ranges are proposed: Bits 1 to 16, Rate 1 to 48 kHz. Module ON is off by default. The spec names Digital Degradation and Digital Noise but does not define the controls. The readings used are:

- **Rate and Interp:** one sample is captured per interval. Hold repeats the capture until the next one. Linear ramps from the previous capture to the new one, so the output lags by about one interval. The rate cannot go above the host rate, where the module does nothing. There is no anti-alias filter before the capture, so the aliasing is part of the sound.
- **Bits and Crush:** whole bits from 1 to 16. The signal is rounded to steps of 1 / 2^(bits − 1). Crush blends the rounding in: 0 % is none, 100 % is full.
- **Jitter:** each interval changes by up to ±50 % at 100 %, so the captures fall at irregular times.
- **Artifacts:** short stutters. A stutter repeats one sample for 2 to 24 samples. At 100 %, about 24 start per second at 48 kHz, whatever the Rate.
- **Noise:** hiss with a peak of 0.01 (−40 dBFS) at 100 %, added before Tone.
- **Tone:** as in the saturation module. Below 50 %, a lowpass whose cutoff falls on a log scale from 20 kHz (at 50 %) to 1.2 kHz (at 0 %). Above 50 %, it adds high frequencies. 50 % is flat.
- **Amount:** blends the clean and the degraded signal. At 0 the output is the clean input, bit-exact at Mix 100 %.
- The module reports no latency. At the defaults it passes the signal unchanged.

## Codec (phase 2d, proposed)

The spec has no separate CODEC module. It lists "Lo-Fi Codec-inspired degradation" as a feature of Digital Degradation, without controls. The screenshot shows four controls, so they are kept here as a proposal.

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `codecOn` | bool | not clear | |
| Amount | `codecAmount` | float, % | 50 % | |
| Bandwidth | `codecBandwidth` | float, % | 60 % | Phase 7: was 100 %, see the Phase 7 notes |
| Smear | `codecSmear` | float, % | 0 % | |
| Mix | `codecMix` | float, % | 100 % | |

Codec notes. The ranges are proposed. Module ON is off by default. The readings used are:

- **Bandwidth:** a second-order lowpass, 12 dB per octave, with its cutoff on a log scale from 1.5 kHz (at 0 %) to 20 kHz (at 100 %). At 100 % it is bypassed.
- **Smear:** four first-order allpass stages. They change the phase, not the level, so transients come out spread in time. At 0 % it is bypassed.
- **Amount and Mix:** as in the digital module.
- The codec reports no latency. At the defaults it passes the signal unchanged.

## Preamp (phase 3a)

Spec: "Tape Preamp". Its controls are Drive, Boost, Tone, Saturation, Noise and Output Gain.

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `preampOn` | bool | not clear | |
| Input Boost (button) | `preampInputBoost` | bool | off (grey) | Spec: Boost |
| Drive | `preampDrive` | float, dB | 6.0 dB | |
| Tone | `preampTone` | float, % | 50 % | |
| Saturation | `preampSaturation` | float, % | 50 % | |
| Noise | `preampNoise` | float, % | 0 % | |
| Output | `preampOutput` | float, dB | 0.0 dB | Spec: Output Gain |

## Wow & Flutter (phase 3b)

Spec: "Module 02, Tape Wow & Flutter". Registered in 3b, with the notes below.

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `wowFlutterOn` | bool | not clear | |
| Sync (button) | `wowFlutterSync` | bool | off (grey) | Spec: Tempo Sync |
| Length | `wowFlutterLength` | choice | 1 beat | Not in the spec. Five options proposed, see [Choice options](#choice-options) |
| Wow | `wowFlutterWow` | float, % | 50 % | Spec: Wow Amount |
| Flutter | `wowFlutterFlutter` | float, % | 30 % | Spec: Flutter Amount |
| Rate | `wowFlutterRate` | float, Hz | 9.0 Hz | Flutter rate, used when Sync is off. Range 1 to 20 Hz (proposed). The spec has Wow Rate and Flutter Rate; here the wow rate is fixed at 0.8 Hz |
| Random | `wowFlutterRandom` | float, % | 50 % | Spec: Randomness |
| Tempo | `wowFlutterTempo` | float, BPM | 120 BPM | Not in the spec. Shown next to Sync |

## Wear (phase 3a)

Spec: "Tape Wear".

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `wearOn` | bool | not clear | |
| Amount | `wearAmount` | float, % | 50 % | Spec: Wear |
| Freq Loss | `wearFreqLoss` | float, % | 50 % | Spec: Frequency Loss |
| Dropouts | `wearDropouts` | float, % | 30 % | |
| Level Var | `wearLevelVar` | float, % | 30 % | Spec: Random Level Variation |
| Tape Age | `wearTapeAge` | float, % | 30 % | |

## Mechanics (phase 3a)

Spec: "Tape Mechanics".

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `mechanicsOn` | bool | not clear | |
| Amount | `mechanicsAmount` | float, % | 30 % | Spec: Mechanics |
| Motor | `mechanicsMotor` | float, % | 50 % | Spec: Motor Noise |
| Intensity | `mechanicsIntensity` | float, % | 50 % | |
| Random | `mechanicsRandom` | float, % | 50 % | Spec: Randomness |

## Phase 3a notes (preamp, wear, mechanics)

Registered in `ParameterLayout`: 18 parameters. Module ON is off by default, as in the other modules. The spec names the controls but does not define them. The ranges are proposed: Drive 0 to 24 dB, Output ±24 dB. The readings used are:

- **Preamp Drive and Boost:** the curve is a soft clipper (`tanh`) with a small fixed asymmetry, divided by √drive as in the saturation module. Boost adds 6 dB of drive.
- **Preamp Saturation:** blends the clean input with the shaped signal. At 0 % the input passes unchanged (bit-exact at Tone 50 %, Noise 0 % and Output 0 dB). The preamp has no oversampling, so some aliasing remains at high drive. Heavy distortion belongs to the Saturation module.
- **Preamp Tone:** as in the saturation module. Below 50 %, a lowpass. Above 50 %, adds a copy of the content above about 1 kHz, up to a full copy at 100 %. 50 % is flat.
- **Preamp Noise:** hiss added before the curve, about −55 dBFS RMS at 100 %.
- **Wear Amount:** scales the whole module. At 0 % the module passes the signal bit-exact.
- **Wear Freq Loss:** a one-pole lowpass whose cutoff falls on a log scale from 20 kHz (at 0 %) to 3 kHz (at 100 %).
- **Wear Dropouts:** up to about 1.5 dips per second at 100 %. Each dip lasts 5 to 40 ms. The level falls by 30 to 100 % at the centre of the dip, on a sine-squared curve, so the edges are smooth.
- **Wear Level Var:** a slow level wander at 0.2 Hz, up to ±2 dB at 100 %.
- **Wear Tape Age:** a second lowpass, from 20 kHz (at 0 %) to 8 kHz (at 100 %), and a level drop of up to 1.5 dB at 100 %.
- **Mechanics Amount:** scales the rumble and the clicks. At 0 % the module passes the signal bit-exact.
- **Mechanics Motor:** rumble, white noise low-passed at 80 Hz. At 100 % Amount and Motor it is about −48 dBFS RMS.
- **Mechanics Intensity:** the click rate, up to about 3 clicks per second at 100 %. A click is a softened impulse that decays within a few milliseconds.
- **Mechanics Random:** spreads the click levels, and sets the depth of a 0.35 Hz wobble in the rumble level.
- The two channels have independent random sources.
- None of the three modules reports latency. At phase 3a the plugin reported 6 samples, from the saturation oversampler. Phase 3b adds the wow and flutter delay.

## Tape Stop (phase 3c)

Spec: "Tape Stop".

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `tapeStopOn` | bool | not clear | Off by default (proposed). Switching it off starts the restart; the module always runs |
| Length | `tapeStopLength` | choice | 1 bar | 6 options in the spec, see [Choice options](#choice-options) |

## Stereo (phase 3b)

Spec: "Stereo Width".

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `stereoOn` | bool | not clear | |
| Width | `stereoWidth` | float, % | 100 % | Spec: Stereo width |
| Correl. | `stereoCorrelation` | float, % | 100 % | Spec: Adjustable correlation |

## Phase 3b notes (wow and flutter, stereo, analog drift)

Registered in `ParameterLayout`: 13 parameters. Module ON is off by default. The spec names the controls but does not define them, so the readings below are the author's and need confirming after listening. The ranges are proposed. The readings used are:

- **Wow and flutter:** a delay line that swings around a centre of 5 ms. That centre is the latency the module reports, 240 samples at 48 kHz. The swing sets the pitch: at full Wow Amount the wow's peak pitch change is about ±0.6 % at rates from about 0.5 Hz up, and at full Flutter Amount the flutter's is about ±0.3 % from about 1 Hz up. Slower rates are capped (the swing is at most 2 ms for the wow and 0.5 ms for the flutter), so their pitch change is smaller, and very slow wows stay inside the delay.
- **Rates:** with Sync off, the wow runs at 0.8 Hz and the flutter at Flutter Rate (1 to 20 Hz, 9 Hz shown). With Sync on, one wow cycle lasts Length beats at the tempo, and the flutter runs at eight times the wow. Flutter Rate is not used then.
- **Tempo:** the host tempo, when the host gives one. Without it, Sync uses Tempo (20 to 300 BPM, 120 BPM shown). The Standalone app gives no host tempo.
- **Randomness:** the depth of the wow and of the flutter wanders around its value, by up to half of it at 100 %. The wander changes at 0.3 Hz for the wow and 2.5 Hz for the flutter.
- **Stereo Correlation:** how much the left and right sides move together. At 100 % both sides have the same wow and flutter; at 0 % they move apart. It counts only while the Stereo module is on. Otherwise the sides move together, so the image is unchanged.
- **Stereo Width (module):** mid/side. The mid stays, and the side is scaled by the width. At 0 % the signal is mono, at 100 % it is unchanged (bit-exact), and at 200 % the side is doubled. The width is ramped over 20 ms.
- **Global Stereo Width:** the same width, with no ON switch, at the end of the chain. At 100 % it is bit-exact.
- **Analog Drift:** at full amount, the level wanders by up to ±1.5 dB (0.2 Hz), and up to half of the signal moves to a 6 kHz lowpass as the tone wanders (0.15 Hz). Both channels get the same change. At 0 % it is bit-exact and has no ON switch.
- The plugin reports 246 samples at 48 kHz: 240 from wow and flutter and 6 from saturation.

## Phase 3c notes (tape stop)

- **Tape Stop On:** switching it on starts the stop, and switching it off starts the restart. The module is not bypassed,
  so the restart can finish after the switch goes off. It reports 2 ms of latency whether the switch is on or off.
- **Tape Stop Length:** the stop lasts that many bars of the host tempo, from 8 bars (16 s at 120 BPM) to 1/4 bar
  (0.5 s at 120 BPM). The choices are the spec's. The default, 1 bar, is proposed.
- The tempo is the host tempo at the moment the switch changes, limited to 60 to 300 BPM. Without a host tempo, 120 BPM is
  used. The Standalone app gives no host tempo, so it always uses 120 BPM.
- The speed follows a cosine curve over the stop, so the pitch falls smoothly. The output is faded only below 10 % speed,
  where the tape has effectively stopped. Above that, the change is in speed and pitch only.
- The restart takes 0.5 s, or the length of the stop when that is shorter. The read point then catches up with the input in a
  20 ms crossfade. The 0.5 s, the 10 % and the 20 ms are the author's readings, not from the spec.
- Long holds: the read point falls behind the input while the tape is stopped. When it is about 16.5 s behind (the ring holds
  17.5 s), it is moved back with a crossfade, while the output is silent. Only at the ring's limit, about 17 s, is it moved at
  any speed. A restart from the 16.5 s point stays below that limit.
- Not listened to. The readings above are the author's.

## Phase 4a notes (magnetic loss, tape filter)

The spec gives the names, the shown values and the proposed ranges, not the behaviour. The behaviour below is the author's
reading, to be confirmed by listening.

- **Dropout and Intensity:** Dropout is how often a dropout happens: up to three a second at 100 %. Intensity is how deep it
  is: at 100 % the centre of a dropout falls to silence. The global Magnitude (phase 4c) is the overall scale, so Intensity
  is not one. In the tape mechanics, Intensity is an event rate; here the rate is Dropout.
- **Randomness:** spreads the dropouts. At 0 % each lasts 10 ms and has the depth of Intensity. At 100 % the length runs from
  1 to 19 ms, and the depth from half of Intensity up to Intensity.
- **Wear:** a dip of up to 4 dB around 2.5 kHz (a bell with Q 0.8), where a worn head loses the middle band.
- **Loss:** a fixed level loss, up to 6 dB at 100 %.
- **Degrade:** print-through. A copy of the input, 0.6 s later, dulled by a one-pole lowpass at 3 kHz, is added at up to
  -34 dB. The module adds no latency, and its delay line is cleared when the module switches on.
- **HF Loss:** a 12 dB per octave lowpass. At 0 % it is off. At 100 % its cutoff is 3 kHz; in between, the cutoff moves on a
  log scale from 20 kHz.
- **Volume:** the level wanders at about 3 Hz, up to ±1.5 dB at 100 %.
- **Low Pass and High Pass:** each is 12 dB per octave. Each is off at its limit (20 kHz and 20 Hz), so the defaults are
  transparent.
- **Resonance:** the Q of both filters, from 0.71 (flat) at 0 % to 4 at 100 % (a peak of about 12 dB at the cutoff).
- **Tilt:** a low shelf and a high shelf around 1 kHz, each with a slope of 1, up to ±6 dB at the ends. Positive is brighter.
  The response is flat at 1 kHz. The tilt runs before the cutoffs, so the cutoffs keep their exact values.
- **Switches:** both are off by default (proposed). Switching on starts the module from clean memory.
- **Ranges:** the cutoffs run from 20 Hz to 20 kHz, and the Tilt from -100 to +100 (both proposed).
- Not listened to. The readings above are the author's.

## Space (phase 4b)

Spec: "Module 05, Space / Reverb".

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `spaceOn` | bool | not clear | |
| Type | `spaceType` | choice | Vintage Plate | 7 options, see [Choice options](#choice-options) |
| Size | `spaceSize` | float, % | 50 % | |
| Decay | `spaceDecay` | float, % | 50 % | |
| Pre-delay | `spacePreDelay` | float, ms | 10 ms | Range 0 to 250 ms (proposed) |
| Damping | `spaceDamping` | float, % | 40 % | |
| Diffusion | `spaceDiffusion` | float, % | 70 % | |
| Tone | `spaceTone` | float, % | 50 % | |
| Width | `spaceWidth` | float, % | 100 % | Range 0 to 200 % (proposed) |
| Wet | `spaceWet` | float, % | 30 % | |
| Dry | `spaceDry` | float, % | 100 % | |
| Ducking | `spaceDucking` | float, % | 0 % | |

## Phase 4b notes (space)

The spec gives the names, the shown values and the proposed ranges, not the behaviour. The behaviour below is the author's
reading, to be confirmed by listening. Registered in `ParameterLayout`: 12 parameters. The Pre-Delay range (0 to 250 ms) and
the Width range (0 to 200 %) are proposed. The switch is off by default (proposed). The readings used are:

- **Type:** the type sets three factors (size, damping and decay) for one reverberator. The reverberator is Freeverb-style:
  eight damped comb lines and four allpass stages per channel. The factors are:
  - Small Room: size 0.45, damping 1.3, decay 0.6.
  - Vintage Plate (shown): size 1.0, damping 0.7, decay 1.0.
  - Spring-inspired: size 0.8, damping 1.0, decay 0.8. Its allpass feedback is higher, so the reflections are smeared further.
  - Hall: size 1.6, damping 0.8, decay 1.0.
  - Tape Echo-inspired Ambience: size 1.2, damping 1.4, decay 0.9. Three fixed echoes of the input at 110, 230 and 370 ms
    (gains 0.5, 0.35 and 0.2), lowpassed at 3 kHz.
  - Lo-Fi Room: size 0.6, damping 1.2, decay 0.7. A lowpass at 4 kHz on the wet; the tone's cutoff applies if it is lower.
  - Dark Space: size 1.3, damping 2.0, decay 1.0. A lowpass at 2.5 kHz on the wet.
  The spring and tape echo types are approximations of those ideas, not models of hardware.
- **Size:** scales the line lengths from 0.5 to 1.5 times, before the type's factor. The right channel's lines are longer by
  23 samples at 44.1 kHz (scaled to the rate), so the two sides differ. A change glides over 0.1 s.
- **Decay:** the reverberation time runs from 0.4 s at 0 % to 10 s at 100 % (on a log scale), times the type's factor. At 50 %
  with Vintage Plate it is 2 s. Each comb's feedback is set from that time.
- **Pre-Delay:** the reverberation starts after 0 to 250 ms. A change glides over 0.1 s.
- **Damping:** each comb's feedback passes a one-pole lowpass, so the reflections lose their highs. The coefficient is Damping
  times the type's factor, kept below 0.92. The level is set so that the power of the reverberation stays within 3 dB from no
  damping to full damping.
- **Diffusion:** the allpass stages have feedback Diffusion times 0.5 (times 0.6 for Spring-inspired). At 0 % they are skipped.
- **Tone:** a 12 dB per octave lowpass on the wet, with its cutoff on a log scale from 800 Hz at 0 % to 20 kHz at 100 % (off
  there). At the shown 50 % the cutoff is 4 kHz, so the default reverberation is darker than the dry signal. Whether that is
  wanted is the owner's decision.
- **Width:** mid and side of the reverberation. 0 % folds it to mono, 100 % leaves it unchanged, and 200 % doubles the side.
  The dry signal is not affected.
- **Dry and Wet:** the output is Dry times the input plus Wet times the reverberation. The shown values (Dry 100 %, Wet 30 %)
  put the reverberation under the dry signal.
- **Ducking:** while the input is loud, the reverberation is lowered by up to 18 dB at 100 %. The input level is followed with
  a 5 ms attack and a 250 ms release. The ducking is full at an input of -20 dBFS.
- **Latency and switching:** none. Off is bit-exact. Switching on clears the lines first, so audio from before a switch-off
  does not come back as reverberation.
- Not listened to. The readings above are the author's.

## Magnetic / Loss (phase 4a)

Spec: "Module 06, Magnetic / Loss".

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `magneticLossOn` | bool | not clear | |
| Wear | `magneticLossWear` | float, % | 30 % | |
| Dropout | `magneticLossDropout` | float, % | 30 % | |
| Loss | `magneticLossLoss` | float, % | 30 % | |
| Degrade | `magneticLossDegrade` | float, % | 30 % | Spec: Degradation |
| Random | `magneticLossRandom` | float, % | 50 % | Spec: Randomness |
| Volume | `magneticLossVolume` | float, % | 30 % | Spec: Volume Instability |
| HF Loss | `magneticLossHfLoss` | float, % | 20 % | Spec: High Frequency Loss |
| Intensity | `magneticLossIntensity` | float, % | 50 % | |

## Tape Filter (phase 4a)

Spec: "Tape Filter". A 12 dB/octave low pass and high pass, with a single TILT-style macro.

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Module ON | `tapeFilterOn` | bool | not clear | |
| Low Pass | `tapeFilterLowPass` | float, Hz | 20.0 kHz | Range 20 Hz to 20 kHz (proposed) |
| High Pass | `tapeFilterHighPass` | float, Hz | 20 Hz | Range 20 Hz to 20 kHz (proposed) |
| Resonance | `tapeFilterResonance` | float, % | 0 % | |
| Tilt | `tapeFilterTilt` | float, bipolar | Flat | Centre position is shown as "Flat". Range -100 to +100 (proposed) |

## Master (phase 4c)

Spec: "5. GLOBAL CONTROLS" lists GLOBAL DRIVE, GLOBAL TONE, MASTER LOW CUT and MASTER HIGH CUT. Output protection is in another part of the spec. This section has no ON switch.

| Control (as shown) | ID | Type | Shown | Notes |
|---|---|---|---|---|
| Protection (button) | `masterProtection` | bool | lit (orange outline) | Spec: output protection against clipping. Proposed default: on |
| Drive | `masterDrive` | float, % | 0 % | Spec: GLOBAL DRIVE |
| Tone | `masterTone` | float, % | 50 % | Spec: GLOBAL TONE |
| Low Cut | `masterLowCut` | float, Hz | 20 Hz | Spec: MASTER LOW CUT. Range 20 Hz to 2 kHz, log scale (proposed) |
| High Cut | `masterHighCut` | float, Hz | 20.0 kHz | Spec: MASTER HIGH CUT. Range 1 kHz to 20 kHz, log scale (proposed) |

## Phase 4c notes (master, output protection, dry/wet, bypass, magnitude)

The spec gives the names and the shown values of the master controls. Output protection is named in another part of the spec. Neither gives the behaviour, so the readings below are the author's, to be confirmed by listening. Registered in `ParameterLayout`: 8 parameters. The cut ranges are proposed, taken from the earlier architecture notes. Output protection is on by default (proposed). The readings used are:

- **Drive:** a tanh curve with up to 12 dB of pre-gain at full Drive. The output is divided by the square root of the pre-gain, so more Drive adds colour more than level. The curve runs at 4× oversampling. The shaped signal is blended with the clean one by the Drive amount, over 20 ms. At 0 % the clean input passes, delayed by the latency, bit for bit.
- **Tone:** two shelves at 1 kHz, with equal and opposite gains of up to ±6 dB at the ends. Below 50 % the low end rises and the high end falls (darker). Above 50 % it is the reverse (brighter). 50 % is flat, and the shelves are bypassed there.
- **Low Cut and High Cut:** 12 dB per octave filters with a Butterworth Q (0.71). Low Cut is a high pass, and High Cut a low pass. Each is off at its limit (20 Hz and 20 kHz), so the defaults are transparent. A cut switches in and out over 20 ms, so switching does not click. Moving a cutoff, or Tone, while the filter is on changes it at once, so a fast sweep may click. This is to listen for.
- **Output protection:** a stereo-linked limiter with a ceiling of 0 dBFS, 1 ms of lookahead and a release of about 100 ms. The gain falls to the level needed before the peak comes out, and then recovers gradually. When nothing rises above the ceiling, the output is the input delayed by the lookahead, bit for bit. The lookahead is reported as latency whether the protection is on or off, so switching it does not move the delay. The switch fades over 20 ms.
- **Dry/Wet:** the output is the dry signal plus Wet times the difference between the processed signal and the dry signal. The dry signal is the input after the input gain. It is delayed by the latency of the modules before the mix (684 samples at 48 kHz, including the 336 of the VINYL section added in Phase 5), and it takes the output gain, so changing the output gain changes both parts equally. The mix moves over 20 ms. At 0 % the output is the dry signal, after output protection.
- **Bypass:** a crossfade over 20 ms, after output protection, to the raw input. That is the input before the input gain, delayed by the whole latency (732 samples at 48 kHz in Phase 5). So Bypass plays the input without the input and output gains. The dry signal of Dry/Wet does take them. The two differ by choice, and the owner should confirm it.
- **Magnitude:** at 100 % nothing changes. Below 100 %, it moves the intensities of the modules towards their neutral values. It scales the vinyl section's mechanical and electrical noise, wear, dust, scratch, warp and stereo amounts, the preamp saturation and noise, the noise amount, the mechanics amount, the wow and flutter depths, the wear amount, the saturation amount, the digital and codec amounts, the magnetic loss intensity, the delay mix, the compressor's mix, drive and makeup, the space wet, the master drive and the analog drift. The compressor's ratio moves towards 1:1. The space dry moves towards 100 %. The tape filter's cutoffs move towards open (20 kHz for the low pass, 20 Hz for the high pass) on a log scale, and its tilt and resonance move towards flat. Input and output gains, the stereo widths, the vinyl year, RPM, Spin Down and gains, the tape stop, the master tone and cuts, output protection, Dry/Wet, Bypass and the module switches are not scaled. The list is the author's choice, to confirm.
- **Latency:** in Phase 4c the plugin reported 396 samples at 48 kHz: 240 from wow and flutter, 96 from tape stop, 6 from saturation, 6 from master drive, and 48 from output protection. Phase 5 adds the 336 of the VINYL section, so the plugin now reports 732.

## Delay (phase 4d)

Not on the screenshots: the DELAY module comes from the owner's test notes of 2026-12-16. Registered in `ParameterLayout`: 10 parameters. It sits after the magnetic loss and before the space. The defaults and ranges are the author's, to be confirmed by listening.

| Control (as shown) | ID | Type | Shown (default) | Range | Notes |
|---|---|---|---|---|---|
| Module ON | `delayOn` | bool | off | off, on | Starts the echo. Turning it on clears the delay line, so old repeats do not come back |
| Type | `delayType` | choice | 60s | 60s, 70s, Dub | See [Choice options](#choice-options) |
| Time | `delayTime` | float, ms | 320 ms | 20 to 1000 ms, steps of 0.1 ms | Used when Sync is off |
| Sync | `delaySync` | bool | off | off, on | The time is a note value of the host tempo |
| Division | `delayDivision` | choice | 1/4 | 1/16, 1/8, 1/8 dotted, 1/4, 1/4 dotted, 1/2 | The note value used when Sync is on. It stays visible when Sync is off |
| Feedback | `delayFeedback` | float, % | 35 % | 0 to 100 % | The repeats. The type sets the most they can be fed back |
| Tone | `delayTone` | float, % | 60 % | 0 to 100 % | How dark the repeats are |
| Wobble | `delayWobble` | float, % | 20 % | 0 to 100 % | The speed wobble of the tape in the delay line |
| Drive | `delayDrive` | float, % | 25 % | 0 to 100 % | How hard the repeats are pushed into saturation |
| Mix | `delayMix` | float, % | 35 % | 0 to 100 % | The level of the echoes over the dry signal |

- **The three voices.** Each type sets its own limits. At 100 % Feedback, a voice feeds back its own maximum; Drive takes the gain before the saturation from 1 up to the figure in the last column.

| Voice | Feedback maximum | Low cut in the loop | Tone range (log scale) | Wobble rate, depth | Drive gain |
|---|---|---|---|---|---|
| 60s | 0.62 | 80 Hz | 1.2 kHz to 12 kHz | 0.9 Hz, 0.35 % of the time | 1 to 2 |
| 70s | 0.72 | 140 Hz | 0.9 kHz to 7 kHz | 1.6 Hz, 0.6 % of the time | 1 to 2.7 |
| Dub | 0.93 | 260 Hz | 0.8 kHz to 6 kHz | 0.5 Hz, 0.4 % of the time | 1 to 3.4 |

- **70s second head:** a second read of the delay line at half the time, at 0.55 of the echo level. It is not fed back, so it cannot make the loop louder.
- **The loop:** the repeats pass a lowpass (Tone), lose their lows (the low cut above) and go through the saturation (Drive) before they are fed back. The feedback is below one for every type, so the echoes always decay.
- **Time and Sync:** the time glides over about 60 ms when it changes, as a tape head moves. With Sync, the time is the note value at the host tempo, with the tempo kept between 60 and 300 BPM. A host that gives no tempo, and the Standalone app, use 120 BPM.
- **Mix:** moves over about 20 ms, like the module switch.
- **Latency:** zero. The echoes come after the dry sound, and nothing is held back to line them up.
- **Magnitude:** scales the Mix, as it scales the space wet. At 100 % nothing changes.

## Compressor (phase 4e)

Not on the screenshots: the COMPRESSOR is the eighth unit of MODULES, below DELAY. Registered in `ParameterLayout`: 10 parameters. It sits after the tape filter and before the master section, and it adds no latency. The defaults and ranges are the author's, to be confirmed by listening.

| Control | ID | Type | Default | Range | Notes |
|---|---|---|---|---|---|
| Module ON | `compOn` | bool | off | off, on | Starts the compressor. Turning it on starts the detector and the gain from rest |
| Detector | `compDetector` | choice | RMS | RMS, Peak | See [Choice options](#choice-options) |
| Threshold | `compThreshold` | float, dB | −18 dB | −40 to 0 dB | The level above which the gain comes down |
| Ratio | `compRatio` | float, :1 | 4.0:1 | 1:1 to 10:1 | How far the level may rise above the threshold, for each dB it is over |
| Attack | `compAttack` | float, ms | 10 ms | 0.5 to 100 ms | How fast the gain comes down. The skew puts the geometric middle, 7.1 ms, at the centre of the knob |
| Release | `compRelease` | float, ms | 200 ms | 20 to 1000 ms | How fast the gain comes back up |
| Knee | `compKnee` | float, dB | 6 dB | 0 to 12 dB | The width of the soft knee, centred on the threshold. 0 is a hard knee |
| Makeup | `compMakeup` | float, dB | 0 dB | 0 to 24 dB | Gain after the compression, to make up the level it took away |
| Drive | `compDrive` | float, % | 20 % | 0 to 100 % | Tape saturation after the gain and the makeup. At 0 % it is off |
| Mix | `compMix` | float, % | 100 % | 0 to 100 % | The compressed signal over the dry one. Below 100 % is parallel compression |

- **Detector.** RMS averages the power of both channels over about 10 ms, so it follows the body of the sound. Peak takes each new peak at once and lets go of it over about 10 ms, so it follows the transients. Both channels are measured together and share one gain, so the stereo image does not move.
- **Gain curve.** The knee is quadratic and centred on the threshold. Above it, the output rises 1 dB for every `ratio` dB of input over the threshold. Inside it, the curve bends between the two, so the gain changes smoothly into and out of the knee.
- **Attack and release.** The gain falls with the Attack time and rises with the Release time, as one-pole smoothing: each time is the time constant.
- **Makeup and Mix.** Both move over about 20 ms, as the other mixes do.
- **Drive.** A tanh soft clip: the output is tanh(d × x) / d, with d = 1 + 2 × Drive. It is linear for small levels and bounded for large ones.
- **Latency:** zero. There is no look-ahead.
- **Magnitude:** below 100 %, it scales the Mix, the Drive and the Makeup, and moves the Ratio towards 1:1 (ratio = 1 + (ratio − 1) × Magnitude). At 0 % there is no compression, and the Mix, Drive and Makeup are off.
- **Tests:** `Tests/CompressorTests.cpp`, 11 sections.

## Meters (phase 4e)

Nothing here is a parameter. The MODULES page has a VU meter on each of its eight units. The three tube modules (SATURATION, PREAMP and COMPRESSOR) also have a valve beside their VU meter.

- **Stage levels.** Each metered stage keeps the mean square of its output, averaged over about 30 ms: preamp, noise, saturation, digital, codec, delay, space and compressor (`Source/DSP/StageLevels.*`). The chain writes each one once per block, and the interface reads them at 30 Hz.
- **VU meter.** Zero VU is −18 dBFS RMS. The scale runs from −20 to +6 VU, with marks at −20, −10, −5, 0, +3 and +6, and the red zone is 0 to +6 VU. The needle has a time constant of 65 ms, so it reaches 99 % of a step in about 300 ms. When its module is off, the needle rests at −20 VU and the face is dimmer.
- **Valve.** An exposed glass valve, drawn after the valve of a mic preamp, with its grid bars, plate, heater, getter and pins in view. It stands in the instrument area of the unit, beside the VU meter, and only SATURATION, PREAMP and COMPRESSOR have one. When the module is on, the heater glows amber and the plate turns red-orange. When it is off, the valve is cold: the plate is grey and the glass smoky. The glow comes up with a time constant of 0.2 s (nearly full in about a second) and goes down with 0.12 s (nearly dark in about half a second). It reads the module's ON parameter, not the button.
- **Layout.** Every MODULES unit has its ON switch in the name column, then a rule, then its controls. The VU meter is at the right end of the unit: 0.9 times the unit's height wide and 0.6 of its height high. On a tube module the valve is at its left, 0.34 of the unit's height wide, with a gap of 0.08 of the height between it and the meter. TAPE and VINYL units have neither.
- **Tests:** `Tests/MeterTests.cpp`, 6 sections, and the MODULES checks in `Tests/UiTests.cpp`.

## Vinyl (phase 5)

Not on the screenshots: the VINYL tab comes from the Phase 5 brief. Registered in `ParameterLayout`: 12 parameters. The ranges are proposed, and the readings are the author's, to be confirmed by listening. The 0 to 1 controls are shown as percent; the stored value is 0 to 1.

| Control (as shown) | ID | Type | Shown (default) | Range | Notes |
|---|---|---|---|---|---|
| Mech Noise | `vinylMechNoise` | float, % | 0 % | 0 to 100 % | Surface noise and rumble. Its amount is Mech Noise + Wear / 2 |
| Elec Noise | `vinylElecNoise` | float, % | 0 % | 0 to 100 % | 60 Hz mains hum |
| Wear | `vinylWear` | float, % | 0 % | 0 to 100 % | Lowers the top end, from 20 kHz at 0 % to 5 kHz at 100 %. Adds surface noise |
| Dust | `vinylDust` | float, % | 0 % | 0 to 100 % | Clicks: 2 + 60 × Dust per second |
| Scratch | `vinylScratch` | float, % | 0 % | 0 to 100 % | A second, sparser layer of clicks, mostly quiet: 0.1 + 0.4 × Scratch per second |
| Warp | `vinylWarp` | float, % | 0 % | 0 to 100 % | Slow speed wobble at 0.4 Hz, with its depth set by Warp |
| Year | `vinylYear` | int | 2020 | 1920 to 2020 | Pressing age: the bandwidth. Steps of ten years, interpolated between them |
| RPM | `vinylRPM` | choice | 33 RPM | 33, 45, 78 | Changes the bandwidth only, not the speed or the pitch |
| Spin Down | `vinylSpinDown` | switch | off | off, on | Latching: on stops the turntable, off restarts it |
| Spin Length | `vinylSpinLength` | choice | 2 bars | 8 bars, 4 bars, 2 bars, 1 bar, 1/2 bar, 1/4 bar | The Spin Down stop's length, in bars of the host tempo (120 BPM when the host gives none) |
| Stereo | `vinylStereo` | float, % | 0 % | 0 to 100 % | Groove crosstalk: each channel takes up to 20 % of the other |
| Input | `vinylInGain` | float, dB | 0.0 dB | −24 to +24 dB | Gain before the vinyl section |
| Output | `vinylOutGain` | float, dB | 0.0 dB | −24 to +24 dB | Gain after the vinyl section |

- **Place in the chain:** after the input gain and before the tape preamp, on the wet path only. The dry signal of Dry/Wet does not pass through it, but it is delayed by the same amount, so the two stay aligned.
- **Surface and clicks:** Dust and Scratch use the crackle generator of the noise engine. The clicks are random, so the count varies from second to second around the rate given.
- **Warp:** the wow of the tape engine, with the flutter off. Its depth wanders at random, as the tape wow does. The Warp ring on the knob pulses at 0.4 Hz, the rate in use. The Phase 5 brief gives 0.1 to 0.5 Hz. The rate is fixed at 0.4 Hz and has no control.
- **Year and RPM:** the bandwidth of the record. The top end runs from 4 kHz (1920) to 20 kHz (2020), and the bass rolloff from 120 Hz to 20 Hz, both on a log scale. RPM scales them: the top end × 1.0, × 1.2 and × 1.5 at 33, 45 and 78 RPM; the bass rolloff × 1.0, × 0.8 and × 0.5. These readings are the author's.
- **Spin Down:** the switch is latching. On: the turntable stops over the length chosen in Spin Length, in bars of the host tempo. The default, two bars, is 4 s at 120 BPM. The tempo and the length are taken when the switch turns on, as TAPE STOP takes them, so a tempo change during the stop does not change its curve. The stop has a cosine speed curve, so the pitch falls smoothly. Off: it restarts over 0.5 s. The output fades only as the speed reaches zero. It is not a hold-to-stop control, and it is not a volume fade.
- **Stereo:** at 0 % the channels are untouched, bit for bit.
- **Magnitude:** scales the Mech Noise, Elec Noise, Wear, Dust, Scratch, Warp and Stereo amounts, as the Phase 4c notes list. Year, RPM, Spin Down and the gains are not scaled. An earlier note said that Magnitude did not touch this section; the code does (`withMagnitude` in `Source/DSP/SignalChain.cpp`).
- **Defaults and latency:** every VINYL control is at its neutral value. The section then does no DSP, but it still delays the signal by its 336 samples at 48 kHz. The plugin therefore reports 732 samples of latency even with the section unused.

## Envelope follower (phase 5)

Registered in `ParameterLayout`: 1 parameter. Not on the screenshots. It sits in the global bar.

| Control (as shown) | ID | Type | Shown (default) | Range | Notes |
|---|---|---|---|---|---|
| Env Follow | `envFollowAmount` | float, % | 0 % | 0 to 100 % | Depth of the ducking. At 0 % nothing changes |

- **How it works:** the input level is followed with an attack of 5 ms and a release of 200 ms. The level is read in dB and mapped from −60 dB (0) to 0 dB (1). The wet signal and the noise amount are multiplied by (1 − depth × envelope). A louder input therefore ducks the wet signal and the noise, by up to the full depth.
- **Fixed constants:** the 5 ms and 200 ms are not controls. Whether they should be is an owner decision.

## Phase 7 notes (digital and codec defaults, modulation rings, factory presets)

These come from the owner's first test on Windows.

- **Crush starts at 100 % (was 0 %).** At 0 % the rounding is off, so Bits did nothing and the module seemed not to work. At 100 %, Bits works on its own.
- **At 16 bits the rounding is skipped, whatever Crush is.** The default settings still pass the signal unchanged.
- **Bandwidth starts at 60 % (was 100 %).** At 100 % the lowpass is bypassed, so Amount did nothing. At 60 % the codec is heard as soon as it is switched on.
- **These two defaults are a change to the proposals above.** The owner can put either back in `Source/Parameters/ParameterLayout.cpp`.
- **Modulation rings:** a ring pulses only while its modulation rate is 2 Hz or less. A faster ring, such as Flutter at its 9 Hz default, is drawn steady. Before, it pulsed at its own rate, so the Flutter knob seemed to blink.
- **Factory presets:** a browser in the top bar lists eighteen presets: Clean / Default; Master; Guitarra, Violão, Baixo and Vocal; 50s, 60s and 70s analog tape, and Cola de fita; Voz de telefone, Rádio AM, Fita gasta, Gravador 8 pistas and Vinil antigo (Lo-fi); and Eco 60s, Eco 70s and Dub (Delay). The last eight presets and Clean / Default were added on 2026-12-16, and Cola de fita on 2026-12-17, with the compressor. The values are in `Source/Presets/FactoryPresets.cpp`. Loading a preset sets its values and puts every other sound control back at its default. Bypass, Magnitude and Dry/Wet are kept. The values are starting points, set by ear, and nobody has listened to them yet.

## Choice options

Options from the spec are listed in full. Where the spec gives none, only the value on screen is known.

- **noiseType** (9, spec): Vinyl Crackle, Vinyl Surface Noise, Cassette Hiss, VHS Noise, Analog Tape Hiss, Electrical Hum, Studio Room Noise, Static Noise, Dust and Random Transient Crackles.
- **noiseRouting** (2, from "Pre/Post Routing"): Pre, Post.
- **satType** (8, spec): Tape Saturation (shown as "Tape"), Tube Saturation, Transistor, Analog Console, Soft Clipping, Hard Clipping, Fuzz, Warm Overdrive.
- **digitalInterp** (2; Linear is proposed): Hold (shown), Linear. The spec does not list the options.
- **spaceType** (7, spec): Small Room, Vintage Plate, Spring-inspired, Hall, Tape Echo-inspired Ambience, Lo-Fi Room, Dark Space.
- **wowFlutterLength** (5, proposed): 1/2 beat, 1 beat (shown), 2 beats, 4 beats, 8 beats. The spec does not list the options.
- **tapeStopLength** (6, spec): 8 bars, 4 bars, 2 bars, 1 bar, 1/2 bar, 1/4 bar.
- **vinylRPM** (3, Phase 5 brief): 33 RPM (default), 45 RPM, 78 RPM.
- **delayType** (3, phase 4d): 60s (default), 70s, Dub.
- **delayDivision** (6, phase 4d): 1/16, 1/8, 1/8 dotted, 1/4 (default), 1/4 dotted, 1/2. In beats: 0.25, 0.5, 0.75, 1, 1.5 and 2.
- **compDetector** (2, phase 4e): RMS (default) or Peak. RMS averages the power over about 10 ms; Peak follows each new peak at once.

## Spec and screenshots: differences

These are not decided here. Each one is recorded so the owner can choose. The screenshot is the reference for the 107 parameters above. The 13 added in Phase 5, and the 10 of the compressor (phase 4e), are not on the screenshots.

**In the spec, not on the screenshots (not registered):**

- Wow & Flutter: Modulation Shape, Stereo Phase, Flux, and one of Wow Rate and Flutter Rate. The screenshot has one Rate control, and it is not clear which one it is.
- Stereo: Stereo Wow, Stereo Flutter, independent L/R modulation phases.

**On the screenshots, not described in the spec (kept):**

- The CODEC module (four controls). The spec mentions a codec-inspired degradation only as a Digital feature.
- Wow & Flutter Tempo (BPM) and Length. The spec names neither, and gives no options for Length.
- The Digital Interp options. The spec says "adjustable interpolation" but lists none. Linear is a proposal.

**Same control, different name:**

- "Amount" on Wear and Mechanics is the spec's "Wear" and "Mechanics".
- "Random" is "Randomness", "Level Var" is "Random Level Variation", "Correl." is "Adjustable correlation", "Degrade" is "Degradation".
- "Stereo Width" appears twice on the screenshots: in the bottom bar (`globalStereoWidth`) and in the Stereo module (`stereoWidth`). The spec has the same two: a global STEREO WIDTH control, and a STEREO WIDTH module section.
