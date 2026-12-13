#include "GlobalBar.h"

#include "HordakLookAndFeel.h"
#include "RackFaceplate.h"

namespace hordak::ui
{

GlobalBar::GlobalBar (juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi)
{
    for (const auto& spec : globalControls())
    {
        knobs.push_back (std::make_unique<CustomKnob> (apvts, spec, Page::modules, midi));
        addAndMakeVisible (*knobs.back());
    }
}

GlobalBar::~GlobalBar() = default;

void GlobalBar::paint (juce::Graphics& g)
{
    rack::paintFaceplate (g, getLocalBounds().toFloat(), cardFor (Page::modules), faceplateTexture);
}

void GlobalBar::resized()
{
    faceplateTexture = rack::makeBrushedTexture (getWidth(), getHeight());

    if (knobs.empty())
        return;

    // The row sits inside the ears at each side, with the same margin as before.
    const auto ear = juce::roundToInt (rack::earWidthFor (static_cast<float> (getWidth())));
    const auto area = getLocalBounds().reduced (ear + juce::roundToInt (static_cast<float> (getWidth()) * 0.012f),
                                                juce::roundToInt (static_cast<float> (getHeight()) * 0.06f));
    const auto slot = static_cast<float> (area.getWidth()) / static_cast<float> (knobs.size());

    // Each knob's edges are rounded from their exact positions, so that neighbouring knobs meet with no gap and no overlap.
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const auto left = juce::roundToInt (static_cast<float> (area.getX()) + slot * static_cast<float> (i));
        const auto right = juce::roundToInt (static_cast<float> (area.getX()) + slot * static_cast<float> (i + 1));
        knobs[i]->setBounds (left, area.getY(), right - left, area.getHeight());
    }
}

void GlobalBar::forEachKnob (const std::function<void (CustomKnob&)>& visit)
{
    for (auto& knob : knobs)
        visit (*knob);
}

} // namespace hordak::ui
