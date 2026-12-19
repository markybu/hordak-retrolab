# Changelog

## [Unreleased] — Tape compressor, VU meters, valves and hardware switches, 2026-12-17

### Added
- A tape compressor, the COMPRESSOR module (phase 4e): the eighth unit of MODULES, below DELAY. It sits after the tape filter and before the master section, and adds no latency. Its controls are Detector (RMS or Peak), Threshold, Ratio, Attack, Release, Knee, Makeup, Drive and Mix. Both channels share one gain, so the image does not move. Drive is a tape-style soft clip after the gain. Magnitude scales its Mix, Drive and Makeup, and moves its Ratio towards 1:1. The layout has 140 parameters, ten of them new.
- A valve on each of the three tube modules, SATURATION, PREAMP and COMPRESSOR, beside its VU meter. It is an exposed glass valve in a dark case, drawn after the valve of a mic preamp: while the module is on, its heater glows amber and its plate turns red-orange, and while it is off the valve is cold and smoky. It takes about a second to warm up and about half a second to cool down, so it fades rather than switching at once.
- A VU meter on each MODULES unit, at the right end of the unit. Zero VU is -18 dBFS RMS, and the scale runs from -20 to +6 VU. The needle rests at -20 VU while the module is off.
- The factory preset Cola de fita, in the Analog tape group after 70s analog tape. The browser lists eighteen presets. Its values are starting points, not yet listened to.
- Tests: `Tests/CompressorTests.cpp` (11 sections) and `Tests/MeterTests.cpp` (6 sections). `Tests/UiTests.cpp` checks that each MODULES unit has a VU meter, that only the three tube modules have a valve, that TAPE and VINYL units have neither, and that the valve and the meter follow their own ON switch and stage level.
- MIDI notes for the switches. Right-click BYPASS, a module's ON switch, or the TAPE and VINYL switches, and choose MIDI Learn. The next note-on from a pad or key is assigned to the switch, and each later note-on of that note toggles it. The note shows in the switch's tooltip, and its menu can clear it. Knobs keep the controller learn. Clear MIDI Map clears the notes too, and the notes are saved in the plugin's state.
- Spin Length, a choice in the RECORD page of VINYL: the length of the Spin Down stop, in bars of the host tempo, from 8 bars to a quarter bar. The default, 2 bars, is 4 s at 120 BPM, as before. The tempo is 120 BPM when the host gives none. Like TAPE STOP, the stop takes its length and tempo when Spin Down turns on, so a tempo change during the stop does not change it. The layout now has 141 parameters.
- A stereo correlation meter under the OUT meter: the correlation of the output, from -1 to +1. The bar grows to the right when the two channels agree, and to the left when they cancel, which is a warning for mono. It is averaged over about 0.3 s, and reads 0 in silence. It only measures the output, so no sound changes. Tests: `Tests/MeterTests.cpp` (three sections).
- User presets in a file. The SAVE and OPEN buttons in the top bar save the sound of the plugin to a `.hrpreset` file, and open one again. The file holds the sound parameters only: Bypass, Magnitude, Dry/Wet, TAPE STOP and Spin Down are left out, so a preset never changes the bypass or stops the platter or the reels. Values are clamped to their ranges, unknown parameters are ignored, and a file that is not a preset, or is from a later version, is refused with a message and changes nothing. Tests: `Tests/PresetFileTests.cpp` (four sections).

### Changed
- The copyright holder and the plugin's company name are both Hordak Records. The company name is the vendor a DAW shows. The README and the installer (its publisher and copyright line) say so too. The macOS bundle identifier keeps its old value. A DAW identifies the plugin by its manufacturer and plugin codes, which did not change.
- The ON switches of the modules, and the TAPE and VINYL switches, look like hardware push-buttons: a steel bezel around a dark well. When off, the cap stands proud with a pale cream face; when on, the cap sinks and the whole face lights in the page's colour, with a halo. This replaces the look described under 2026-12-16.
- MODULES has eight modules and no blank unit. Each unit has its ON switch in the name column, then a rule, then its controls. On a unit with a meter the VU meter is at the right end, and on the three tube modules the valve sits beside it. The name column is the same width on every unit. TAPE and VINYL units are unchanged.
- The MIDI learn and the A and B snapshots, with their morph, are in their own classes: `hordak::midi::MidiLearn` and `hordak::state::SnapshotController`. The processor forwards to them, so the sound and the interface do not change. Both classes are tested without a processor, in `Tests/MidiLearnTests.cpp` and `Tests/SnapshotControllerTests.cpp` (20 sections in all).

### Not checked yet
- Nobody has listened to the compressor, and the valves and meters have not been seen in a DAW or on Windows. The compressor's defaults, the preset, the VU reference, the look of the valves and switches, and the VU meters on the five units without a valve are the author's choices, open for the owner (PROJECT_STATUS.md, decisions 22 to 27).
- The Spin Length and the MIDI notes have not been tried in Ableton Live or on a MIDI device.
- The stereo correlation meter has not been seen in a DAW. Its 0.3 s averaging is the author's choice.
- The preset files have not been saved or opened on Windows or macOS, or in a DAW. This is the first preset file format.

## [Unreleased] — Tape delay and presets, 2026-12-16

### Added
- A tape delay, the DELAY module, after MAGNETIC LOSS and before SPACE. Its Type list has three voices: 60s (one bright head), 70s (a second head at half the time, darker and more worn) and Dub (long repeats that lose their lows at every pass). Time is in milliseconds, or, with Sync on, a note value of the host tempo (1/16 to 1/2, dotted values included). Its controls are Feedback, Tone, Wobble, Drive and Mix. Its latency is zero. The layout has 130 parameters, ten of them new. MODULES has seven modules and one blank unit.
- Factory presets: Clean / Default, which sets no sound control; five Lo-fi presets (Voz de telefone, Rádio AM, Fita gasta, Gravador 8 pistas, Vinil antigo); and three Delay presets (Eco 60s, Eco 70s, Dub). The browser lists seventeen presets. Their values are starting points, not yet listened to.

## [Unreleased] — Interface: switches and the machine, 2026-12-16

### Changed
- The ON switches of the modules, and the TAPE and VINYL switches, are lit push-buttons in the style of studio outboard gear. Lit,
  the lens takes the page's colour; unlit, it stays easy to see. They were small dots and dark text buttons.
- Spin Down and TAPE STOP both drive the two animations on the VINYL page: either switch brakes the turntable and the reels, and both
  restart in half a second. The sound keeps its own timing; the picture only shows the switches.

## [Unreleased] — Licence: AGPL-3.0, 2026-12-15

### Added
- `LICENSE`: the GNU Affero General Public License, version 3, for HORDAK RETROLAB. The Windows installer also puts it in the install folder as `LICENSE.txt`.

### Changed
- JUCE is used under its AGPLv3 option. The project's licence was "not yet chosen" before this entry; see `LICENSES.md`.

## [Unreleased] — Phase 7, follow-up: the Windows installer and its updates, 2026-12-15

### Added
- A Windows installer (`Installer/HordakRetroLab.iss`, Inno Setup 6). It installs the VST3 plugin into the system VST3 folder, always,
  and the Standalone app, optionally, with a Start menu entry. The uninstaller is listed in Installed apps, and it removes the
  scheduled tasks, the Start menu entries and the saved update token. The Windows CI job builds it as
  `HORDAK-RETROLAB-<version>.<run number>-setup.exe`, and tests a silent install and uninstall.
- Automatic updates (`Installer/HordakUpdate.ps1`, see `Installer/README.md`), for the owner only. The repository stays private. The
  updater uses a read-only GitHub token that the owner creates, stored encrypted for the Windows user (DPAPI). Two scheduled tasks
  run it, at logon and every 6 hours. It reads the newest successful Windows run on `main`, and installs that run's installer silently
  when the run is newer than the installed build. It skips the update while the plugin or the Standalone app is open, and it never
  closes a program.
- The installer is not signed yet, so Windows shows an unknown-publisher warning.

## [Unreleased] — Phase 7, follow-up: pluginval on Windows, 2026-12-14

### Added
- The Windows build is checked with pluginval, a host-compatibility checker, on every push to `main` that changes code. After the
  unit tests, the job runs `validate` at strictness 10, with its GUI tests, on the built VST3 bundle. A failure fails the run. The
  logs are kept as a download (`pluginval-logs-windows`, 30 days).
- pluginval is pinned to its release tag `v2.0.0-beta3`, the newest tag with a Windows download. The plugin's code is not changed.

## [Unreleased] — Phase 7 (part 2), follow-up: the VINYL machine, 2026-12-14

### Changed
- The six units under SURFACE and RECORD on VINYL are one machine: a tape deck at the left and a turntable at the right, with
  their titles above their windows. SURFACE and RECORD are unchanged. The blank panels on VINYL are gone; MODULES and TAPE keep theirs.
- The turntable's platter turns at the RECORD's speed (33, 45 or 78 RPM, shown on the label). Spin Down brakes it over 4 s, on the
  DSP's curve, and releasing it brings it back to speed in 0.5 s. The tonearm comes off the record when Spin Down is on, and goes
  back on when it is off.
- The tape deck's two reels turn, with the tape between them over a head block. TAPE STOP stops them over its length at the host
  tempo (120 BPM when the host gives none), on the same curve. Releasing it restarts them in 0.5 s, or in the stop's length when
  that is shorter.
- The tape counter (minutes and seconds) runs while the tape moves. A click on it sets it to 0:00. The deck has no transport buttons:
  the machine shows motion only.
- The stop lengths and the restart time are in the DSP headers: `tapeStopSeconds` and `tapeStopRestartSeconds` in
  `Source/DSP/TapeStop.h`, and the Spin Down stop in `Source/DSP/VinylSettings.h`. The DSP and the picture call the same functions,
  so they cannot drift apart. The sound is unchanged.
- `PanelBase` takes an optional component for the units after its modules. `paintFaceplate` takes the number of units, with the
  screws for each.
- The processor publishes the host tempo as an atomic (`getHostTempoBpm`) for the picture. Nothing on the audio thread changed.

### Added
- `Source/UI/MachineMotion.h` (namespace `hordak::ui::machine`, header only): the motion, kept apart from the painting so that the
  tests can check it without a window.
- `Source/UI/MachinePanel.h/.cpp`: the machine, with the tape deck (reels, head, counter) and the turntable (platter, tonearm).
- Tests in `Tests/UiTests.cpp`: VINYL has SURFACE, RECORD and the machine at 100 %, 125 % and 150 %, and the machine's parts lie
  inside and apart. The titles sit above the windows. The platter's speeds, the Spin Down brake and restart, the tape stop, the
  counter and its reset. `Tests/TapeStopTests.cpp`: the stop lengths and the tempo limits.

### Verified
- GCC 13.3 and Clang 18.1, Release, all targets: 0 errors, 0 warnings. `HordakTests`: 241 suites, 0 failures on both. `ctest`: 1 of
  1 on both.
- The Standalone app runs under Xvfb on both (still running at 15 s, exit 124).
- Screenshots at 100 % on a 1400 × 1150 virtual screen: the VINYL page, and the page with Spin Down on (the platter slowing, the
  tonearm parked).

### Not checked yet
- Nothing has been seen on Windows or macOS, or in a DAW.
- The machine at 125 % and 150 % was checked by the layout tests only. The reels stopped by TAPE STOP were checked by the motion
  test only: that switch is on the TAPE page.
- Sanitizers and pluginval were run on this code afterwards. The results are in DEVELOPMENT_LOG.md (2026-12-14, verification). The
  files built only into the plugin were not built with sanitizers.

## [Unreleased] — Phase 7 (part 2), follow-up: the modules are literal 1U rack units, 2026-12-13

### Changed
- Each module is one unit of a 19-inch rack: a strip 1.75 inch (44.45 mm) high over the rack's width (482.6 mm). The unit's height
  follows the window's width. Each page has eight units. A module fills one, and the units left over are blank panels with the
  same faceplate. MODULES has six modules and two blank panels, TAPE has eight modules, and VINYL has two modules and six blank
  panels.
- A module's name and its ON switch are in a column at the left, then a rule, then its controls in one row. Each control takes its
  share of the row by its weight. SPACE's Type combo weighs 2 now (it weighed 1).
- The IN and OUT meters are at the sides of the rack. The rack is the window's width less the two meter columns.
- The global controls are one unit high, fixed under the rack, between the pages and the footer.
- The window's height follows the rack: 1043 px at the 1200 px design width (was 756). The minimum size is 1100 × 958 (was
  1100 × 696). The zoom buttons and "Ajustar à janela" set the height the same way.
- The labels above the knobs are a little larger: 17 % of the cell's height (was 14 %). The cap is unchanged.
- The screws sit at the positions of the rack's mounting holes, at 0.357 and 0.643 of the height (were 12 % and 88 %).
- The top bar and the footer are the same size at the design width.

### Added
- `Source/UI/RackLayout.h` (namespace `hordak::ui::rack`, header only): the sizes of the rack from the window's width. The unit's
  height, the meter columns, the tab strip, the margins, the gaps and the window's height.
- `BlankPanel` in `Source/UI/RackFaceplate.h/.cpp`: a plain faceplate for the units with no module.
- Tests in `Tests/UiTests.cpp`: each page has at most eight units, and each module's controls share at most twelve parts of its
  row. A rack unit is 1.75 inch high at any width. Every module and the global bar keep their controls inside the unit and apart
  from each other at 100 %, 125 % and 150 %. The tabs and the units of each page fit the window from 100 % to 200 %, and each page
  has eight units.

### Fixed
- Neighbouring knobs could overlap by one pixel, because the width of each cell was rounded on its own. The module controls and the
  global knobs now take their edges from their exact positions, so neighbours meet with no gap and no overlap.

### Verified
- GCC 13.3 and Clang 18.1, Release, all targets: 0 errors, 0 warnings. `HordakTests`: 237 suites, 0 failures on both. `ctest`: 1 of
  1 on both.
- The Standalone app runs under Xvfb on both (still running at 15 s, exit 124).
- Screenshots at 100 % zoom on a 1400 × 1150 virtual screen (the 900 px screen used before cannot show the window): MODULES, TAPE and
  VINYL were read.

### Not checked yet
- Nothing has been seen on Windows or macOS, or in a DAW. The Windows build runs on each push, and takes about 17 minutes.
- The window is 1043 px high at 100 %, so it needs a screen about 1080 px high with no taskbar. The 125 % (1304 px) and 150 %
  (1565 px) zooms do not fit a 1080p screen, and the minimum size (958 px high) does not fit a 768 px laptop screen. A 75 % zoom would
  need the minimum width (1100 px) lowered. Not done.
- Sanitizers and pluginval were not run for this checkpoint. The last runs are on `7a9a818` and `0eeaa86`.

## [Unreleased] — Phase 7 (part 2), follow-up: the rack look of the modules, 2026-12-13

### Changed
- The module cards and the global bar look like 19-inch rack faceplates, for a more vintage look. Each has a metal face with a
  brushed texture and a dark edge, and an ear at each side with a seam and two screws. The title sits to the right of the left
  ear, and the rule under it stops before the right ear. The layout, the controls, the colours and the knobs are unchanged.

### Added
- `Source/UI/RackFaceplate.h/.cpp` (namespace `hordak::ui::rack`): the faceplate, the brushed texture (made for each size, with a
  fixed seed, so it does not change between runs), the screws and the ear width. `ModuleCard` and `GlobalBar` use it.

### Verified
- GCC 13.3 and Clang 18.1, Release: 0 errors, 0 warnings (incremental build). `HordakTests`: 235 suites, 0 failures on both.
  `ctest`: 1 of 1 on both.
- The Standalone app runs under Xvfb on both (still running at 15 s, exit 124). The MODULES and TAPE pages were checked in
  screenshots at 100 % zoom. The texture and the screws were made less strong after the first screenshots.

### Not checked yet
- Nothing has been seen on Windows or macOS. The owner should look at the faceplates on Windows and in the DAW.
- A literal 1U layout was not made. A 1U strip is about 10.9 times as wide as it is tall; the cards are about 1.3 times as wide as
  tall, so that would be a redesign of the layout.
- Sanitizers and pluginval were not run for this change. The last runs are on `0eeaa86` and `7a9a818`.

## [Unreleased] — Phase 7 (part 2), follow-up: the preset browser's tests, 2026-12-13

### Changed
- The factory preset browser takes the parameter tree, not the processor, so the unit tests can build it. The plugin behaves the
  same. The browser's source moved to the list shared with the tests in `CMakeLists.txt`.

### Added
- A test for the browser (`Tests/UiTests.cpp`): nothing is chosen when it opens; back from nothing goes to the last preset;
  forward and back wrap at both ends; `select` loads the preset, and the low-pass it sets is read back from the parameter; an
  index outside the list is ignored.

### Fixed
- A comment in `Tests/UiTests.cpp` said 107 parameters. The layout has 120.

### Verified
- GCC 13.3 and Clang 18.1, Release: every target builds with 0 errors and 0 warnings. `HordakTests`: 235 suites, 0 failures on
  both. `ctest`: 1 of 1 passed on both.
- The Standalone app runs under Xvfb on both (still running at 15 s, exit 124).
- AddressSanitizer and UBSan on all 50 project translation units of `HordakTests`: 235 suites, 0 failures, no sanitizer report.

### Not checked yet
- pluginval was not run again for this follow-up. The last run, on `7a9a818`, passed 21 test cases.
- Nothing has been run on a Windows or macOS machine yet. The DAW check in Ableton Live 11 and 12 is still open.

## [Unreleased] — Phase 7 (part 2): the owner's Windows test, factory presets, 2026-12-12

### Added
- A factory preset browser in the top bar, between the title and the A and B buttons: previous and next arrows, and a list of
  eight presets. The groups are Master (Master), Instruments (Guitarra, Violão, Baixo, Vocal) and Analog tape (50s, 60s and
  70s analog tape). Loading a preset sets its values and puts every other sound control back at its default, including the
  input and output gains and the vinyl section. Bypass, Magnitude and Dry/Wet are kept. The code is in
  `Source/Presets/FactoryPresets.*` and `Source/UI/FactoryPresetBrowser.*`.
- `Tests/PresetTests.cpp`: the order and groups, every value inside its parameter's range, loading (the defaults and the
  performance controls), and each preset run through the signal chain (finite, neither silent nor loud).
- Tests: at 16 bits Crush changes nothing (`Tests/DigitalTests.cpp`), and a modulation ring pulses only at 2 Hz or less
  (`Tests/UiTests.cpp`).

### Changed
- The modulation ring of a knob pulses only while its rate is 2 Hz or less. The Flutter knob's ring (9 Hz by default) was
  pulsing at its own rate, so the knob seemed to blink. The ring is steady above 2 Hz now.
- The digital Crush starts at 100 % (was 0 %). At 0 %, Bits did nothing. This changes the proposal in `Docs/PARAMETERS.md`.
- The codec Bandwidth starts at 60 % (was 100 %). At 100 %, the lowpass is bypassed and Amount did nothing. This changes the
  proposal in `Docs/PARAMETERS.md`.
- At 16 bits the digital rounding is skipped, so the default settings still pass the signal unchanged.

### Verified
- GCC 13.3 and Clang 18.1, Release: every target builds with 0 errors and 0 warnings. `HordakTests`: 234 suites, 0 failures on
  both. `ctest`: 1 of 1 passed on both.
- The Standalone app runs under Xvfb on both (still running at 15 s, exit 124). The top bar was checked in a screenshot.
- pluginval 2.0.0 at strictness 5: 21 test cases, 0 failures, GUI tests included, on the GCC build.

### Not checked yet
- The factory presets are starting points, set by ear. Nobody has listened to them yet.
- Nothing has been run on a Windows or macOS machine yet. The owner's Windows test is the next check. The DAW check in
  Ableton Live 11 and 12 is still open.

## [Unreleased] — Phase 7 (part 1): Windows and macOS builds, 2026-12-12

### Added
- `.github/workflows/build.yml`: GitHub Actions builds the plugin for Windows (Visual Studio 2022, x64) on every push to `main`
  that changes code, and for macOS (universal, Xcode 16.4) when started by hand. Each job runs the unit tests and keeps the
  plugin as a download for 30 days.

### Changed
- The unit tests call `std::min` and `std::max` for `size_t` values. JUCE's `jmin` and `jmax` do not compile for `size_t` on
  macOS. The plugin is unchanged.

### Verified
- Windows: runs `49008500594` and `49010396205` passed, with 0 compiler warnings, and `ctest` 1 of 1.
- macOS: run `49008500594` passed for `arm64` and `x86_64`, with 0 warnings, and `ctest` 1 of 1.
- Icon files: `Plugin.ico` is in the Windows VST3 bundle (listing in run `49010396205`). The macOS build log of run `49008500594` shows `AppIcon.icns` copied into the VST3 bundle and the Standalone app.
- Local checkpoint on Linux (GCC 13.3 and Clang 18.1): builds, HordakTests (227 suites) and `ctest` pass, and the Standalone app runs under Xvfb.

### Not checked yet
- The plugin has not been opened on a Windows or macOS machine, or in a DAW.
- The artifacts were not opened here. The icon inside the Standalone `.exe` was not inspected.

## [Unreleased] — Phase 6: pluginval and the VST3 validator, 2026-12-12

### Changed
- The plugin reports one program to the host, named "Default". It had no name, which the Steinberg VST3 validator rejects. The
  presets are still in the plugin's own preset browser.

### Verified
- pluginval 2.0.0, strictness 5 (21 tests) and strictness 10 (31 tests): all passed, GUI tests included.
- Steinberg VST3 validator: 47 of 47 tests passed, and 537 of 537 in extensive mode (`-e`).
- `HordakTests`: 227 suites, 0 failures on GCC 13.3 and Clang 18.1. `ctest`: 1 of 1 passed on both.

### Not checked yet
- DAW loading in Ableton Live 11 and 12. Those need Windows or macOS.
- pluginval's own VST3 validator test: skipped, because this pluginval build leaves out the embedded validator. The Steinberg
  validator was run separately.

## [Unreleased] — Icons from the logo, 2026-12-12

### Added
- Two sizes of the logo for the icons: `Resources/hordak_records_icon_1024.png` and `Resources/hordak_records_icon_256.png`,
  scaled from the logo with the transparent background kept. They are `ICON_BIG` and `ICON_SMALL` in `juce_add_plugin`, so JUCE
  makes the application and plugin icon files from them on Windows and macOS.
- The Standalone window's icon is the 256 px logo, set once the window exists. A plugin inside a host leaves the host's window alone.

### Not checked yet
- The window icon on screen, and the Windows and macOS icon files (these are built only on those systems).

## [Unreleased] — Phase 5, 2026-12-12

### Added
- The interface, in `Source/UI/`: a top bar (the Hordak Records logo, the title, the A and B snapshots, and BYPASS), three tabs
  (MODULES, TAPE and VINYL) on `juce::TabbedComponent`, the IN and OUT meters, a global bar with seven knobs, and a footer.
  The footer has the snapshot copies, a morph slider, the zoom buttons (100 %, 125 % and 150 %), and a fit-to-width button.
  Free resizing is kept.
- Tooltips on every knob, with the real value and the MIDI assignment when there is one.
- Pulsing rings on Wow, Flutter, Drift and Warp, at the rate the DSP uses.
- MIDI learn: right-click a knob, choose MIDI Learn, then move a controller. The assignments are saved in the state, and
  Clear MIDI Map removes them.
- A and B snapshots with a morph between them, and Copy A → B and Copy B → A. Both snapshots are saved in the state.
- `hordak::dsp::VinylEngine` (not a `ModuleBase`): surface noise, crackle, mains hum, a warp (wow only, at 0.4 Hz), a spin-down
  over 4 s, the year and RPM bandwidth, groove crosstalk, and the input and output gains. It sits after the input gain, before the preamp.
- `hordak::dsp::EnvelopeFollower` in `ModulationEngine`, with the envelope follow amount, which ducks the wet signal and the noise.
- Twelve vinyl parameters and the envelope follower amount: 120 parameters in all. Presets saved with the earlier version load
  with the new parameters at their defaults.
- A colour palette for the VINYL page (sepia, copper and burnt orange), in named colours in `HordakLookAndFeel`. The MODULES
  and TAPE pages keep the copper palette.
- Tests: `Tests/VinylTests.cpp` (spin-down, warp, crackles, defaults, transitions, envelope follower),
  `Tests/ParameterTests.cpp` (the vinyl parameters, preset compatibility, the morph, and the state), and `Tests/UiTests.cpp`
  (the controls, the pages, the tabs at four scales, the snapshot slots and the meter ballistics).

### Changed
- `PluginEditor` only arranges the parts, runs the timer and passes MIDI learn on. The panels, the top bar and the controls
  lay themselves out in proportion to their size, with no fixed pixel positions.
- The plugin reports 732 samples of latency at 48 kHz (it was 396): 336 from the vinyl section, even when it is unused.
- `HordakTests`: 227 suites, all passing on GCC 13.3 and Clang 18.1.

### Known limitations
- Nothing has been listened to. The vinyl readings, the envelope follower's constants and the morph's behaviour are the
  author's (see Docs/PARAMETERS.md, Vinyl and Envelope follower).
- The processor's MIDI learn and morph logic is not in `HordakTests`. It was checked by review and by the Standalone run. No
  MIDI device was available.
- The sanitizers were not run on the Phase 5 code.
- Phase 5 is one commit, not the five checkpoints the brief planned (see PROJECT_STATUS.md).

## [Unreleased] — Phase 4c, 2026-12-10

### Added
- `hordak::dsp::MasterSection` (`Source/DSP/MasterSection.*`): the master drive (a tanh curve at 4× oversampling, up to
  12 dB of pre-gain, blended by the amount), a tone tilt made of two shelves at 1 kHz (up to ±6 dB), and a low cut and a
  high cut (12 dB per octave). The drive adds 6 samples of latency.
- `hordak::dsp::OutputProtection` (`Source/DSP/OutputProtection.*`): a stereo-linked lookahead limiter with a 0 dBFS
  ceiling, 1 ms of lookahead and about 100 ms of release. It is on by default. Its 48 samples of latency at 48 kHz are
  reported whether it is on or off.
- Eight parameters: Output Protection, Global Drive, Global Tone, Master Low Cut, Master High Cut, Magnitude, Dry/Wet and
  Bypass. With them the layout registers all 107 parameters.
- Dry/Wet in `SignalChain`: the dry signal (after the input gain, delayed to line up, and given the output gain) is mixed
  with the processed signal over 20 ms.
- Bypass in `SignalChain`: a 20 ms crossfade, after output protection, to the raw input delayed by the whole latency.
- Magnitude: scales the module intensities listed in Docs/PARAMETERS.md (Phase 4c notes). At 100 % nothing changes.
- Unit tests in `Tests/MasterTests.cpp` (14 sections) and `Tests/GlobalControlsTests.cpp` (7 sections), and parameter
  sections in `Tests/DSPTests.cpp`.

### Changed
- The chain runs the master section after the tape filter and before the output gain. Output protection, Dry/Wet and
  Bypass come last.
- The plugin reports 396 samples of latency at 48 kHz: 240 from wow and flutter, 96 from tape stop, 6 from saturation,
  6 from master drive and 48 from output protection.
- `HordakTests`: 207 suites, all passing on GCC 13.3 and Clang 18.1. The sanitizer run is clean.

### Known limitations
- Nothing has been listened to. The readings of the master controls, the protection, Dry/Wet, Bypass and Magnitude are
  the author's (see Docs/PARAMETERS.md, Phase 4c notes).
- Bypass plays the raw input without the input and output gains, while the dry signal of Dry/Wet has them. This is a
  choice for the owner to confirm.
- Tone and the cut frequencies change at once, without smoothing, so a fast sweep may click.
- The cut ranges (20 Hz to 2 kHz for Low Cut, 1 kHz to 20 kHz for High Cut) are proposals.

## [Unreleased] — Phase 4b, 2026-12-10

### Added
- `hordak::dsp::SpaceReverb` (`Source/DSP/SpaceReverb.*`): the space, a Freeverb-style reverberator with eight damped comb
  lines and four allpass stages per channel, a pre-delay, a tone lowpass, width (mid and side), ducking, and dry and wet
  gains. Seven types (Small Room, Vintage Plate, Spring-inspired, Hall, Tape Echo-inspired Ambience, Lo-Fi Room, Dark Space)
  set its size, damping and decay, and a few switches. It adds no latency.
- Twelve parameters: Space On, Type, Size, Decay, Pre-Delay, Damping, Diffusion, Tone, Width, Wet, Dry and Ducking. The switch
  is off by default (proposed). The defaults are the screenshot values, with Vintage Plate as the type. The Pre-Delay range
  (0 to 250 ms) and the Width range (0 to 200 %) are proposed.
- Unit tests in `Tests/SpaceReverbTests.cpp` (14 sections): latency at 44.1, 48 and 96 kHz, the bit-exact off and dry-only
  states, the pre-delay, the tail and its length, width, tone, ducking, every type staying finite and bounded, a mono reverb,
  reset, switching on from silent memory, and the level at any damping. Two parameter sections in `Tests/DSPTests.cpp`. The
  layout registers 99 parameters.

### Changed
- The chain runs the space between the magnetic loss and the tape filter, as in the target design. The chain latency is
  unchanged: 342 samples at 48 kHz.
- `HordakTests`: 184 suites, all passing on GCC 13.3 and Clang 18.1.

### Known limitations
- Nothing has been listened to. The readings of the seven types, of Tone and Ducking, and the defaults are the author's
  (see Docs/PARAMETERS.md, Phase 4b notes).
- At the shown Tone of 50 %, the wet is lowpassed at 4 kHz, so the default sound is darker than the dry signal. The owner
  should say whether that is wanted.
- The spring and tape echo types are approximations of those ideas, not models of hardware.

## [Unreleased] — Phase 4a, 2026-12-09

### Added
- `hordak::dsp::MagneticLoss` (`Source/DSP/MagneticLoss.*`): the losses of magnetic recording, with no latency. Head-gap
  wear (a dip of up to 4 dB at 2.5 kHz), level loss (up to 6 dB), print-through (a faint copy of the signal 0.6 s later,
  dulled by a 3 kHz lowpass, up to -34 dB), high-frequency loss (a 12 dB per octave lowpass from 20 kHz towards 3 kHz),
  volume instability (a random level wander of up to 1.5 dB at about 3 Hz), and dropouts. Dropout sets how often (up to
  three a second), Intensity how deep, and Randomness spreads their lengths and depths.
- `hordak::dsp::TapeFilter` (`Source/DSP/TapeFilter.*`): a 12 dB per octave high pass and low pass, with Resonance on both
  (Q from 0.71 to 4), and a tilt of up to 6 dB around 1 kHz, made of a low shelf and a high shelf. The tilt runs first, so
  the cutoffs keep their values at the end. A cutoff at its limit (20 Hz, 20 kHz) or a tilt at zero is not run.
- `hordak::dsp::Biquad`: peaking, low shelf and high shelf coefficients (RBJ cookbook).
- Fourteen parameters: Magnetic Loss On, Wear, Dropout, Loss, Degrade, Randomness, Volume, HF Loss and Intensity, and Tape
  Filter On, Low Pass, High Pass, Resonance and Tilt. The switches are off by default (proposed).
- Unit tests in `Tests/MagneticLossTests.cpp` (12 sections) and `Tests/TapeFilterTests.cpp` (12 sections), and three
  parameter sections in `Tests/DSPTests.cpp`. They cover the latency, the bit-exact off and transparent states, the
  measured responses (loss, high-frequency loss, wear, the 12 dB per octave slopes, resonance, tilt), the print-through
  timing, the dropout rate and depth, the volume range, reset, and switching on again.

### Changed
- The chain runs the magnetic loss and the tape filter after the codec and before the output gain, as in the target design.
  Space goes between them in phase 4b. The latency is unchanged: 342 samples at 48 kHz.
- Switching a module on starts it from clean memory: the print-through delay line and the filter state are cleared, so
  audio from before a switch-off does not come back.

## [Unreleased] — Phase 3c, 2026-12-08

### Added
- `hordak::dsp::TapeStop` (`Source/DSP/TapeStop.*`): the tape stop. The input is written into a ring buffer all the time,
  and the output is read from it at the tape speed. Turning the module on slows the tape to a halt over the Length, on a
  cosine curve, so the pitch falls with it. Turning it off restarts the tape over 0.5 s (or over the length of the stop,
  when that is shorter), and the read point then catches up with the input in a 20 ms crossfade.
- Length: 8, 4, 2, 1, 1/2 and 1/4 bars of the host tempo. The tempo is taken when the switch changes, and it is limited to
  60 to 300 BPM. Without a host tempo, 120 BPM is used.
- Long holds: while the tape is held stopped, the read point falls further behind the input. At the limit of the ring it is
  moved back with a crossfade. The move is made while the output is silent, so it is inaudible.
- Two parameters: Tape Stop On and Tape Stop Length. The switch is off by default, and the length is 1 bar (both proposed).
- Unit tests in `Tests/TapeStopTests.cpp` (15 test sections): latency at 44.1, 48 and 96 kHz, bit-exact delay when off, the
  cosine curve, the length and tempo choices, the tempo taken at the start, the pitch following the speed (sign changes) and
  the level, silence when stopped, the restart timing, the exact return to the input after a restart, mono, reset, a 40 s
  hold, and a regression test: a restart after a long hold must not move the read point while the tape is audible.

### Changed
- The plugin reports 342 samples of latency at 48 kHz: 240 from wow and flutter, 96 from the tape stop and 6 from saturation.
  The tape stop always runs, so its 96 samples count whether the switch is on or off.
- Chain order: the tape stop goes after the tape wear and before the saturation.
- `HordakTests`: 141 suites, all passing on GCC 13.3 and Clang 18.1.

### Known limitations
- Nothing has been listened to. The stop's readings (the 0.5 s restart, the 10 % point where the output fades, the 20 ms
  crossfades and the default length) are the author's (see Docs/PARAMETERS.md, Phase 3c notes).
- The tape stop is not a ModuleBase. Its switch does not bypass it: switching off starts the restart.
- The Standalone app gives no host tempo, so the stop always uses 120 BPM there.

## [Unreleased] — Phase 3b, 2026-12-07

### Added
- `hordak::dsp::WowFlutter` (`Source/DSP/WowFlutter.*`): wow and flutter as a delay line that swings around a 5 ms
  centre. The wow runs at 0.8 Hz, or in Sync to the tempo. The flutter runs at Flutter Rate (1 to 20 Hz). Wow Amount,
  Flutter Amount and Randomness set the depth. At full depth the peak pitch change is about ±0.6 % (wow) and ±0.3 % (flutter), except at the slowest rates, where the swing is capped.
  The module reports the centre as its latency.
- Sync: one wow cycle lasts Length beats (1/2 to 8 beats), and the flutter runs at eight times the wow. The host tempo is
  read from the playhead. Without one, the Tempo parameter (120 BPM) is used.
- `hordak::dsp::StereoWidth` (`Source/DSP/StereoWidth.*`): mid/side width from 0 % (mono) to 200 %. Its Correlation sets
  how much the two sides' wow and flutter move together, while the module is on.
- `hordak::dsp::StereoImage`: the same width without an ON switch. It is the global Stereo Width, at the end of the chain.
- `hordak::dsp::AnalogDrift` (`Source/DSP/AnalogDrift.*`): slow level (up to ±1.5 dB) and tone drift at full amount.
  Both channels get the same change.
- Thirteen parameters: wow and flutter (8), stereo (3), global stereo width (1) and analog drift (1). The module ON switches
  are off by default. Ranges are proposed.
- Unit tests in `Tests/PlaybackTests.cpp` (17 test sections): wow and flutter (bit-exact off and zero-depth delay, level,
  sync rates, correlation at 100 % and 0 %, finite output at the fastest settings), the stereo module and the global width,
  and analog drift.

### Changed
- `HordakTests`: 126 suites, all passing on GCC 13.3 and Clang 18.1.
- The plugin reports 246 samples of latency at 48 kHz: 240 from wow and flutter and 6 from saturation.
- Chain order: wow and flutter after the mechanics, stereo after them, and analog drift and the global stereo width last.
- The host tempo is read in `processBlock` and passed to the chain in `SignalSettings`.

### Known limitations
- Nothing has been listened to. The readings and ranges of wow and flutter, stereo and drift are the author's (see
  Docs/PARAMETERS.md, Phase 3b notes).
- The Length choices and the Rate, Tempo and Width ranges are proposals.
- The Standalone app gives no host tempo, so Sync uses the Tempo parameter there.
## [Unreleased] — Phase 3a, 2026-12-07

### Added
- `hordak::dsp::TapePreamp`: Drive (0 to 24 dB), Boost (+6 dB), Tone, Saturation, Noise and Output.
- `hordak::dsp::TapeMechanics`: motor rumble (white noise low-passed at 80 Hz) and clicks, with Amount, Motor,
  Intensity and Random.
- `hordak::dsp::TapeWear`: a slow level wander, dropouts, a frequency-loss lowpass and a tape-age lowpass with a
  level drop, with Amount, Freq Loss, Dropouts, Level Var and Tape Age.
- `hordak::dsp::SmoothRandom` (`Source/DSP/ModulationEngine.*`): smooth random values for the slow movements of the
  tape modules.
- Eighteen parameters: preamp (7), wear (6) and mechanics (5), each with a module ON switch that is off by default.
  Ranges are proposed.
- The preamp, mechanics and wear in `SignalChain`: input gain, preamp, noise (Pre), mechanics, wear, saturation,
  digital degradation, codec, output gain, noise (Post).
- Unit tests in `Tests/TapeTests.cpp` (26 test sections: the random source, the preamp, mechanics and wear, and the
  chain with the three modules off and on), and parameter tests for the three modules in `Tests/DSPTests.cpp`.

### Changed
- `HordakTests`: 109 suites, all passing on GCC 13.3 and Clang 18.1.
- The noise now sits before the tape mechanics, as in the target design.
- The plugin still reports 6 samples of latency. The three tape modules report none.

### Known limitations
- Nothing has been listened to. The readings of the three modules are the author's (see Docs/PARAMETERS.md).
- The preamp has no oversampling, so some aliasing remains at high drive.
- Wow and flutter, the stereo section, analog drift, the global stereo width and tape stop are not built yet (3b, 3c).

## [Unreleased] — Phase 2d, 2026-12-07

### Added
- `hordak::dsp::DigitalDegradation`: sample-rate reduction with Hold or Linear interpolation, bit depth from
  1 to 16 bits with a Crush blend, jitter on the capture interval, artifacts (short stutters), digital hiss and Tone.
- `hordak::dsp::Codec`: a codec-inspired lowpass (Bandwidth, 1.5 to 20 kHz) and four allpass stages (Smear).
  It is not an emulation of a real codec.
- Sixteen parameters: eleven digital (module ON, Interp, Amount, Bits, Rate, Crush, Jitter, Noise, Tone,
  Artifacts, Mix) and five codec (module ON, Amount, Bandwidth, Smear, Mix). Both modules are off by default.
  Ranges are proposed.
- Digital degradation and the codec in `SignalChain`, after the saturation and before the output gain.
- Unit tests: 19 checks for the digital module and the codec in `Tests/DigitalTests.cpp`, and three checks in
  `Tests/DSPTests.cpp` (the chain with both modules on and off, and the parameter defaults and host values).

### Changed
- `HordakTests`: 81 suites, all passing on GCC 13.3 and Clang 18.1.
- The digital module and the codec report no latency, so the plugin still reports 6 samples.

### Known limitations
- The digital module and the codec have not been listened to. Their readings, ranges and the Linear option are
  the author's (see Docs/PARAMETERS.md).
- The rate reduction has no anti-alias filter in front of it, so aliasing is part of the sound. The owner should
  say whether that is the intended sound.
- The digital module and the codec sit after the saturation, as in the target design. The tape modules in front
  of them come with Phase 3.

## [Unreleased] — Phase 2c, 2026-12-06

### Added
- `hordak::dsp::Saturation`: eight saturation types (Tape, Tube, Transistor, Analog Console, Soft Clipping,
  Hard Clipping, Fuzz, Warm Overdrive), run at 4× oversampling to reduce aliasing.
- Ten saturation parameters: module ON (off by default), Type, Boost, Drive, Amount, Tone, Bias, Harmonics,
  Mix and Output. Drive runs 0 to 24 dB and Bias runs −100 to 100 %. Both ranges are proposed.
- Saturation in `SignalChain`, after the Pre noise and before the output gain.
- Unit tests for the saturation module: finite and bounded output, the bit-exact clean path at Amount 0 and
  Mix 0, harmonics from drive, asymmetry from bias, DC removal, Tone, aliasing against the base-rate clipper,
  Output gain, latency and reset. Also chain and parameter tests for saturation.

### Changed
- The plugin now reports 6 samples of latency from the saturation oversampler. Hosts that support latency compensation use it.
- `HordakTests`: 59 suites, all passing on GCC 13.3 and Clang 18.1.

### Known limitations
- Saturation has not been listened to. The meaning of Amount, Tone, Harmonics and Boost, and the Bias and Drive
  ranges, are the author's readings of the spec and the screenshots. The owner should confirm them.
- Aliasing is reduced, not removed. For Hard Clipping with a 15 kHz input, the 3 kHz alias is 32 dB below the
  base-rate version. An 8× mode would reduce it further at more CPU cost; that is not measured.
- Saturation is not yet between the preamp and the tape mechanics. The tape preamp (Phase 3) has its own
  saturation control, which is not this module.
- Output protection and MAGNITUDE scaling (spec lines 565 to 573) are not built.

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

Rebuilt from the master specification after the earlier repository was lost. The earlier code was never in git, so there is no commit
history to restore.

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
