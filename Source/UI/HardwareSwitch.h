#pragma once

#include <JuceHeader.h>

namespace hordak::ui
{

//==============================================================================
// A lit push-button, drawn like the switches of studio outboard gear: a dark bezel, a cap that sits a little lower when it is on,
// and a lens with the legend on it. The lens glows in the page's accent when the switch is on, and is a light grey when it is
// off, so that both states can be read at a glance.
class HardwareSwitch final : public juce::Button
{
public:
    explicit HardwareSwitch (const juce::String& legend);

    // The colour of the lit lens: the page's accent, set by the card that holds the switch.
    void setAccent (juce::Colour newAccent);

    void paintButton (juce::Graphics& g, bool isMouseOverButton, bool isButtonDown) override;

private:
    juce::Colour accent = juce::Colour (0xffc7813f);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HardwareSwitch)
};

} // namespace hordak::ui
