#include "ControlPages.h"

#include "HordakLookAndFeel.h"

namespace hordak::ui
{

ControlPages::ControlPages (juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi)
    : modules (apvts, midi),
      tape (apvts, midi),
      vinyl (apvts, midi),
      tabs (juce::TabbedButtonBar::TabsAtTop)
{
    // A tab's colour is the one it shows when selected. The look and feel paints the idle tabs in the idle colour.
    tabs.addTab (modules.getPageTitle(), selectedTabFor (Page::modules), &modules, false);
    tabs.addTab (tape.getPageTitle(), selectedTabFor (Page::tape), &tape, false);
    tabs.addTab (vinyl.getPageTitle(), selectedTabFor (Page::vinyl), &vinyl, false);

    // The strip behind the tabs. The page behind the cards is painted by each page, so the tab's colour never shows there.
    tabs.setColour (juce::TabbedComponent::backgroundColourId, palette::background);
    tabs.setOutline (0);

    addAndMakeVisible (tabs);
    tabs.setCurrentTabIndex (0);
}

ControlPages::~ControlPages() = default;

void ControlPages::resized()
{
    tabs.setTabBarDepth (juce::jmax (18, juce::roundToInt (static_cast<float> (getHeight()) * 0.045f)));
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

} // namespace hordak::ui
