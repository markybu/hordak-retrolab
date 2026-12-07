#include "TapePreamp.h"

#include <cmath>

namespace hordak::dsp
{

namespace
{
    constexpr float asymmetry = 0.06f;      // operating point of the curve: gives the even harmonics
    constexpr float hissPeak = 0.003f;      // preamp hiss at 100 %: about -50 dBFS peak
    constexpr double dcCutoffHz = 5.0;      // removes the DC that the asymmetry leaves behind, as in the saturation module
    constexpr float boostDb = 6.0f;         // Boost adds this much drive, as in the saturation module

    // A different seed for each channel, so the hiss of the two channels is independent.
    std::uint32_t seedFor (int channel) noexcept
    {
        return 0x7A9E11u ^ (0x9E3779B9u * static_cast<std::uint32_t> (channel + 1));
    }
}

void TapePreamp::onPrepare()
{
    // The processing is set up for one or two channels, and the per-channel state has two slots.
    jassert (numChannels >= 1 && numChannels <= 2);

    updateDerived();
    resetState();
}

void TapePreamp::onReset()
{
    resetState();
}

void TapePreamp::setSettings (const PreampSettings& newSettings) noexcept
{
    setEnabled (newSettings.enabled);
    settings = newSettings;
    updateDerived();
}

void TapePreamp::resetState() noexcept
{
    for (int ch = 0; ch < 2; ++ch)
    {
        auto& state = channels[ch];
        state.toneDarkLowpass.reset();
        state.toneTiltLowpass.reset();
        state.dcBlocker.reset();
        state.rng.setSeed (seedFor (ch));
    }
}

void TapePreamp::updateDerived() noexcept
{
    drive = juce::Decibels::decibelsToGain (settings.driveDb + (settings.boost ? boostDb : 0.0f), -100.0f);
    stageGain = 1.0f / std::sqrt (drive);
    asymmetryOffset = std::tanh (drive * asymmetry);
    noiseAmplitude = hissPeak * settings.noise;
    outputGain = static_cast<float> (std::pow (10.0, static_cast<double> (settings.outputDb) / 20.0));

    // Tone, as in the saturation module: below the middle a lowpass, above it some brightness.
    toneMode = settings.tone < 0.5f ? 1 : (settings.tone > 0.5f ? 2 : 0);
    brightAmount = 2.0f * (settings.tone - 0.5f);

    const auto darkCutoffHz = 1200.0 * std::pow (20000.0 / 1200.0, 2.0 * static_cast<double> (settings.tone));

    for (auto& state : channels)
    {
        state.toneDarkLowpass.setCutoff (sampleRate, toneMode == 1 ? darkCutoffHz : 20000.0);
        state.toneTiltLowpass.setCutoff (sampleRate, 1000.0);
        state.dcBlocker.setCutoff (sampleRate, dcCutoffHz);   // without this the highpass passes nothing
    }
}

void TapePreamp::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    const auto numSamples = buffer.getNumSamples();
    const auto channelsHere = juce::jmin (buffer.getNumChannels(), 2);
    const auto saturationAmount = settings.saturation;

    for (int ch = 0; ch < channelsHere; ++ch)
    {
        auto& state = channels[ch];
        auto* data = buffer.getWritePointer (ch);

        for (int n = 0; n < numSamples; ++n)
        {
            auto x = data[n];

            if (noiseAmplitude > 0.0f)
                x += noiseAmplitude * state.rng.bipolar();

            // The curve: a soft clipper with its operating point moved by the asymmetry. Its DC is removed.
            const auto curved = std::tanh (drive * (x + asymmetry)) - asymmetryOffset;
            const auto shaped = state.dcBlocker.process (curved * stageGain);

            // Saturation blends the clean input with the shaped signal. At 0 the input passes unchanged.
            const auto blended = (1.0f - saturationAmount) * x + saturationAmount * shaped;

            data[n] = applyTone (state, blended) * outputGain;
        }
    }
}

float TapePreamp::applyTone (ChannelState& state, float x) noexcept
{
    // Both filters run on every sample, so they are current when Tone changes.
    const auto dark = state.toneDarkLowpass.process (x);
    const auto tilt = state.toneTiltLowpass.process (x);

    if (toneMode == 1)
        return dark;

    if (toneMode == 2)
        return x + brightAmount * (x - tilt);

    return x;
}

} // namespace hordak::dsp
