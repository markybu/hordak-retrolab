#include "AnalogDrift.h"

namespace hordak::dsp
{

namespace
{
    constexpr double levelWanderHz = AnalogDrift::levelWanderRateHz;  // the level changes at this rate
    constexpr double toneWanderHz = 0.15;       // and the tone at this one
    constexpr double darkToneHz = 6000.0;       // the tone the drift moves towards
    constexpr float maxLevelDb = 1.5f;          // at full amount the level moves this far either way
    constexpr float maxDarkShare = 0.5f;        // at full amount, up to this share of the signal moves to the dark tone
    constexpr std::uint32_t levelSeed = 0x6B2D91u;
    constexpr std::uint32_t toneSeed = 0x1E4F07u;
}

void AnalogDrift::prepare (double sampleRate) noexcept
{
    amount.reset (sampleRate, 0.02);
    levelWander.prepare (sampleRate, levelWanderHz, levelSeed);
    toneWander.prepare (sampleRate, toneWanderHz, toneSeed);

    for (auto& filter : darkTone)
        filter.setCutoff (sampleRate, darkToneHz);

    reset();
}

void AnalogDrift::reset() noexcept
{
    amount.setCurrentAndTargetValue (amount.getTargetValue());
    levelWander.reset();
    toneWander.reset();

    for (auto& filter : darkTone)
        filter.reset();
}

void AnalogDrift::setAmount (float newAmount) noexcept
{
    const auto clamped = juce::jlimit (0.0f, 1.0f, newAmount);

    if (! juce::exactlyEqual (clamped, amount.getTargetValue()))
        amount.setTargetValue (clamped);
}

void AnalogDrift::process (juce::AudioBuffer<float>& buffer) noexcept
{
    // At an amount of zero the drift is off, and the signal passes untouched.
    if (! amount.isSmoothing() && juce::exactlyEqual (amount.getCurrentValue(), 0.0f))
        return;

    const auto numSamples = buffer.getNumSamples();
    const auto channelsHere = juce::jmin (buffer.getNumChannels(), 2);

    for (int n = 0; n < numSamples; ++n)
    {
        const auto drift = amount.getNextValue();
        const auto gain = juce::Decibels::decibelsToGain (drift * maxLevelDb * levelWander.next());

        // Only the dark half of the tone wander has an effect, so the tone never gets brighter than the input.
        const auto darkShare = drift * maxDarkShare * juce::jmax (0.0f, -toneWander.next());

        for (int ch = 0; ch < channelsHere; ++ch)
        {
            auto* data = buffer.getWritePointer (ch);
            const auto input = data[n];
            const auto dark = darkTone[ch].process (input);

            data[n] = gain * (input + darkShare * (dark - input));
        }
    }
}

} // namespace hordak::dsp
