#include "ControlPages.h"

#include "HordakLookAndFeel.h"
#include "RackLayout.h"

namespace hordak::ui
{

ControlPages::ControlPages (juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi, std::function<double()> hostTempoBpm)
    : modules (apvts, midi),
      tape (apvts, midi),
      vinyl (apvts, midi, std::move (hostTempoBpm)),
      tabs (juce::TabbedButtonBar::TabsAtTop)
{
    // A tab's colour is the one it shows when selected. The look and feel paints the idle tabs in the idle colour.
    tabs.addTab (modules.getPageTitle(), selectedTabFor (Page::modules), &modules, false);
    tabs.addTab (tape.getPageTitle(), selectedTabFor (Page::tape), &tape, false);
    tabs.addTab (vinyl.getPageTitle(), selectedTabFor (Page::vinyl), &vinyl, false);

    // The strip behind the tabs. The page behind the units is painted by each page, so the tab's colour never shows there.
    tabs.setColour (juce::TabbedComponent::backgroundColourId, palette::background);
    tabs.setOutline (0);

    addAndMakeVisible (tabs);
    tabs.setCurrentTabIndex (0);
}

ControlPages::~ControlPages() = default;

void ControlPages::resized()
{
    // The tab strip is as deep as the rack's proportions give at this width, the same at any height.
    tabs.setTabBarDepth (rack::tabBarDepthFor (getWidth()));
    tabs.setBounds (getLocalBounds());
}

void ControlPages::setBypassed (bool shouldDim)
{
    modules.setBypassed (shouldDim);
    tape.setBypassed (shouldDim);
    vinyl.setBypassed (shouldDim);
}

void ControlPages::forEachKnob (const std::function<void (CustomKnob&)>& visit)
{
    modules.forEachKnob (visit);
    tape.forEachKnob (visit);
    vinyl.forEachKnob (visit);
}

void ControlPages::refreshMeters (const std::function<float (hordak::dsp::MeteredStage)>& meanSquareOf, double elapsedSeconds)
{
    modules.refreshMeters (meanSquareOf, elapsedSeconds);
    tape.refreshMeters (meanSquareOf, elapsedSeconds);
    vinyl.refreshMeters (meanSquareOf, elapsedSeconds);
}

} // namespace hordak::ui
