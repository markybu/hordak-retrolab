#pragma once

#include <JuceHeader.h>

#include "PluginProcessor.h"

namespace hordak::ui
{

//==============================================================================
// The preset browser in the top bar: a list of the factory presets, with previous and next buttons. Choosing a preset sets
// the sound parameters to its values (see Presets/FactoryPresets.h). The list is fixed, so the browser does not save presets.
class FactoryPresetBrowser final : public juce::Component
{
public:
    explicit FactoryPresetBrowser (HordakRetroLabProcessor& processor);
    ~FactoryPresetBrowser() override;

    void resized() override;

    int getSelectedIndex() const noexcept { return selected; }   // -1 until a preset is chosen

private:
    void select (int index);      // loads the preset at this index and shows its name
    void step (int direction);    // one preset forward (1) or back (-1), wrapping at the ends

    HordakRetroLabProcessor& processor;
    juce::TextButton previousButton;
    juce::TextButton nextButton;
    juce::ComboBox presetList;
    int selected = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FactoryPresetBrowser)
};

} // namespace hordak::ui
