#pragma once

#include "ModuleBase.h"

namespace hordak::dsp
{

//==============================================================================
// The eight saturation types, in the order of the master specification.
enum class SaturationType : int
{
    tape = 0,        // Tape Saturation
    tube,            // Tube Saturation
    transistor,
    analogConsole,
    softClipping,
    hardClipping,
    fuzz,
    warmOverdrive,
    count
};

//==============================================================================
// Plain values for the saturation module. Percentages are fractions here (0 to 1).
struct SaturationSettings
{
    bool enabled = false;
    SaturationType type = SaturationType::tape;
    bool boost = false;             // Boost: adds 6 dB of drive
    float driveDb = 6.0f;           // 0 to 24 dB, into the curve
    float amount = 0.5f;            // 0 is the clean signal, 1 is fully shaped
    float tone = 0.5f;              // 0.5 is flat; below darkens, above brightens
    float bias = 0.0f;              // -1 to 1: a DC offset of up to 0.3 into the curve; gives asymmetry and even harmonics
    float harmonics = 0.3f;         // 0 is the curve of the type; 1 mixes in hard clipping (upper harmonics)
    float mix = 1.0f;               // module dry/wet
    float outputDb = 0.0f;          // -24 to 24 dB, after Tone
};

//==============================================================================
// Saturation, a ModuleBase. The curves run at four times the sample rate, so the harmonics
// that would fold back (aliasing) are removed by the downsampling filter. The filters add a
// fixed latency, which the module reports. The dry path is delayed by the same amount, so
// Amount, Mix and the ON/OFF crossfade stay sample-aligned with the shaped signal.
class Saturation final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const SaturationSettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    int computeLatencySamples() const override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    struct ChannelState
    {
        OnePoleLowpass warmLowpass;     // Warm Overdrive pre-emphasis, at the oversampled rate
        OnePoleLowpass toneLowpass;     // dark side of Tone
        OnePoleLowpass tiltLowpass;     // reference for the bright side of Tone
        OnePoleHighpass dcBlocker;      // removes the DC that Bias leaves in the shaped signal
    };

    void resetState() noexcept;
    void updateDerived() noexcept;
    float shape (ChannelState& state, float x) noexcept;     // one sample at the oversampled rate
    float applyTone (ChannelState& state, float x) noexcept; // one sample at the base rate

    SaturationSettings settings;
    ChannelState channels[2];
    juce::dsp::Oversampling<float> oversampling { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::AudioBuffer<float> dryScratch;   // the clean input, delayed by the latency
    SampleDelay dryDelay;

    float drive = 1.0f;                    // linear drive, Boost included
    float stageGain = 1.0f;                // 1 / sqrt(drive): see updateDerived()
    float bias = 0.0f;                     // DC offset into the curve, already scaled
    float outputGain = 1.0f;
    float brightAmount = 0.0f;
    int toneMode = 0;                      // 0 flat, 1 dark, 2 bright
};

} // namespace hordak::dsp
