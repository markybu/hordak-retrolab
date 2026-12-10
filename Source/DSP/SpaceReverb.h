#pragma once

#include "ModuleBase.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace hordak::dsp
{

//==============================================================================
// The space types, in the order of the master specification (Docs/PARAMETERS.md). The spring and the tape echo
// types are approximations of those ideas, not models of any hardware.
enum class SpaceType : int
{
    smallRoom = 0,
    vintagePlate,
    springInspired,
    hall,
    tapeEchoAmbience,
    loFiRoom,
    darkSpace,
    count
};

//==============================================================================
// Plain values for the space. Percentages are fractions, and the pre-delay is in milliseconds.
struct SpaceSettings
{
    bool enabled = false;
    SpaceType type = SpaceType::vintagePlate;
    float size = 0.5f;          // 0 to 1: scales the line lengths from 0.5 to 1.5 times the type's base
    float decay = 0.5f;         // 0 to 1: the reverberation time, 0.4 s at zero and 10 s at one, before the type's factor
    float preDelayMs = 10.0f;   // 0 to 250 ms: the gap before the reverberation starts
    float damping = 0.4f;       // 0 to 1: how much of the highs each reflection loses
    float diffusion = 0.7f;     // 0 to 1: how much the reflections are smeared. At zero the allpass stages are skipped.
    float tone = 0.5f;          // 0 to 1: a lowpass on the wet, from 800 Hz at zero to 20 kHz at one, on a log scale
    float width = 1.0f;         // a factor, 0 to 2: 0 is mono and 1 leaves the reverberation as it is
    float wet = 0.3f;           // 0 to 1
    float dry = 1.0f;           // 0 to 1
    float ducking = 0.0f;       // 0 to 1: up to 18 dB less wet while the input is loud
};

//==============================================================================
// A delay line whose length glides toward a target, so that a change of size or pre-delay does not click. Storage is
// allocated in prepare() only. Reads interpolate linearly between two samples. A delay is from 1 to capacity - 2 samples.
class GlidingDelay
{
public:
    void prepare (int maxDelaySamples, double sampleRate, double glideSeconds)
    {
        buffer.assign (static_cast<size_t> (juce::jmax (4, maxDelaySamples + 4)), 0.0f);
        capacity = static_cast<int> (buffer.size());
        glideCoefficient = 1.0 - std::exp (-1.0 / juce::jmax (1.0, glideSeconds * sampleRate));
        reset();
    }

    // Clears the line and snaps the length to the target.
    void reset() noexcept
    {
        std::fill (buffer.begin(), buffer.end(), 0.0f);
        writeIndex = 0;
        length = target;
    }

    // Clamped, so every read stays inside the storage and at least one sample back.
    void setTarget (double samples) noexcept
    {
        target = juce::jlimit (1.0, static_cast<double> (capacity - 2), samples);
    }

    double getTarget() const noexcept
    {
        return target;
    }

    // The value written delaySamples ago. Called before write(), it is the value one sample back for a delay of 1.
    float readAt (double delaySamples) const noexcept
    {
        auto position = static_cast<double> (writeIndex) - delaySamples;

        if (position < 0.0)
            position += static_cast<double> (capacity);

        // A position just below zero, such as -2e-13 from a length a hair above an integer, rounds up to exactly the
        // capacity when the capacity is added. Without this second test the read below would be one past the end.
        if (position >= static_cast<double> (capacity))
            position -= static_cast<double> (capacity);

        const auto first = static_cast<int> (position);
        const auto second = first + 1 == capacity ? 0 : first + 1;
        const auto fraction = static_cast<float> (position - static_cast<double> (first));
        const auto a = buffer[static_cast<size_t> (first)];
        const auto b = buffer[static_cast<size_t> (second)];

        return a + fraction * (b - a);
    }

    // The value at the current length, which glides toward the target.
    float read() const noexcept
    {
        return readAt (length);
    }

    // Stores the value, advances the write position and moves the length one step toward the target.
    void write (float value) noexcept
    {
        buffer[static_cast<size_t> (writeIndex)] = value;

        if (++writeIndex == capacity)
            writeIndex = 0;

        length += glideCoefficient * (target - length);
    }

private:
    std::vector<float> buffer;
    int capacity = 4;
    int writeIndex = 0;
    double length = 1.0;
    double target = 1.0;
    double glideCoefficient = 1.0;
};

//==============================================================================
// Space, a ModuleBase: a Freeverb-style reverberator with eight damped combs and four allpass stages per channel. The
// input is the mono sum after a pre-delay, and the right channel's lines are a little longer, so the two sides differ.
// A type sets the size, the damping, the decay, the dispersion, an echo layer and a lowpass. After the reverberator come
// the echo layer, the tone lowpass, the width (mid and side), the ducking and the dry and wet gains. The module adds no
// latency. A stage that is off is not run at all.
class SpaceReverb final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const SpaceSettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    static constexpr int numCombs = 8;
    static constexpr int numAllpasses = 4;

    struct Comb
    {
        GlidingDelay line;
        float feedback = 0.0f;
        float level = 1.0f;
        float dampState = 0.0f;
    };

    struct ChannelState
    {
        Comb combs[numCombs];
        GlidingDelay allpasses[numAllpasses];
        Biquad tone;
    };

    static float processComb (Comb& comb, float input, float damp) noexcept;
    static float processAllpass (GlidingDelay& allpass, float input, float feedback) noexcept;

    void updateDerived() noexcept;

    SpaceSettings settings;
    ChannelState channels[2];
    GlidingDelay preDelay;
    GlidingDelay echoLine;
    OnePoleLowpass echoLowpass;
    float dampCoefficient = 0.0f;
    float allpassFeedback = 0.0f;
    float duckAttack = 0.0f;
    float duckRelease = 0.0f;
    float duckEnvelope = 0.0f;
    bool allpassActive = false;
    bool toneActive = false;
    bool echoActive = false;
};

} // namespace hordak::dsp
