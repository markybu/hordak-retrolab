#include "DigitalDegradation.h"

#include <cmath>

namespace hordak::dsp
{

namespace
{
    // A different seed for each channel, so the jitter, hiss and stutters of the two channels are independent.
    std::uint32_t seedFor (int channel) noexcept
    {
        return 0x2D16A7u ^ (0x9E3779B9u * static_cast<std::uint32_t> (channel + 1));
    }
}

void DigitalDegradation::onPrepare()
{
    // The processing is set up for one or two channels, and the per-channel state has two slots.
    jassert (numChannels >= 1 && numChannels <= 2);

    updateDerived();
    resetState();
}

void DigitalDegradation::onReset()
{
    resetState();
}

void DigitalDegradation::setSettings (const DigitalSettings& newSettings) noexcept
{
    setEnabled (newSettings.enabled);
    settings = newSettings;
    updateDerived();
}

void DigitalDegradation::resetState() noexcept
{
    for (int ch = 0; ch < 2; ++ch)
    {
        auto& state = channels[ch];
        state.elapsed = 0.0;
        state.interval = nominalInterval;
        state.held = 0.0f;
        state.anchor = 0.0f;
        state.burstValue = 0.0f;
        state.burstRemaining = 0;
        state.toneLowpass.reset();
        state.tiltLowpass.reset();
        state.rng.setSeed (seedFor (ch));
    }
}

void DigitalDegradation::updateDerived() noexcept
{
    // The target rate is limited to the host rate. At the host rate, the interval is one sample and nothing changes.
    const auto rate = juce::jlimit (1000.0, sampleRate, static_cast<double> (settings.rateHz));
    nominalInterval = sampleRate / rate;

    // Bits are whole numbers. Bit depth b gives 2^(b - 1) steps per unit, so 16 bit is 32768.
    const auto bitCount = juce::jlimit (1, 16, juce::roundToInt (settings.bits));
    levels = static_cast<float> (1 << (bitCount - 1));

    // At 16 bits the rounding is below the output's resolution, so the module skips it and passes the signal unchanged.
    crushActive = settings.crush > 0.0f && bitCount < 16;

    noiseAmplitude = 0.01f * settings.noise;
    stutterChance = 0.0005f * settings.artifacts;
    linearInterpolation = settings.interpolation == DigitalInterpolation::linear;

    // Tone works as in the saturation module: below the middle a lowpass, above it some brightness.
    toneMode = settings.tone < 0.5f ? 1 : (settings.tone > 0.5f ? 2 : 0);
    brightAmount = 2.0f * (settings.tone - 0.5f);

    const auto darkCutoffHz = 1200.0 * std::pow (20000.0 / 1200.0, 2.0 * static_cast<double> (settings.tone));

    for (auto& state : channels)
    {
        state.toneLowpass.setCutoff (sampleRate, toneMode == 1 ? darkCutoffHz : 20000.0);
        state.tiltLowpass.setCutoff (sampleRate, 1000.0);
    }
}

void DigitalDegradation::onProcess (juce::AudioBuffer<float>& buffer) noexcept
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
            const auto degraded = degrade (state, dry);
            const auto wet = dry + settings.amount * (degraded - dry);     // Amount: how much of the degradation is used
            data[n] = (1.0f - settings.mix) * dry + settings.mix * wet;   // Mix: the module's dry/wet
        }
    }
}

float DigitalDegradation::degrade (ChannelState& state, float x) noexcept
{
    // 1. Sample-rate reduction. A capture is taken once per interval. Hold repeats it until the next one;
    //    Linear ramps from the previous capture to it, so the output lags by about one interval.
    float value = x;

    if (nominalInterval > 1.0)
    {
        state.elapsed += 1.0;

        if (state.elapsed >= state.interval)
        {
            state.anchor = state.held;
            state.held = x;
            state.elapsed -= state.interval;

            state.interval = nominalInterval;

            if (settings.jitter > 0.0f)
                state.interval = juce::jmax (1.0, nominalInterval * (1.0 + 0.5 * static_cast<double> (settings.jitter * state.rng.bipolar())));
        }

        value = state.held;

        if (linearInterpolation)
        {
            const auto t = static_cast<float> (juce::jlimit (0.0, 1.0, state.elapsed / state.interval));
            value = state.anchor + (state.held - state.anchor) * t;
        }
    }

    // 2. Bitcrusher: quantize to the chosen resolution, then blend it in by Crush.
    if (crushActive)
    {
        const auto quantized = std::round (value * levels) / levels;
        value += settings.crush * (quantized - value);
    }

    // 3. Artifacts: short stutters, where the output repeats one sample for a few samples.
    if (state.burstRemaining > 0)
    {
        --state.burstRemaining;
        value = state.burstValue;
    }
    else if (stutterChance > 0.0f && state.rng.chance (stutterChance))
    {
        const auto length = 2 + static_cast<int> (state.rng.nextUInt() % 23u);   // 2 to 24 samples
        state.burstValue = value;
        state.burstRemaining = length - 1;
    }

    // 4. Digital noise: a little hiss, added after the stutters.
    if (noiseAmplitude > 0.0f)
        value += noiseAmplitude * state.rng.bipolar();

    // 5. Tone. Both filters run every sample, so they are current when Tone changes.
    const auto dark = state.toneLowpass.process (value);
    const auto tilt = state.tiltLowpass.process (value);

    if (toneMode == 1)
        value = dark;
    else if (toneMode == 2)
        value += brightAmount * (value - tilt);

    return value;
}

} // namespace hordak::dsp
