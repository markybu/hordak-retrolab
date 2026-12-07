#pragma once

#include "ModuleBase.h"
#include "ModulationEngine.h"

namespace hordak::dsp
{

//==============================================================================
// Plain values for the tape mechanics. Percentages are fractions (0 to 1).
struct MechanicsSettings
{
    bool enabled = false;
    float amount = 0.3f;        // overall level of the mechanical noises
    float motor = 0.5f;         // motor rumble, in the low frequencies
    float intensity = 0.5f;     // how often the clicks and ticks happen
    float randomness = 0.5f;    // spread of the click levels and depth of the reel wobble
};

//==============================================================================
// Tape mechanics, a ModuleBase. It adds procedural mechanical sounds to the signal: the rumble of the motor
// (white noise low passed to about 80 Hz, with a slow wobble in level for the reels), and clicks and ticks at
// random moments. Each channel has its own random sources, so the two sides are not identical.
class TapeMechanics final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const MechanicsSettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    struct ChannelState
    {
        Rng rng;
        OnePoleLowpass rumbleLowpass;       // the motor rumble: white noise, low passed
        OnePoleLowpass clickLowpass;        // softens the clicks
        SmoothRandom reelWobble;            // slow change in the level of the rumble
        float clickValue = 0.0f;            // the click, decaying from its start value
    };

    void resetState() noexcept;
    void updateDerived() noexcept;

    MechanicsSettings settings;
    ChannelState channels[2];
    float motorGain = 0.0f;
    float clickLevel = 0.0f;
    float wobbleDepth = 0.0f;
    double clickProbability = 0.0;          // per sample
};

} // namespace hordak::dsp
