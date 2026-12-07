#include "ModulationEngine.h"

namespace hordak::dsp
{

void SmoothRandom::prepare (double newSampleRate, double rateHz, std::uint32_t seed) noexcept
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    initialSeed = seed;
    setRate (rateHz);
    reset();
}

void SmoothRandom::setRate (double rateHz) noexcept
{
    increment = juce::jlimit (0.01, 50.0, rateHz) / sampleRate;
}

void SmoothRandom::reset() noexcept
{
    rng.setSeed (initialSeed);
    progress = 0.0;
    previous = 0.0f;
    target = rng.bipolar();
}

float SmoothRandom::next() noexcept
{
    progress += increment;

    if (progress >= 1.0)
    {
        progress -= 1.0;
        previous = target;
        target = rng.bipolar();
    }

    // Smoothstep: zero slope at both ends of a segment, so the value never kinks.
    const auto p = static_cast<float> (progress);
    const auto s = p * p * (3.0f - 2.0f * p);
    return previous + (target - previous) * s;
}

} // namespace hordak::dsp
