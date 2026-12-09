#pragma once

#include "ModuleBase.h"

namespace hordak::dsp
{

//==============================================================================
// Plain values for the tape filter. Frequencies are in hertz, and Resonance and Tilt are fractions.
struct TapeFilterSettings
{
    bool enabled = false;
    float lowPassHz = 20000.0f;     // the top is cut at 12 dB per octave above this. At 20 kHz the low pass is off.
    float highPassHz = 20.0f;       // the bottom is cut at 12 dB per octave below this. At 20 Hz the high pass is off.
    float resonance = 0.0f;         // 0 to 1: the Q of both filters, from 0.71 (flat) to 4 (a peak at the cutoff)
    float tilt = 0.0f;              // -1 to 1: up to 6 dB, darker at -1 and brighter at +1, pivoting at 1 kHz
};

//==============================================================================
// Tape filter, a ModuleBase: a high pass and a low pass, both 12 dB per octave, with Resonance on both, and a tilt
// made of a low shelf and a high shelf at 1 kHz. The tilt runs first, so the two cutoffs hold exactly at the end.
// The module adds no latency. A filter that is at its limit, and a tilt at zero, are not run at all.
class TapeFilter final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const TapeFilterSettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    struct ChannelState
    {
        Biquad lowShelf;
        Biquad highShelf;
        Biquad highPass;
        Biquad lowPass;
    };

    void updateDerived() noexcept;

    TapeFilterSettings settings;
    ChannelState channels[2];
    bool tiltActive = false;
    bool highPassActive = false;
    bool lowPassActive = false;
};

} // namespace hordak::dsp
