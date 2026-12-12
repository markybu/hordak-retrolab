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

//==============================================================================
// Envelope follower for the input level, used by the Envelope Follow control. It takes the peak of each block in dB and
// maps it to 0 to 1 as (dB + 60) / 60, clamped: silence and anything at or below -60 dB give 0, and 0 dB gives 1.
// The mapped level is followed with a 5 ms attack and a 200 ms release. Each block is one step, and the time constants
// are applied over the block's own length, so the envelope runs at the same speed whatever the block size.
class EnvelopeFollower
{
public:
    // Sets the sample rate and clears the level. Not real-time safe.
    void prepare (double newSampleRate) noexcept;

    // Clears the level. Real-time safe.
    void reset() noexcept;

    // The peak of a block of numSamples samples, in dB, in; the envelope, 0 to 1, out. Real-time safe.
    float process (float peakDb, int numSamples) noexcept;

    float getValue() const noexcept { return level; }

private:
    double sampleRate = 44100.0;
    float level = 0.0f;
};

} // namespace hordak::dsp
