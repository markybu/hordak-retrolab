#include "VuMeter.h"

#include <cmath>

namespace hordak::ui
{

namespace
{
constexpr double ballisticsSeconds = 0.065;     // a first-order response: 99 % of a step in about 300 ms, as a VU meter's is
constexpr float swingDegrees = 34.0f;           // the needle's swing to each side of the centre of the scale

// The angle of a reading on the scale, in radians from straight up. The bottom of the scale is at the left and the top at the right.
float angleOf (float vu) noexcept
{
    const auto fraction = (vu - VuMeter::minimumVu) / (VuMeter::maximumVu - VuMeter::minimumVu);
    return juce::degreesToRadians (-swingDegrees + 2.0f * swingDegrees * juce::jlimit (0.0f, 1.0f, fraction));
}

// The direction of a reading from the pivot, as a unit vector: up is zero, and the angle runs clockwise.
juce::Point<float> directionOf (float angle) noexcept
{
    return { std::sin (angle), -std::cos (angle) };
}
} // namespace

float VuMeter::vuFromMeanSquare (float meanSquare) noexcept
{
    // Written so that a NaN fails the test and reads as silence.
    if (! (meanSquare > 1.0e-12f))
        return minimumVu;

    // The power in dB is ten times the log of the power, and an RMS level of -18 dBFS is the zero of the scale.
    const auto powerDb = 10.0f * std::log10 (meanSquare);
    return juce::jlimit (minimumVu, maximumVu, powerDb - zeroVuDbfs);
}

float VuMeter::stepTowards (float needle, float target, double elapsedSeconds) noexcept
{
    const auto share = 1.0 - std::exp (-juce::jmax (0.0, elapsedSeconds) / ballisticsSeconds);
    return static_cast<float> (static_cast<double> (needle) + (static_cast<double> (target) - static_cast<double> (needle)) * share);
}

void VuMeter::update (float targetVu, bool lit, double elapsedSeconds)
{
    const auto next = stepTowards (needleVu, juce::jlimit (minimumVu, maximumVu, targetVu), elapsedSeconds);
    const auto moved = std::abs (next - needleVu) > 0.01f || lit != faceLit;

    needleVu = next;
    faceLit = lit;

    if (moved)
        repaint();
}

void VuMeter::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto height = bounds.getHeight();
    const auto light = faceLit ? 1.0f : 0.7f;

    // The case: a dark frame with a faint edge.
    g.setColour (juce::Colour (0xff14120d));
    g.fillRoundedRectangle (bounds, height * 0.12f);

    // The face: warm cream, a little darker towards the foot.
    const auto face = bounds.reduced (height * 0.06f);
    const auto faceHeight = face.getHeight();

    juce::ColourGradient faceGradient (juce::Colour (0xfff0e6c8).withMultipliedBrightness (light), face.getX(), face.getY(),
                                       juce::Colour (0xffd3c398).withMultipliedBrightness (light), face.getX(), face.getBottom(), false);
    g.setGradientFill (faceGradient);
    g.fillRoundedRectangle (face, height * 0.08f);

    // The scale is an arc whose centre is the pivot, below the face.
    const auto radius = faceHeight * 1.25f;
    const auto pivot = juce::Point<float> (face.getCentreX(), face.getY() + faceHeight * 0.45f + radius);
    const auto ink = juce::Colour (0xff2b241c).withMultipliedBrightness (light);
    const auto stroke = juce::jmax (1.0f, faceHeight * 0.02f);

    juce::Path scale;
    scale.addCentredArc (pivot.x, pivot.y, radius, radius, 0.0f, angleOf (minimumVu), angleOf (maximumVu), true);
    g.setColour (ink);
    g.strokePath (scale, juce::PathStrokeType (stroke));

    // The red zone, from 0 VU to the top of the scale.
    juce::Path redZone;
    redZone.addCentredArc (pivot.x, pivot.y, radius - faceHeight * 0.02f, radius - faceHeight * 0.02f, 0.0f,
                           angleOf (0.0f), angleOf (maximumVu), true);
    g.setColour (juce::Colour (0xffb8402a).withMultipliedBrightness (light));
    g.strokePath (redZone, juce::PathStrokeType (faceHeight * 0.08f));

    // The marks and their figures, inside the arc.
    struct Mark
    {
        float vu;
        const char* label;
    };

    constexpr Mark marks[] {
        { -20.0f, "-20" }, { -10.0f, "-10" }, { -5.0f, "-5" }, { 0.0f, "0" }, { 3.0f, "+3" }, { 6.0f, "+6" }
    };

    const auto figures = juce::Font (juce::FontOptions (faceHeight * 0.14f));
    g.setFont (figures);

    for (const auto& mark : marks)
    {
        const auto direction = directionOf (angleOf (mark.vu));
        g.setColour (mark.vu > 0.0f ? juce::Colour (0xffb8402a).withMultipliedBrightness (light) : ink);
        g.drawLine (juce::Line<float> (pivot + direction * radius, pivot + direction * (radius - faceHeight * 0.12f)), stroke);

        const auto centre = pivot + direction * (radius - faceHeight * 0.26f);
        g.drawText (juce::String (mark.label), juce::Rectangle<float> (faceHeight * 0.4f, faceHeight * 0.2f).withCentre (centre),
                    juce::Justification::centred, false);
    }

    // The name of the scale, at the foot of the face.
    g.setColour (ink);
    g.setFont (juce::Font (juce::FontOptions (faceHeight * 0.22f).withStyle ("Bold")));
    g.drawText ("VU", juce::Rectangle<float> (faceHeight * 1.0f, faceHeight * 0.22f)
                          .withCentre (juce::Point<float> (face.getCentreX(), face.getBottom() - faceHeight * 0.14f)),
                juce::Justification::centred, false);

    // The needle, from the pivot to the scale. It is clipped to the face, so the part below the face does not show.
    g.saveState();
    g.reduceClipRegion (face.toNearestInt());
    g.setColour (ink);
    const auto needleDirection = directionOf (angleOf (needleVu));
    g.drawLine (juce::Line<float> (pivot, pivot + needleDirection * (radius + faceHeight * 0.04f)), stroke * 1.4f);
    g.restoreState();

    // A gloss across the top of the glass.
    juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.18f), face.getX(), face.getY(),
                                juce::Colours::white.withAlpha (0.0f), face.getX(), face.getY() + faceHeight * 0.6f, false);
    g.setGradientFill (gloss);
    g.fillRoundedRectangle (face, height * 0.08f);

    g.setColour (juce::Colour (0xff3a3932));
    g.drawRoundedRectangle (bounds.reduced (0.5f), height * 0.12f, 1.0f);
}

} // namespace hordak::ui
