#include "ModulationEngine.h"

#include <cmath>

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

namespace
{
    constexpr double envelopeAttackSeconds = 0.005;     // a rise reaches 63 % of a step in 5 ms
    constexpr double envelopeReleaseSeconds = 0.200;    // a fall reaches 63 % of a step in 200 ms
    constexpr float envelopeFloorDb = -60.0f;           // the level that maps to 0
    constexpr float envelopeRangeDb = 60.0f;            // the range from the floor to 0 dB, which maps to 1
}

void EnvelopeFollower::prepare (double newSampleRate) noexcept
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    reset();
}

void EnvelopeFollower::reset() noexcept
{
    level = 0.0f;
}

float EnvelopeFollower::process (float peakDb, int numSamples) noexcept
{
    const auto target = juce::jlimit (0.0f, 1.0f, (peakDb - envelopeFloorDb) / envelopeRangeDb);
    const auto seconds = target > level ? envelopeAttackSeconds : envelopeReleaseSeconds;
    const auto blockSamples = static_cast<double> (juce::jmax (1, numSamples));
    const auto coefficient = static_cast<float> (1.0 - std::exp (-blockSamples / (seconds * sampleRate)));

    level += coefficient * (target - level);
    return level;
}

} // namespace hordak::dsp
