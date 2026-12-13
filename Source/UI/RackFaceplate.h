#pragma once

#include <JuceHeader.h>

namespace hordak::ui::rack
{

//==============================================================================
// The faceplate of a 19-inch rack unit, drawn for the module cards and the bottom bar. The metal is brushed, and each side
// has an ear: a seam, and two mounting screws, one near the top and one near the foot. The ears stand outside the content,
// so no control sits on a screw. This is the look only. The layout is the caller's, and earWidthFor gives the space the
// ears take.

// The width of one ear. On a 19-inch rack each ear is 0.625 inch out of 19 inches, so about 3.3 % of the width.
float earWidthFor (float width) noexcept;

// The brushed texture of a faceplate of this size. It is made once per size, because a faceplate is painted often.
juce::Image makeBrushedTexture (int width, int height);

// Paints a faceplate in the metal colour given, with the texture (made for the same size), the seams and the screws.
void paintFaceplate (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour metal, const juce::Image& texture);

// One mounting screw: a domed head with a slot across it, at the angle given in radians.
void paintScrew (juce::Graphics& g, juce::Point<float> centre, float diameter, float slotAngle);

} // namespace hordak::ui::rack
