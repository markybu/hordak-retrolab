#pragma once

#include <vector>

// The layout of the interface as data: which controls sit on which panel, in which row, with which label and
// display format. The window reads it, and the unit tests check that every parameter appears exactly once.
//
// The arrangement follows the owner's screenshots (Docs/reference/ui-modules-tab.png and ui-tape-tab.png).
namespace hordak::ui
{

// The two pages. MODULES shows six module panels in three columns; TAPE shows eight in four columns.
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
    tilt             // "Flat" at zero, otherwise a signed percentage
};

// One control. A knob's label sits above it, a combo box's label to its left, and a toggle's label is its text.
struct ControlSpec
{
    const char* parameterId;
    ControlKind kind;
    const char* label;
    Format format;
    int weight;  // share of a spread row (see RowLayout::spread); knobs in pitch rows ignore it
};

// spread: the controls share the row by weight, each in its own cell.
// pitch: knobs sit side by side at a fixed pitch, centred in the row.
enum class RowLayout
{
    spread,
    pitch
};

struct RowSpec
{
    RowLayout layout;
    bool fill;  // takes the rest of the panel's height and centres its controls there, instead of stacking from the top
    std::vector<ControlSpec> controls;
};

struct PanelSpec
{
    const char* title;           // shown in capitals; empty for the bottom bar
    const char* ledParameterId;  // the module's ON switch, or nullptr when the panel has none
    std::vector<RowSpec> rows;
};

// The panels of a page, in reading order: panel n sits in column n % columns and row n / columns.
const std::vector<PanelSpec>& panelsOf (Page page);
int columnsOf (Page page);

// The six global controls of the bottom bar, and the Bypass switch of the top bar.
const std::vector<ControlSpec>& globalControls();
const ControlSpec& bypassControl();

} // namespace hordak::ui
