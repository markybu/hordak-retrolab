#pragma once

#include <JuceHeader.h>

#include "PluginProcessor.h"

namespace hordak::ui
{

//==============================================================================
// The A and B buttons of the top bar. The lit one is the settings being edited; pressing the other stores the live
// settings in the lit one and loads the other.
class PresetBrowser final : public juce::Component
{
public:
    explicit PresetBrowser (HordakRetroLabProcessor& processor);
    ~PresetBrowser() override;

    void resized() override;

    // Lights the active slot. Called on each interface tick, so a state loaded elsewhere shows at once.
    void refresh();

private:
    HordakRetroLabProcessor& processor;
    juce::TextButton slotA;
    juce::TextButton slotB;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowser)
};

} // namespace hordak::ui
