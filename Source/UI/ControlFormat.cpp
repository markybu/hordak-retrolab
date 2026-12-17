#include "ControlFormat.h"

#include <cmath>

namespace hordak::ui
{

namespace
{
// A percentage with a sign for positive values; a negative value carries its own minus sign.
juce::String signedPercent (double value)
{
    const auto rounded = juce::roundToInt (value);
    return juce::String (rounded > 0 ? "+" : "") + juce::String (rounded) + " %";
}
}

juce::String formatValue (Format format, double value)
{
    switch (format)
    {
        case Format::plain:
            return {};

        case Format::percent:
            return juce::String (juce::roundToInt (value)) + " %";

        case Format::percentBipolar:
            return signedPercent (value);

        case Format::decibel:
            // A value that rounds to zero is shown as 0.0 dB, not as -0.0 dB.
            return juce::String (std::abs (value) < 0.05 ? 0.0 : value, 1) + " dB";

        case Format::hertz:
            if (value < 1000.0)
                return juce::String (juce::roundToInt (value)) + " Hz";

            return juce::String (value / 1000.0, 1) + " kHz";

        case Format::hertzOneDecimal:
            return juce::String (value, 1) + " Hz";

        case Format::kiloHertzRate:
            return juce::String (value, 1) + " kHz";

        case Format::milliseconds:
            return juce::String (juce::roundToInt (value)) + " ms";

        case Format::bits:
            return juce::String (juce::roundToInt (value)) + " bit";

        case Format::bpm:
            return juce::String (juce::roundToInt (value)) + " BPM";

        case Format::unitPercent:
            return juce::String (juce::roundToInt (value * 100.0)) + " %";

        case Format::year:
            return juce::String (juce::roundToInt (value));

        case Format::tilt:
            if (std::abs (value) < 0.5)
                return "Flat";

            return signedPercent (value);

        case Format::ratio:
            return juce::String (value, 1) + ":1";

        case Format::millisecondsFine:
            // Under 10 ms one decimal is shown, so that a short attack reads as 0.5 ms rather than 1 ms.
            if (value < 10.0)
                return juce::String (value, 1) + " ms";

            return juce::String (juce::roundToInt (value)) + " ms";
    }

    return {};
}

} // namespace hordak::ui
