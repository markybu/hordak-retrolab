#pragma once

#include <JuceHeader.h>

namespace hordak::ui
{

//==============================================================================
// The stereo correlation of the output, from -1 to +1 on a scale whose centre is 0. The bar grows to the right for a positive value,
// when the channels agree, and to the left for a negative one, when they cancel, which is a warning for mono. The marks -1, 0 and +1
// sit under the bar, and the caption CORR under them.
class CorrelationMeter final : public juce::Component,
                               public juce::SettableTooltipClient
{
public:
    CorrelationMeter();

    // Called on each interface tick with the reading from the DSP, from -1 to +1.
    void setValue (float newValue);

    void paint (juce::Graphics& g) override;

private:
    float value = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CorrelationMeter)
};

} // namespace hordak::ui
