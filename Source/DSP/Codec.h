#pragma once

#include "ModuleBase.h"

namespace hordak::dsp
{

//==============================================================================
// Plain values for the codec module. Percentages are fractions here (0 to 1).
struct CodecSettings
{
    bool enabled = false;
    float amount = 0.5f;            // 0 is the clean signal, 1 is fully processed
    float bandwidth = 1.0f;         // 1 is the full band; lower narrows it, down to 1.5 kHz at 0
    float smear = 0.0f;             // 0 to 1: spreads transients in time with allpass stages
    float mix = 1.0f;               // module dry/wet
};

//==============================================================================
// A codec-inspired degradation, a ModuleBase. It is not a codec: it narrows the band and
// smears transients, which is what the lo-fi effect of a low-bitrate codec sounds like.
// Runs at the base rate and adds no latency.
class Codec final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const CodecSettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    struct AllpassStage
    {
        float x1 = 0.0f;            // previous input
        float y1 = 0.0f;            // previous output
    };

    struct ChannelState
    {
        Biquad bandwidthFilter;     // second-order lowpass; its cutoff follows Bandwidth
        AllpassStage smear[4];
    };

    void resetState() noexcept;
    void updateDerived() noexcept;
    float processSample (ChannelState& state, float x) noexcept;

    CodecSettings settings;
    ChannelState channels[2];
    bool bandwidthActive = false;   // false at full bandwidth: the filter runs but its output is not used
    bool smearActive = false;       // false at zero smear: the stages run with zero gain and are not used
    float smearGain[4] { 0.0f, 0.0f, 0.0f, 0.0f };
};

} // namespace hordak::dsp
