#pragma once

#include "ModuleBase.h"

namespace hordak::dsp
{

//==============================================================================
// Plain values for the tape preamp. Percentages are fractions (0 to 1), as in the other modules.
struct PreampSettings
{
    bool enabled = false;
    float driveDb = 6.0f;       // 0 to 24 dB, into the curve
    bool boost = false;         // Boost: adds 6 dB of drive
    float tone = 0.5f;          // 0.5 is flat; below darkens, above brightens
    float saturation = 0.5f;    // 0 is the clean input, 1 is fully shaped
    float noise = 0.0f;         // preamp hiss, added before the curve
    float outputDb = 0.0f;      // -24 to 24 dB, last in the module
};

//==============================================================================
// The tape preamp, a ModuleBase. Its curve is its own, not the distortion module's: a soft tanh with a small
// asymmetry, a DC blocker, and Tone as in the saturation module. The curve is divided by the square root of the
// drive, like the saturation curves, so more drive adds colour more than level. It runs at the base rate without
// oversampling, so at high drive a little aliasing remains. Heavy distortion belongs to the Saturation module.
class TapePreamp final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const PreampSettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    struct ChannelState
    {
        OnePoleLowpass toneDarkLowpass;     // dark side of Tone
        OnePoleLowpass toneTiltLowpass;     // reference for the bright side of Tone
        OnePoleHighpass dcBlocker;          // removes the DC that the asymmetry leaves behind
        Rng rng;                            // preamp hiss
    };

    void resetState() noexcept;
    void updateDerived() noexcept;
    float applyTone (ChannelState& state, float x) noexcept;

    PreampSettings settings;
    ChannelState channels[2];
    float drive = 1.0f;                     // linear drive, Boost included
    float stageGain = 1.0f;                 // 1 / sqrt(drive)
    float asymmetryOffset = 0.0f;           // tanh(drive * asymmetry), removed so that silence stays silent
    float noiseAmplitude = 0.0f;
    float outputGain = 1.0f;
    float brightAmount = 0.0f;
    int toneMode = 0;                       // 0 flat, 1 dark, 2 bright
};

} // namespace hordak::dsp
