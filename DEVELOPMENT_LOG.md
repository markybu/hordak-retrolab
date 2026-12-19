# Development Log

## 2026-12-10 — Verification: Phase 4c, GCC 13.3 and Clang 18.1, Release

- GCC 13.3: full build of all targets: 22 steps, 0 errors, 0 warnings. `HordakTests`: 207 suites, 0 failures. `ctest`:
  1 of 1 passed (2.9 s).
- Clang 18.1: full build of all targets: 22 steps, 0 errors, 0 warnings. `HordakTests`: 207 suites, 0 failures. `ctest`:
  1 of 1 passed (3.1 s).
- Sanitizers: AddressSanitizer and UBSan (`-fsanitize=address,undefined`, no recovery) built into all 33 DSP, parameter and
  test translation units, and linked into the test binary. The compile commands were regenerated from the current build
  first, so the four new files are in the run. The run gave 207 suites, 0 failures, no sanitizer report, exit 0.
- Standalone under Xvfb, GCC build: still running at 15 s (exit 124), no crash. The ALSA message about `/dev/snd/seq` is
  expected. Output protection is on by default, so this run covers it.
- Parameters: 107 of 107 registered. The layout test checks the count.
- Push: still blocked (PROJECT_STATUS.md, decision 6). The checkpoint zip is the copy until it is.

## 2026-12-10 — Phase 4c: master section, output protection, dry/wet, bypass, magnitude

- Phase 4 is complete: 4a magnetic loss (9) and tape filter (5), 4b space (12), and 4c master (5) with the global magnitude,
  dry/wet and bypass (3). The layout registers all 107 parameters.
- Built `MasterSection` (`Source/DSP/MasterSection.*`). Drive: the clean input, delayed by the oversampler's latency, is
  blended with the shaped signal (tanh, up to 12 dB of pre-gain, 4× oversampling). The level is divided by the square root
  of the pre-gain, as in the saturation curves. Tone: two RBJ shelves at 1 kHz with equal and opposite gains, bypassed at
  50 %. Cuts: a high pass and a low pass, each switched by a weight that moves over 20 ms, so an off cut is bit-exact.
- Built `OutputProtection` (`Source/DSP/OutputProtection.*`). It is a stereo-linked lookahead limiter with 1 ms of
  lookahead. Each input sample sets the gain needed when that sample comes out. The gain falls to a line that reaches the
  needed value exactly when the peak comes out, and recovers towards unity with a time constant of 0.1 s. It reports its
  lookahead as latency whether it is on or off.
- Dry/Wet and Bypass in `SignalChain`. The dry copy is taken after the input gain, delayed by the latency of everything
  before the mix (348 samples at 48 kHz), and given the output gain, so changing the output gain moves both parts equally.
  Bypass is a 20 ms crossfade, after the output protection, to the raw input delayed by the whole latency (396 samples).
- Magnitude: the settings are copied and scaled before the modules see them, so the stored parameters are unchanged. The
  scaled controls are listed in Docs/PARAMETERS.md (Phase 4c notes).
- Latency: 396 samples at 48 kHz (240 wow and flutter, 96 tape stop, 6 saturation, 6 master drive, 48 output protection).
  The chain latency test in `Tests/DSPTests.cpp` expects the sum of the module latencies.
- Tests: `Tests/MasterTests.cpp` (14 sections) and `Tests/GlobalControlsTests.cpp` (7 sections). `Tests/DSPTests.cpp` has
  two more parameter sections (the defaults, and the host values set on the host side), and the layout count is now 107.
  The protection test checks that the limiter is stereo-linked: a peak on the left lowers the right channel too.
- The first build and test run after writing the code passed.
- Open for the owner: the Bypass gain choice; Tone and the cut frequencies change without smoothing (listen for clicks on
  fast sweeps); the cut ranges are proposals.
- Docs: `Docs/PARAMETERS.md` (phase 4c notes), `ARCHITECTURE.md`, `PROJECT_STATUS.md` (decision 14), `NEXT_STEPS.md`,
  `CHANGELOG.md` and `README.md`.

## 2026-12-10 — Verification: Phase 4b, GCC 13.3 and Clang 18.1, Release

- GCC 13.3: the first build of the phase took 19 steps and gave one warning: `-Wfloat-equal` in the test helper
  `countChannelDifferences`. It is fixed by comparing with `<` and `>`. The full build of all targets at the checkpoint:
  0 errors, 0 warnings.
- Clang 18.1: full build of all targets: 10 steps, 0 errors, 0 warnings.
- Unit tests: `HordakTests` 184 suites, 0 failures, on both compilers (168 before phase 4b, plus 16). `ctest`: 1 of 1 passed
  on both.
- Sanitizers: AddressSanitizer and UndefinedBehaviorSanitizer (`-fsanitize=address,undefined`, no recovery) built into all 29
  DSP, parameter and test translation units, and linked into the test binary. The run gave 184 suites, 0 failures, no
  sanitizer report, exit 0. A narrower run of the two reverb translation units had found the out-of-bounds read described
  below; this full run is clean.
- Mutation check: with the reset on switch-on removed, "the reverb rang with audio from before the switch-off" fails
  (184 suites, 1 failure). With the reset restored, all pass.
- Standalone under Xvfb, GCC build: still running at 15 s (exit 124), no crash. The ALSA message about `/dev/snd/seq` is
  expected. The space is off by default, so this run covers the pass-through path; the reverb itself is covered by the unit
  tests and the sanitizer run.
- Push: still blocked (PROJECT_STATUS.md, decision 6). The checkpoint zip is the copy until it is.

## 2026-12-10 — Phase 4b: space (reverb)

- Phase 4 holds 34 parameters, built in three steps: 4a magnetic loss (9) and tape filter (5), done; 4b space (12), this
  step; 4c master (5) and the global magnitude, dry/wet and bypass (3). The work started on 2026-12-09.
- Built `SpaceReverb` (`Source/DSP/SpaceReverb.*`), a `ModuleBase`. The mono sum of the input goes through the pre-delay, then
  into eight damped comb lines in parallel and four allpass stages in series for each channel, with Freeverb's line lengths.
  The echo layer (Tape Echo type only), the tone lowpass, the width, and the dry and wet gains follow. The right channel's
  lines are 23 samples longer at 44.1 kHz, scaled to the rate, so the two sides differ.
- Size and Pre-Delay change their delay lines over 0.1 s, so a change does not click.
- Decay: each comb's feedback is set so that its sound falls by 60 dB in the reverberation time. A delay of d seconds is
  multiplied by 10^(−3d / RT60) on each pass. RT60 runs from 0.4 s to 10 s, on a log scale, times the type's factor.
- Level, a fix made in this phase: the damping lowpass in each loop takes away power, on average the fraction (1 − d) / (1 + d)
  per recirculation. The first version set the level from the feedback alone, so at the default damping the tail was about
  2.8 times too quiet in power (4.5 dB). The tail test at 0.5 s caught it. The level now includes the damping. The test
  threshold was not changed. A regression test holds the power within 3 dB from no damping to full damping.
- Defect, found with AddressSanitizer: the first run of the new tests had five failures in five sections. The output began at
  480 samples, before the 50 ms pre-delay; the tail check at 2.5 s failed; the long and short decay checks failed (the long
  decay came out quieter than the short one); the reverb rang after a reset; and it rang after a switch-off. The cause was one
  defect: `GlidingDelay::readAt` could read one sample past the end of its storage. A position a hair below zero (about
  −2e−13) comes from a length a hair above a whole number, which is the rate scale 48000 / 44100 times an integer line length.
  Adding the storage size to such a position rounds it to exactly that size, so the index equals the size. Only whole-number
  lengths were hit: the left channel's eighth comb (1760 samples) and second allpass (480 samples) at 48 kHz. That explains
  the early output and the ringing after the resets. A second wrap test fixed it. After the fix the timing, reset and
  switch-off checks passed. One tail check remained, which led to the level fix above.
- Diagnostic test sections and trace code were added while finding these defects. All were removed before the checkpoint. The
  final test file has 14 sections.
- The first Standalone run used a binary left from an older build. It was discarded, and the run was repeated on the binary
  built at the checkpoint. The Standalone executable comes from the `HordakRetroLab_Standalone` target.
- Tests: 14 sections in `Tests/SpaceReverbTests.cpp`: latency at 44.1, 48 and 96 kHz; bit-exact when off, and when the dry is 1
  and the wet 0; silence until the pre-delay; a fading tail; a longer decay giving a longer tail; width at 0 and 1; tone;
  ducking; every type finite and bounded at the largest settings; a mono reverb; reset; switching on from silent memory; and
  the level at any damping. Two parameter sections in `Tests/DSPTests.cpp`, and the layout count, now 99 instead of 87.
- Parameters: `spaceOn` to `spaceDucking`, with the screenshot defaults: Vintage Plate, Size 50 %, Decay 50 %, Pre-Delay 10 ms,
  Damping 40 %, Diffusion 70 %, Tone 50 %, Width 100 %, Wet 30 %, Dry 100 %, Ducking 0 %.
- Docs: `Docs/PARAMETERS.md` (phase 4b notes), `ARCHITECTURE.md` (chain and components), `PROJECT_STATUS.md` (decision 13),
  `NEXT_STEPS.md`, `CHANGELOG.md` and `README.md`.

## 2026-12-09 — Verification: Phase 4a, GCC 13.3 and Clang 18.1, Release

- First build, GCC 13.3: 52 steps, 0 errors, 0 warnings. First build, Clang 18.1: 52 steps, 0 warnings.
- Unit tests: `HordakTests` 168 suites, 0 failures, on both compilers (141 before phase 4a, plus 27). `ctest`: 1 of 1 passed on both.
- Mutation check on the switch-on reset: with the two resets removed, the two switch-on tests fail ("audio from before the
  switch-off came back as print-through" and "the filter rang with audio from before the switch-off"). With them restored,
  both pass. The check is how the regression tests were confirmed to test something.
- Standalone under Xvfb, GCC build: still running at 15 s (exit 124), no crash. The ALSA message about `/dev/snd/seq` is
  expected.
- Latency: 342 samples at 48 kHz, unchanged. The chain latency test passes: the new modules add none.

## 2026-12-09 — Phase 4a: magnetic loss and tape filter

- Phase 4 holds 34 parameters. It is built in three steps: 4a magnetic loss (9) and tape filter (5), this step; 4b space
  (12); 4c master (5) and the global magnitude, dry/wet and bypass (3).
- The specification in Docs/PARAMETERS.md gives the names, the shown values and the proposed ranges, but not the behaviour.
  The behaviour is the author's reading, written up in the phase 4a notes of Docs/PARAMETERS.md, as in the earlier phases.
- Dropout and Intensity: Dropout is the rate of the dropouts and Intensity their depth. Intensity could not be an overall
  scale as in the tape mechanics, because the global Magnitude (phase 4c) is that scale. In the tape mechanics Intensity
  is an event rate, so here the rate is Dropout, which matches the Dropouts control of the tape wear.
- The print-through is a feedforward copy of the input 0.6 s later, so it adds no latency. It is dulled by a one-pole
  lowpass at 3 kHz and added at up to -34 dB.
- The tilt is two RBJ shelves at 1 kHz with a slope of 1, up to 6 dB each way. Their gains are opposite and their corners
  are the same, so the sum is flat at 1 kHz. The tilt runs before the two cutoffs, so the cutoffs keep their values.
- Defaults: both switches are off, so the module does nothing. With the switch on and the tape filter at its defaults, the
  output is bit-for-bit the input: a cutoff at its limit and a zero tilt are not run.
- Placement: after the codec and before the output gain, as in the target design. Space goes between the magnetic loss and
  the filter in 4b.
- Found by reading the code, after the first passing run (not by a test): switching a module on kept the old memory. The
  print-through delay line still held audio from before a switch-off, and the filter kept the state of its last block. The
  fix clears the state when a module switches on. Two regression tests cover it.
- A test mistake, found when the mutation check did not fail: the first switch-on test processed 48000 samples before the
  switch-off. That was longer than the 0.6 s delay line, so the impulse had already left the line and the test passed
  without the fix. It now processes 1000 samples. The check then failed as it should.
- A stale count in ARCHITECTURE.md was corrected. After phase 3b, the registered count was 71, not 73. 73 is the count after
  phase 3c. The layout has 87 `layout.add` calls and 87 IDs, which match after phase 4a.
- Possible follow-up, not done: the dropout code in `TapeWear` and `MagneticLoss` is nearly the same. It can become one
  shared helper when a third module needs it.

## 2026-12-08 — Phase 3c: tape stop

- Built `TapeStop` (`Source/DSP/TapeStop.*`). It is not a `ModuleBase`: `ModuleBase` does not run a module while its switch
  is off, and the restart has to keep running after the switch goes off. `SignalChain` calls it after the tape wear, in every
  block, whether the switch is on or off.
- Design: the input goes into a ring buffer, and the output is read from it at the tape speed. The speed is 1 at rest and
  follows a cosine ramp to 0 over the stop. The stop's length is the chosen number of bars at the host tempo, taken when the
  switch changes. The restart ramps back to 1 over 0.5 s (or over the stop's length, if shorter), and then the read point
  catches up with the input in a 20 ms crossfade. The output is faded only below 10 % speed.
- Latency: 96 samples (2 ms) at 48 kHz, at every rate. It is reported always, because the tape stop is always in the chain.
- A review of the long-hold path, done before the first build, found a fault. While the tape is held stopped, the read point
  falls behind the input until it reaches the limit of the ring, and then it is moved back with a crossfade. The move was made
  at any speed. A restart that began with the lag near the limit crossed it while the tape was audible, so the output jumped
  about one second of audio inside a 20 ms crossfade. By estimate, that happens for roughly a quarter of the possible phases
  of a long hold. The fix: a second threshold, `quietRelocateAt`, one restart's length below the limit. The move is made there
  only while the speed is below 10 %, where the output is silent. The limit still moves the read point at any speed, as a
  backstop. A restart from `quietRelocateAt` adds at most half its length to the lag, so it cannot reach the limit.
- Regression test: the last section of `Tests/TapeStopTests.cpp` runs at 8 kHz. It finds the lag of the first move, then
  restarts from a range of lags just below it, and checks that the read point never falls while the speed is between 10 %
  and 100 %. With the old rule, the test failed: "the read point was moved back while the restart was audible". With the fix
  it passes. The old rule was put back only for that check, and the fix was restored afterwards.
- Wiring: `SignalSettings::tapeStop` holds the switch and the length. `SignalChain::setSettings` sets the tempo from the host
  (120 BPM when there is none). `ParameterCache::read` fills the switch and the length.
- Parameters: `tapeStopOn` (off) and `tapeStopLength` (1 bar, the fourth of six choices). 73 of 107 are registered.
- Docs: `Docs/PARAMETERS.md` (phase 3c notes), `ARCHITECTURE.md` (chain and components), `PROJECT_STATUS.md` (decision 11).

## 2026-12-08 — Verification: Phase 3c, GCC 13.3 and Clang 18.1, Release

- GCC 13.3: the first build took 19 steps, with 0 errors and 0 warnings. After the regression check, the rebuild with the fix
  restored took 7 steps, with 0 errors and 0 warnings. `HordakTests`: 141 suites, 0 failures. `ctest`: 1 of 1 passed.
- Clang 18.1: 19 steps, 0 errors, 0 warnings. `HordakTests`: 141 suites, 0 failures. `ctest`: 1 of 1 passed.
- Standalone under Xvfb (GCC): still running when the timeout ended (exit code 124), no crash. The ALSA message about
  `/dev/snd/seq` is expected. The tape stop is off by default, so this run covers the pass-through path only.

## 2026-12-07 — Verification: Phase 3b, GCC 13.3 and Clang 18.1, Release

- GCC 13.3: the first build took 23 steps, with 0 errors and 1 warning: `-Wshadow` in `PluginProcessor.cpp` (line 46).
  A local named `playHead` shadowed the processor's own member. The local is now `hostPlayHead`. The rebuild took 5 steps,
  with 0 errors and 0 warnings. `HordakTests`: 126 suites, 0 failures. `ctest`: 1 of 1 passed.
- Clang 18.1: 23 steps, 0 errors, 0 warnings. `HordakTests`: 126 suites, 0 failures. `ctest`: 1 of 1 passed.
- Standalone under Xvfb (GCC): still running when the timeout ended (exit code 124), no crash. The ALSA message about
  `/dev/snd/seq` is expected: this machine has no MIDI device. All modules are off by default, so this run covers the
  pass-through path only.
- Push: blocked. `add_repo` for `markybu/hordak-retrolab` returned "not found on github.com, or this session's GitHub
  credential doesn't have access to it". Nothing was pushed and no remote was added. The owner needs to connect GitHub
  (claude.ai Settings → Connectors) and grant access to that repository, then Claude retries the push. A later
  `list_repos` check found no repository matching "hordak".

## 2026-12-07 — Phase 3b: wow and flutter, stereo, global stereo width, analog drift

- Built `WowFlutter` (`Source/DSP/WowFlutter.*`), `StereoWidth` and `StereoImage` (`Source/DSP/StereoWidth.*`), and
  `AnalogDrift` (`Source/DSP/AnalogDrift.*`). `WowFlutter` and `StereoWidth` are `ModuleBase`s, so they have the same ON/OFF
  crossfade and the same bit-exact off state. `StereoImage` and `AnalogDrift` have no ON switch: their amount is the control.
- Wow and flutter: a delay line with a 5 ms centre, read with four-point Hermite interpolation. The centre is rounded to a
  whole number of samples, so at zero depth the output is bit-exact. The module reports the centre as its latency (240 samples at 48 kHz).
- Pitch rule: the delay swing is p / (2πf), where p is the peak pitch change at full depth (0.6 % for the wow, 0.3 % for the
  flutter). This keeps the pitch change at its depth at every rate the cap allows. A fixed swing would give 2.5 times the pitch change at 2 Hz
  as at 0.8 Hz. The swing is capped at 2 ms (wow) and 0.5 ms (flutter), so slow rates stay inside the delay. The cap applies below
  about 0.5 Hz for the wow and about 1 Hz for the flutter, and there the pitch change is smaller than its depth.
- Correlation: each side's depth wander is √ρ · shared + √(1 − ρ) · own. That makes the correlation between the sides exactly ρ.
  At 100 % the sides are identical; at 0 % they are independent. The correlation counts only while the Stereo module is on.
  Otherwise `SignalChain` passes 100 %, which leaves the image as it was.
- Sync: one wow cycle is Length beats at the host tempo, and the flutter is eight times the wow. The host tempo comes from
  `AudioPlayHead::getPosition()` in `processBlock`. Without one (the Standalone app), the Tempo parameter (120 BPM) is used.
- Stereo: mid/side, with the side scaled by the width. At exactly 1 the signal passes untouched, because the mid/side round
  trip would change the last bits.
- Analog drift: the level and the tone wander on shared random sources at 0.2 Hz and 0.15 Hz. The tone only moves toward a
  6 kHz lowpass, so it is never brighter than the input. Both channels get the same change.
- Placement: `SignalChain` runs input gain, preamp, noise (Pre), mechanics, wow and flutter, stereo, wear, saturation, digital
  degradation, codec, output gain, noise (Post), analog drift, global stereo width. The chain latency is the sum of the module
  latencies: 246 samples at 48 kHz.
- Parameters: 13 (`wowFlutterOn` to `wowFlutterTempo`, `stereoOn` to `stereoCorrelation`, `globalStereoWidth`, `analogDrift`).
  71 of 107 are registered now. The Length choices (1/2, 1, 2, 4, 8 beats) are a proposal; the spec gives no options.
- Tests: `Tests/PlaybackTests.cpp` (17 test sections). The chain latency test in `Tests/DSPTests.cpp` now expects the saturation
  latency plus the wow and flutter latency.
- Docs: `Docs/PARAMETERS.md` places Tape Stop under phase 3c. Its section had been labelled "Wow & Flutter (phase 3b)" by mistake,
  and that is corrected.

## 2026-12-07 — Verification: Phase 3a, GCC 13.3 and Clang 18.1, Release

- GCC 13.3: 24 steps (the first build after the new files), 0 errors, 0 warnings. `HordakTests`: 109 suites, 0 failures.
  `ctest`: 1 of 1 passed.
- Clang 18.1: 24 steps, 0 errors, 0 warnings. `HordakTests`: 109 suites, 0 failures. `ctest`: 1 of 1 passed.
- Standalone under Xvfb (GCC): still running at 15 s (exit code 124), no crash. The three modules are off by default,
  so this run covers the pass-through path only.
- Measurements, the same on both compilers (Release, 48 kHz):
  - Preamp third harmonic of a 1 kHz sine at amplitude 0.2: 0.0033 at 0 dB drive, 0.154 at 24 dB.
  - Preamp hiss RMS at 100 %: 0.00173 (about −55 dBFS).
  - Motor rumble RMS at 100 % Amount and Motor: 0.0042 (about −48 dBFS).
  - Tape Age level at 1 kHz: 0.836 (the 1.5 dB drop, and the lowpass barely touches 1 kHz).
- Push: not done. GitHub is still not connected to this session. The checkpoint zip is the copy until it is.

## 2026-12-07 — Phase 3a: tape preamp, mechanics and wear

- Built `TapePreamp`, `TapeMechanics`, `TapeWear` and the `SmoothRandom` source (`Source/DSP/ModulationEngine.*`). Each is
  a `ModuleBase`, so each has the same ON/OFF crossfade and the same bit-exact off state. None reports latency.
- Phase 3 is split into three increments. 3a: preamp (7), mechanics (5) and wear (6), 18 parameters. 3b: wow and flutter (8),
  stereo (3), global stereo width (1) and analog drift (1). 3c: tape stop (2). The split follows the chain of the master
  specification: preamp and noise, then mechanics, then wow and flutter, then wear.
- Placement: `SignalChain` runs input gain, preamp, noise (Pre), mechanics, wear, saturation, digital degradation, codec,
  output gain, noise (Post). Wow and flutter (3b) goes between the mechanics and the wear. Tape stop (3c) goes before the saturation.
- Preamp. The curve is `tanh(drive · (x + 0.06)) − tanh(drive · 0.06)`, so silence stays silent. It is divided by √drive, as
  in the saturation module. Its DC is removed by a 5 Hz highpass. Boost adds 6 dB through the same decibel conversion as the
  saturation module. The readings are the author's, as for the other modules.
- A fault found in review before the first build: the preamp's DC blocker never received its cutoff. A one-pole highpass with
  no cutoff passes nothing, so the shaped path would have been silent. The 5 Hz cutoff is now set in `updateDerived`.
- Mechanics. The rumble is white noise low-passed at 80 Hz, so its RMS is about 0.042 before the gain. Clicks are impulses at up
  to about 3 a second, softened by a 2.5 kHz lowpass and decaying within a few milliseconds. Each channel has its own random source.
- Wear. The level wander is `1 + u + u²/2` with `u` up to ±0.23, which is ±2 dB. The second-order form is within 0.03 dB at 2 dB.
  Dropouts are sine-squared dips of 5 to 40 ms. Frequency loss and tape age are one-pole lowpasses that run on every sample, so a
  branch that is switched in does not click.
- Parameters: 18 (`preampOn` to `preampOutput`, `wearOn` to `wearTapeAge`, `mechanicsOn` to `mechanicsRandom`), with the
  screenshot defaults and proposed ranges. 58 of 107 are registered now.
- Tests: `Tests/TapeTests.cpp` (26 test sections) and the three parameter tests in `Tests/DSPTests.cpp`. The chain test checks
  that the idle chain returns the input delayed by its latency, bit-exact, and that the tape modules change the signal only
  when they are on.

## 2026-12-07 — Phase 2d: digital degradation and codec

- Built `DigitalDegradation` (`Source/DSP/DigitalDegradation.*`) and `Codec` (`Source/DSP/Codec.*`), both as `ModuleBase`,
  so each has the same ON/OFF crossfade and the same bit-exact off state. Neither reports latency.
- Placement: `SignalChain` runs input gain, noise (Pre), saturation, digital degradation, codec, output gain, noise (Post).
  The target design puts DIGITAL after DISTORT, and this keeps that order. The tape modules come with Phase 3.
- Digital degradation. The spec names the features but not the controls, so these readings are the author's:
  - Rate and Interp: one capture per interval. The rate runs from 1 to 48 kHz and is limited to the host rate.
    Hold repeats the capture. Linear ramps from the previous capture to the new one, so it lags by about one interval.
    Linear is a proposal; the spec lists no options.
  - No anti-alias filter precedes the capture. The aliasing is kept as part of the sound. This is a decision for the owner.
  - Bits and Crush: whole bits from 1 to 16, rounded to steps of 1 / 2^(bits − 1). Crush blends the rounding in.
  - Jitter: the interval changes by up to ±50 % at 100 %, with a minimum of one sample.
  - Artifacts: each sample starts a stutter with probability 0.0005 × Artifacts. A stutter lasts 2 to 24 samples.
    At 100 % that is about 24 stutters per second at 48 kHz.
  - Noise: uniform hiss with a peak of 0.01 at 100 %, added before Tone.
  - Tone: as in the saturation module. Both filters run on every sample, so they are current when Tone changes.
- Codec. The readings are the author's:
  - Bandwidth: a 12 dB/octave lowpass (second order, Q 0.707), cutoff 1.5 kHz at 0 % to 20 kHz at 100 % on a log scale.
    Bypassed at 100 %. The filter keeps running while it is bypassed.
  - Smear: four first-order allpass stages with gains 0.7 × Smear × (1 − 0.15 × stage). They change phase, not level,
    so transients spread out in time. Bypassed at 0 %, with the stages still running at zero gain.
  - The name describes the sound only. There is no encoder.
- Parameters: 16 (`digitalOn` to `digitalMix`, `codecOn` to `codecMix`), with the screenshot defaults. Digital: Amount 50 %,
  Bits 16, Rate 48 kHz, Crush 0, Jitter 0, Noise 0, Tone 50 %, Artifacts 0, Mix 100 %. Codec: Amount 50 %, Bandwidth 100 %,
  Smear 0 %, Mix 100 %. 40 of 107 are registered now.
- Tests: `Tests/DigitalTests.cpp` (13 digital checks and 6 codec checks) and three in `Tests/DSPTests.cpp`.
- One test failed on the first GCC run: "the second run differed from the first". The cause was the test, not the module.
  The first run starts with the 20 ms fade-in from `prepare()`, because the module is switched on after it is prepared.
  `reset()` sets the fade to its target at once, so the second run started fully on. The test now calls `reset()` before
  the first run as well. The module was not changed.

## 2026-12-07 — Verification: Phase 2d, GCC 13.3 and Clang 18.1, Release

- GCC 13.3: 20 steps (incremental, the first build of the phase), 0 errors, 0 warnings. After the test additions, 3 steps.
  After the reset-test fix, 3 steps. `HordakTests`: 81 suites, 0 failures. `ctest`: 1 of 1 passed.
- Clang 18.1: 20 steps (incremental), 0 errors, 0 warnings. `HordakTests`: 81 suites, 0 failures. `ctest`: 1 of 1 passed.
- Standalone under Xvfb (GCC): still running at 15 s (exit code 124), no crash. Digital degradation and the codec are off
  by default, so this run covers the pass-through path only.
- Push: the owner asked for a push so the code is not lost again. No remote is configured and GitHub is not connected to
  this session, so the push is not done. The checkpoint zip is the copy until it is.

## 2026-12-06 — Phase 2c: saturation

- Built `Saturation` (`Source/DSP/Saturation.*`) as a `ModuleBase`. Eight curves: Tape, Tube, Transistor,
  Analog Console, Soft Clipping, Hard Clipping, Fuzz, Warm Overdrive. The curves run at 4× through
  `juce::dsp::Oversampling` (half-band polyphase IIR, max quality). The module reports 6 samples of latency,
  and its dry path is delayed by the same amount, so Amount, Mix and the ON/OFF crossfade stay aligned.
- Placement: `SignalChain` runs input gain, noise (Pre), saturation, output gain, noise (Post). The spec's
  chain puts NOISE before DISTORT, and this order keeps that relative order. The tape mechanics come later.
- Ten parameters (`satOn` to `satOutput`), registered with the screenshot defaults. Module ON is off by
  default. Ranges are proposed: Drive 0 to 24 dB, Bias −100 to 100 % (bipolar), Output ±24 dB.
- The spec names the controls but does not define them. These readings are the author's and need the owner's
  confirmation:
  - Drive is the gain into the curve. Boost adds 6 dB of drive.
  - Each curve is divided by √drive. More drive adds colour rather than level: the quiet-signal level rises by
    √drive, and the curve's ceiling falls by the same factor. Fuzz has a slope of 3 at the origin, so it is
    louder on quiet signals.
  - Amount blends the clean and the shaped signal. At 0 the output is the clean input, bit-exact.
  - Tone: below the middle, a one-pole lowpass from 20 kHz (at the middle) down to 1.2 kHz (at 0), on a log
    scale. Above the middle, it adds high frequencies: x + k·(x − lowpass at 1 kHz).
  - Bias: a DC offset of up to ±0.3 into the curve. The shaped signal is high-passed at 5 Hz, so no DC leaves
    the module.
  - Harmonics: a blend between the curve of the type (0) and hard clipping (1). This is a guess at the
    screenshot control.
  - Output: gain on the processed signal, before Mix.
  - Mix: dry/wet, after Amount, Tone and Output.
- `Tests/SaturationTests.cpp`: 12 checks. Three checks were added to `Tests/DSPTests.cpp`: the chain reports
  the saturation latency, saturation inside the chain changes the signal only when it is on, and the
  saturation parameters' defaults and host values.
- The first run failed 8 checks of the bounded-output test. The check covered the first 20 ms, while the
  module is still switching on and the dry input (amplitude 4.0) passes through. The check now starts after
  the 0.5 s settle. The module was not changed.
- Measured on the Release builds (GCC and Clang print the same figures):
  - Third harmonic of a 1 kHz tape stage at amplitude 0.2: 0.0033 at 0 dB drive, 0.243 at 24 dB.
  - Hard Clipping with a 15 kHz input at 12 dB drive: the 3 kHz alias is 0.132 at the base rate and 0.0032
    with 4× oversampling, 32 dB lower.
  - Saturation latency: 6 samples. The chain reported 0 before this phase.
- Parameters: 24 of 107 are registered now.

## 2026-12-06 — Verification: Phase 2c, GCC 13.3 and Clang 18.1, Release

- GCC 13.3: 62 steps, 0 errors, 0 warnings. After one test fix, 3 steps, 0 errors, 0 warnings.
  `HordakTests`: 59 suites, 0 failures. `ctest`: 1 of 1 passed.
- Clang 18.1: 62 steps, 0 errors, 0 warnings. `HordakTests`: 59 suites, 0 failures. `ctest`: 1 of 1 passed.
- Standalone under Xvfb (GCC): still running at 15 s, no crash. Saturation is off by default, so this run
  covers the pass-through path only. The ALSA message about `/dev/snd/seq` is expected.

## 2026-12-06 — Phase 2b: noise generator

- Built `NoiseEngine` (`Source/DSP/NoiseEngine.*`) as a `ModuleBase`, so it has the same ON/OFF
  crossfade and the same bit-exact off state as the other modules.
- Placement: `SignalChain` runs input gain, then the noise if Routing is Pre, then output gain, then the
  noise if Routing is Post. Pre noise is scaled by the output gain; Post noise is not. This is an interim
  placement; the target design puts the noise between the preamp and the tape mechanics (Phase 3).
- Nine types, all generated:
  - Vinyl Crackle: pink noise at 0.2 plus random clicks.
  - Vinyl Surface Noise: pink noise.
  - Cassette Hiss and Analog Tape Hiss: white noise band-limited to 1 to 19 kHz and 0.8 to 12 kHz.
  - VHS Noise: white noise band-limited to 1.5 to 8 kHz, with a slow 0.7 Hz level wobble.
  - Electrical Hum: 60 Hz with its first four harmonics. Both channels hear the same mains.
  - Studio Room Noise: brown noise.
  - Static Noise: white noise whose level jumps between random targets.
  - Dust and Random Transient Crackles: clicks only.
- Behaviour of the other controls:
  - Stereo mixes an independent noise source into the right channel and keeps the power constant.
  - Follow and Ducking read the dry input level before the noise is added (attack 5 ms, release 100 ms,
    full effect at a peak of 0.25).
  - Tone below the middle darkens with a one-pole lowpass (800 Hz at 0 to 20 kHz at 50 %). Above the middle
    it adds high-frequency tilt.
  - High Cut and Low Cut filter the noise only, never the signal.
  - Texture sets the crackle density and the VHS wobble depth. Randomness sets the spread of the crackle
    levels and the static bursts.
- Level calibration. The first Release run measured RMS at 100 % amount from 0.0097 (Dust crackle) to 0.21
  (Static). The crackle types keep their own level, because they are sparse clicks; a higher RMS would make
  them too loud. The seven continuous types were trimmed to 0.06 RMS (`typeTrim` in NoiseEngine.cpp). This
  is a measured match, not a listening test. The owner needs to listen to it.
- Parameters: twelve IDs (`noiseOn` to `noiseRandom`), registered after the 2a group with the screenshot
  defaults. Ranges are proposed. The choice lists follow the spec; routing is "Pre" and "Post". 14 of 107
  are registered now.
- Tests: `Tests/NoiseTests.cpp` (14 checks) and two parameter checks in `Tests/DSPTests.cpp`. The first run
  used a wide level band and logged the RMS of each type. The band was then narrowed and a level-matching
  check was added.

## 2026-12-06 — Verification: Clang 18.1, Phases 2a and 2b

- Phase 2a, Release: 51 of 51 steps, 0 errors, 0 warnings. `HordakTests`: 27 suites, 0 failures. `ctest`:
  1 of 1 passed. This closes the Clang gap recorded for Phase 2a.
- Phase 2b, Release, incremental: 17 steps, 0 errors, 0 warnings. `HordakTests`: 44 suites, 0 failures.
  `ctest`: 1 of 1 passed.
- Phase 2b, GCC 13.3, Release, incremental: 17 steps, then 8 after the calibration change. 0 errors, 0 warnings.
  `HordakTests`: 44 suites, 0 failures.
- Standalone under Xvfb (GCC build, Phase 2b): still running at 15 s, no crash. Noise is off by default, so
  this run covers the pass-through path only. The ALSA message about `/dev/snd/seq` is expected.

## 2026-12-06 — Phase 2a: signal chain, input and output gain

- Built `ModuleBase` (the module contract), `GainStage`, `SignalChain`, the parameter layout and
  `ParameterCache`, and the `HordakTests` unit tests.
- Review before the first build: `SmoothedValue::setTargetValue` was called every block, which could
  restart the ramp. It is now called only when the target changes. The module ON flag became
  `std::atomic<bool>`, because the audio thread reads it while the message thread writes it.
- Build failure: `reference to 'dsp' is ambiguous`. `JuceHeader.h` has `using namespace juce;`, so a
  bare `dsp` clashes with `juce::dsp`. Fixed by naming the code `hordak::dsp` and `hordak::params`.
  `DONT_SET_USING_JUCE_NAMESPACE` would also have fixed it, but it forces a full JUCE rebuild and
  changes every JUCE include, so it was not used.
- `-Wfloat-equal` on exact float comparisons. The comparisons in `GainStage` and in the tests are
  exact on purpose, so they use `juce::exactlyEqual`, which says so.
- Warning from JUCE itself: `juce_LookAndFeel_V2.cpp:413` triggers GCC 13's `-Wdangling-reference`.
  It is switched off for GCC only, in both targets (`HORDAK_JUCE_GCC_FLAGS` in CMakeLists.txt). Clang
  has no such warning. The flag change rebuilt every JUCE object.
- GCC 13.3 Release: 54 of 54 steps, 0 errors, 0 warnings. `HordakTests`: 27 suites, 0 failures.
  `ctest`: 1 of 1 passed. VST3 exports `GetPluginFactory`, `ModuleEntry` and `ModuleExit`.
  Standalone under Xvfb still running at 12 s, no crash.
- Parameters: the MODULES and TAPE screenshots show 107 parameters including global bypass, the same
  count as the earlier architecture document. Names, types, shown values and phase are in
  `Docs/PARAMETERS.md`. Ranges and IDs are proposed; the earlier IDs are not available.
- The spec and the screenshots differ in several places (Wow & Flutter Rate, Stereo modulation,
  CODEC, the choice lists). They are listed in `Docs/PARAMETERS.md` for the owner to decide. The
  spec-only controls are not registered yet.

## 2026-12-04 — Earlier repository lost; rebuild authorised

- The working container was replaced. The earlier repository (phases 1 to 5, increment 8
  uncommitted) was not in the new container. It had no commits, no remote and no archive.
- The owner has no copy and authorised a rebuild from the master specification and the project
  documents.
- Plan: rebuild in verified, committed increments. Every checkpoint is a zip with `.git`, sent to
  the owner.

## 2026-12-04 — Phase 1: environment and first build

- Environment: Ubuntu 24.04, Linux x86_64, 2 vCPU. GCC 13.3.0, Clang 18.1.3, CMake 3.28.3,
  Ninja 1.11.1.
- JUCE 9.0.5 is fetched by tag through `FetchContent` (shallow). Commit `d60b7a7`.
- Licence check: JUCE is dual-licensed (AGPLv3 or commercial). The VST3 SDK inside JUCE is MIT.
  Recorded in [LICENSES.md](LICENSES.md).
- The first Release build failed on missing X11 extension headers (`X11/extensions/Xrandr.h`,
  then `XInput2.h`). Installed the X11 development packages (`libx11-dev`, `libxrandr-dev`,
  `libxinerama-dev`, `libxcursor-dev`, `libxext-dev`, `libxi-dev`, `libxrender-dev`, `libxtst-dev`).
- `-Wshadow` warning in `PluginEditor.cpp`: the constructor parameter `processor` hid the
  base-class member. Renamed the parameter to `audioProcessor`.

## 2026-12-05 — Standalone link failure: stale pkg-config cache

- Symptom: the Standalone link failed with about 230 undefined `snd_*` references (ALSA). The
  project sources had no warnings.
- Cause: the CMake configure ran at 2026-12-04 20:21:25. `libasound2-dev` was installed at
  20:21:56 (dpkg log). CMake's `FindPkgConfig` caches its results. The cache recorded ALSA as not
  found, and the build did not configure again. JUCE therefore never added `libasound.so` to the
  link.
- Fix: run the configure step again. `juce_audio_devices_LINUX_DEPS_FOUND` became 1, and
  `libasound.so` appeared on the link lines of both targets. The VST3 binary does not end up with
  an ALSA dependency, because nothing in it refers to ALSA (`--as-needed`). The Standalone does.
- Rule: configure again after installing system packages, or delete the build folder.

## 2026-12-05 — Verification: GCC 13.3, Release

- Build log: 0 errors, 0 warnings.
- Standalone: `readelf -d` lists `libasound.so.2`, `libfontconfig.so.1` and `libfreetype.so.6`.
  `ldd` reports no missing libraries.
- VST3 (`HORDAK RETROLAB.so`): exports `GetPluginFactory`, `ModuleEntry` and `ModuleExit`.
- Standalone under Xvfb at 1280×800: still running at 8 s and 12 s, no crash. The test stopped it.
  The only log line is `ALSA lib seq_hw.c ... /dev/snd/seq`, expected on a machine without MIDI.
- Screenshot: the placeholder window, with the title and a centred label on the background colour.
  JUCE's Standalone shows the banner "Audio input is muted to avoid feedback loop" by default
  when the plugin has audio inputs. That is standard JUCE behaviour.

## 2026-12-05 — Verification: Clang 18.1, Release

- Build: 66 of 66 steps, 0 errors, 0 warnings. Compiler `clang++-18` (18.1.3).
- Standalone: `readelf -d` lists `libasound.so.2`, `libfontconfig.so.1`, `libfreetype.so.6` and
  `libatomic.so.1`. `ldd` reports no missing libraries.
- VST3: exports `GetPluginFactory`, `ModuleEntry` and `ModuleExit`. Unlike the GCC build, this
  binary lists `libasound.so.2` as needed, because the linker keeps it. ALSA is installed on
  standard Linux desktops, so this is harmless, but it is a runtime dependency to know about.
- Standalone under Xvfb: still running at 10 s, no crash. Same ALSA message as the GCC build.

## 2026-12-05 — Backups

- `Scripts/backup.sh` is in place. It zips the repository with `.git` (build output and the JUCE
  checkout excluded), tests the archive with `unzip -t`, and writes a SHA-256 file next to it.
- Checkpoint zips go to the owner. The first (uncommitted, before the link fix) was sent on
  2026-12-05. The committed Phase 1 state is the second checkpoint.

## Not verified and not claimed

- Windows and macOS builds: not performed. This environment is Linux only.
- pluginval and the Steinberg VST3 validator: not run. `pluginval` is not installed here. Planned
  for Phase 6.
- Ableton Live 11 and 12: not tested.
- Audio processing: none. Phase 1 is a pass-through by design.

## 2026-12-11 to 2026-12-12 — Phase 5: interface, vinyl section, envelope follower, usability

Scope: the Phase 5 brief ("FASE 5 EXPANDIDA"), items A to G, and its six required tests. It is one commit; PROJECT_STATUS.md
says why.

### Choices made while building

These are the author's choices. They are open decision 15 in PROJECT_STATUS.md.

- `VinylEngine` is a section with its own settings and a fixed latency of 336 samples (WowFlutter 240, TapeStop 96). It is not a
  `ModuleBase`, because it has no ON switch and its latency must not move when a control moves.
- At the neutral settings the section does no DSP, but its delay keeps running. A change between neutral and active is a 20 ms
  crossfade. Before processing starts from rest, it is warmed up on the last latency samples, so the wow, the tape and the filters
  are in a steady state when the crossfade begins.
- Spin Down is a latching switch (on at 0.5 and above): on stops the turntable over 4 s, off restarts it over 0.5 s.
- Warp is the wow of WowFlutter alone, at 0.4 Hz, with its depth set by Warp.
- RPM changes the bandwidth only. The top end is scaled by 1.0, 1.2 and 1.5, and the bass rolloff by 1.0, 0.8 and 0.5, for 33, 45 and 78 RPM.
- Envelope follower: attack 5 ms, release 200 ms, with the input level read from −60 dB (0) to 0 dB (1).
- MIDI learn: the next controller message after "MIDI Learn" is assigned, and the audio thread sets the parameter with
  `setValueNotifyingHost`. One controller per parameter.
- A and B: the first morph move stores the live settings in the active slot. Selecting a slot or copying ends a morph first.
- The meter peaks, the modulation rates and the learn state cross from the audio thread through atomics only.

### Problems found and fixed

Build (GCC and Clang):
- `CustomKnob.cpp` used `formatValue` without including `ControlFormat.h`.
- JUCE 9 has no `TabbedButtonBar::tabBackgroundColourId`. The tab colours come from `addTab` and from the look-and-feel's `drawTabButton`.
- The plugin target needed `Source` on its include path, and the processor needed `ParameterIDs.h`.
- `Font` has no `getStringWidthFloat` in JUCE 9. `GlyphArrangement::getStringWidth` is the call.
- Clang: `ModuleCard` kept a reference it never used. Removed. GCC does not report unused private fields, so only Clang showed it.

Tests:
- The knob check accepted only float parameters, and `vinylYear` is an int. Knobs now accept both. `SliderParameterAttachment`
  copies the range and the interval, so integer knobs work.
- The crackle density test counted the tails of clicks. It now counts their starts, using diagnostic counters in `NoiseEngine`
  and `VinylEngine` that the DSP does not read.

Look:
- The tab names were not drawn: the look-and-feel's `drawTabButton` override skipped the text.
- The tab content took the colour of the current tab, because `TabbedComponent` fills its content with it. `PanelBase` now paints
  its own page background.
- Knob and combo labels were clipped, the meter scale labels were clipped at −12 dB, and knobs in the fill rows were too large.
  Labels now fit their text, the meter scale is wider, and knob sizes are capped and scale with the window.

Morph and A/B (found in review, before the test run):
- A morph that ended at one end left the active slot wrong. `SnapshotSlots::adopt` now sets it without storing or restoring.
- Selecting or copying during a morph stored the mix in the active slot. `endMorph()` now runs first.
- Restoring a snapshot with `replaceState` shared nodes with the stored snapshot. The restore now copies the tree first.
- Saving during a morph stored the mix. `settledSnapshot()` now stores the slot the morph started from.
- The footer's morph slider moved under the user during a morph. `FooterBar::refresh()` now skips while morphing, and the editor's
  timer refreshes the footer, which it had not done.

Layout:
- The top bar moved out of the editor into `TopBar`, and the three pages into their own headers. The arithmetic is the same as
  before, and the window was captured to check it.

### Licence check

- 2026-12-12: JUCE's `LICENSE.md` read in full, as its README asks of AI assistants. The JUCE 9 terms (free Starter tier up to
  USD 20,000 a year, then paid tiers counted per seat and by revenue) were checked from the licence page. The summary is in
  LICENSES.md. The owner decides the project licence before any sale.

### Verification

| Check | Result |
|---|---|
| Build, GCC 13.3, all targets (final) | 14 steps, 0 errors, 0 warnings |
| Build, Clang 18.1, all targets (final) | 14 steps, 0 errors, 0 warnings |
| `HordakTests`, GCC 13.3 and Clang 18.1 | 227 suites, 0 failures |
| `ctest`, GCC 13.3 and Clang 18.1 | 1 of 1 passed on both |
| Standalone under `xvfb-run -a timeout 15`, GCC | exit 124 (still running), no crash |
| Window capture (MODULES page) | top bar, tabs, cards, meters, global bar and footer in place |

### Not run, and why

- AddressSanitizer and UBSan on the Phase 5 code: not run this phase. It is the next item in NEXT_STEPS.md.
- MIDI learn with a real device, and a real HiDPI display: no such hardware here.
- pluginval and the Steinberg VST3 validator: Phase 6.

## 2026-12-12 — Top bar: the Hordak Records logo

- The owner sent the Hordak Records logo (received as `hdk_color_transparent.png`) and asked that it stay as it is, and that
  the plugin keep the name HORDAK RETROLAB. The file is copied byte for byte to `Resources/hordak_records_logo.png`: 1080 × 1080,
  RGBA, transparent background, SHA-256 `d44bbf44d8435ab7e3d91d0ff201b38e6c5e654a8c9472013f719ea037590eb7`.
- `juce_add_binary_data(HordakLogo ...)` compiles the file into the plugin, so no image has to sit beside it. `TopBar` decodes it
  once and draws it into the square at the left of the bar, scaled without changing its proportions. It replaces the "H"
  placeholder. The title stays "HORDAK RETROLAB", and the product name in CMake is unchanged.
- The Standalone window icon and the plugin's icon are not set. Whether the logo should be used for them is an open decision.

| Check | Result |
|---|---|
| Build, GCC 13.3 and Clang 18.1, all targets | 104 steps each, 0 errors, 0 warnings |
| `HordakTests`, GCC and Clang | 227 suites, 0 failures |
| `ctest`, GCC and Clang | 1 of 1 passed on both |
| Standalone under `xvfb-run -a timeout 15`, GCC | exit 124 (still running), no crash |
| Window capture | the logo at the top left, with its transparent edges over the dark bar |

## 2026-12-12 — Icons from the logo

- The owner was asked whether the logo should also be the window icon and the plugin's icon. The reply was "continue", which was
  taken as yes.
- How JUCE 9.0.5 uses the icon arguments (read in `extras/Build/CMake/JUCEUtils.cmake` and
  `extras/Build/juce_build_tools/utils/juce_Icons.cpp`):
  - macOS: `juceaide macicon` makes an `.icns` for the application and plugin bundles from both images.
  - Windows: `juceaide winicon` makes `icon.ico` with the 16, 32, 48 and 256 px sizes. The VST3 folder gets it as `Plugin.ico`,
    with a `desktop.ini`.
  - Linux: JUCE writes no icon file.
- The window icon: `ComponentPeer::setIcon` is public. On Linux it sets `_NET_WM_ICON`, on Windows `WM_SETICON`, and on macOS the
  document icon in the title bar. JUCE's Standalone wrapper never calls it, so `PluginEditor` does, once the window exists. Only
  the Standalone does this (`PluginHostType::getPluginLoadedAs() == wrapperType_Standalone`). A plugin inside a host keeps the
  host's window.
- The two icon files are the logo scaled with ImageMagick 6.9 (`convert -filter Lanczos -resize`), RGBA 8-bit, transparent
  background kept. `Resources/hordak_records_logo.png` is unchanged (SHA-256 `d44bbf44…90eb`).
- Not checked: the window icon on screen. Reading `_NET_WM_ICON` needs `xprop` or a Python X11 library. Installing one was refused
  by a safety check, and the check was not retried another way. The Windows and macOS icon files are made only by those configures,
  so they are not built here (Phase 7).

| Check | Result |
|---|---|
| Icon files | 1024 and 256 px, square, RGBA, transparent corners (alpha 0), opaque centre |
| Build, GCC 13.3 | 44 steps, 0 errors, 0 warnings |
| Build, Clang 18.1 | 44 steps, 0 errors, 0 warnings |
| `HordakTests`, GCC and Clang | 227 suites, 0 failures |
| `ctest`, GCC and Clang | 1 of 1 passed |
| Standalone under `xvfb-run -a timeout 15`, GCC and Clang | exit 124 (still running), no crash; only the ALSA message |

## 2026-12-12 — Phase 6: pluginval and the Steinberg VST3 validator

- Neither tool is installed on this machine, so both were built from source in scratch folders outside the repository.
- **pluginval** 2.0.0 (Tracktion, GPLv3), cloned at tag `v2.0.0`:
  - It pins JUCE 9.0.4. Built against JUCE 9.0.5 it fails at `source/MainComponent.cpp:146`, because JUCE 9.0.5 removed the
    `createAlertWindow` overload that pluginval calls. So the tool uses JUCE 9.0.4, while the plugin uses 9.0.5.
  - Local changes: `JUCE_PLUGINHOST_LADSPA=1` removed from its `CMakeLists.txt` (the `ladspa.h` header is not on this machine),
    and the build made with `PLUGINVAL_VST3_VALIDATOR=OFF` and `PLUGINVAL_ENABLE_RTCHECK=OFF`. Without the embedded validator,
    pluginval skips its own "vst3 validator" test.
  - Dependencies from their pinned tags: magic_enum 0.9.7, CLI11 2.6.2, nlohmann/json 3.12.0, xxHash 0.8.3.
- **Steinberg VST3 validator**, built from the SDK at commit `3cdf9ca` (the "VST 3.8.1 Plug-in Validator" commit):
  - The SDK's four submodules are empty in a shallow clone. They were cloned at their pinned commits and linked in.
  - Local change to `public.sdk/samples/vst-hosting/CMakeLists.txt`: only the `validator` sample is added. The other samples need
    GTK and X11, which are not installed.
- **The fault the validator found:** `Programlist 000->Program 000: has no name!!!`. `getProgramName` returned an empty string.
  It now returns `"Default"`. The plugin still has one program, and its presets stay in its own preset browser.
- The rebuild after that change was incremental: only the files that include `PluginProcessor.h` were compiled. The full build at
  the icons checkpoint had 44 steps per compiler, with no warnings.

| Check | Result |
|---|---|
| Validator self-test | 51 tests, 0 failed |
| Validator on the plugin, before the fix | 46 passed, 1 failed (the program name) |
| Validator on the plugin, after the fix | 47 passed, 0 failed |
| Validator, extensive (`-e`) | 537 passed, 0 failed |
| pluginval, strictness 5 | 21 of 21 passed, 0 failed, 0 errors. Run under `xvfb-run`, GUI tests included. Skipped: "vst3 validator" |
| pluginval, strictness 10 | 31 of 31 passed, 0 failed, 0 errors. Skipped: "vst3 validator", and "Process called with a larger than prepared block size", which pluginval skips for VST3 by design (its source says a larger block than prepared is undefined for VST, VST3 and AU) |
| Release build, GCC 13.3 | 9 steps after the change, then 1 step at the checkpoint. 0 errors, 0 warnings |
| Release build, Clang 18.1 | 9 steps after the change. 0 errors, 0 warnings |
| `HordakTests`, GCC and Clang | 227 suites, 0 failures |
| `ctest`, GCC and Clang | 1 of 1 passed |
| Standalone under `xvfb-run -a timeout 15`, GCC and Clang | exit 124 (still running), no crash; only the ALSA message |

- Not run, and why:
  - **DAW loading in Ableton Live 11 and 12:** needs those DAWs on Windows or macOS.
  - **auval:** pluginval runs it, but it tests Audio Units only, so it checks nothing in this VST3 plugin.
  - **Real-time safety check:** pluginval supports it on macOS only.
  - **Processor logic tests:** still open (see NEXT_STEPS.md).
- Licences: pluginval is GPLv3, and the SDK clone's `LICENSE.txt` is MIT (see LICENSES.md, "Test tools"). Neither tool is shipped
  with the plugin.

## 2026-12-12 — Phase 7 (part 1): GitHub Actions builds for Windows and macOS

- No Windows or macOS machine is available here, so the builds run on GitHub's runners. The workflow is
  `.github/workflows/build.yml`. Each job configures the CMake project, builds Release, runs `HordakTests` through `ctest`,
  lists the files in the VST3 bundle, and keeps the plugin as an artifact for 30 days.
  - Windows: Visual Studio 2022, x64. It runs on every push to `main` that changes a file other than Markdown or `Docs/`.
  - macOS: Xcode, universal (`-DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"`). It runs only when started by hand. In run `49008500594` it used Xcode 16.4 with the macOS 15.5 SDK.
  - The repository is private, so GitHub counts macOS minutes at ten times the Linux rate and Windows minutes at twice. That is
    why macOS is manual.
  - Runs on the same branch share one concurrency group, so a newer run cancels an older one still in progress. Two jobs were
    cancelled this way.
- What this session can read: the run list, the jobs, the steps and the job logs, through the GitHub API. What it cannot read:
  the artifact files, because this session's network proxy blocks the file host. So the zips were not opened here. The owner
  downloads them from the run page.

| Run | Commit | Trigger | Result |
|---|---|---|---|
| `49005289475` | `e275552` (workflow added) | push | Windows: every step passed |
| `49007136959` | `e275552` | manual | macOS failed in Build (the error below). Its Windows job was cancelled by the next push |
| `49008493667` | `192055f` | push | Cancelled by the manual run that started right after it |
| `49008500594` | `192055f` | manual | Windows passed (about 17 minutes). macOS passed (about 3 minutes). Both 0 compiler warnings, `ctest` 1 of 1 on both |
| `49010396205` | `65b4af9` (file listing) | push | Windows passed. The listing shows `Plugin.ico` (64,458 bytes) and `desktop.ini` (80 bytes) in the VST3 bundle |

- The macOS failure: `Tests/VinylTests.cpp` line 83 used `juce::jmax<size_t>`. On macOS `size_t` is `unsigned long`, and JUCE's
  SIMD code has no implementation for `unsigned long`. The compiler stopped with "implicit instantiation of undefined template
  `juce::dsp::SIMDNativeOps<unsigned long>`". Linux and Windows compile the same line. Most likely the reason: there `size_t` is the same type as a 64-bit unsigned integer that JUCE's SIMD code supports, while on macOS `size_t` is `unsigned long`, which that code does not support. A search found nine more calls in the tests that pass `size_t` to `juce::jmin`, such as `juce::jmin (input.size() -
  start, ...)`, which would fail on macOS too. All ten now use `std::min` or `std::max` with the same arguments (commit `192055f`).
  The plugin does not pass `size_t` to these functions.
- Icon files:
  - Windows: the log shows that `juceaide`, the JUCE helper that writes the icon files, was built and used to export the icon files. The listing step then
    shows `Plugin.ico` and `desktop.ini` in the VST3 bundle, and `Contents/Resources/moduleinfo.json`.
  - macOS: the log shows `AppIcon.icns` copied into the VST3 bundle and into the Standalone app.
  - Not checked: how the icons look in Explorer or Finder, and the icon embedded in the Standalone `.exe`.
- The macOS build is universal: its log has compile steps for both `-arch arm64` and `-arch x86_64`.
- Cost, as an estimate: the runs so far used roughly 190 to 200 minutes, counting Windows at two times and macOS at
  ten times. On the free plan the monthly allowance is 2,000 minutes. Check the billing page on GitHub for the real figures.
- Not run or not checked: the plugin has not been opened on a Windows or macOS machine, nor in a DAW. The artifacts were not
  opened. The listing step in the macOS job has not run yet. pluginval is not in the workflow yet. GitHub shows a notice that
  `actions/checkout@v4` and `actions/upload-artifact@v4` target an older Node.js version. The runs still pass, and updating them is
  a separate change.
- Local checkpoint, on Linux with GCC 13.3 and Clang 18.1: both builds were up to date with no errors. The sources have not changed since `192055f`, the last commit that changed plugin or test code, and that build had 0 warnings and 0 errors on both compilers. HordakTests: 227 suites, 0 failures on both. `ctest`: 1 of 1 on both. The Standalone app ran under `xvfb-run -a timeout 15` and exited with 124 (still running after 15 seconds) on both.
- Files changed: `.github/workflows/build.yml` (new), the eight test files with the `std::min` and `std::max` change, and the
  documents (README, PROJECT_STATUS, NEXT_STEPS, CHANGELOG, DEVELOPMENT_LOG, ARCHITECTURE).

## 2026-12-12 — Phase 7 part 2: the owner's Windows test, factory presets

- The owner tested the Windows build from part 1 and reported three things.
  - **The flutter knob blinks** (TAPE tab). Cause: the knob's modulation ring pulsed at the modulation rate. The Flutter rate
    is 9 Hz by default and the interface repaints at 30 Hz, so the pulse showed as blinking. Fix: `CustomKnob::ringPulses`. A
    ring pulses only at 2 Hz or less. Above that it is drawn steady.
  - **Digital and codec seem not to work.** Not a DSP fault. The digital Crush default was 0 %. At 0 % the rounding is off, so
    Bits did nothing. The codec Bandwidth default was 100 %, which bypasses its lowpass, so Amount did nothing. Fix: Crush starts
    at 100 % and Bandwidth at 60 %. At 16 bits the rounding is skipped, so the defaults still pass the signal unchanged. The DSP
    test that asserted the old defaults now asserts the new ones. Both defaults change the proposals in `Docs/PARAMETERS.md`, and
    the owner can revert them.
  - **A preset browser** with Master, Guitarra, Violão, Baixo, Vocal, 50s, 60s and 70s analog tape. The values are starting
    points, set by ear.
- Naming: the A and B buttons are `PresetBrowser`, the snapshot switch. The new class is `FactoryPresetBrowser`, so the two stay apart.
- Choice: loading a preset resets every other sound parameter, including Input Gain, Output Gain and the vinyl section. Bypass,
  Magnitude and Dry/Wet are kept. PROJECT_STATUS.md, decision 17, asks the owner whether the gains should be kept.
- Known limit, not changed: the browser shows the last preset it loaded. It does not follow knob changes or snapshot loads, and
  it has no "modified" mark.
- Verification: GCC 13.3 and Clang 18.1, 39 build steps each, 0 warnings. `HordakTests`: 234 suites, 0 failures on both. `ctest`:
  1 of 1 on both. Standalone under Xvfb: exit 124 on both. The top bar was checked in a screenshot. Details in CHANGELOG.md.
- The first GCC run gave one `-Wshadow` warning in `Tests/PresetTests.cpp`: a local named `name` shadowed `UnitTest::name`. It is
  renamed to `presetName`, and the rerun is clean on both compilers.
- pluginval 2.0.0 at strictness 5, on the GCC build: 21 test cases, 0 failures, GUI tests included. The same count as in Phase 6.
- Not run: nothing on a Windows or macOS machine yet. The DAW check in Ableton Live 11 and 12 is still open.

## 2026-12-13 — Phase 7 part 2, follow-up: the preset browser's tests

- The factory preset browser took the processor, so the unit tests could not build it. It now takes the parameter tree
  (`juce::AudioProcessorValueTreeState&`), and `TopBar` passes `processor.apvts`. The browser needs nothing else from the
  processor. Its source moved from the plugin's list to the list shared with the tests in `CMakeLists.txt`. The plugin's
  behaviour is the same.
- Test added in `Tests/UiTests.cpp`: nothing is chosen at the start; back from nothing goes to the last preset; forward and back
  wrap at both ends; `select` loads the preset, and the third preset (Violão) sets the low-pass to 14 kHz, which the test reads
  back from the parameter; an index outside the list is ignored. `select` and `step` are public for this.
- Fixed a comment in `Tests/UiTests.cpp`: it said 107 parameters, and the layout has 120.
- Verification: GCC 13.3 and Clang 18.1, 11 build steps each (incremental), 0 warnings. `HordakTests`: 235 suites, 0 failures on
  both. `ctest`: 1 of 1 on both. Standalone under Xvfb: exit 124 on both.
- Sanitizers, on the final code: AddressSanitizer and UBSan on the 50 project translation units of `HordakTests`. 235 suites,
  0 failures, no sanitizer report, exit 0. LeakSanitizer used the suppression file for libfontconfig and libexpat, as the earlier
  run did. The compile commands were listed again with `ninja -t commands HordakTests`, because the list had changed.
- Not run: pluginval, on this follow-up. The last run, on `7a9a818`, passed. Nothing has been run on a Windows or macOS machine;
  the CI run for this commit is the next check of those builds.

## 2026-12-13 — the rack look of the modules and the global bar

- The owner asked for a more vintage interface, "as if each module were a 19U rack unit". I read it as the look of a 19-inch rack
  faceplate, not as the proportion of a 1U strip. A 1U strip is 482.6 mm wide and 44.45 mm high, about 10.9 times as wide as
  tall. The cards here are about 1.3 times as wide as tall, so a literal 1U layout would redesign every page. It is left as an
  option in NEXT_STEPS.md.
- What was done: `Source/UI/RackFaceplate.h/.cpp` paints the face (a vertical gradient in the card's colour, and a brushed
  texture), the outline, the seams of the two ears, and two screws in each ear, at 12 % and 88 % of the height. `ModuleCard` and
  `GlobalBar` call it. The texture is made in `resized()`, for the size of each card, with a fixed seed (7), so it is the same
  every time. The ear is 3.3 % of the width. The title and the LED were moved clear of the ears; nothing else in the layout moved.
- Tuning after the first screenshots: the texture was too strong (4 streaks per row, alpha 0.025 to 0.075), and the screws were
  small. The streaks are now 3 per row, with alpha 0.02 to 0.06. The screws are 0.72 of the ear's width (was 0.6), at most 13 %
  of the height (was 12 %).
- Kept on purpose: the palette, the knobs, the layout, and the reference screenshots in `Docs/reference/`. Not done: tick marks
  around the knobs. The knob cells are too small for them, and the top tick collides with the label. A warm tint of the metal was
  considered and not added.
- Verification: GCC 13.3 and Clang 18.1, Release: 0 errors and 0 warnings. `HordakTests`: 235 suites, 0 failures on both. `ctest`:
  1 of 1 on both. The Standalone app runs under Xvfb on both (exit 124). The MODULES and TAPE pages were read in screenshots, and
  zoomed crops of a card corner and the global bar were read too.
- Not run: sanitizers, pluginval, Windows, macOS, and a DAW.

## 2026-12-13 — the literal 1U strips

- The owner asked for the 1U literal: each module is a hardware unit of 19 inches. The earlier entry above left this as an option.
  This entry makes it.
- The owner's choices, from the three questions: the window grows taller rather than the page scrolling ("Janela mais alta", not
  the recommended scrolling); the meters stay at the sides (recommended); the global controls are a fixed unit at the bottom
  (recommended).
- The sizes are in `Source/UI/RackLayout.h`, from the window's width. A unit is 44.45 / 482.6 of the rack's width: about 98 px at the
  1200 px design width. The rack is the window's width less two meter columns of 5.5 % each. The tab strip is 2.6 % of the rack's
  width, and the page margin is 1.12 %. The global unit sits under the rack. The window's height is the sum of all the parts: 1043 px
  at 1200 px wide.
- The controls: a module's controls are one row across the unit, each taking its share by weight. The rows add up to at most 12
  shares: NOISE and SPACE have 12 each, SATURATION and DIGITAL 10 each. At 1200 px that is about 73 px a share. SPACE's Type combo
  weighs 2, up from 1, so it has the room a combo box needs.
- The screws sit at the positions of the 1U mounting holes, at 0.357 and 0.643 of the height (they were at 12 % and 88 %).
- Blank panels: the units a page has no module for are filled with a plain faceplate (`BlankPanel`). This is my choice, not the
  owner's. It reads as a rack. It is easy to take out in the `PanelBase` constructor if the owner prefers empty space.
- Knob labels: 17 % of the cell's height, was 14 %, still capped at 14 px at 100 %. A unit is short, so the label had to be a little
  larger to read.
- Edges: the cells of the controls, and the global knobs, take their edges from the rounded exact positions. Rounding each width on
  its own let neighbours overlap by a pixel. The new unit test caught it in `GlobalBar`, which had the same fault and is fixed too.
- `ControlLayout.cpp` is flatter: a module has one list of controls, not rows. The controls, their order, labels and formats were
  checked against the previous commit (`fb21b58`), control by control. Only the SPACE weight changed.
- The window's limits: the minimum is 1100 × 958 and the maximum 2400 × 2095, both from `rack::windowHeightFor`. The zoom buttons and
  "Ajustar à janela" set the height from the rack at the new width. Before, they used a fixed 756 px height.
- Owner-facing consequence: at 100 % the window is 1043 px high. The 125 % and 150 % zooms do not fit a 1080p screen. A 75 % zoom
  would need the minimum width lowered, since 75 % of 1200 px is below 1100 px. Not changed; for the owner to decide.
- Verification: GCC 13.3 and Clang 18.1, all targets: 0 errors and 0 warnings. `HordakTests`: 237 suites, 0 failures on both.
  `ctest`: 1 of 1 on both. The Standalone app runs under Xvfb on both (exit 124). Screenshots at 100 % of the MODULES, TAPE and VINYL
  pages were read, on a 1400 × 1150 virtual screen. The old 900 px one could not show the window.
- Not run: sanitizers, pluginval, Windows, macOS, and a DAW. The push starts the Windows build on GitHub (about 17 minutes). The macOS
  build runs only when started by hand.

## 2026-12-14 — the VINYL machine: tape deck and turntable

- The owner asked for the six units under SURFACE and RECORD to hold a tape deck and a turntable that turn, in the style of a
  multitrack recorder. The owner accepted the proposal in conversation ("topo, continue"). SURFACE and RECORD keep their units.
  The rest is as proposed, with these choices:
  - The tape deck takes 60 % of the width between the ears, and the turntable the rest. The proposal said about 64 %.
  - No transport buttons on the deck. The counter resets on a click.
  - The platter turns at the RECORD's RPM. Spin Down brakes it over 4 s (the DSP's two-bar stop at 120 BPM, on its cosine curve),
    and releasing it restarts it in 0.5 s. The tonearm moves in 0.3 s (a time constant).
  - The reels follow TAPE STOP: they stop over its length at the host tempo (120 BPM when the host gives none), and restart in
    0.5 s, or in the stop's length when that is shorter.
  - The counter counts the tape's travel while the tape moves. It keeps counting while the VINYL page is hidden, as the tape does.
- The DSP refactor: `tapeStopSeconds` and `tapeStopRestartSeconds` are in `Source/DSP/TapeStop.h`, and `vinylSpinLengthIndex`,
  `vinylSpinTempoBpm` and `vinylSpinTrigger` are in `Source/DSP/VinylSettings.h`. `TapeStop.cpp` and `VinylEngine.cpp` use them, and
  the machine calls the same functions, so the two cannot drift apart. The tape stop's existing tests pass, and a new one checks the
  lengths and the tempo limits.
- The processor publishes the host tempo as an atomic (`hostTempoBpm`, read by `getHostTempoBpm()`). The UI reads it on its timer.
- `paintFaceplate` takes the number of units. With one unit, as before, the blank panels are unchanged.
- The motion is in `Source/UI/MachineMotion.h`, apart from the painting, so the tests check the speeds, the brake, the restart, the
  tonearm, the counter and its reset without a window.
- Found while building and testing: `setTooltip` is not on `juce::Component`, so the counter takes `juce::SettableTooltipClient`.
  The RPM number crossed the spindle, so it moved above the spindle, with "RPM" below it. The counter stopped while its page was
  hidden, and now it keeps time.
- Verification: GCC 13.3 and Clang 18.1, Release, all targets: 0 errors, 0 warnings. `HordakTests`: 241 suites, 0 failures on both.
  `ctest`: 1 of 1 on both. The Standalone app runs under Xvfb on both (exit 124). Screenshots at 100 %: the VINYL page, and the page
  with Spin Down on.
- Not run: sanitizers, pluginval, Windows, macOS, and a DAW.

## 2026-12-14 — Verification: the VINYL machine, sanitizers and pluginval

- Sanitizers: AddressSanitizer and UBSan (`-fsanitize=address,undefined`, no recovery, `-O1 -g`) on all 52 project translation units
  of `HordakTests`, linked into the test binary. The compile commands were regenerated from the current build first, so
  `MachinePanel.cpp` is in the run. Result: 241 suites, 0 failures, exit 0, with `lsan_p7b.supp` in place.
- Without the suppression file, LeakSanitizer reports one leak: 8,839 bytes in 128 allocations, from libfontconfig and JUCE's font
  list, the same as in the earlier runs. No project code is in the report.
- Not covered: the files built only into the plugin (`PluginProcessor.cpp`, `PluginEditor.cpp`, `PresetBrowser.cpp`, `TopBar.cpp`,
  `FooterBar.cpp`).
- pluginval 2.0.0 on the GCC VST3 build, with its GUI tests, under `xvfb-run`:
  - Strictness 5: 21 of 21 test cases completed, SUCCESS.
  - Strictness 10: 31 of 31 completed, exit 0. Two tests were skipped, as in Phase 6: the embedded validator is not built in, and
    one test that pluginval skips for VST3 by design (a block larger than the one prepared).
- Not run: pluginval on Windows (the workflow does not run it yet), macOS, and a DAW.

## 2026-12-14 — pluginval on the Windows build

- The change is in `.github/workflows/build.yml`, the Windows job only. After the unit tests, a PowerShell step downloads
  `pluginval_Windows.zip` from the GitHub release tag `v2.0.0-beta3`, and runs `pluginval.exe validate --strictness-level 10
  --output-dir build/pluginval-logs` on the built `HORDAK RETROLAB.vst3`. A non-zero exit code fails the job. A last step keeps the
  logs with `if: always()`. The macOS job is not changed (see below).
- Why this tag: the `tracktion/pluginval` repository has tags up to `v2.0.0-beta3`, and the final `v2.0.0` tag does not exist yet.
  Its release job uploads `pluginval_Windows.zip` for every `v*` tag. At that tag the command line has `validate`,
  `--strictness-level`, `--skip-gui-tests` and `--output-dir`, and a failure gives a non-zero exit code (`source/SettingsParser.cpp`
  and `source/CommandLine.cpp` in that tag). The binary used in Phase 6 is 2.0.0 built from that repository's `main` against
  JUCE 9.0.4, so it is not the same build as the one CI downloads.
- GUI tests are on. pluginval's own CI runs its `validate` calls on its runners without `--skip-gui-tests`.
- Checked here before the push, with the same command on the GCC VST3 under `xvfb-run`: strictness 10, 31 of 31 completed, 2 skipped
  (the embedded validator, and the VST3 test that skips a block larger than the one prepared), exit 0. A plugin path that does not
  exist exits 1 and prints `FAILURE`, so the step's check works.
- The checkpoint checks ran again. GCC 13.3 and Clang 18.1, Release: no source changed since the last full build, so ninja had
  nothing to rebuild (0 warnings, 0 errors on the last full build). `HordakTests` 241 suites and 0 failures on both. `ctest` 1 of 1
  on both. Standalone exit 124 on both.
- Not done: pluginval on macOS. The macOS job runs only on demand, and an untested step there would cost macOS minutes to check. The
  owner decides this (PROJECT_STATUS.md, decision 16).
- The first Windows run of this change (run 49448198104, commit 78a85aa) failed in the pluginval step. Cause: pluginval.exe is a GUI
  program (`juce_add_gui_app` in its CMakeLists.txt), so PowerShell's `&` returned before pluginval finished. `$LASTEXITCODE` was
  empty, and the step threw. The tests shown as completed in that log passed: Audio processing, Non-releasing audio processing,
  Plugin state, Plugin state restoration, Discrete parameter state restoration, Automation, Editor, and Open editor whilst processing.
  Editor Automation had started when the step ended, so its result is unknown.
- The fix waits for the process with `Start-Process -Wait -PassThru` and reads its exit code. The result of that run is recorded in
  the next entry.

## 2026-12-15 — Verification: pluginval on the Windows CI

- Run 49450285101 (commit `1a7601d`) succeeded. The pluginval step ran `validate` at strictness 10 with GUI tests, on the VST3 the CI
  built: SUCCESS, 32 test groups completed, 1 skipped (the plugin-format test, as on Linux), 0 failed.
- The VST3 validator test ran on Windows and exited with code 0. On Linux it was skipped, since the local pluginval build has no
  VST3 validator support.
- The same run: `ctest` 1 of 1 passed, and the log has 0 `warning C` and 0 `error C`.
- Not done here: pluginval on macOS, and the DAW check in Ableton Live.

## 2026-12-15 — The Windows installer

- The script is `Installer/HordakRetroLab.iss` (Inno Setup 6). Its AppId is fixed, so a newer installer replaces an older one in place.
- The plugin goes into `{commoncf64}\VST3\HORDAK RETROLAB.vst3` (always). The Standalone app and its Start menu entry go into
  `{autopf}\HORDAK RETROLAB` (optional, the "standalone" component). The uninstaller is written to that folder and listed in Installed
  apps. Install and uninstall need administrator rights, because the VST3 folder is in Program Files (`PrivilegesRequired=admin`).
- The Windows job reads the version from CMakeLists.txt (0.2.0), installs Inno Setup with Chocolatey, and builds
  `HORDAK-RETROLAB-0.2.0-setup.exe` (uploaded as `HORDAK-RETROLAB-windows-setup`). Then it runs the installer silently
  (`/VERYSILENT /SUPPRESSMSGBOXES /NORESTART /SP- /TYPE=full`), checks the plugin, the app, the Start menu shortcut and the Installed
  apps entry, runs the uninstaller silently, and waits up to 120 seconds for everything to go.
- Not checked yet: the wizard by hand on a Windows desktop, and an install while a DAW has the plugin open (files in use). The
  installer is not signed.
- Automatic updates from GitHub: not built. The repository is private, and GitHub does not let a download without a login fetch
  release files from a private repository. The owner chooses between: (1) a read-only token kept on the owner's own machine, which
  keeps the repository private and serves only the owner; (2) a public channel for installers only, which distributes the plugin and
  so depends on the licence decision (LICENSES.md); (3) no automatic updates for now. Also open: whether an update installs by itself
  or only asks.

## 2026-12-15 — Automatic updates, with the owner's token

- The owner chose option 1 of the entry above, "por enquanto" (for now): a read-only token for the owner only, kept on the owner's
  own machine. The repository stays private, and this route does not send the plugin to anyone else.
- `Installer/HordakUpdate.ps1` is installed next to the Standalone app. It runs with Windows PowerShell 5.1, which every Windows 10 and
  11 PC has, so nothing extra is installed. Its modes: `-RegisterTasks` and `-UnregisterTasks` (the installer runs them), `-Silent` (the
  two scheduled tasks run it), `-Interactive` (Start menu: "Verificar atualizacoes do HORDAK RETROLAB"), `-SetToken` (Start menu:
  "Configurar token de atualizacao"), and `-SelfTest`.
- How an update is found: the newest successful run of `build.yml` on `main`. If its run number is greater than the build number of the
  installed version, the updater downloads that run's artifact `HORDAK-RETROLAB-windows-setup` (an expired artifact is skipped), unpacks
  it, and runs the installer silently with the components the PC has now (`plugin`, or `plugin,standalone`).
- The version carries the run number: `0.2.0.<GITHUB_RUN_NUMBER>`. Each run number is greater than the last, so the check compares numbers.
- Before it installs, the updater opens the plugin's DLL and the Standalone `.exe` with no sharing. If another program has either file open
  (a DAW with the plugin loaded, or the app running), it skips the update, logs that, and tries again at the next check. The installer
  has `CloseApplications=no`, so Inno Setup never closes a DAW.
- The token: a fine-grained GitHub token for `markybu/hordak-retrolab` only, with Actions read-only. It is typed into a hidden prompt,
  checked with one API call (reading the workflow), and saved with `ConvertFrom-SecureString` (DPAPI, no key) to
  `%LOCALAPPDATA%\HORDAK RETROLAB\github-token.dat`. Only this Windows user can read it. The script never prints it, and it is not in
  the repository, the zips or the log.
- Downloads: GitHub answers the artifact address with a redirect to a short-lived address. The updater reads that redirect with
  auto-redirect off, then fetches the file from the redirect address without the token, so the token never goes to the storage host.
- Uninstall: the uninstaller runs `-UnregisterTasks`, then removes the token, the update log and the download folder. The folder
  `%LOCALAPPDATA%\HORDAK RETROLAB` is removed only if it is empty, so any other file there stays.
- CI, Windows job: `actions: read` is granted, and the installer's build number is the run number. After the silent install it checks
  the two scheduled tasks and runs the installed copy's `-SelfTest` with Windows PowerShell 5.1. The self-test saves a fake token in a
  temporary folder and reads it back. Its dry run lists this run's artifacts with the job's own token, downloads the installer and
  unpacks it, without installing it. The uninstall check also waits for the tasks to go.
- Checks on this machine before the commit: the workflow parses as YAML; the updater has no non-ASCII bytes and balanced brackets (a
  rough script check, since `pwsh` is not installed here); GCC and Clang: `ninja` had no work to do, 0 warnings, 0 errors, `ctest` 1 of
  1, Standalone exit 124.
- Not verified: the updater has not run on the owner's PC. Not tested here or in CI: typing a real token at the prompt, the DPAPI round
  trip of a real token file, an update from an older build, and the scheduled tasks firing. The CI run covers the self-test and the dry
  run only.
- Open for the owner: whether an update installs by itself at the next check (as now) or only asks first. The token needs an expiry
  date, set when it is created. When it expires, the log shows the refusal, and a new token is saved with "Configurar token de atualizacao".

## 2026-12-15 — Verification: the updater on the Windows CI

- Run 49502946363 (commit `a00c645`) failed in one step: the installer test. Everything before the end of that step passed: the install,
  the files and shortcuts, both scheduled tasks, the self-test (11 checks), the dry run that downloaded this run's artifact and unpacked
  it, and the uninstall with the tasks gone. The step then ended with exit code 1: its last native command, `schtasks` for the two tasks
  that had just been removed, had left `$LASTEXITCODE` at 1.
- Fix, commit `ed572f3`: `Test-Task` clears `$LASTEXITCODE` after each check, and the step ends with `exit 0`.
- Run 49506258359 (commit `ed572f3`) succeeded. Windows job: 0 `warning C`, 0 `error C`, `ctest` 1 of 1, and pluginval passed. The
  installer built as `HORDAK-RETROLAB-0.2.0.15-setup.exe` (8,721,453 bytes). The silent install put the plugin, the Standalone app with
  its Start menu entry, the updater with its two Start menu entries, and the uninstaller in place, with the Installed apps entry and both
  scheduled tasks. The self-test passed 11 of 11 checks, and the silent uninstall removed everything.
- The local check of the updater (brackets and characters) is not a parser. This CI run is the first time the script ran under Windows
  PowerShell 5.1, and it passed its self-test.
- Not done here: a real GitHub token typed on the owner's PC, an update from an older build, the scheduled tasks firing on their
  triggers, a DAW with the plugin open during an update, the wizard run by hand, macOS, and signing.

## 2026-12-15 — The licence: AGPL-3.0

- The owner chose AGPLv3 for the project, the free route. `LICENSE` is the AGPL-3.0 text, version 3, with no "or later" clause.
- Where the text came from: `gh api licenses/agpl-3.0` is refused in this session (only repository-scoped endpoints), and gnu.org is blocked by the agent proxy. The file is the copy that JUCE 9.0.5 ships in `modules/juce_gui_extra/native/typescript/webview-interop/LICENSE-AGPL.md`, with its Markdown headings and bullets removed (37 lines). Its words match the SPDX list's AGPL-3.0-only text (npm package `spdx-license-list` 6.12.0), which writes the FSF links as `http`; `LICENSE` keeps the `https` links of the JUCE copy. SHA-256 of `LICENSE`: `be5e3feaa6f99aa7b9ee26d10a9ca8c86304439c6177aae7b38b01a9f606191c`.
- Not checked: a byte-for-byte match with the FSF file at gnu.org. Open `https://www.gnu.org/licenses/agpl-3.0.txt` in a browser to compare, if wanted.
- The Windows installer puts `LICENSE.txt` in the install folder, always, and the CI test expects it. AGPL-3.0 asks that the licence text travel with the program.
- The copyright line in the README is `Copyright (C) 2026 Hordak` (the plugin's company name). The owner's legal name is not in the repository; confirm the holder before a public release.
- As read on 2026-12-15, the JUCE 9 page presents AGPLv3 as a route separate from the commercial tiers, so their revenue caps do not apply to it. The page does not restate the AGPLv3 terms. Check the page before any sale.


## 2026-12-16 — macOS pluginval step, and the macOS runner problem

- Commit `8faf482` adds pluginval to the macOS job: `pluginval_macOS.zip` from the pinned tag `v2.0.0-beta3` (the Windows tag), strictness 10 with the GUI tests, on the universal VST3. The logs are kept as the `pluginval-logs-macos` artifact. The job still runs only when started by hand.
- Windows CI on `8faf482`: run `49731971292` passed, including pluginval (SUCCESS) and the silent installer test (`HORDAK-RETROLAB-0.2.0.20-setup.exe`, with `LICENSE.txt` installed). 0 `warning C` and 0 `error C` in the log.
- macOS: no macOS step ran on `8faf482`. Runs `49628861099` (2026-12-15) and `49731971292` (2026-12-16) were each cancelled about 15 minutes after they started, with GitHub's annotation "The job was not acquired by Runner of type hosted even after multiple attempts", and a notice that jobs for macOS arm64 runners may queue longer because of capacity. Run `49626557104` was cancelled by the push of `8faf482` before it got a runner, as the workflow's concurrency setting intends.
- Not verified: the macOS build and the macOS pluginval step at `8faf482`. The last macOS result is run `49008500594` (2026-12-12, success), on the code of that day.
- To finish the check: on the Actions tab, open "Build Windows and macOS", press "Run workflow" on `main`, and check the macOS job and the `pluginval-logs-macos` artifact once GitHub has a macOS runner free.

## 2026-12-16 — The owner's Ableton 12 notes: switches, motion, the tape delay and presets

The owner tested the plugin in Ableton Live 12 and sent four notes. Each one is handled here, in two checkpoints: `f1d0bd9` for the first two, and the commit that records this entry for the last two.

- **Switches (`f1d0bd9`).** The ON switches of the modules, and the TAPE and VINYL switches, are now `HardwareSwitch` push-buttons: a dark bezel, a cap that sits lower when it is on, and a lens with the legend. Lit, the lens takes the page's colour; unlit, it is grey, with light legend text. The old dots and dark text buttons are gone. Checked in a screenshot of the Standalone, and in a temporary snapshot test that was removed before the commit.
- **Spin Down and TAPE STOP (`f1d0bd9`).** Either switch now stops both the platter and the reels, and the tonearm lifts for either. Spin Down brakes in 4 s; TAPE STOP brakes in its length at the host tempo; with both on, the shorter stop is used. Releasing either restarts both in 0.5 s, or in the stop's length when that is shorter. The sound keeps its own timing; the picture only shows the switches. `Tests/UiTests.cpp` checks each case.
- **Tape delay.** `TapeDelay` (`Source/DSP/TapeDelay.*`) is a ModuleBase after MAGNETIC LOSS and before SPACE, with its own DSP. Ten parameters, `delayOn` to `delayMix`, in a DELAY panel on MODULES. The Type list is 60s, 70s and Dub; the voices differ in feedback limit, low cut, tone range, wobble and drive (see Docs/PARAMETERS.md). Sync takes the time from the host tempo, with note values from 1/16 to 1/2. The latency is zero. Turning the module on clears the delay line.
- **Presets.** Clean / Default sets no sound control. Five Lo-fi presets (Voz de telefone, Rádio AM, Fita gasta, Gravador 8 pistas, Vinil antigo) and three Delay presets (Eco 60s, Eco 70s, Dub) are added, so the browser lists seventeen. The values are starting points chosen by the author, not yet listened to.
- **Tests.** `Tests/TapeDelayTests.cpp`: the latency is zero; the module off passes the sound unchanged; the 60s echo returns once, at the set time; the 70s second head returns at half the time, at 0.55 of the level; Sync at 1/4 with no host tempo uses 120 BPM (24,000 samples at 48 kHz); Dub at feedback 1.0 stays finite and decays; Mix at 0 gives no echo. The preset tests now look presets up by name. The first version used list positions, and adding Clean / Default moved them, which made three tests fail.
- **Verification.** GCC 13.3 and Clang 18.1, Release, all targets: 0 errors, 0 warnings. `HordakTests`: 248 suites, 0 failures on both. `ctest`: 1 of 1 on both. The Standalone under Xvfb: still running at 15 seconds on both (exit 124). A screenshot of MODULES with the DELAY unit: the unit fits, and the switches and knobs are legible.
- **Not verified.** Nobody has listened to the delay or the presets. The plugin has not been run again in Ableton Live 12 with this build. The Windows CI run for this push passed, as recorded below.
- **Windows CI.** Run `49923321457` on `f378060` (a push to main): success. The Windows job's log has 0 compiler warnings and 0 errors (`warning C` and `error C` counted). ctest passed; the installer built; the silent install, the updater self-test and the uninstall passed. The macOS job does not run on a push, so it did not run.
- **Open for the owner.** The empty unit under DELAY: candidates are a tape-style compressor ("glue") for the mix, or a radio band with static and dropouts. The Division knob stays visible when Sync is off. The ranges and the defaults of the delay and the presets.

## 2026-12-17 — Tape compressor, valve lamps and VU meters

- **The compressor (phase 4e).** `TapeCompressor` (`Source/DSP/TapeCompressor.*`) is a ModuleBase after the tape filter and before the master section, with zero latency. Ten parameters, `compOn` to `compMix`, in a COMPRESSOR unit below DELAY on MODULES. The detector is RMS (power averaged over about 10 ms) or Peak (an envelope that takes each new peak at once and lets go over about 10 ms). The level is measured on both channels together, and the two share one gain. The soft knee is quadratic and centred on the threshold. The gain falls at the attack and rises at the release. Makeup and Mix move over about 20 ms. Drive is a tanh soft clip after the gain and the makeup: tanh(d·x)/d with d = 1 + 2·Drive.
- **Stage levels.** `StageLevels` (`Source/DSP/StageLevels.*`) keeps the mean square of each metered stage's output, averaged over about 30 ms: preamp, noise, saturation, digital, codec, delay, space and compressor. `SignalChain` records after each stage. The processor exposes it through `getStageMeanSquare`, and the editor's 30 Hz timer passes it down to the units (`ControlPages`, `PanelBase`, `ModuleCard::refreshMeter`).
- **VU meter and valve lamp.** `VuMeter` and `ValveLamp` (`Source/UI/`), one of each on every MODULES unit. Zero VU is -18 dBFS RMS (a mean square of 10^-1.8). The scale runs from -20 to +6 VU, and the red zone is 0 to +6 VU. The needle has a 65 ms time constant. The valve warms up with 0.2 s and cools down with 0.12 s. Both read the ON parameter, not the button. When the module is off, the needle rests at -20 VU.
- **Layout.** `unitLayoutFor` in `Source/UI/ModuleCard.cpp`: a unit with a meter has a name column of 0.115 of the width (0.095 without), the ON switch and the valve on its top row, a rule, and a VU column at the right end, 1.04 times the unit height wide. TAPE and VINYL are unchanged. The COMPRESSOR unit is the eighth on MODULES, so the page has no blank unit.
- **Parameters, presets, formats.** `ParameterIDs.h` and `ParameterLayout.cpp` (the layout registers 140), `ParameterCache.*`, `SignalChain.*` (the chain order and Magnitude), `FactoryPresets.cpp` (Cola de fita, the eighteenth preset), and `ControlFormat.cpp`, with two new formats: Ratio (for example `4.0:1`) and the fine milliseconds (one decimal under 10 ms).
- **Decisions.** (1) The compressor follows the tape filter and comes before the master section. (2) The VU reference is -18 dBFS RMS, on a -20 to +6 VU scale. (3) The valve lamp sat beside the ON switch, on the top row of the name column. The owner corrected this the same day: see the next entry. (4) The compressor's defaults and the Cola de fita preset are the author's. (5) The VU follows the RMS level of each stage, not true peaks; the owner decides. (6) The compressor is labelled phase 4e, as the code comments label it, so the phase table keeps its numbers.
- **Two fixes, found while checking the screen.** These are fixes to code that is not yet released, so they are not in CHANGELOG.md. (a) The VU scale figures are smaller, so they no longer collide. (b) The two arcs of the VU face now start new subpaths, which removed a stray line from the origin.
- **Documentation.** The Magnitude notes said that Magnitude does not scale the vinyl section. The code does: `withMagnitude` in `Source/DSP/SignalChain.cpp` scales the Mech Noise, Elec Noise, Wear, Dust, Scratch, Warp and Stereo amounts. The notes now say so, and whether it should stay is for the owner to decide.
- **Tests.** `Tests/CompressorTests.cpp` (11 sections) and `Tests/MeterTests.cpp` (6 sections). `Tests/UiTests.cpp` has two new sections (each MODULES unit has a valve lamp and a meter; the lamp and the meter follow their ON switch and their stage level) and the Ratio and fine-millisecond format checks. `Tests/DSPTests.cpp` expects 140 parameters, and `Tests/PresetTests.cpp` expects Cola de fita in the Analog tape group. `CMakeLists.txt` adds the new sources and tests.
- **Verification.** GCC 13.3 and Clang 18.1, Release: both build with 0 warnings. `HordakTests`: 267 suites, 0 failures. The Standalone app under Xvfb runs for 15 seconds without exiting (exit 124).
- **Committed.** `c5c1fde`, and pushed. Its Windows CI run is recorded in the next entry. Nobody has listened to the compressor, and the owner has not yet tested the valves, the meters or the compressor in a DAW.
- **Open for the owner.** PROJECT_STATUS.md, decisions 22 to 25 (the VU reference and scale, the valve place, the compressor defaults and the preset, and RMS or true peaks for the VU), and the DAW test in NEXT_STEPS.md.

## 2026-12-17 — The owner's corrections: the valves and the switches

The owner reviewed the checkpoint above (`c5c1fde`) and asked for three changes. They are made in the checkpoint that records this entry, and they replace the decisions of the entry above that they touch.

- **The valve is an exposed tube, beside the VU meter.** The owner's reference is the glass valve of a mic preamp, which shows its parts. `ValveLamp` now draws those parts: a glass envelope with a rounded top, three grid bars, a plate, a zigzag heater filament, a getter at the top, and a base with three pins. While the module is on, the heater glows amber and the plate turns red-orange, with a halo. While it is off, the plate is grey and the glass smoky. The warm-up and cool-down are unchanged (time constants of 0.2 s and 0.12 s), and the valve reads the module's ON parameter, not the button. It sits in the instrument area of the unit, left of the VU meter, at the same height.
- **Only the three tube modules have a valve:** SATURATION, PREAMP and COMPRESSOR, as the `hasValve` flag in `ControlLayout.cpp` says. The other five MODULES units keep their ON switch and their VU meter. The owner asked for the valve to go from those units and did not mention the meter, so the meter stays. PROJECT_STATUS.md, decision 26, asks the owner about it.
- **The ON switch looks like hardware.** `HardwareSwitch` draws a steel bezel around a dark well. When off, the cap stands proud, with its side showing and a pale cream face. When on, the cap sinks into the well, and the whole face takes the page's accent colour, with a halo. The owner's reference was an on/off switch of outboard gear, and the model was not named (the word "album" was not identified), so this is a generic illuminated push-button. PROJECT_STATUS.md, decision 27, asks for the model if a closer copy is wanted.
- **Layout.** The name column is the same width on every unit (`ruleX` is 0.095 of the width, plus the ear), and the ON switch is in it. On a unit with a meter, the VU meter is 0.9 of the unit's height wide and 0.6 of its height high, at the right end. On a tube unit the valve is 0.34 of the height wide, with a gap of 0.08 of the height between it and the VU meter.

The UI checks in `Tests/UiTests.cpp` follow the same rules: each MODULES unit has a meter, only the three tube units have a valve, and the valve and the meter follow their own ON switch and stage level.

- **Windows CI for `c5c1fde`.** Run `49973511574`: success. 0 `warning C` and 0 `error C` in the Windows log. `ctest` 1 of 1. pluginval passed. The installer built, and its silent install and uninstall passed. The macOS job was skipped, as it runs only when started by hand.
- **Verification.** GCC 13.3 and Clang 18.1, Release, all targets: 0 errors and 0 warnings on both. `HordakTests`: 267 suites, 0 failures on both. `ctest`: 1 of 1 on both. The Standalone app under `xvfb-run -a timeout 15`: exit 124 on both.
- **How the look was checked.** A temporary test rendered the three pages with the switches lit and the valves lit and unlit, and the Standalone was captured under Xvfb and zoomed on the valve. The cold valve's glass was first too dark to read as glass, so its colours were lightened. The temporary test was removed before this commit, so the test file here has none of that code.
- **Not checked.** Nothing has been seen on Windows or in a DAW, and nobody has listened to the compressor.
- **Open for the owner.** PROJECT_STATUS.md, decisions 22 to 27.

## 2026-12-17 — Phase 6: the MIDI learn and the snapshots in their own classes

The last open item of Phase 6 was that the snapshot and MIDI logic lived in `PluginProcessor`, which `HordakTests` does not link. The logic is now in two classes that the tests reach without a processor. The processor keeps its public methods and forwards to them, so the interface does not change.

- **`hordak::midi::MidiLearn`** (`Source/Parameters/MidiLearn.h/.cpp`): the learn, the table of controllers, and `handle()`, which runs on the audio thread. The code moved as it was. A learn message is assigned first and then moves its parameter, and a learn takes its controller away from the parameter that had it.
- **`hordak::state::SnapshotController`** (`Source/Parameters/SnapshotController.h/.cpp`): the A and B slots (`SnapshotSlots`), the morph, the end of a morph before a select or a copy, the saved state with both slots, and the load. A state with no parameters is refused and changes nothing, and it does not end a morph that is running.
- **The processor.** `setStateInformation` checks the state through `restoreState` and then loads the MIDI assignments. The MIDI member is called `midiLearn`, not `midi`, because `processBlock` takes a parameter called `midi`.
- **Tests.** `Tests/MidiLearnTests.cpp` (10 sections) and `Tests/SnapshotControllerTests.cpp` (10 sections), with a stub host and the plugin's parameters. The MIDI side covers: the learn takes the next controller and not a note; a later controller moves the parameter; a relearn drops the old controller; a learn takes a controller from another parameter; cancel, clear and clear-all; unknown parameters are ignored; the assignments survive a save and a load. The snapshot side covers the starting slots, select and copy (including a copy into the active slot), the two ends of a morph and the mix between them, the bypass that is not morphed, select and copy ending a morph, a state saved during a morph, a refused state, and a load during a morph.
- **Mutation check.** To see that the tests can fail, one rule was broken in each class: the learn no longer takes its controller back from the parameter that had it (3 MIDI tests fail), and `select` no longer ends a morph first (4 snapshot tests fail). Both files were then restored, compared byte for byte with saved copies, and the suites passed again.
- **Verification.** GCC 13.3 and Clang 18.1, Release, all targets: 0 errors and 0 warnings on both. `HordakTests`: 287 suites, 0 failures on both (267 before, plus the 20 new sections). `ctest`: 1 of 1 on both. Standalone under `xvfb-run -a timeout 15`: exit 124 on both.
- **Not checked.** No MIDI device is here, so no real controller has been tested; the tests send controller messages to the learn directly. The processor's forwarding methods are not unit-tested; the build and the Standalone run cover them.

## 2026-12-18 — Phase 7: the macOS run by hand, and the verification record

- **Manual run of both builds, commit `3352a13`** (run `50225936489`). The Windows job finished at 04:48 UTC: 0 `warning C` and 0 `error C`, `ctest` 1 of 1 (7.31 s), and the pluginval step passed. The macOS job got a runner this time, after two earlier manual runs had none (see the 2026-12-16 entry). It ran from 04:39 to 04:54 UTC: no compiler or linker warning and no error, for `x86_64` and `arm64`; `ctest` 1 of 1 (5.76 s); pluginval at strictness 10: SUCCESS, the VST3 validator exited with 0, 31 test groups completed, and the plugin-format test skipped, as on Linux.
- **The artifact.** `pluginval-logs-macos` (1,505 bytes) was uploaded. It was not downloaded here: the proxy blocks the host that serves artifact files. The same pluginval output is in the step's part of the job log, which was read.
- **Push run for `3352a13`** (run `50224774325`): success, 0 `warning C` and 0 `error C`, `ctest` 1 of 1, pluginval passed, and the installer built and passed its silent install and uninstall. The macOS job was skipped, as it runs only by hand.
- **Sanitizers, MIDI learn and snapshots.** AddressSanitizer and UBSan on all 65 project translation units of `HordakTests` (`Source/DSP`, `Source/Parameters`, `Source/Presets`, `Source/UI` and `Tests`), `MidiLearn.cpp` and `SnapshotController.cpp` among them: 287 suites, 0 failures, no UBSan or AddressSanitizer report. LeakSanitizer found 128 allocations (8,839 bytes), all through libfontconfig, with no project frame. With `lsan_p7b.supp` the run exits 0.
- **Repository and runner cost.** The repository is public (checked over the GitHub API on 2026-12-17). GitHub's Actions billing page says standard runners are free in public repositories and does not name macOS separately. Decision 16 in PROJECT_STATUS.md is still the owner's. Its reason, the private-repository minutes, no longer holds, so the owner should check the page before the rule changes.
- **Phases.** No Phase 8 is written in these docs. What is left of Phase 7 needs the owner: the DAW check, the signing certificates, the token on the owner's PC, and the decisions in PROJECT_STATUS.md.
- **Docs-only commit.** This commit changes only Markdown files, so it does not start a CI run: the workflow ignores `**.md` and `Docs/**`.

## 2026-12-18 — The copyright holder, and automatic updates

- **The owner's answers.** Updates install by themselves, and the copyright holder is Hordak Records. The updater already worked this way: the scheduled tasks run it at logon (one minute after) and every 6 hours; it downloads the newest successful Windows build on `main` and installs it silently, with no question. Nothing in the updater changed. The docs still listed the question as open; PROJECT_STATUS.md, decision 19, now records the answer.
- **What this means for the owner.** Updates need the token saved on the PC first (Start menu, "Configurar token de atualizacao"). While the DAW has the plugin open, the update waits and is tried again at the next check. A build that passes CI reaches the PC at the next check after it is published, so a faulty build is fixed by a new push, not by undoing the install.
- **Copyright.** The README says `Copyright (C) 2026 Hordak Records.`. The installer's publisher is Hordak Records, with an `AppCopyright` line. The plugin's company name stays `Hordak`, because it is the vendor a DAW shows. Changing it would also change JUCE's default macOS bundle identifier (`com.<company>.HordakRetroLab`), so it is a separate choice for the owner.
- **Verification.** Windows CI, run `50233489601` (commit `aaaf637`): success. 0 `warning C` and 0 `error C`. `ctest` 1 of 1 passed. pluginval passed. Inno Setup 6.7.1 built `HORDAK-RETROLAB-0.2.0.27-setup.exe` (8,792,709 bytes) with the new publisher and copyright line. The silent install, the Installed apps entry, both scheduled tasks, the updater self-test (11 checks, `failures: 0`, with a dry run on this run's artifact) and the silent uninstall all passed. The macOS job was skipped, as it runs only by hand.

## 2026-12-18 — The DAW vendor is Hordak Records

- **The owner's decision.** The vendor that a DAW shows for the plugin is Hordak Records, the same as the copyright holder. This reverses the last line of the entry above, which kept the company name as Hordak.
- **The change.** `CMakeLists.txt` sets `COMPANY_NAME "Hordak Records"`. The macOS bundle identifier is pinned to `com.Hordak.HordakRetroLab`. JUCE would otherwise build it from the company name, and a name with a space is not a valid identifier (JUCE only warns about it). The VST3 plugin ID comes from the manufacturer code `Hdrk` and the plugin code `Hrlb` (`juce_VST3ModuleInfo.h`), and neither changed, so a DAW still sees the same plugin.
- **Verification.** The GCC Release build passed with 0 warnings. The built plugin's `moduleinfo.json` says `"Vendor": "Hordak Records"`. The Windows and macOS jobs of the push run check the rest on their runners.

## 2026-12-18 — MIDI notes for the switches

- **The suggestion.** The owner accepted suggestion 2: a pad or key toggles a switch (Spin Down, TAPE STOP, BYPASS). Before this, MIDI learn took only controllers, and only on knobs.
- **The rule.** A switch is a parameter whose range is 0 to 1 in steps of 1: a boolean, or Spin Down. `MidiLearn` decides that from the range. A knob takes a controller, as before, and a switch takes a note. A parameter never has both, and a controller or a note drives at most one parameter. The code paths keep that: a learn takes only the kind its parameter takes, and loading drops entries of the wrong kind.
- **The decision.** The note that completes a learn only assigns. It does not toggle the switch, so setting up a pad cannot stop the turntable by accident. A controller that completes a knob learn still moves the knob, as before. The two cases differ on purpose: a note-on is a press, and a controller is a position.
- **The state.** A new `MIDI_NOTE` element in the saved XML holds the note assignments. A state saved before this change has none, and loads with none.
- **The interface.** `MidiLearnTarget` moved from `CustomKnob.h` to `UI/MidiLearnTarget.h`, and gained `getMidiNote`. The header also holds the shared switch menu and tooltip. `HardwareSwitch` opens that menu on a right click when it has a target, and so does BYPASS. `ModuleCard` gives the target to the module ON switches and to the TAPE and VINYL switches.
- **Tests.** `Tests/MidiLearnTests.cpp` gains eight sections: a switch learns a note, the note toggles it, the two kinds stay apart, relearn, a note moves to another switch, cancel and clear, a switch is not a controller target, and the note round trip through the state's XML. `HordakTests`: 295 suites, 0 failures.
- **Not yet checked on a device.** There is no MIDI device here, so the tests use a stub host, as the other learn tests do. A pad on the owner's machine is still needed.

## 2026-12-18 — Spin Down in bars, synced to the host tempo

- **The suggestion.** The owner accepted suggestion 3: the Spin Down stop is measured in bars of the host tempo, as TAPE STOP is. It was fixed at 4 s.
- **The choice.** Spin Length, in the RECORD page of VINYL, gives 8, 4, 2, 1, 1/2 or 1/4 bars. The default, 2 bars, is 4 s at 120 BPM, so a project saved before this change sounds the same. The host tempo is read each block, and 120 BPM is used when the host gives none, as TAPE STOP does.
- **The decision.** The stop takes its length and tempo when Spin Down turns on, as TAPE STOP takes them, so a tempo change during the stop does not change its speed curve. The picture does the same: `MachineMotion` takes the stop length at the start of the stop. The restart stays 0.5 s.
- **The code.** The new parameter `vinylSpinLength` is a choice. `VinylSettings` gained `spinLength` and `spinTempoBpm`, `VinylEngine` gives them to its `TapeStop`, and `SignalChain` supplies the host tempo. The layout registers 141 parameters, and the RECORD page shows the control.
- **Verification.** GCC Release build: 0 warnings, 0 errors. `HordakTests`: 296 suites, 0 failures. The new section `TestVinylEngine_SpinDownBarsAndTempo` checks that 1 bar at 120 BPM stops in 2 s and 2 bars at 60 BPM in 8 s, measured from the last loud sample of a sine. The existing Spin Down test (3 to 5 s at the default) still passes.
- **Not yet checked.** The stop length in Ableton Live is the owner's test.

## 2026-12-18 — The stereo correlation meter

- **The suggestion.** The owner accepted suggestion 4: a meter for the stereo correlation of the output. There was none.
- **The reading.** `StereoCorrelation` (`Source/DSP/StereoCorrelation.*`) gives the correlation of the output's two channels, from -1 to +1. The products of the channels are averaged over about 0.3 s, and the reading is their ratio, so the level does not move it. +1 is the same signal in both channels, 0 is unrelated, and -1 is one channel inverted, which cancels in mono.
- **The decisions.** The averages follow the output over about 0.3 s, which is the author's choice. A block in which both channels are quieter than -100 dBFS clears the averages, so the reading falls to 0 at once when a sound stops. Without that rule the averages would decay for several seconds, and the meter would hold +1 through the silence. A buffer with one channel reads +1 while it plays.
- **The meter.** `CorrelationMeter` is a bar from -1 to +1, with its centre at 0, under the OUT meter: right for agreement, left for cancellation, with the marks -1, 0 and +1 and the caption CORR. It is a bar, not a goniometer (the dot display of left and right against each other). A goniometer would be a separate item.
- **Wiring.** `processBlock` measures the output after the chain. The editor's 30 Hz timer reads the value through `getStereoCorrelation()`. The meter takes the bottom of the OUT column, 5 % of the window width (`rack::correlationHeightFor`), and the OUT meter keeps the rest. Nothing in the sound changes.
- **Verification.** GCC Release build: 0 warnings, 0 errors. `HordakTests`: 299 suites, 0 failures. The three new sections in `Tests/MeterTests.cpp` check that two equal channels read +1 and two inverted ones -1, that unrelated noise reads within 0.1 of 0, and that silence reads 0 at once while one channel reads +1.
- **Not checked yet.** How the meter looks and reads in Ableton Live is the owner's test.

## 2026-12-18 — User presets in a file

- **The suggestion.** The owner accepted suggestion 1: the sound can be saved to a file and opened again. Before, there were only the factory presets and the A and B snapshots, and the state lived inside the DAW's project.
- **The file.** `Source/Parameters/PresetFile.*` writes XML with the root `HORDAK_PRESET` (version 1) and one `PARAM` per sound parameter, holding its plain value. The extension is `.hrpreset`. The module reads and writes the parameters of the value tree only, so the tests run without a host.
- **The decisions.** The performance controls are neither saved nor loaded. Bypass, Magnitude and Dry/Wet are left out as the factory presets leave them. TAPE STOP and Spin Down are left out too, so that a preset never stops the platter or the reels by itself: the factory presets reset those two switches, and a file preset leaves them as they are. The snapshots and the MIDI assignments are not in the file, because they belong to the setup rather than the sound. A value outside its range is clamped. A parameter the file does not hold goes to its default, so an older file loads as a whole sound. Unknown parameters are ignored. A file that is not a preset, or is from a later version, is refused with a message in Portuguese and changes nothing.
- **The interface.** SAVE and OPEN sit in the top bar, beside the factory presets. They use the system's file dialogs, which run asynchronously. A `SafePointer` guards the callback, in case the window closes while a dialog is open. `Source/UI/TopBar.*` holds them, so they exist in the plugin only.
- **Verification.** GCC Release build: 0 warnings, 0 errors. `HordakTests`: 303 suites, 0 failures. The four new sections in `Tests/PresetFileTests.cpp` check that a preset comes back as it was saved, that the performance controls are neither saved nor loaded, that a file which is not a preset, or is from a later version, changes nothing, and that unknown parameters are ignored, out-of-range values clamped and a missing parameter defaulted.
- **Not checked yet.** The dialogs, and the saved files in a DAW and on Windows and macOS, are the owner's test. This is the first preset file format, so there is no older file to load.
