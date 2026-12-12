#pragma once

#include <JuceHeader.h>

#include "PluginProcessor.h"
#include "PresetBrowser.h"

namespace hordak::ui
{

//==============================================================================
// The strip across the top of the window: the logo, the name, the snapshot buttons A and B, and BYPASS. The logo is a
// placeholder until the owner's logo file is added.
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
    juce::Rectangle<int> logoArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TopBar)
};

} // namespace hordak::ui
