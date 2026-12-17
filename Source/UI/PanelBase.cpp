#include "PanelBase.h"

#include "HordakLookAndFeel.h"
#include "RackLayout.h"

namespace hordak::ui
{

PanelBase::PanelBase (Page pageToShow, juce::String title, juce::AudioProcessorValueTreeState& apvts, MidiLearnTarget& midi,
                      std::unique_ptr<juce::Component> remainderToShow)
    : page (pageToShow),
      pageTitle (std::move (title)),
      remainder (std::move (remainderToShow))
{
    const auto& panels = panelsOf (pageToShow);
    jassert (static_cast<int> (panels.size()) <= rack::unitsPerPage);

    for (const auto& spec : panels)
    {
        cards.push_back (std::make_unique<ModuleCard> (apvts, spec, pageToShow, midi));
        addAndMakeVisible (*cards.back());
    }

    if (remainder != nullptr)
    {
        addAndMakeVisible (*remainder);
    }
    else
    {
        // The units that no module takes are blank panels, as a rack has where nothing is mounted.
        for (auto unit = cards.size(); unit < static_cast<size_t> (rack::unitsPerPage); ++unit)
        {
            blanks.push_back (std::make_unique<rack::BlankPanel> (cardFor (pageToShow)));
            addAndMakeVisible (*blanks.back());
        }
    }
}

PanelBase::~PanelBase() = default;

void PanelBase::paint (juce::Graphics& g)
{
    // The page fills its tab, so the colour that a tab takes when it is selected never shows behind the units.
    g.fillAll (pageBackgroundFor (page));
}

void PanelBase::resized()
{
    const auto area = getLocalBounds();
    const auto width = area.getWidth();
    const auto margin = rack::pageMarginFor (width);

    // The units share the page's height. Each is as tall as the rack's proportion allows, and shorter only if the page is too
    // short for that. The stack is centred when the page has room to spare.
    const auto space = static_cast<float> (area.getHeight() - 2 * margin) / static_cast<float> (rack::unitsPerPage);
    const auto unit = juce::jmax (0.0f, juce::jmin (static_cast<float> (rack::unitHeightFor (width)), space));
    const auto stackHeight = unit * static_cast<float> (rack::unitsPerPage);
    const auto stackTop = static_cast<float> (area.getY()) + (static_cast<float> (area.getHeight()) - stackHeight) * 0.5f;

    for (int slot = 0; slot < rack::unitsPerPage; ++slot)
    {
        // The edges are rounded from their exact positions, so neighbouring units meet with no gap between them.
        const auto top = juce::roundToInt (stackTop + unit * static_cast<float> (slot));
        const auto bottom = juce::roundToInt (stackTop + unit * static_cast<float> (slot + 1));
        const auto bounds = juce::Rectangle<int> (area.getX(), top, width, bottom - top);

        if (slot < static_cast<int> (cards.size()))
            cards[static_cast<size_t> (slot)]->setBounds (bounds);
        else if (remainder == nullptr)
            blanks[static_cast<size_t> (slot - static_cast<int> (cards.size()))]->setBounds (bounds);
    }

    if (remainder != nullptr)
    {
        // The component spans the units that no module takes, from the first of them to the foot of the last.
        const auto top = juce::roundToInt (stackTop + unit * static_cast<float> (cards.size()));
        const auto bottom = juce::roundToInt (stackTop + unit * static_cast<float> (rack::unitsPerPage));
        remainder->setBounds (area.getX(), top, width, bottom - top);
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

void PanelBase::refreshMeters (const std::function<float (hordak::dsp::MeteredStage)>& meanSquareOf, double elapsedSeconds)
{
    for (auto& card : cards)
        card->refreshMeter (meanSquareOf, elapsedSeconds);
}

} // namespace hordak::ui
