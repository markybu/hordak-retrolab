#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <vector>

#include "ControlLayout.h"
#include "CustomKnob.h"
#include "ModuleCard.h"

namespace hordak::ui
{

//==============================================================================
// The content of one page: its cards, in columns, placed from the page's proportions. The page is the only thing a
// subclass sets; the cards and the colours come from the layout table and the palette, so nothing here is in pixels.
class PanelBase : public juce::Component
{
public:
    PanelBase (Page pageToShow, juce::String pageTitle, juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi);
    ~PanelBase() override;

    Page getPage() const noexcept { return page; }
    const juce::String& getPageTitle() const noexcept { return pageTitle; }

    void paint (juce::Graphics& g) override;
    void resized() override;

    // Dims the page while the plugin is bypassed.
    void setBypassed (bool shouldDim);

    // Visits every knob of the page, for the rings and the tooltips.
    void forEachKnob (const std::function<void (CustomKnob&)>& visit);

protected:
    // The proportional layout of the cards: columns with a gap that grows with the width, and rows that share the height.
    virtual void layoutContent (juce::Rectangle<int> area);

private:
    Page page;
    juce::String pageTitle;
    int columns;
    std::vector<std::unique_ptr<ModuleCard>> cards;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanelBase)
};

} // namespace hordak::ui
