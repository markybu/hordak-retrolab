#include "TapeMechanics.h"

namespace hordak::dsp
{

namespace
{
    constexpr double rumbleCutoffHz = 80.0;     // the motor rumble is the white noise below this frequency
    constexpr double clickCutoffHz = 2500.0;    // softens the clicks
    constexpr double wobbleRateHz = 0.35;       // the reels move slowly
    constexpr float clickDecay = 0.85f;         // per sample: a click is gone within a few milliseconds

    // A different seed for each channel, so the two sides are independent.
    std::uint32_t seedFor (int channel) noexcept
    {
        return 0x3C4A11u ^ (0x9E3779B9u * static_cast<std::uint32_t> (channel + 1));
    }
}

void TapeMechanics::onPrepare()
{
    // The processing is set up for one or two channels, and the per-channel state has two slots.
    jassert (numChannels >= 1 && numChannels <= 2);

    for (int ch = 0; ch < 2; ++ch)
        channels[ch].reelWobble.prepare (sampleRate, wobbleRateHz, seedFor (ch) ^ 0x51u);

    updateDerived();
    resetState();
}

void TapeMechanics::onReset()
{
    resetState();
}

void TapeMechanics::setSettings (const MechanicsSettings& newSettings) noexcept
{
    setEnabled (newSettings.enabled);
    settings = newSettings;
    updateDerived();
}

void TapeMechanics::resetState() noexcept
{
    for (int ch = 0; ch < 2; ++ch)
    {
        auto& state = channels[ch];
        state.rng.setSeed (seedFor (ch));
        state.rumbleLowpass.reset();
        state.clickLowpass.reset();
        state.reelWobble.reset();
        state.clickValue = 0.0f;
    }
}

void TapeMechanics::updateDerived() noexcept
{
    // The rumble is white noise at unit amplitude, low passed to 80 Hz, so its RMS is about 0.04 before this gain.
    // At 100 % amount and motor it comes out near 0.004 RMS, about -48 dBFS.
    motorGain = 0.1f * settings.amount * settings.motor;
    clickLevel = 0.01f * settings.amount * settings.intensity;
    clickProbability = static_cast<double> (settings.amount * settings.intensity) * 3.0 / sampleRate;   // about 3 a second at full
    wobbleDepth = 0.5f * settings.randomness;

    for (auto& state : channels)
    {
        state.rumbleLowpass.setCutoff (sampleRate, rumbleCutoffHz);
        state.clickLowpass.setCutoff (sampleRate, clickCutoffHz);
    }
}

void TapeMechanics::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    const auto numSamples = buffer.getNumSamples();
    const auto channelsHere = juce::jmin (buffer.getNumChannels(), 2);

    for (int ch = 0; ch < channelsHere; ++ch)
    {
        auto& state = channels[ch];
        auto* data = buffer.getWritePointer (ch);

        for (int n = 0; n < numSamples; ++n)
        {
            // Motor rumble: low-passed white noise, with a slow wobble in its level.
            const auto rumble = state.rumbleLowpass.process (state.rng.bipolar());
            const auto wobble = state.reelWobble.next();
            const auto motor = motorGain * rumble * (1.0f + wobbleDepth * wobble);

            // Clicks and ticks: an impulse at a random moment, its level spread by Randomness, softened and decaying.
            if (clickProbability > 0.0 && state.rng.chance (static_cast<float> (clickProbability)))
                state.clickValue = clickLevel * (1.0f + 0.5f * settings.randomness * state.rng.bipolar()) * state.rng.bipolar();

            state.clickValue *= clickDecay;
            const auto click = state.clickLowpass.process (state.clickValue);

            data[n] += motor + click;
        }
    }
}

} // namespace hordak::dsp
