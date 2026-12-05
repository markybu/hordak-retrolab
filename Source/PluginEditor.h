#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
// Phase 1 placeholder editor: the product name on the documented default page size.
// The real interface (two pages, top and bottom bars, meters) is Phase 5.
class HordakRetroLabEditor : public juce::AudioProcessorEditor
{
public:
    explicit HordakRetroLabEditor (HordakRetroLabProcessor&);
    ~HordakRetroLabEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    juce::Label title;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HordakRetroLabEditor)
};
