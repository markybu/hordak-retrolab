#pragma once

#include <JuceHeader.h>

#include "MeterBallistics.h"

namespace hordak::ui
{

//==============================================================================
// A vertical level meter on a linear dB scale from 0 down to -60 dB, with its caption under it (IN or OUT). The reading
// jumps up at once and falls at the rate of MeterBallistics.
class MeterComponent final : public juce::Component
{
public:
    explicit MeterComponent (juce::String caption);

    // Called on each interface tick with the peak since the last tick, as a linear gain.
    void pushPeak (float linearPeak, double elapsedSeconds);

    void paint (juce::Graphics& g) override;

private:
    juce::String caption;
    MeterBallistics ballistics;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MeterComponent)
};

} // namespace hordak::ui
