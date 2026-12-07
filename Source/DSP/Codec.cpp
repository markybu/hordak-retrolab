#include "Codec.h"

#include <cmath>

namespace hordak::dsp
{

void Codec::onPrepare()
{
    // The processing is set up for one or two channels, and the per-channel state has two slots.
    jassert (numChannels >= 1 && numChannels <= 2);

    updateDerived();
    resetState();
}

void Codec::onReset()
{
    resetState();
}

void Codec::setSettings (const CodecSettings& newSettings) noexcept
{
    setEnabled (newSettings.enabled);
    settings = newSettings;
    updateDerived();
}

void Codec::resetState() noexcept
{
    for (auto& state : channels)
    {
        state.bandwidthFilter.reset();

        for (auto& stage : state.smear)
            stage = {};
    }
}

void Codec::updateDerived() noexcept
{
    // Bandwidth: 1.5 kHz at 0 %, 20 kHz at 100 %, on a log scale. At full bandwidth the filter is bypassed.
    const auto cutoffHz = 1500.0 * std::pow (20000.0 / 1500.0, static_cast<double> (settings.bandwidth));
    bandwidthActive = settings.bandwidth < 0.999f;

    for (auto& state : channels)
        state.bandwidthFilter.setLowpass (sampleRate, cutoffHz);

    // Smear: four first-order allpass stages. Their gains fall a little from stage to stage.
    smearActive = settings.smear > 0.0f;

    for (int i = 0; i < 4; ++i)
        smearGain[i] = smearActive ? 0.7f * settings.smear * (1.0f - 0.15f * static_cast<float> (i)) : 0.0f;
}

void Codec::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    const auto numSamples = buffer.getNumSamples();
    const auto channelsHere = juce::jmin (buffer.getNumChannels(), 2);

    for (int ch = 0; ch < channelsHere; ++ch)
    {
        auto& state = channels[ch];
        auto* data = buffer.getWritePointer (ch);

        for (int n = 0; n < numSamples; ++n)
        {
            const auto dry = data[n];
            const auto degraded = processSample (state, dry);
            const auto wet = dry + settings.amount * (degraded - dry);     // Amount: how much of the codec is used
            data[n] = (1.0f - settings.mix) * dry + settings.mix * wet;   // Mix: the module's dry/wet
        }
    }
}

float Codec::processSample (ChannelState& state, float x) noexcept
{
    // Bandwidth. The filter keeps running while it is bypassed, so it is current when it returns.
    const auto filtered = state.bandwidthFilter.process (x);
    const auto band = bandwidthActive ? filtered : x;

    // Smear. An allpass stage y[n] = -g x[n] + x[n-1] + g y[n-1] changes the phase, not the level,
    // so transients come out spread in time. The stages keep running at zero gain while the smear is off.
    auto smeared = band;

    for (int i = 0; i < 4; ++i)
    {
        auto& stage = state.smear[i];
        const auto g = smearGain[i];
        const auto out = -g * smeared + stage.x1 + g * stage.y1;

        stage.x1 = smeared;
        stage.y1 = out;
        smeared = out;
    }

    return smearActive ? smeared : band;
}

} // namespace hordak::dsp
