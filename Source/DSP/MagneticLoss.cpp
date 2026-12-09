#include "MagneticLoss.h"

#include <algorithm>
#include <cmath>

namespace hordak::dsp
{

namespace
{
    constexpr double pi = juce::MathConstants<double>::pi;

    constexpr double wearFrequencyHz = 2500.0;      // the band that the head gap loses
    constexpr double wearQ = 0.8;
    constexpr double maxWearDb = -4.0;
    constexpr double maxLossDb = -6.0;
    constexpr double maxVolumeDb = 1.5;
    constexpr double echoLevel = 0.02;              // -34 dB at full
    constexpr double echoCutoffHz = 3000.0;
    constexpr double hfTopHz = 20000.0;             // the high-frequency loss runs from here at 0 %
    constexpr double hfBottomHz = 3000.0;           // to here at 100 %, on a log scale
    constexpr double maxDipsPerSecond = 3.0;
    constexpr double dipLengthMs = 10.0;            // the mean length of a dropout, spread by Randomness
    constexpr double dipSpreadMs = 9.0;             // so that 1 to 19 ms at full Randomness

    std::uint32_t seedFor (int channel, std::uint32_t base) noexcept
    {
        return base ^ (0x9E3779B9u * static_cast<std::uint32_t> (channel + 1));
    }
}

void MagneticLoss::onPrepare()
{
    // The processing is set up for one or two channels, and the per-channel state has two slots.
    jassert (numChannels >= 1 && numChannels <= 2);

    const auto echoSamples = juce::jmax (1, juce::roundToInt (echoDelaySeconds * sampleRate));

    for (int ch = 0; ch < 2; ++ch)
    {
        channels[ch].wander.prepare (sampleRate, wanderRateHz, seedFor (ch, 0x3A6Eu));
        channels[ch].echoRing.assign (static_cast<size_t> (echoSamples), 0.0f);
    }

    updateDerived();
    resetState();
}

void MagneticLoss::onReset()
{
    resetState();
}

void MagneticLoss::setSettings (const MagneticLossSettings& newSettings) noexcept
{
    // Switching on starts from a clean state, so the print-through does not repeat audio from before the module was off.
    if (newSettings.enabled && ! isEnabled())
        resetState();

    setEnabled (newSettings.enabled);
    settings = newSettings;
    updateDerived();
}

void MagneticLoss::resetState() noexcept
{
    for (int ch = 0; ch < 2; ++ch)
    {
        auto& state = channels[ch];
        state.rng.setSeed (seedFor (ch, 0x51E0u));
        state.wander.reset();
        state.wearPeak.reset();
        state.hfLowpass.reset();
        state.echoLowpass.reset();
        std::fill (state.echoRing.begin(), state.echoRing.end(), 0.0f);
        state.echoIndex = 0;
        state.dipRemaining = 0;
        state.dipLength = 1;
        state.dipPhase = 0;
        state.dipDepth = 0.0f;
    }
}

void MagneticLoss::updateDerived() noexcept
{
    const auto wear = static_cast<double> (settings.wear);
    const auto loss = static_cast<double> (settings.loss);
    const auto hf = static_cast<double> (settings.hfLoss);
    const auto volume = static_cast<double> (settings.volume);
    const auto degrade = static_cast<double> (settings.degrade);

    wearActive = wear > 0.001;
    hfActive = hf > 0.001;
    volumeActive = volume > 0.001;
    echoActive = degrade > 0.001;

    lossGain = static_cast<float> (std::pow (10.0, maxLossDb * loss / 20.0));
    echoGain = static_cast<float> (echoLevel * degrade);

    // The wander is applied as exp(u), with u = volumeScale * v and v in [-1, 1]. The natural log of 10, over 20,
    // turns the level in decibels into the exponent.
    volumeScale = static_cast<float> (std::log (10.0) / 20.0 * maxVolumeDb * volume);

    dipProbability = static_cast<double> (settings.dropout) * maxDipsPerSecond / sampleRate;

    const auto wearDb = maxWearDb * wear;
    const auto hfCutoffHz = hfTopHz * std::pow (hfBottomHz / hfTopHz, hf);

    for (auto& state : channels)
    {
        state.wearPeak.setPeak (sampleRate, wearFrequencyHz, wearQ, wearDb);
        state.hfLowpass.setLowpass (sampleRate, hfCutoffHz);
        state.echoLowpass.setCutoff (sampleRate, echoCutoffHz);
    }
}

float MagneticLoss::nextDropoutGain (ChannelState& state) noexcept
{
    if (state.dipRemaining > 0)
    {
        // The dip is a sine-squared curve: it falls and rises with no corners.
        const auto s = std::sin (pi * static_cast<double> (state.dipPhase) / static_cast<double> (state.dipLength));
        ++state.dipPhase;
        --state.dipRemaining;
        return 1.0f - state.dipDepth * static_cast<float> (s * s);
    }

    if (dipProbability > 0.0 && state.rng.chance (static_cast<float> (dipProbability)))
    {
        // Randomness spreads the length over 1 to 19 ms at full, and the depth down to half of Intensity.
        const auto randomness = static_cast<double> (settings.randomness);
        const auto lengthMs = dipLengthMs + dipSpreadMs * randomness * static_cast<double> (state.rng.bipolar());

        state.dipLength = juce::jmax (1, juce::roundToInt (lengthMs * 0.001 * sampleRate));
        state.dipDepth = settings.intensity * (1.0f - 0.5f * settings.randomness * state.rng.uniform());
        state.dipPhase = 0;
        state.dipRemaining = state.dipLength;
    }

    return 1.0f;
}

void MagneticLoss::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    const auto numSamples = buffer.getNumSamples();
    const auto channelsHere = juce::jmin (buffer.getNumChannels(), 2);

    for (int ch = 0; ch < channelsHere; ++ch)
    {
        auto& state = channels[ch];
        auto* data = buffer.getWritePointer (ch);
        const auto ringSize = static_cast<int> (state.echoRing.size());

        for (int n = 0; n < numSamples; ++n)
        {
            const auto input = data[n];

            // Print-through: the input from 0.6 s ago, dulled, is added at a low level. The ring is written on every
            // sample it runs, so the echo is ready as soon as the module switches on.
            const auto ringIndex = static_cast<size_t> (state.echoIndex);
            const auto delayed = state.echoRing[ringIndex];
            state.echoRing[ringIndex] = input;

            if (++state.echoIndex == ringSize)
                state.echoIndex = 0;

            const auto echo = state.echoLowpass.process (delayed);
            auto x = echoActive ? input + echoGain * echo : input;

            if (wearActive)
                x = state.wearPeak.process (x);

            x *= lossGain;

            if (hfActive)
                x = state.hfLowpass.process (x);

            if (volumeActive)
            {
                // exp(u) to second order: within 0.03 dB at the full 1.5 dB.
                const auto u = volumeScale * state.wander.next();
                x *= 1.0f + u + 0.5f * u * u;
            }

            data[n] = x * nextDropoutGain (state);
        }
    }
}

} // namespace hordak::dsp
