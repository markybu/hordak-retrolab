#include "Saturation.h"

#include <cmath>

namespace hordak::dsp
{

namespace
{
    constexpr double dcCutoffHz = 5.0;          // removes the DC that Bias leaves behind
    constexpr double warmCutoffHz = 700.0;      // Warm Overdrive pre-emphasis, at the oversampled rate
    constexpr double tiltCutoffHz = 1000.0;     // reference point of the bright side of Tone
    constexpr double biasScale = 0.3;           // Bias at 100 % is a DC offset of 0.3 into the curve
    constexpr float boostDb = 6.0f;             // Boost adds this much drive
    constexpr double darkestToneHz = 1200.0;    // Tone at 0 (below the middle): a 1.2 kHz lowpass
    constexpr double flatToneHz = 20000.0;      // Tone at the middle, and above: no lowpass
}

void Saturation::onPrepare()
{
    // The oversampler is set up for two channels, and the per-channel state has two slots.
    jassert (numChannels >= 1 && numChannels <= 2);

    oversampling.initProcessing (static_cast<size_t> (maxBlockSize));

    // Read the latency after initProcessing(): the fractional-delay compensation is set there.
    const auto latency = juce::roundToInt (oversampling.getLatencyInSamples());
    const auto ratio = static_cast<double> (oversampling.getOversamplingFactor());

    dryScratch.setSize (numChannels, maxBlockSize, false, true, false);
    dryScratch.clear();
    dryDelay.prepare (numChannels, latency);
    dryDelay.setDelay (latency);

    for (auto& state : channels)
    {
        state.warmLowpass.setCutoff (sampleRate * ratio, warmCutoffHz);
        state.tiltLowpass.setCutoff (sampleRate, tiltCutoffHz);
        state.dcBlocker.setCutoff (sampleRate, dcCutoffHz);
    }

    resetState();
    updateDerived();
}

void Saturation::onReset()
{
    oversampling.reset();
    dryDelay.reset();
    resetState();
}

int Saturation::computeLatencySamples() const
{
    return juce::roundToInt (oversampling.getLatencyInSamples());
}

void Saturation::setSettings (const SaturationSettings& newSettings) noexcept
{
    setEnabled (newSettings.enabled);
    settings = newSettings;
    updateDerived();
}

void Saturation::resetState() noexcept
{
    for (auto& state : channels)
    {
        state.warmLowpass.reset();
        state.toneLowpass.reset();
        state.tiltLowpass.reset();
        state.dcBlocker.reset();
    }
}

void Saturation::updateDerived() noexcept
{
    const float driveDb = settings.driveDb + (settings.boost ? boostDb : 0.0f);
    drive = juce::Decibels::decibelsToGain (driveDb, -100.0f);

    // Most curves have a slope of 1 at the origin, so the small-signal level rises by sqrt(drive), half the
    // drive in dB. Dividing by sqrt(drive) also lowers the curve's ceiling by the same factor, so more drive
    // saturates the signal without raising its peaks. Fuzz is the exception: its slope is 3, so it is louder
    // on quiet signals, as a fuzz pedal is.
    stageGain = 1.0f / std::sqrt (drive);

    bias = static_cast<float> (biasScale) * settings.bias;
    outputGain = juce::Decibels::decibelsToGain (settings.outputDb, -100.0f);

    const float toneValue = settings.tone;
    toneMode = toneValue < 0.5f ? 1 : (toneValue > 0.5f ? 2 : 0);
    brightAmount = 2.0f * (toneValue - 0.5f);

    // The dark cutoff falls from 20 kHz at the middle to 1.2 kHz at 0, on a log scale.
    const double darkCutoffHz = darkestToneHz
                              * std::pow (flatToneHz / darkestToneHz, 2.0 * static_cast<double> (toneValue));

    for (auto& state : channels)
        state.toneLowpass.setCutoff (sampleRate, toneMode == 1 ? darkCutoffHz : flatToneHz);
}

void Saturation::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    jassert (buffer.getNumChannels() <= 2);

    const int numSamples = buffer.getNumSamples();
    const int numChannelsHere = juce::jmin (buffer.getNumChannels(), 2);

    // The clean input, delayed by the latency, is kept for Amount and Mix.
    for (int ch = 0; ch < numChannelsHere; ++ch)
        dryScratch.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    dryDelay.process (dryScratch, numChannelsHere, numSamples);

    // Shape at four times the sample rate. The oversampler reads the undelayed input.
    // Only the channels of this buffer are shaped, so a mono buffer works with the stereo oversampler.
    const juce::dsp::AudioBlock<const float> input (buffer.getArrayOfReadPointers(),
                                                    static_cast<size_t> (numChannelsHere),
                                                    static_cast<size_t> (numSamples));
    auto oversampled = oversampling.processSamplesUp (input);

    for (size_t ch = 0; ch < static_cast<size_t> (numChannelsHere); ++ch)
    {
        auto* samples = oversampled.getChannelPointer (ch);
        auto& state = channels[ch];

        for (size_t i = 0; i < oversampled.getNumSamples(); ++i)
            samples[i] = shape (state, samples[i]);
    }

    // Back to the base rate. The result is the shaped signal, delayed by the latency.
    juce::dsp::AudioBlock<float> output (buffer.getArrayOfWritePointers(),
                                         static_cast<size_t> (numChannelsHere),
                                         static_cast<size_t> (numSamples));
    oversampling.processSamplesDown (output);

    // Only the shaped part is DC-blocked, so Amount 0 gives exactly the clean signal.
    // Amount blends the two, Tone and Output act on the blend, and Mix blends with the clean signal.
    for (int ch = 0; ch < numChannelsHere; ++ch)
    {
        auto& state = channels[ch];
        auto* wet = buffer.getWritePointer (ch);
        const auto* dry = dryScratch.getReadPointer (ch);

        for (int n = 0; n < numSamples; ++n)
        {
            const float shaped = state.dcBlocker.process (wet[n]);
            const float blended = (1.0f - settings.amount) * dry[n] + settings.amount * shaped;
            const float processed = applyTone (state, blended) * outputGain;
            wet[n] = (1.0f - settings.mix) * dry[n] + settings.mix * processed;
        }
    }
}

float Saturation::shape (ChannelState& state, float x) noexcept
{
    const float u = drive * x + bias;

    // Tracked for every type, so the filter is current when Warm Overdrive is chosen.
    const float low = state.warmLowpass.process (u);
    float y = u;

    switch (settings.type)
    {
        case SaturationType::tape:
        {
            // Smooth tanh knee with a small even-order term, so the curve is not symmetric.
            const float t = std::tanh (u);
            y = t - 0.1f * t * t;
            break;
        }

        case SaturationType::tube:
            // A slow arctangent knee, which gives long, open harmonics.
            y = (2.0f / juce::MathConstants<float>::pi)
              * std::atan (0.5f * juce::MathConstants<float>::pi * u);
            break;

        case SaturationType::transistor:
            // An algebraic knee with a sharper bend than tanh.
            y = u / std::sqrt (1.0f + u * u);
            break;

        case SaturationType::analogConsole:
            // Equal parts of a tanh knee and a rational knee: a smooth, broad curve.
            y = 0.5f * (std::tanh (u) + u / (1.0f + std::abs (u)));
            break;

        case SaturationType::softClipping:
        {
            // A cubic knee: smooth at |u| = 1, where it flattens out at 2/3.
            const float c = juce::jlimit (-1.0f, 1.0f, u);
            y = c - c * c * c / 3.0f;
            break;
        }

        case SaturationType::hardClipping:
            y = juce::jlimit (-1.0f, 1.0f, u);
            break;

        case SaturationType::fuzz:
            // Steep tanh: a slope of 3 at the origin, so quiet signals come out louder, as with a fuzz pedal.
            y = std::tanh (3.0f * u);
            break;

        case SaturationType::warmOverdrive:
            // Low frequencies are emphasised before a tanh clipper, which makes the overdrive warmer.
            y = std::tanh (u + 0.4f * low) / 1.4f;
            break;

        case SaturationType::count:
        default:
            break;
    }

    // Harmonics: mixes in the hard-clipped version of the same drive, which adds upper harmonics.
    const float hard = juce::jlimit (-1.0f, 1.0f, u);
    y += settings.harmonics * (hard - y);

    return stageGain * y;
}

float Saturation::applyTone (ChannelState& state, float x) noexcept
{
    // Both filters always run, so their states stay current when Tone changes.
    const float dark = state.toneLowpass.process (x);
    const float tilt = state.tiltLowpass.process (x);

    if (toneMode == 1)
        return dark;

    if (toneMode == 2)
        return x + brightAmount * (x - tilt);

    return x;
}

} // namespace hordak::dsp
