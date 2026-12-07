#include "TapeWear.h"

#include <cmath>

namespace hordak::dsp
{

namespace
{
    constexpr double pi = juce::MathConstants<double>::pi;

    std::uint32_t seedFor (int channel, std::uint32_t base) noexcept
    {
        return base ^ (0x9E3779B9u * static_cast<std::uint32_t> (channel + 1));
    }
}

void TapeWear::onPrepare()
{
    // The processing is set up for one or two channels, and the per-channel state has two slots.
    jassert (numChannels >= 1 && numChannels <= 2);

    for (int ch = 0; ch < 2; ++ch)
        channels[ch].wander.prepare (sampleRate, wanderRateHz, seedFor (ch, 0x7EA2u));

    updateDerived();
    resetState();
}

void TapeWear::onReset()
{
    resetState();
}

void TapeWear::setSettings (const WearSettings& newSettings) noexcept
{
    setEnabled (newSettings.enabled);
    settings = newSettings;
    updateDerived();
}

void TapeWear::resetState() noexcept
{
    for (int ch = 0; ch < 2; ++ch)
    {
        auto& state = channels[ch];
        state.rng.setSeed (seedFor (ch, 0x1A9Eu));
        state.wander.reset();
        state.freqLowpass.reset();
        state.ageLowpass.reset();
        state.dropoutRemaining = 0;
        state.dropoutLength = 1;
        state.dropoutPhase = 0;
        state.dropoutDepth = 0.0f;
    }
}

void TapeWear::updateDerived() noexcept
{
    const auto wear = settings.amount;

    // The wander is applied as exp(k v) with v in [-1, 1]. The second-order form below is within 0.03 dB at 2 dB.
    levelScale = wear * settings.levelVariation * 0.2303f;     // ln(10) / 20 * 2 dB

    // Tape Age: a level drop of up to 1.5 dB at full.
    ageGain = static_cast<float> (std::pow (10.0, -1.5 * static_cast<double> (wear * settings.tapeAge) / 20.0));

    dropoutProbability = static_cast<double> (wear * settings.dropouts) * 1.5 / sampleRate;   // about 1.5 a second at full

    freqActive = wear * settings.freqLoss > 0.001f;
    ageActive = wear * settings.tapeAge > 0.001f;

    // Each lowpass moves its cutoff on a log scale with its amount. At zero the cutoff is 20 kHz, and the filter is bypassed.
    const auto freqCutoffHz = 20000.0 * std::pow (3000.0 / 20000.0, static_cast<double> (wear * settings.freqLoss));
    const auto ageCutoffHz = 20000.0 * std::pow (8000.0 / 20000.0, static_cast<double> (wear * settings.tapeAge));

    for (auto& state : channels)
    {
        state.freqLowpass.setCutoff (sampleRate, freqCutoffHz);
        state.ageLowpass.setCutoff (sampleRate, ageCutoffHz);
    }
}

float TapeWear::nextDropoutGain (ChannelState& state) noexcept
{
    if (state.dropoutRemaining > 0)
    {
        // The dip is a sine-squared curve: it falls and rises with no corners.
        const auto s = std::sin (pi * static_cast<double> (state.dropoutPhase) / static_cast<double> (state.dropoutLength));
        ++state.dropoutPhase;
        --state.dropoutRemaining;
        return 1.0f - state.dropoutDepth * static_cast<float> (s * s);
    }

    if (dropoutProbability > 0.0 && state.rng.chance (static_cast<float> (dropoutProbability)))
    {
        state.dropoutLength = juce::jmax (1, juce::roundToInt ((5.0 + 35.0 * static_cast<double> (state.rng.uniform())) * 0.001 * sampleRate));
        state.dropoutDepth = 0.3f + 0.7f * state.rng.uniform();
        state.dropoutPhase = 0;
        state.dropoutRemaining = state.dropoutLength;
    }

    return 1.0f;
}

void TapeWear::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    const auto numSamples = buffer.getNumSamples();
    const auto channelsHere = juce::jmin (buffer.getNumChannels(), 2);

    for (int ch = 0; ch < channelsHere; ++ch)
    {
        auto& state = channels[ch];
        auto* data = buffer.getWritePointer (ch);

        for (int n = 0; n < numSamples; ++n)
        {
            const auto u = levelScale * state.wander.next();
            const auto levelGain = 1.0f + u + 0.5f * u * u;
            const auto level = data[n] * levelGain * nextDropoutGain (state) * ageGain;

            // The filters always run, so their state follows the signal. The output picks the path in use.
            const auto freqRun = state.freqLowpass.process (level);
            const auto freqOut = freqActive ? freqRun : level;
            const auto ageRun = state.ageLowpass.process (freqOut);

            data[n] = ageActive ? ageRun : freqOut;
        }
    }
}

} // namespace hordak::dsp
