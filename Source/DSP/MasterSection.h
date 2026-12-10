#pragma once

#include "DspCommon.h"

#include <vector>

namespace hordak::dsp
{

//==============================================================================
// Plain values for the master section. Each control has a neutral value that does nothing: Drive 0, Tone 0.5 (flat),
// and the two cuts at their off values, 20 Hz and 20 kHz.
struct MasterSettings
{
    float drive = 0.0f;             // 0 to 1: the blend with the shaped signal. The pre-gain rises up to 12 dB with it
    float tone = 0.5f;              // 0 to 1: 0.5 is flat; below darkens, above brightens, with a tilt about 1 kHz of up to 6 dB
    float lowCutHz = 20.0f;         // 20 Hz is off; above it, a high pass at 12 dB per octave
    float highCutHz = 20000.0f;     // 20 kHz is off; below it, a low pass at 12 dB per octave
};

//==============================================================================
// The master section: Drive, Tone, Low Cut and High Cut, in that order. It has no ON switch, because each control is
// neutral at its default. Drive shapes the signal at four times the sample rate, as the saturation module does, so it
// adds the oversampler's latency, which is reported. Its dry path is delayed by the same amount, so the blend stays
// aligned. Tone and the cuts add no latency. The cut filters always run, so their memory is current when a cut comes
// on, and a cut fades in and out over 20 ms. With a cut at its off value, the signal passes bit for bit.
class MasterSection
{
public:
    // Allocates. Not real-time safe. Call from prepare.
    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    // Real-time safe. Call once per block.
    void setSettings (const MasterSettings& newSettings) noexcept;

    // Real-time safe. Processes the buffer in place. The buffer must hold no more than maxBlockSize samples.
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    // The latency of the drive's oversampler, in samples. Tone and the cuts add none.
    int getLatencySamples() const noexcept { return latencySamples; }

private:
    struct ChannelState
    {
        Biquad toneLow;
        Biquad toneHigh;
        Biquad highPass;
        Biquad lowPass;
    };

    void applySettings (const MasterSettings& newSettings, bool force) noexcept;
    void shapeDrive (juce::AudioBuffer<float>& buffer, int channels, int numSamples) noexcept;

    double sampleRate = 44100.0;
    int maxBlockSize = 512;
    int latencySamples = 0;

    MasterSettings settings;

    // The values the filter coefficients were last set with, so they are only recomputed on a change.
    float appliedTilt = 0.0f;
    float appliedLowCut = 20.0f;
    float appliedHighCut = 20000.0f;
    bool toneActive = false;

    // Drive: the oversampler, the clean signal kept for the blend, and one value per base-rate sample.
    juce::dsp::Oversampling<float> oversampling { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    SampleDelay dryDelay;
    juce::AudioBuffer<float> dryScratch;
    juce::AudioBuffer<float> shapedScratch;
    std::vector<float> amountScratch;
    std::vector<float> preGainScratch;
    std::vector<float> outputScaleScratch;
    juce::SmoothedValue<float> drive { 0.0f };

    // Tone and cuts.
    ChannelState channelStates[2];
    juce::SmoothedValue<float> lowCutWeight { 0.0f };    // 1 when the low cut is on, 0 when it is off
    juce::SmoothedValue<float> highCutWeight { 0.0f };   // 1 when the high cut is on, 0 when it is off
};

} // namespace hordak::dsp
