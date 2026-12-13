#include "FactoryPresetBrowser.h"

#include "Presets/FactoryPresets.h"

namespace hordak::ui
{

FactoryPresetBrowser::FactoryPresetBrowser (juce::AudioProcessorValueTreeState& parameters)
    : apvts (parameters)
{
    previousButton.setButtonText ("<");
    nextButton.setButtonText (">");

    presetList.setTextWhenNothingSelected ("Presets");

    // The list has a section heading wherever the group changes. Item IDs start at 1, so that 0 means nothing.
    const auto& catalogue = hordak::presets::factoryPresets();
    juce::String currentGroup;

    for (int i = 0; i < static_cast<int> (catalogue.size()); ++i)
    {
        const auto& preset = catalogue[static_cast<size_t> (i)];

        if (juce::String (preset.group) != currentGroup)
        {
            currentGroup = preset.group;
            presetList.addSectionHeading (currentGroup);
        }

        presetList.addItem (preset.name, i + 1);
    }

    presetList.onChange = [this]
    {
        select (presetList.getSelectedId() - 1);
    };

    previousButton.onClick = [this] { step (-1); };
    nextButton.onClick = [this] { step (1); };

    addAndMakeVisible (previousButton);
    addAndMakeVisible (presetList);
    addAndMakeVisible (nextButton);
}

FactoryPresetBrowser::~FactoryPresetBrowser() = default;

void FactoryPresetBrowser::resized()
{
    auto area = getLocalBounds();

    // The arrows are square, as tall as the strip allows.
    const auto arrowWidth = juce::jmin (area.getHeight(), area.getWidth() / 4);

    previousButton.setBounds (area.removeFromLeft (arrowWidth).reduced (1));
    nextButton.setBounds (area.removeFromRight (arrowWidth).reduced (1));
    presetList.setBounds (area.reduced (2, 0));
}

void FactoryPresetBrowser::select (int index)
{
    const auto& catalogue = hordak::presets::factoryPresets();

    if (! juce::isPositiveAndBelow (index, static_cast<int> (catalogue.size())))
        return;

    selected = index;
    hordak::presets::applyPreset (apvts, catalogue[static_cast<size_t> (index)]);
    presetList.setSelectedId (index + 1, juce::dontSendNotification);
}

void FactoryPresetBrowser::step (int direction)
{
    const auto count = static_cast<int> (hordak::presets::factoryPresets().size());

    if (count == 0)
        return;

    // With nothing chosen yet, forward starts at the first preset and back at the last.
    const auto target = selected < 0 ? (direction > 0 ? 0 : count - 1)
                                     : (selected + direction + count) % count;

    select (target);
}

} // namespace hordak::ui
