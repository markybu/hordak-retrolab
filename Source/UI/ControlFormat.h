#pragma once

#include <JuceHeader.h>

#include "ControlLayout.h"

namespace hordak::ui
{

// The text shown under a knob for a value, in the parameter's own units (dB, percent, Hz and so on).
// Combo boxes and toggles have no value text, so Format::plain gives an empty string.
juce::String formatValue (Format format, double value);

} // namespace hordak::ui
