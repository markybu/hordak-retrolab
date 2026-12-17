#include "ValveLamp.h"

#include <cmath>

namespace hordak::ui
{

namespace
{
constexpr double warmUpSeconds = 0.2;      // the glow comes up to nearly full in about a second
constexpr double coolDownSeconds = 0.12;   // and goes down to nearly dark in about half a second

// The colours of the tube. Cold, the glass is smoky and the metal dull; warm, the heater and the plate glow.
const juce::Colour caseColour (0xff14120d);      // the dark case, the same as the VU meter's
const juce::Colour caseEdge (0xff3a3932);
const juce::Colour coldGlass (0xff3d3a34);
const juce::Colour coldPlate (0xff625e54);
const juce::Colour hotPlate (0xffb9532b);        // the plate, warm: a dull red-orange
const juce::Colour coldHeater (0xff5b5447);
const juce::Colour hotHeater (0xffffd27a);       // the heater, bright
const juce::Colour hotCore (0xfffff1c4);         // the middle of the glow, where the heater is
const juce::Colour hotEdge (0xffb84a12);         // the glow at the walls of the glass
const juce::Colour getterSilver (0xffc4c0b2);    // the flash of silver near the top of the glass
const juce::Colour baseColour (0xff1f1c17);
const juce::Colour baseRing (0xff8c8775);
const juce::Colour pinColour (0xffb9b19a);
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
    const auto area = getLocalBounds().toFloat().reduced (0.5f);
    const auto width = area.getWidth();
    const auto height = area.getHeight();

    // The case, as the VU meter's: a dark frame with a faint edge, so that the two read as one panel.
    const auto corner = height * 0.12f;
    g.setColour (caseColour);
    g.fillRoundedRectangle (area, corner);

    // The tube: a glass envelope with a rounded top, and at its foot a base with three pins.
    const auto tube = area.reduced (width * 0.16f, height * 0.08f);
    const auto baseHeight = tube.getHeight() * 0.2f;
    const juce::Rectangle<float> glassArea (tube.getX(), tube.getY(), tube.getWidth(), tube.getHeight() - baseHeight);
    const auto glassWidth = glassArea.getWidth();
    const auto glassHeight = glassArea.getHeight();
    const auto heaterY = glassArea.getBottom() - glassHeight * 0.14f;

    juce::Path glass;
    glass.addRoundedRectangle (glassArea.getX(), glassArea.getY(), glassWidth, glassHeight,
                               glassWidth * 0.5f, glassWidth * 0.5f, true, true, false, false);

    // Smoky glass: the look of a cold tube.
    g.setColour (coldGlass);
    g.fillPath (glass);

    // The light of the heater spreads through the glass from its foot.
    if (glow > 0.001f)
    {
        juce::ColourGradient light (hotCore.withAlpha (glow), glassArea.getCentreX(), heaterY,
                                    hotEdge.withAlpha (glow * 0.35f), glassArea.getX(), glassArea.getY(), true);
        g.setGradientFill (light);
        g.fillPath (glass);
    }

    // The anode plate, with three lines of its grid. Cold, it is dull metal; warm, it takes a dull red-orange.
    const auto plate = juce::Rectangle<float> (glassWidth * 0.46f, glassHeight * 0.5f)
                           .withCentre (juce::Point<float> (glassArea.getCentreX(), glassArea.getY() + glassHeight * 0.42f));
    g.setColour (coldPlate.interpolatedWith (hotPlate, glow));
    g.fillRoundedRectangle (plate, glassWidth * 0.06f);

    g.setColour (juce::Colours::black.withAlpha (0.35f));

    for (const float fraction : { 0.3f, 0.5f, 0.7f })
    {
        const auto gridX = plate.getX() + plate.getWidth() * fraction;
        g.drawLine (gridX, plate.getY(), gridX, plate.getBottom(), 1.0f);
    }

    // The heater: a filament zig-zagging across the foot of the glass. Cold, it is dark; warm, it is bright, with a soft halo.
    juce::Path filament;
    const auto left = glassArea.getX() + glassWidth * 0.2f;
    const auto right = glassArea.getRight() - glassWidth * 0.2f;
    const auto swing = glassHeight * 0.025f;
    constexpr int zigs = 6;

    filament.startNewSubPath (left, heaterY);

    for (int zig = 1; zig <= zigs; ++zig)
    {
        const auto zigX = left + (right - left) * static_cast<float> (zig) / static_cast<float> (zigs);
        filament.lineTo (zigX, heaterY + ((zig % 2) != 0 ? -swing : swing));
    }

    if (glow > 0.001f)
    {
        g.setColour (hotHeater.withAlpha (glow * 0.35f));
        g.strokePath (filament, juce::PathStrokeType (glassWidth * 0.22f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    g.setColour (coldHeater.interpolatedWith (hotHeater, glow));
    g.strokePath (filament, juce::PathStrokeType (juce::jmax (1.0f, glassWidth * 0.06f),
                                                  juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // The getter: the flash of silver that a valve has near the top of its glass.
    g.setColour (getterSilver.withAlpha (0.6f));
    g.fillEllipse (juce::Rectangle<float> (glassWidth * 0.5f, glassHeight * 0.1f)
                       .withCentre (juce::Point<float> (glassArea.getCentreX(), glassArea.getY() + glassHeight * 0.14f)));

    // A highlight down the left of the glass.
    g.setColour (juce::Colours::white.withAlpha (0.13f));
    g.fillRect (juce::Rectangle<float> (glassArea.getX() + glassWidth * 0.14f, glassArea.getY() + glassHeight * 0.2f,
                                        glassWidth * 0.1f, glassHeight * 0.55f));

    g.setColour (juce::Colour (0xff0d0b08).withAlpha (0.85f));
    g.strokePath (glass, juce::PathStrokeType (1.0f));

    // The base, with a metal ring at its top and three pins under it.
    const juce::Rectangle<float> base (tube.getX(), glassArea.getBottom() - 1.0f, tube.getWidth(), baseHeight + 1.0f);
    g.setColour (baseColour);
    g.fillRoundedRectangle (base, 1.5f);
    g.setColour (baseRing);
    g.drawLine (base.getX(), base.getY() + 0.5f, base.getRight(), base.getY() + 0.5f, 1.0f);

    g.setColour (pinColour);
    const auto pinWidth = glassWidth * 0.08f;

    for (const float fraction : { 0.3f, 0.5f, 0.7f })
        g.fillRoundedRectangle (juce::Rectangle<float> (base.getX() + base.getWidth() * fraction - pinWidth * 0.5f,
                                                        base.getBottom() - 1.0f, pinWidth, height * 0.04f), 0.8f);

    // The outline of the case.
    g.setColour (caseEdge);
    g.drawRoundedRectangle (area, corner, 1.0f);
}

} // namespace hordak::ui
