#pragma once

#include <JuceHeader.h>

#include <functional>

#include "PluginProcessor.h"

namespace hordak::ui
{

//==============================================================================
// The footer: the A-to-B copies and the morph between A and B, the Clear MIDI Map button, and the window zoom.
class FooterBar final : public juce::Component
{
public:
    FooterBar (HordakRetroLabProcessor& processor, std::function<void (int)> zoomToPercent, std::function<void()> fitToWidth);
    ~FooterBar() override;

    void resized() override;

    // Puts the morph back at the active end, after the slot changed.
    void refresh();

private:
    HordakRetroLabProcessor& processor;
    std::function<void (int)> zoomTo;
    std::function<void()> fitWindow;

    juce::TextButton copyAtoB;
    juce::TextButton copyBtoA;
    juce::Label morphA;
    juce::Label morphB;
    juce::Slider morph;
    juce::TextButton clearMidi;
    juce::TextButton zoom100;
    juce::TextButton zoom125;
    juce::TextButton zoom150;
    juce::TextButton fit;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FooterBar)
};

} // namespace hordak::ui
