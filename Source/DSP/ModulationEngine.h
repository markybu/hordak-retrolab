#pragma once

#include "DspCommon.h"

namespace hordak::dsp
{

//==============================================================================
// Smooth random values between -1 and 1. A new random target is drawn every 1 / rateHz seconds, and the value
// moves to it along a smoothstep curve, so the result has no corners and no steps. The tape section uses it for
// the slow changes: the wobble of the reels, drift, and level variation.
//
// Deterministic: reset() restarts the sequence from the seed, so the same settings always give the same result.
// Allocation-free after prepare().
class SmoothRandom
{
public:
    // Sets the sample rate, the rate of new targets in Hz, and the seed. Not real-time safe.
    void prepare (double newSampleRate, double rateHz, std::uint32_t seed) noexcept;

    // Changes the rate of new targets. Takes effect at the next segment.
    void setRate (double rateHz) noexcept;

    // Restarts the sequence from the seed.
    void reset() noexcept;

    // The next value, in [-1, 1]. Real-time safe.
    float next() noexcept;

private:
    double sampleRate = 44100.0;
    double increment = 0.0;     // progress through a segment, per sample
    double progress = 0.0;      // 0 to 1 within the current segment
    float previous = 0.0f;
    float target = 0.0f;
    std::uint32_t initialSeed = 1u;
    Rng rng;
};

} // namespace hordak::dsp
