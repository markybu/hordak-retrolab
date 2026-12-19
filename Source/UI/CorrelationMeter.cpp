#include "CorrelationMeter.h"

#include "HordakLookAndFeel.h"

#include <cmath>

namespace hordak::ui
{

CorrelationMeter::CorrelationMeter()
{
    setTooltip ("Stereo correlation of the output, from -1 to +1. +1: the channels are the same. 0: they are unrelated. "
                "-1: they cancel, so the sound fades in mono.");
}

void CorrelationMeter::setValue (float newValue)
{
    const auto clamped = juce::jlimit (-1.0f, 1.0f, newValue);

    if (std::abs (clamped - value) > 0.001f)
    {
        value = clamped;
        repaint();
    }
}

void CorrelationMeter::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    const auto rowHeight = juce::jmax (8.0f, area.getHeight() * 0.24f);
    const auto captionArea = area.removeFromBottom (rowHeight * 1.2f);
    const auto scaleArea = area.removeFromBottom (rowHeight);
    const auto bar = area.reduced (area.getWidth() * 0.08f, area.getHeight() * 0.12f);
    const auto centre = bar.getCentreX();
    const auto half = bar.getWidth() * 0.5f;

    g.setColour (palette::fieldBackground);
    g.fillRoundedRectangle (bar, 3.0f);

    // The bar grows from the centre: to the right for agreement, to the left for cancellation.
    if (value > 0.0f)
    {
        g.setColour (palette::meterBar);
        g.fillRect (juce::Rectangle<float> (centre, bar.getY(), value * half, bar.getHeight()));
    }
    else if (value < 0.0f)
    {
        g.setColour (palette::meterHot);
        g.fillRect (juce::Rectangle<float> (centre + value * half, bar.getY(), -value * half, bar.getHeight()));
    }

    g.setColour (palette::muted);
    g.fillRect (juce::Rectangle<float> (centre - 0.5f, bar.getY(), 1.0f, bar.getHeight()));

    // The marks -1, 0 and +1 under the bar: at its left end, its centre and its right end.
    const auto third = bar.getWidth() / 3.0f;
    const auto markHeight = juce::jlimit (8.0f, 11.0f, scaleArea.getHeight() * 0.8f);
    g.setFont (juce::Font (juce::FontOptions (markHeight)));
    g.drawText ("-1", juce::Rectangle<float> (bar.getX(), scaleArea.getY(), third, scaleArea.getHeight()),
                juce::Justification::centredLeft, false);
    g.drawText ("0", juce::Rectangle<float> (bar.getX() + third, scaleArea.getY(), third, scaleArea.getHeight()),
                juce::Justification::centred, false);
    g.drawText ("+1", juce::Rectangle<float> (bar.getX() + 2.0f * third, scaleArea.getY(), third, scaleArea.getHeight()),
                juce::Justification::centredRight, false);

    g.setColour (palette::cream);
    g.setFont (juce::Font (juce::FontOptions (rowHeight).withStyle ("Bold")));
    g.drawText ("CORR", captionArea, juce::Justification::centred, false);
}

} // namespace hordak::ui
