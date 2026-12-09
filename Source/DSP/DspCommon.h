#pragma once

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace hordak::dsp
{

//==============================================================================
// Deterministic random source (xorshift32). Each module owns one, seeded in its
// constructor, so the same settings give the same result. Not for cryptography.
class Rng
{
public:
    explicit Rng (std::uint32_t seed = 0x9E3779B9u) noexcept
        : state (seed != 0u ? seed : 1u)
    {
    }

    void setSeed (std::uint32_t seed) noexcept
    {
        state = seed != 0u ? seed : 1u;
    }

    std::uint32_t nextUInt() noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    // Uniform in [0, 1).
    float uniform() noexcept
    {
        return static_cast<float> (nextUInt() >> 8) * (1.0f / 16777216.0f);
    }

    // Uniform in [-1, 1).
    float bipolar() noexcept
    {
        return 2.0f * uniform() - 1.0f;
    }

    // True with probability p.
    bool chance (float p) noexcept
    {
        return uniform() < p;
    }

private:
    std::uint32_t state;
};

//==============================================================================
// One-pole lowpass: y += a * (x - y), with a set from the cutoff frequency.
class OnePoleLowpass
{
public:
    void setCutoff (double sampleRate, double cutoffHz) noexcept
    {
        const auto hz = juce::jlimit (1.0, 0.45 * sampleRate, cutoffHz);
        coefficient = static_cast<float> (1.0 - std::exp (-juce::MathConstants<double>::twoPi * hz / sampleRate));
    }

    float process (float x) noexcept
    {
        state += coefficient * (x - state);
        return state;
    }

    void reset() noexcept
    {
        state = 0.0f;
    }

private:
    float coefficient = 1.0f;
    float state = 0.0f;
};

//==============================================================================
// One-pole highpass: the input minus its lowpass.
class OnePoleHighpass
{
public:
    void setCutoff (double sampleRate, double cutoffHz) noexcept
    {
        lowpass.setCutoff (sampleRate, cutoffHz);
    }

    float process (float x) noexcept
    {
        return x - lowpass.process (x);
    }

    void reset() noexcept
    {
        lowpass.reset();
    }

private:
    OnePoleLowpass lowpass;
};

//==============================================================================
// Second-order (12 dB/octave) biquad from the RBJ cookbook, direct form I.
// One instance per channel.
class Biquad
{
public:
    void setLowpass (double sampleRate, double cutoffHz, double q = 0.70710678) noexcept
    {
        const auto w0 = juce::MathConstants<double>::twoPi * clampCutoff (sampleRate, cutoffHz) / sampleRate;
        const auto cosW = std::cos (w0);
        const auto alpha = std::sin (w0) / (2.0 * q);
        const auto a0 = 1.0 + alpha;

        setCoefficients ((1.0 - cosW) * 0.5 / a0, (1.0 - cosW) / a0, (1.0 - cosW) * 0.5 / a0,
                         -2.0 * cosW / a0, (1.0 - alpha) / a0);
    }

    void setHighpass (double sampleRate, double cutoffHz, double q = 0.70710678) noexcept
    {
        const auto w0 = juce::MathConstants<double>::twoPi * clampCutoff (sampleRate, cutoffHz) / sampleRate;
        const auto cosW = std::cos (w0);
        const auto alpha = std::sin (w0) / (2.0 * q);
        const auto a0 = 1.0 + alpha;

        setCoefficients ((1.0 + cosW) * 0.5 / a0, -(1.0 + cosW) / a0, (1.0 + cosW) * 0.5 / a0,
                         -2.0 * cosW / a0, (1.0 - alpha) / a0);
    }

    // Peaking band: a bell of gainDb around centreHz, as in the RBJ cookbook. Zero gain is a flat response.
    void setPeak (double sampleRate, double centreHz, double q, double gainDb) noexcept
    {
        const auto w0 = juce::MathConstants<double>::twoPi * clampCutoff (sampleRate, centreHz) / sampleRate;
        const auto cosW = std::cos (w0);
        const auto alpha = std::sin (w0) / (2.0 * q);
        const auto a = std::pow (10.0, gainDb / 40.0);
        const auto a0 = 1.0 + alpha / a;

        setCoefficients ((1.0 + alpha * a) / a0, -2.0 * cosW / a0, (1.0 - alpha * a) / a0,
                         -2.0 * cosW / a0, (1.0 - alpha / a) / a0);
    }

    // Shelves with a slope of 1, as in the RBJ cookbook. A low shelf has gainDb at DC and half of it at cornerHz.
    // The high shelf is its mirror image, so a low and a high shelf at the same corner make a tilt that is flat there.
    void setLowShelf (double sampleRate, double cornerHz, double gainDb) noexcept
    {
        const auto w0 = juce::MathConstants<double>::twoPi * clampCutoff (sampleRate, cornerHz) / sampleRate;
        const auto cosW = std::cos (w0);
        const auto a = std::pow (10.0, gainDb / 40.0);
        const auto twoSqrtAAlpha = std::sqrt (2.0 * a) * std::sin (w0);     // 2 sqrt(A) alpha, with alpha = sin(w0) / sqrt(2)
        const auto a0 = (a + 1.0) + (a - 1.0) * cosW + twoSqrtAAlpha;

        setCoefficients (a * ((a + 1.0) - (a - 1.0) * cosW + twoSqrtAAlpha) / a0,
                         2.0 * a * ((a - 1.0) - (a + 1.0) * cosW) / a0,
                         a * ((a + 1.0) - (a - 1.0) * cosW - twoSqrtAAlpha) / a0,
                         -2.0 * ((a - 1.0) + (a + 1.0) * cosW) / a0,
                         ((a + 1.0) + (a - 1.0) * cosW - twoSqrtAAlpha) / a0);
    }

    void setHighShelf (double sampleRate, double cornerHz, double gainDb) noexcept
    {
        const auto w0 = juce::MathConstants<double>::twoPi * clampCutoff (sampleRate, cornerHz) / sampleRate;
        const auto cosW = std::cos (w0);
        const auto a = std::pow (10.0, gainDb / 40.0);
        const auto twoSqrtAAlpha = std::sqrt (2.0 * a) * std::sin (w0);
        const auto a0 = (a + 1.0) - (a - 1.0) * cosW + twoSqrtAAlpha;

        setCoefficients (a * ((a + 1.0) + (a - 1.0) * cosW + twoSqrtAAlpha) / a0,
                         -2.0 * a * ((a - 1.0) + (a + 1.0) * cosW) / a0,
                         a * ((a + 1.0) + (a - 1.0) * cosW - twoSqrtAAlpha) / a0,
                         2.0 * ((a - 1.0) - (a + 1.0) * cosW) / a0,
                         ((a + 1.0) - (a - 1.0) * cosW - twoSqrtAAlpha) / a0);
    }

    float process (float x) noexcept
    {
        const auto y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1;
        x1 = x;
        y2 = y1;
        y1 = y;
        return y;
    }

    void reset() noexcept
    {
        x1 = x2 = y1 = y2 = 0.0f;
    }

private:
    static double clampCutoff (double sampleRate, double hz) noexcept
    {
        return juce::jlimit (1.0, 0.45 * sampleRate, hz);
    }

    void setCoefficients (double nb0, double nb1, double nb2, double na1, double na2) noexcept
    {
        b0 = static_cast<float> (nb0);
        b1 = static_cast<float> (nb1);
        b2 = static_cast<float> (nb2);
        a1 = static_cast<float> (na1);
        a2 = static_cast<float> (na2);
    }

    float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
    float x1 = 0.0f, x2 = 0.0f, y1 = 0.0f, y2 = 0.0f;
};

//==============================================================================
// Integer-sample delay line. Storage is allocated in prepare() only.
class SampleDelay
{
public:
    void prepare (int numChannels, int maxDelaySamples)
    {
        capacity = juce::jmax (2, maxDelaySamples + 1);
        rings.assign (static_cast<size_t> (juce::jmax (1, numChannels)),
                      std::vector<float> (static_cast<size_t> (capacity), 0.0f));
        writeIndices.assign (rings.size(), 0);
        delay = 0;
    }

    void setDelay (int samples) noexcept
    {
        delay = juce::jlimit (0, capacity - 1, samples);
    }

    int getDelay() const noexcept
    {
        return delay;
    }

    void reset() noexcept
    {
        for (auto& ring : rings)
            std::fill (ring.begin(), ring.end(), 0.0f);

        std::fill (writeIndices.begin(), writeIndices.end(), 0);
    }

    // Delays the first numChannels channels of the buffer in place. Real-time safe.
    void process (juce::AudioBuffer<float>& buffer, int numChannels, int numSamples) noexcept
    {
        if (delay == 0)
            return;

        const auto channelsToDo = juce::jmin (numChannels, buffer.getNumChannels(), static_cast<int> (rings.size()));

        for (int ch = 0; ch < channelsToDo; ++ch)
        {
            auto& ring = rings[static_cast<size_t> (ch)];
            auto& writeIndex = writeIndices[static_cast<size_t> (ch)];
            auto* data = buffer.getWritePointer (ch);

            for (int n = 0; n < numSamples; ++n)
            {
                auto readIndex = writeIndex - delay;

                if (readIndex < 0)
                    readIndex += capacity;

                const auto in = data[n];
                data[n] = ring[static_cast<size_t> (readIndex)];
                ring[static_cast<size_t> (writeIndex)] = in;

                if (++writeIndex == capacity)
                    writeIndex = 0;
            }
        }
    }

private:
    std::vector<std::vector<float>> rings;
    std::vector<int> writeIndices;
    int capacity = 2;
    int delay = 0;
};

} // namespace hordak::dsp
