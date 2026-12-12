#include "GlobalBar.h"

#include "HordakLookAndFeel.h"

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
    const auto bounds = getLocalBounds().toFloat();
    const auto corner = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.08f;

    g.setColour (cardFor (Page::modules));
    g.fillRoundedRectangle (bounds, corner);

    g.setColour (palette::panelEdge);
    g.drawRoundedRectangle (bounds.reduced (0.5f), corner, 1.0f);
}

void GlobalBar::resized()
{
    if (knobs.empty())
        return;

    const auto area = getLocalBounds().reduced (juce::roundToInt (static_cast<float> (getWidth()) * 0.012f),
                                                juce::roundToInt (static_cast<float> (getHeight()) * 0.06f));
    const auto slot = static_cast<float> (area.getWidth()) / static_cast<float> (knobs.size());

    for (size_t i = 0; i < knobs.size(); ++i)
        knobs[i]->setBounds (juce::Rectangle<float> (static_cast<float> (area.getX()) + slot * static_cast<float> (i),
                                                     static_cast<float> (area.getY()), slot, static_cast<float> (area.getHeight())).toNearestInt());
}

void GlobalBar::forEachKnob (const std::function<void (CustomKnob&)>& visit)
{
    for (auto& knob : knobs)
        visit (*knob);
}

} // namespace hordak::ui
