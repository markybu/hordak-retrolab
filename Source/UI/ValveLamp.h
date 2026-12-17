#pragma once

#include <JuceHeader.h>

namespace hordak::ui
{

//==============================================================================
// A valve (vacuum tube) as a lamp. Its glass glows amber while the module it belongs to is on, with the filament bright across
// the middle, and it is dark and smoky while the module is off. The glow comes up as a tube warms and goes down as it cools, so the
// change is not a switch.
class ValveLamp final : public juce::Component
{
public:
    // Declared, because the non-copyable macro below would otherwise remove the default constructor.
    ValveLamp() = default;

    // The glow, from 0 (dark) to 1 (full), moved towards lit or dark by the share that the elapsed time covers.
    static float stepGlow (float glow, bool lit, double elapsedSeconds) noexcept;

    // Moves the glow towards the state. Called at a steady rate, with the time since the last call.
    void update (bool lit, double elapsedSeconds);

    float getGlow() const noexcept { return glow; }

    void paint (juce::Graphics& g) override;

private:
    float glow = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ValveLamp)
};

} // namespace hordak::ui
