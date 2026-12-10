#include "OutputProtection.h"

#include <algorithm>
#include <cmath>

namespace hordak::dsp
{

namespace
{
    constexpr double lookaheadSeconds = 0.001;      // 1 ms of lookahead
    constexpr double releaseSeconds = 0.1;          // the recovery towards unity gain, about 100 ms
    constexpr double rampSeconds = 0.02;            // the on and off fade
    constexpr float ceiling = 1.0f;                 // 0 dBFS
}

void OutputProtection::prepare (double sampleRate, int newMaxBlockSize, int newNumChannels)
{
    juce::ignoreUnused (newNumChannels);

    maxBlockSize = juce::jmax (1, newMaxBlockSize);
    lookaheadSamples = juce::jmax (1, juce::roundToInt (lookaheadSeconds * sampleRate));
    ringSize = lookaheadSamples + 1;

    gainRing.assign (static_cast<size_t> (ringSize), 1.0f);
    ringHead = 0;

    slopes.resize (static_cast<size_t> (lookaheadSamples + 1));

    for (int d = 0; d <= lookaheadSamples; ++d)
        slopes[static_cast<size_t> (d)] = static_cast<float> (d) / static_cast<float> (lookaheadSamples);

    gain = 1.0f;
    releaseCoefficient = static_cast<float> (std::exp (-1.0 / (releaseSeconds * sampleRate)));

    delay.prepare (2, lookaheadSamples);
    delay.setDelay (lookaheadSamples);

    delayed.setSize (2, maxBlockSize, false, true, false);

    amount.reset (sampleRate, rampSeconds);
    amount.setCurrentAndTargetValue (targetOn ? 1.0f : 0.0f);
}

void OutputProtection::reset()
{
    delay.reset();
    std::fill (gainRing.begin(), gainRing.end(), 1.0f);
    ringHead = 0;
    gain = 1.0f;
    amount.setCurrentAndTargetValue (amount.getTargetValue());
}

void OutputProtection::setEnabled (bool shouldBeOn) noexcept
{
    // Retarget only on a change, because a new target restarts the fade.
    if (shouldBeOn == targetOn)
        return;

    targetOn = shouldBeOn;
    amount.setTargetValue (shouldBeOn ? 1.0f : 0.0f);
}

void OutputProtection::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numSamples = buffer.getNumSamples();
    const int channels = juce::jmin (buffer.getNumChannels(), 2);

    jassert (numSamples <= maxBlockSize);

    // The input, delayed by the lookahead. The gain is applied to this, so each gain value meets the peak it was
    // computed for.
    for (int ch = 0; ch < channels; ++ch)
        delayed.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    delay.process (delayed, channels, numSamples);

    for (int n = 0; n < numSamples; ++n)
    {
        // The peak of this input sample over the channels, read before the output overwrites it. It sets the gain
        // that is needed when this sample comes out, lookaheadSamples later.
        float peak = 0.0f;

        for (int ch = 0; ch < channels; ++ch)
            peak = juce::jmax (peak, std::abs (buffer.getSample (ch, n)));

        const auto required = peak > ceiling ? ceiling / peak : 1.0f;
        gainRing[static_cast<size_t> (ringHead)] = required;

        // The gain may not exceed, at any sample of the window, the line from unity at d samples before the peak to the
        // required gain at the peak. The lowest line is the target, so the gain is at or below the required gain when
        // the peak comes out.
        float target = 1.0f;

        for (int d = 1; d <= lookaheadSamples; ++d)
        {
            int index = ringHead - d;

            if (index < 0)
                index += ringSize;

            const auto line = 1.0f - (1.0f - gainRing[static_cast<size_t> (index)]) * slopes[static_cast<size_t> (d)];
            target = juce::jmin (target, line);
        }

        // The gain falls at once to the target, and recovers towards unity only at the release rate.
        const auto recovered = 1.0f - (1.0f - gain) * releaseCoefficient;
        gain = juce::jmin (target, recovered);

        ringHead = (ringHead + 1 == ringSize) ? 0 : ringHead + 1;

        // The fade: 0 is the delayed input, bit for bit, and 1 is the limited signal.
        const auto weight = amount.getNextValue();

        for (int ch = 0; ch < channels; ++ch)
        {
            const auto clean = delayed.getSample (ch, n);
            const auto limited = clean * gain;

            if (weight >= 1.0f)
                buffer.setSample (ch, n, limited);
            else if (weight <= 0.0f)
                buffer.setSample (ch, n, clean);
            else
                buffer.setSample (ch, n, clean + weight * (limited - clean));
        }
    }
}

} // namespace hordak::dsp
