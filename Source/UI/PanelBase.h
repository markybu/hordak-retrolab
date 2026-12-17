#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <vector>

#include "ControlLayout.h"
#include "CustomKnob.h"
#include "ModuleCard.h"
#include "RackFaceplate.h"

namespace hordak::ui
{

//==============================================================================
// The content of one page: its modules, one to a unit of the rack, from the top, then blank panels for the units that are left,
// or one component that spans them (the VINYL machine).
// The page is the only thing a subclass sets; the modules and the colours come from the layout table and the palette.
class PanelBase : public juce::Component
{
public:
    // remainder, when given, spans the units that no module takes, in place of the blank panels.
    PanelBase (Page pageToShow, juce::String pageTitle, juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi,
               std::unique_ptr<juce::Component> remainder = nullptr);
    ~PanelBase() override;

    Page getPage() const noexcept { return page; }
    const juce::String& getPageTitle() const noexcept { return pageTitle; }

    void paint (juce::Graphics& g) override;
    void resized() override;

    // Dims the page while the plugin is bypassed.
    void setBypassed (bool shouldDim);

    // Visits every knob of the page, for the rings and the tooltips.
    void forEachKnob (const std::function<void (CustomKnob&)>& visit);

    // Moves the VU meters and valve lamps of the units that have them, from the stage levels (see ModuleCard::refreshMeter).
    void refreshMeters (const std::function<float (hordak::dsp::MeteredStage)>& meanSquareOf, double elapsedSeconds);

private:
    Page page;
    juce::String pageTitle;
    std::vector<std::unique_ptr<ModuleCard>> cards;
    std::vector<std::unique_ptr<rack::BlankPanel>> blanks;
    std::unique_ptr<juce::Component> remainder;   // spans the units left over, or null when blank panels fill them

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PanelBase)
};

} // namespace hordak::ui
