#pragma once

#include <JuceHeader.h>

#include "PluginProcessor.h"
#include "FactoryPresetBrowser.h"
#include "PresetBrowser.h"

namespace hordak::ui
{

//==============================================================================
// The strip across the top of the window: the Hordak Records logo, the name, the factory presets, the snapshot buttons A and B,
// and BYPASS.
class TopBar final : public juce::Component
{
public:
    explicit TopBar (HordakRetroLabProcessor& processor);

    void paint (juce::Graphics& g) override;
    void resized() override;

    // Brings the A and B buttons up to date with the active snapshot.
    void refresh();

private:
    juce::Label title;
    juce::TextButton bypass;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;
    PresetBrowser presets;
    FactoryPresetBrowser factoryPresets;
    juce::Image logo;   // the Hordak Records logo, decoded once when the bar is made
    juce::Rectangle<int> logoArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopBar)
};

} // namespace hordak::ui
