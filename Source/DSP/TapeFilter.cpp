#include "TapeFilter.h"

#include <cmath>

namespace hordak::dsp
{

namespace
{
    constexpr double tiltPivotHz = 1000.0;
    constexpr double maxTiltDb = 6.0;
    constexpr double butterworthQ = 0.70710678;     // the flat response of a second-order filter
    constexpr double maxResonanceQ = 4.0;
    constexpr double topLimitHz = 20000.0;          // a low pass at this cutoff is off
    constexpr double bottomLimitHz = 20.0;          // a high pass at this cutoff is off
}

void TapeFilter::onPrepare()
{
    // The processing is set up for one or two channels, and the per-channel state has two slots.
    jassert (numChannels >= 1 && numChannels <= 2);

    updateDerived();
    onReset();
}

void TapeFilter::onReset()
{
    for (auto& state : channels)
    {
        state.lowShelf.reset();
        state.highShelf.reset();
        state.highPass.reset();
        state.lowPass.reset();
    }
}

void TapeFilter::setSettings (const TapeFilterSettings& newSettings) noexcept
{
    // Switching on starts with silent filter memory, so the first samples are not shaped by audio from before.
    if (newSettings.enabled && ! isEnabled())
        onReset();

    setEnabled (newSettings.enabled);
    settings = newSettings;
    updateDerived();
}

void TapeFilter::updateDerived() noexcept
{
    const auto resonance = static_cast<double> (settings.resonance);
    const auto resonanceQ = butterworthQ + (maxResonanceQ - butterworthQ) * resonance;
    const auto tiltDb = maxTiltDb * static_cast<double> (settings.tilt);

    tiltActive = std::abs (settings.tilt) > 0.001f;
    highPassActive = static_cast<double> (settings.highPassHz) > bottomLimitHz;
    lowPassActive = static_cast<double> (settings.lowPassHz) < topLimitHz;

    for (auto& state : channels)
    {
        // The shelves are set even when the tilt is at zero, so the coefficients are current when it moves.
        state.lowShelf.setLowShelf (sampleRate, tiltPivotHz, -tiltDb);
        state.highShelf.setHighShelf (sampleRate, tiltPivotHz, tiltDb);
        state.highPass.setHighpass (sampleRate, static_cast<double> (settings.highPassHz), resonanceQ);
        state.lowPass.setLowpass (sampleRate, static_cast<double> (settings.lowPassHz), resonanceQ);
    }
}

void TapeFilter::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    const auto numSamples = buffer.getNumSamples();
    const auto channelsHere = juce::jmin (buffer.getNumChannels(), 2);

    for (int ch = 0; ch < channelsHere; ++ch)
    {
        auto& state = channels[ch];
        auto* data = buffer.getWritePointer (ch);

        for (int n = 0; n < numSamples; ++n)
        {
            auto x = data[n];

            if (tiltActive)
                x = state.highShelf.process (state.lowShelf.process (x));

            if (highPassActive)
                x = state.highPass.process (x);

            if (lowPassActive)
                x = state.lowPass.process (x);

            data[n] = x;
        }
    }
}

} // namespace hordak::dsp
