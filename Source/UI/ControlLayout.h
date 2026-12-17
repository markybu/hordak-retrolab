#pragma once

#include <optional>
#include <vector>

#include "../DSP/StageLevels.h"

// The layout of the interface as data: which controls sit on which module, in which order, with which label and display
// format. The window reads it, and the unit tests check that every parameter appears exactly once.
//
// Each module is one unit of a 19-inch rack. Its controls run in one row, from left to right, in the order listed here, and
// each takes a share of the row by its weight.
//
// The arrangement follows the owner's screenshots (Docs/reference/ui-modules-tab.png and ui-tape-tab.png).
namespace hordak::ui
{

// The three pages. MODULES shows eight modules, TAPE eight and VINYL two; the units a page has no module for are blank panels.
enum class Page
{
    modules,
    tape,
    vinyl
};

// A knob (rotary slider), a combo box (a choice) or a toggle button (on or off).
enum class ControlKind
{
    knob,
    combo,
    toggle,
    trigger  // a momentary button: 1 while it is held, 0 when it is released
};

// How a knob's value is written under it. ControlFormat.cpp turns a value into text.
enum class Format
{
    plain,           // combo boxes and toggle buttons show their own text
    percent,         // 0 % to 100 %, and up to 200 % for stereo widths
    percentBipolar,  // -100 % to +100 %, with a sign
    decibel,         // a gain in dB, one decimal
    hertz,           // Hz below 1 kHz, kHz from 1 kHz up (cut-offs)
    hertzOneDecimal, // flutter rate, for example 9.0 Hz
    kiloHertzRate,   // sample rate in kHz, for example 48.0 kHz
    milliseconds,    // pre-delay
    bits,            // digital bit depth
    bpm,             // tempo
    unitPercent,     // 0 to 1, shown as a percentage: the vinyl and envelope controls
    year,            // a year, for example 1960
    tilt,            // "Flat" at zero, otherwise a signed percentage
    ratio,           // a compressor's ratio, for example 4.0:1
    millisecondsFine // a short time: one decimal under 10 ms, so that the attack's shortest times can be read
};

// One control. A knob's label sits above it, a combo box's label above its box, and a toggle's label is its text.
struct ControlSpec
{
    const char* parameterId;
    ControlKind kind;
    const char* label;
    Format format;
    int weight;  // the control's share of its module's row: a knob takes 1, a combo box as many as its text needs
};

struct PanelSpec
{
    const char* title;                  // shown in capitals in the module's name column; empty for the bottom bar
    const char* ledParameterId;         // the module's ON switch, or nullptr when the module has none
    std::vector<ControlSpec> controls;  // the module's row, from left to right
    // The stage whose output the unit's VU meter shows. Only the MODULES page has meters.
    std::optional<hordak::dsp::MeteredStage> meter = std::nullopt;
    // A tube module: its valve lamp sits beside the VU meter, and lights with the ON switch. Only a unit with a meter can have one.
    bool hasValve = false;
};

// The modules of a page, in reading order from the top unit down.
const std::vector<PanelSpec>& panelsOf (Page page);

// The seven global controls of the bottom unit, and the Bypass switch of the top bar.
const std::vector<ControlSpec>& globalControls();
const ControlSpec& bypassControl();

} // namespace hordak::ui
