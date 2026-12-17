#pragma once

#include <JuceHeader.h>

namespace hordak::ui
{

//==============================================================================
// A vintage VU meter: a cream face with a scale in VU, a red zone above 0 VU, and a needle that swings on a pivot below the face.
// Zero VU is a level of -18 dBFS (RMS), the reference that plugin meters usually take. The scale runs from -20 to +6 VU.
//
// The needle has the ballistics of a VU meter: it takes about 300 ms to reach 99 % of a step, so a short sound does not show at
// its peak. When the module is off the needle rests at the bottom of the scale, and the face is dimmer.
class VuMeter final : public juce::Component
{
public:
    // Declared, because the non-copyable macro below would otherwise remove the default constructor.
    VuMeter() = default;

    static constexpr float minimumVu = -20.0f;
    static constexpr float maximumVu = 6.0f;
    static constexpr float zeroVuDbfs = -18.0f;

    // The reading, in VU, of a mean square (a power: the square of an RMS level). Silence, and anything that is not a number, read
    // as the bottom of the scale.
    static float vuFromMeanSquare (float meanSquare) noexcept;

    // One step of the needle's motion: the needle moves towards the target by the share that the elapsed time covers.
    static float stepTowards (float needle, float target, double elapsedSeconds) noexcept;

    // Moves the needle towards the target, in VU, and sets whether the face is lit. Called at a steady rate.
    void update (float targetVu, bool lit, double elapsedSeconds);

    float getNeedleVu() const noexcept { return needleVu; }

    void paint (juce::Graphics& g) override;

private:
    float needleVu = minimumVu;
    bool faceLit = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VuMeter)
};

} // namespace hordak::ui
