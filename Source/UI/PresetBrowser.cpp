#include "PresetBrowser.h"

namespace hordak::ui
{

PresetBrowser::PresetBrowser (HordakRetroLabProcessor& owner)
    : processor (owner)
{
    slotA.setButtonText ("A");
    slotB.setButtonText ("B");

    slotA.onClick = [this]
    {
        processor.selectSnapshot (0);
        refresh();
    };

    slotB.onClick = [this]
    {
        processor.selectSnapshot (1);
        refresh();
    };

    addAndMakeVisible (slotA);
    addAndMakeVisible (slotB);
    refresh();
}

PresetBrowser::~PresetBrowser() = default;

void PresetBrowser::resized()
{
    const auto area = getLocalBounds();
    const auto half = area.getWidth() / 2;

    slotA.setBounds (area.withWidth (half).reduced (juce::roundToInt (static_cast<float> (half) * 0.08f), juce::roundToInt (static_cast<float> (area.getHeight()) * 0.12f)));
    slotB.setBounds (area.withX (area.getX() + half).withWidth (area.getWidth() - half)
                         .reduced (juce::roundToInt (static_cast<float> (half) * 0.08f), juce::roundToInt (static_cast<float> (area.getHeight()) * 0.12f)));
}

void PresetBrowser::refresh()
{
    const auto active = processor.getActiveSnapshot();

    slotA.setToggleState (active == 0, juce::dontSendNotification);
    slotB.setToggleState (active == 1, juce::dontSendNotification);
}

} // namespace hordak::ui
