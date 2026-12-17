#include "ValveLamp.h"

#include <cmath>

namespace hordak::ui
{

namespace
{
constexpr double warmUpSeconds = 0.2;      // the glow comes up to nearly full in about a second
constexpr double coolDownSeconds = 0.12;   // and goes down to nearly dark in about half a second
}

float ValveLamp::stepGlow (float current, bool lit, double elapsedSeconds) noexcept
{
    const auto time = lit ? warmUpSeconds : coolDownSeconds;
    const auto target = lit ? 1.0 : 0.0;
    const auto share = 1.0 - std::exp (-juce::jmax (0.0, elapsedSeconds) / time);
    return static_cast<float> (static_cast<double> (current) + (target - static_cast<double> (current)) * share);
}

void ValveLamp::update (bool lit, double elapsedSeconds)
{
    const auto next = stepGlow (glow, lit, elapsedSeconds);
    const auto moved = std::abs (next - glow) > 0.002f;

    glow = next;

    if (moved)
        repaint();
}

void ValveLamp::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    const auto width = bounds.getWidth();

    // The base carries the pins; the glass above it is a tube with a rounded top.
    const auto baseHeight = bounds.getHeight() * 0.22f;
    const juce::Rectangle<float> glassArea (bounds.getX(), bounds.getY(), width, bounds.getHeight() - baseHeight);
    const juce::Rectangle<float> base (bounds.getX(), glassArea.getBottom(), width, baseHeight);

    juce::Path glass;
    glass.addRoundedRectangle (glassArea.getX(), glassArea.getY(), glassArea.getWidth(), glassArea.getHeight(),
                               width * 0.5f, width * 0.5f, true, true, false, false);

    // Dark, smoky glass while the module is off.
    g.setColour (juce::Colour (0xff302d27));
    g.fillPath (glass);

    if (glow > 0.001f)
    {
        // Amber from the filament outwards, scaled by the glow.
        juce::ColourGradient amber (juce::Colour (0xfffff0b8).withAlpha (glow), glassArea.getCentreX(), glassArea.getCentreY(),
                                    juce::Colour (0xffb84a12).withAlpha (glow * 0.9f), glassArea.getX(), glassArea.getBottom(), true);
        g.setGradientFill (amber);
        g.fillPath (glass);

        // The filament: a short bright line across the middle of the glass.
        g.setColour (juce::Colour (0xffffffe0).withAlpha (glow));
        g.drawLine (glassArea.getX() + width * 0.26f, glassArea.getCentreY(), glassArea.getRight() - width * 0.26f, glassArea.getCentreY(),
                    juce::jmax (1.0f, width * 0.1f));
    }

    // A highlight down the left of the glass, which shows whether it is lit or not.
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.fillRect (juce::Rectangle<float> (glassArea.getX() + width * 0.16f, glassArea.getY() + glassArea.getHeight() * 0.14f,
                                        width * 0.12f, glassArea.getHeight() * 0.6f));

    // The base, with three pins.
    g.setColour (juce::Colour (0xff1f1c17));
    g.fillRoundedRectangle (base, 1.5f);

    g.setColour (juce::Colour (0xffb9b19a).withAlpha (0.8f));

    for (const float fraction : { 0.28f, 0.5f, 0.72f })
        g.fillEllipse (juce::Rectangle<float> (width * 0.12f, width * 0.12f)
                           .withCentre (juce::Point<float> (base.getX() + width * fraction, base.getCentreY())));

    g.setColour (juce::Colour (0xff0d0b08));
    g.strokePath (glass, juce::PathStrokeType (1.0f));
}

} // namespace hordak::ui
