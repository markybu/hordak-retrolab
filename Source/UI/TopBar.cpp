#include "TopBar.h"

#include "HordakLookAndFeel.h"
#include "Parameters/ParameterIDs.h"

namespace hordak::ui
{

TopBar::TopBar (HordakRetroLabProcessor& processor)
    : bypass ("BYPASS"),
      presets (processor)
{
    title.setText ("HORDAK RETROLAB", juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centred);
    title.setColour (juce::Label::textColourId, palette::cream);

    bypass.setClickingTogglesState (true);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, hordak::params::id::bypass, bypass);

    addAndMakeVisible (title);
    addAndMakeVisible (bypass);
    addAndMakeVisible (presets);
}

void TopBar::paint (juce::Graphics& g)
{
    if (logoArea.isEmpty())
        return;

    const auto bounds = logoArea.toFloat();

    g.setColour (palette::copper.withAlpha (0.25f));
    g.fillEllipse (bounds);

    g.setColour (palette::copper);
    g.drawEllipse (bounds.reduced (1.0f), 1.5f);

    g.setColour (palette::cream);
    g.setFont (juce::Font (juce::FontOptions (bounds.getHeight() * 0.42f).withStyle ("Bold")));
    g.drawText ("H", bounds, juce::Justification::centred, false);
}

void TopBar::resized()
{
    auto area = getLocalBounds();
    const auto height = static_cast<float> (area.getHeight());
    const auto width = static_cast<float> (area.getWidth());

    area.reduce (juce::roundToInt (width * 0.012f), juce::roundToInt (height * 0.1f));

    // The buttons are inset from the strip that remains after the reduce, as they were in the single-window layout.
    const auto innerHeight = static_cast<float> (area.getHeight());

    logoArea = area.removeFromLeft (area.getHeight());

    bypass.setBounds (area.removeFromRight (juce::roundToInt (width * 0.085f))
                          .reduced (0, juce::roundToInt (innerHeight * 0.1f)));
    presets.setBounds (area.removeFromRight (juce::roundToInt (width * 0.08f))
                           .reduced (juce::roundToInt (width * 0.004f), juce::roundToInt (innerHeight * 0.1f)));
    title.setBounds (area);
    title.setFont (juce::Font (juce::FontOptions (juce::jmax (14.0f, height * 0.316f)).withStyle ("Bold")));
}

void TopBar::refresh()
{
    presets.refresh();
}

} // namespace hordak::ui
