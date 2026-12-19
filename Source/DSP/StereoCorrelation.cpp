#include "StereoCorrelation.h"

#include <cmath>

namespace hordak::dsp
{

namespace
{
// A mean square below this is silence: it is -100 dBFS RMS.
constexpr double silencePower = 1.0e-10;
}

void StereoCorrelation::prepare (double newSampleRate) noexcept
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    reset();
}

void StereoCorrelation::reset() noexcept
{
    meanLeftRight = 0.0;
    meanLeftSquare = 0.0;
    meanRightSquare = 0.0;
    correlation.store (0.0f, std::memory_order_relaxed);
}

void StereoCorrelation::process (const juce::AudioBuffer<float>& buffer, int numSamples) noexcept
{
    numSamples = juce::jmin (numSamples, buffer.getNumSamples());

    if (numSamples <= 0 || buffer.getNumChannels() == 0)
        return;

    const auto* left = buffer.getReadPointer (0);
    const auto* right = buffer.getReadPointer (buffer.getNumChannels() > 1 ? 1 : 0);
    const auto count = static_cast<double> (numSamples);

    double sumLeftRight = 0.0;
    double sumLeftSquare = 0.0;
    double sumRightSquare = 0.0;

    for (int i = 0; i < numSamples; ++i)
    {
        const auto l = static_cast<double> (left[i]);
        const auto r = static_cast<double> (right[i]);
        sumLeftRight += l * r;
        sumLeftSquare += l * l;
        sumRightSquare += r * r;
    }

    // A block in which both channels are silent clears the averages, so the reading is 0 at once and the next sound starts afresh.
    if (sumLeftSquare / count < silencePower && sumRightSquare / count < silencePower)
    {
        reset();
        return;
    }

    // The blend grows with the length of the block, so the averages take the same time whatever the block size.
    const auto blend = 1.0 - std::exp (-count / (averagingSeconds * sampleRate));
    meanLeftRight += blend * (sumLeftRight / count - meanLeftRight);
    meanLeftSquare += blend * (sumLeftSquare / count - meanLeftSquare);
    meanRightSquare += blend * (sumRightSquare / count - meanRightSquare);

    auto reading = 0.0f;

    if (meanLeftSquare > silencePower && meanRightSquare > silencePower)
        reading = static_cast<float> (juce::jlimit (-1.0, 1.0, meanLeftRight / std::sqrt (meanLeftSquare * meanRightSquare)));

    correlation.store (reading, std::memory_order_relaxed);
}

float StereoCorrelation::getCorrelation() const noexcept
{
    return correlation.load (std::memory_order_relaxed);
}

} // namespace hordak::dsp
