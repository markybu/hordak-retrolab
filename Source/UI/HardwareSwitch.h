#pragma once

#include <JuceHeader.h>

namespace hordak::ui
{

//==============================================================================
// A lit push-button, drawn like the switches of studio outboard gear: a steel bezel around a dark well, and a cap whose face
// carries the legend. When the switch is off the cap stands proud, with its side showing, and the face is a pale cream. When it is
// on, the cap sinks into its well and the whole face lights in the page's accent, as an illuminated push-button does.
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
