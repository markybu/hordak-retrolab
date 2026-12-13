#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <vector>

#include "CustomKnob.h"

namespace hordak::ui
{

//==============================================================================
// The bottom bar: the global controls in one row (Magnitude, Dry/Wet, Input, Output, Stereo Width, Analog Drift and the
// envelope follower). They share the width equally, so the row keeps its proportions at any window size.
class GlobalBar final : public juce::Component
{
public:
    GlobalBar (juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi);
    ~GlobalBar() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

    void forEachKnob (const std::function<void (CustomKnob&)>& visit);

private:
    std::vector<std::unique_ptr<CustomKnob>> knobs;
    juce::Image faceplateTexture;   // the brushed metal, made for the bar's size

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlobalBar)
};

} // namespace hordak::ui
