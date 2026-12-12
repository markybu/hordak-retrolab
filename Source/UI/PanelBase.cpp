#include "PanelBase.h"

#include "HordakLookAndFeel.h"

namespace hordak::ui
{

PanelBase::PanelBase (Page pageToShow, juce::String title, juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi)
    : page (pageToShow),
      pageTitle (std::move (title)),
      columns (columnsOf (pageToShow))
{
    for (const auto& spec : panelsOf (pageToShow))
    {
        cards.push_back (std::make_unique<ModuleCard> (apvts, spec, pageToShow, midi));
        addAndMakeVisible (*cards.back());
    }
}

PanelBase::~PanelBase() = default;

void PanelBase::paint (juce::Graphics& g)
{
    // The page fills its tab, so the colour that a tab takes when it is selected never shows behind the cards.
    g.fillAll (pageBackgroundFor (page));
}

void PanelBase::resized()
{
    layoutContent (getLocalBounds());
}

void PanelBase::layoutContent (juce::Rectangle<int> area)
{
    if (cards.empty() || columns <= 0)
        return;

    const auto padded = area.reduced (juce::roundToInt (static_cast<float> (area.getWidth()) * 0.009f),
                                      juce::roundToInt (static_cast<float> (area.getHeight()) * 0.012f));
    const auto gap = juce::roundToInt (static_cast<float> (area.getWidth()) * 0.0093f);

    const auto count = static_cast<int> (cards.size());
    const auto rowCount = (count + columns - 1) / columns;
    const auto cellWidth = (padded.getWidth() - gap * (columns - 1)) / columns;
    const auto cellHeight = (padded.getHeight() - gap * (rowCount - 1)) / rowCount;

    for (int i = 0; i < count; ++i)
    {
        const auto column = i % columns;
        const auto row = i / columns;

        cards[static_cast<size_t> (i)]->setBounds (padded.getX() + column * (cellWidth + gap),
                                                   padded.getY() + row * (cellHeight + gap),
                                                   cellWidth, cellHeight);
    }
}

void PanelBase::setBypassed (bool shouldDim)
{
    setAlpha (shouldDim ? 0.45f : 1.0f);
}

void PanelBase::forEachKnob (const std::function<void (CustomKnob&)>& visit)
{
    for (auto& card : cards)
        card->forEachKnob (visit);
}

} // namespace hordak::ui
