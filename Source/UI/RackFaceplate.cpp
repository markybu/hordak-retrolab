#include "RackFaceplate.h"

#include <cmath>

namespace hordak::ui::rack
{

namespace
{

constexpr float earShare = 0.033f;   // an ear's width as a share of the faceplate's width

// The screws sit at the mounting holes of a 1U panel: the two holes are centred on the unit, about a third and two thirds down.
constexpr float screwShares[] { 0.357f, 0.643f };

const juce::Colour edgeDark (0xff121209);
const juce::Colour screwLight (0xffd9d4c3);
const juce::Colour screwShadow (0xff4a483f);
const juce::Colour slotDark (0xff1b1b15);

} // namespace

float earWidthFor (float width) noexcept
{
    return width * earShare;
}

juce::Image makeBrushedTexture (int width, int height)
{
    const auto w = juce::jmax (1, width);
    const auto h = juce::jmax (1, height);

    juce::Image texture (juce::Image::ARGB, w, h, true);
    juce::Graphics g (texture);

    // A fixed seed, so the streaks are the same every time the texture is made.
    juce::Random random (7);

    for (int y = 0; y < h; ++y)
    {
        for (int streak = 0; streak < 3; ++streak)
        {
            const auto start = random.nextFloat() * static_cast<float> (w);
            const auto length = static_cast<float> (w) * (0.15f + 0.45f * random.nextFloat());
            const auto alpha = 0.02f + 0.04f * random.nextFloat();
            const auto tone = random.nextBool() ? juce::Colours::white : juce::Colours::black;

            g.setColour (tone.withAlpha (alpha));
            g.fillRect (juce::Rectangle<float> (start, static_cast<float> (y), length, 1.0f));
        }
    }

    return texture;
}

void paintFaceplate (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour metal, const juce::Image& texture, int units)
{
    const auto ear = earWidthFor (bounds.getWidth());

    // The metal: lighter at the top, darker at the foot.
    const juce::ColourGradient sheen (metal.brighter (0.06f), bounds.getX(), bounds.getY(),
                                      metal.darker (0.28f), bounds.getX(), bounds.getBottom(), false);
    g.setGradientFill (sheen);
    g.fillRect (bounds);

    if (texture.isValid())
        g.drawImageWithin (texture, juce::roundToInt (bounds.getX()), juce::roundToInt (bounds.getY()),
                           juce::roundToInt (bounds.getWidth()), juce::roundToInt (bounds.getHeight()),
                           juce::RectanglePlacement::stretchToFit, false);

    // The outline, a light line under the top edge, and a shade above the foot.
    g.setColour (edgeDark.withAlpha (0.9f));
    g.drawRect (bounds, 1.0f);

    g.setColour (juce::Colours::white.withAlpha (0.09f));
    g.drawHorizontalLine (juce::roundToInt (bounds.getY()) + 1, bounds.getX(), bounds.getRight());

    g.setColour (edgeDark.withAlpha (0.35f));
    g.drawHorizontalLine (juce::roundToInt (bounds.getBottom()) - 2, bounds.getX(), bounds.getRight());

    // The seams of the ears: a dark line, and a light one just inside it.
    const auto leftSeam = juce::roundToInt (bounds.getX() + ear);
    const auto rightSeam = juce::roundToInt (bounds.getRight() - ear);

    g.setColour (edgeDark.withAlpha (0.7f));
    g.drawVerticalLine (leftSeam, bounds.getY(), bounds.getBottom());
    g.drawVerticalLine (rightSeam, bounds.getY(), bounds.getBottom());

    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawVerticalLine (leftSeam + 1, bounds.getY(), bounds.getBottom());
    g.drawVerticalLine (rightSeam - 1, bounds.getY(), bounds.getBottom());

    // Two screws in each ear for every unit, at the mounting holes of that unit.
    const auto unitCount = juce::jmax (1, units);
    const auto unitHeight = bounds.getHeight() / static_cast<float> (unitCount);
    const auto diameter = juce::jmin (ear * 0.72f, unitHeight * 0.13f);
    const auto earCentre = ear * 0.5f;
    int screw = 0;

    for (int unit = 0; unit < unitCount; ++unit)
    {
        for (const auto share : screwShares)
        {
            const auto y = bounds.getY() + unitHeight * (static_cast<float> (unit) + share);

            for (const auto x : { bounds.getX() + earCentre, bounds.getRight() - earCentre })
            {
                paintScrew (g, juce::Point<float> (x, y), diameter, 0.6f + 0.9f * static_cast<float> (screw));
                ++screw;
            }
        }
    }
}

void paintScrew (juce::Graphics& g, juce::Point<float> centre, float diameter, float slotAngle)
{
    const auto radius = diameter * 0.5f;
    const juce::Rectangle<float> head (centre.x - radius, centre.y - radius, diameter, diameter);

    // The dome: lit at the top left, dark at the bottom right.
    const juce::ColourGradient dome (screwLight, centre.x - radius * 0.4f, centre.y - radius * 0.5f,
                                     screwShadow, centre.x + radius, centre.y + radius, true);
    g.setGradientFill (dome);
    g.fillEllipse (head);

    g.setColour (edgeDark.withAlpha (0.8f));
    g.drawEllipse (head, 0.6f);

    // The slot runs across the head at its angle.
    const juce::Point<float> direction (std::cos (slotAngle), std::sin (slotAngle));
    const juce::Line<float> slot (centre - direction * (radius * 0.7f), centre + direction * (radius * 0.7f));

    g.setColour (slotDark);
    g.drawLine (slot, juce::jmax (0.8f, diameter * 0.16f));
}

//==============================================================================
BlankPanel::BlankPanel (juce::Colour metalToUse)
    : metal (metalToUse)
{
}

void BlankPanel::paint (juce::Graphics& g)
{
    paintFaceplate (g, getLocalBounds().toFloat(), metal, texture);
}

void BlankPanel::resized()
{
    texture = makeBrushedTexture (getWidth(), getHeight());
}

} // namespace hordak::ui::rack
