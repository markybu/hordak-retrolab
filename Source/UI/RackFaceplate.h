#pragma once

#include <JuceHeader.h>

namespace hordak::ui::rack
{

//==============================================================================
// The faceplate of a 19-inch rack unit, drawn for the module units, the global unit and the blank panels. The metal is brushed,
// and each side has an ear: a seam, and two mounting screws. The ears stand outside the content, so no control sits on a screw.
// This is the look only. The sizes are the caller's (RackLayout.h).

// The width of one ear. On a 19-inch rack each ear is 0.625 inch out of 19 inches, so about 3.3 % of the width.
float earWidthFor (float width) noexcept;

// The brushed texture of a faceplate of this size. It is made once per size, because a faceplate is painted often.
juce::Image makeBrushedTexture (int width, int height);

// Paints a faceplate in the metal colour given, with the texture (made for the same size), the seams and the screws. A faceplate
// of several units, such as the VINYL machine, has two screws in each ear for every unit, at that unit's mounting holes.
void paintFaceplate (juce::Graphics& g, juce::Rectangle<float> bounds, juce::Colour metal, const juce::Image& texture, int units = 1);

// One mounting screw: a domed head with a slot across it, at the angle given in radians.
void paintScrew (juce::Graphics& g, juce::Point<float> centre, float diameter, float slotAngle);

//==============================================================================
// A unit with no module in it: a plain faceplate, as a rack has where nothing is mounted.
class BlankPanel final : public juce::Component
{
public:
    explicit BlankPanel (juce::Colour metal);

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    juce::Colour metal;
    juce::Image texture;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BlankPanel)
};

} // namespace hordak::ui::rack
