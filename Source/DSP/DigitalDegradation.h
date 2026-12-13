#pragma once

#include "ModuleBase.h"

namespace hordak::dsp
{

//==============================================================================
// Interpolation between the captured samples of the sample-rate reduction.
enum class DigitalInterpolation : int
{
    hold = 0,       // zero-order hold: each captured sample stays until the next capture
    linear,         // ramps from the previous capture to the last one over the interval
    count
};

//==============================================================================
// Plain values for the digital degradation module. Percentages are fractions here (0 to 1).
struct DigitalSettings
{
    bool enabled = false;
    DigitalInterpolation interpolation = DigitalInterpolation::hold;
    float amount = 0.5f;            // 0 is the clean signal, 1 is fully degraded
    float bits = 16.0f;             // 1 to 16 bit; the resolution Crush quantizes to (rounded to a whole bit)
    float rateHz = 48000.0f;        // target sample rate; at or above the host rate there is no reduction
    float crush = 0.0f;             // 0 to 1: how much of the quantized signal is used
    float jitter = 0.0f;            // 0 to 1: timing wobble of each interval, up to half an interval at 1
    float noise = 0.0f;             // 0 to 1: digital hiss, up to 0.01 of full scale at 1
    float tone = 0.5f;              // 0.5 is flat; below darkens, above brightens
    float artifacts = 0.0f;         // 0 to 1: how often a short stutter occurs
    float mix = 1.0f;               // module dry/wet
};

//==============================================================================
// Digital degradation, a ModuleBase. It runs at the base rate, with no oversampling: the
// aliasing from the sample-rate reduction is part of the sound. The module adds no latency.
class DigitalDegradation final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const DigitalSettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    struct ChannelState
    {
        double elapsed = 0.0;           // samples since the last capture
        double interval = 1.0;          // length of the current interval, in samples
        float held = 0.0f;              // the last captured sample
        float anchor = 0.0f;            // the capture before it, used by Linear
        float burstValue = 0.0f;        // the value an artifact stutter repeats
        int burstRemaining = 0;         // repeats left in the current stutter
        OnePoleLowpass toneLowpass;     // dark side of Tone
        OnePoleLowpass tiltLowpass;     // reference for the bright side of Tone
        Rng rng;                        // jitter, hiss and stutters; one stream per channel
    };

    void resetState() noexcept;
    void updateDerived() noexcept;
    float degrade (ChannelState& state, float x) noexcept;   // one sample; returns the degraded value

    DigitalSettings settings;
    ChannelState channels[2];

    double nominalInterval = 1.0;       // samples per interval at the target rate; 1 means no reduction
    float levels = 32768.0f;            // quantizer steps per unit: 2^(bits - 1)
    float noiseAmplitude = 0.0f;        // peak of the hiss
    float stutterChance = 0.0f;         // chance per sample that a stutter starts
    float brightAmount = 0.0f;
    int toneMode = 0;                   // 0 flat, 1 dark, 2 bright
    bool linearInterpolation = false;
    bool crushActive = false;           // Crush is above 0 and the bits are below 16, so the rounding is applied
};

} // namespace hordak::dsp
