#include "WowFlutter.h"

#include <algorithm>
#include <cmath>

namespace hordak::dsp
{

namespace
{
    constexpr double centreDelayMs = 5.0;          // the delay the module sits on. It is the latency the module reports
    constexpr double maxWowPitch = 0.006;          // the peak pitch change of the wow at full depth, before randomness
    constexpr double maxFlutterPitch = 0.003;      // and of the flutter
    constexpr double maxWowSwingMs = 2.0;          // caps the swing at slow rates, where the same pitch change needs a long swing
    constexpr double maxFlutterSwingMs = 0.5;
    constexpr double minWowRateHz = 0.05;          // the limits of the wow rate when Sync is off
    constexpr double maxWowRateHz = 10.0;
    constexpr double flutterPerWow = 8.0;          // with Sync on, the flutter runs at eight times the wow
    constexpr double minTempoBpm = 20.0;
    constexpr double maxTempoBpm = 300.0;
    constexpr double minFlutterRateHz = 0.1;
    constexpr double maxFlutterRateHz = 50.0;
    constexpr double minDelaySamples = 4.0;        // the read stays at least this far behind the write
    constexpr double wowWanderHz = 0.3;            // the random depth of the wow changes at this rate
    constexpr double flutterWanderHz = 2.5;        // and the random depth of the flutter at this one
    constexpr double depthPerRandomness = 0.5;     // at full randomness the depth moves by up to half its value either way

    // The length of one wow cycle in beats, for each choice. The names in ParameterLayout.cpp follow the same order.
    constexpr double lengthBeats[wowFlutterLengthCount] { 0.5, 1.0, 2.0, 4.0, 8.0 };

    constexpr std::uint32_t wowSeed = 0x5F0A1BCDu;
    constexpr std::uint32_t flutterSeed = 0x2C7E9301u;

    // A seed for one side's wander, so the two sides are independent.
    std::uint32_t sideSeed (std::uint32_t base, int side) noexcept
    {
        return base ^ (0x9E3779B9u * static_cast<std::uint32_t> (side + 1));
    }

    int centreDelayFor (double sampleRate) noexcept
    {
        return juce::roundToInt (centreDelayMs * 0.001 * sampleRate);
    }

    // Four-point Hermite interpolation at fraction t between x0 and x1. At t = 0 it returns x0 exactly,
    // so a delay of a whole number of samples comes out bit-exact.
    float hermite (float xm1, float x0, float x1, float x2, float t) noexcept
    {
        const auto c1 = 0.5f * (x1 - xm1);
        const auto c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const auto c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);

        return ((c3 * t + c2) * t + c1) * t + x0;
    }

    // The sample `delay` samples behind the write position. The line length is a power of two, so the index wraps with a mask.
    float readDelayed (const std::vector<float>& line, int mask, int writeAt, double delay) noexcept
    {
        auto position = static_cast<double> (writeAt) - delay;

        if (position < 0.0)
            position += static_cast<double> (mask + 1);

        const auto whole = static_cast<int> (std::floor (position));
        const auto fraction = static_cast<float> (position - static_cast<double> (whole));

        const auto before = line[static_cast<size_t> ((whole + mask) & mask)];
        const auto at = line[static_cast<size_t> (whole & mask)];
        const auto after = line[static_cast<size_t> ((whole + 1) & mask)];
        const auto twoAfter = line[static_cast<size_t> ((whole + 2) & mask)];

        return hermite (before, at, after, twoAfter, fraction);
    }

    // The delay of one side: the centre, moved by the wow and the flutter, and kept inside the line.
    double sideDelay (double centre, double wowOffset, double flutterOffset, double maxDelay) noexcept
    {
        return juce::jlimit (minDelaySamples, maxDelay, centre + wowOffset + flutterOffset);
    }
}

void WowFlutter::onPrepare()
{
    // The processing is set up for one or two channels, and the per-side state has two slots.
    jassert (numChannels >= 1 && numChannels <= 2);

    centreSamples = centreDelayFor (sampleRate);

    int capacity = 1;

    while (capacity < 2 * centreSamples + 8)
        capacity <<= 1;

    lineMask = capacity - 1;

    for (auto& line : lines)
        line.assign (static_cast<size_t> (capacity), 0.0f);

    wowCommonWander.prepare (sampleRate, wowWanderHz, wowSeed);
    flutterCommonWander.prepare (sampleRate, flutterWanderHz, flutterSeed);

    for (int side = 0; side < 2; ++side)
    {
        wowSideWander[side].prepare (sampleRate, wowWanderHz, sideSeed (wowSeed, side));
        flutterSideWander[side].prepare (sampleRate, flutterWanderHz, sideSeed (flutterSeed, side));
    }

    updateDerived();
    resetState();
}

void WowFlutter::onReset()
{
    resetState();
}

int WowFlutter::computeLatencySamples() const
{
    return centreDelayFor (sampleRate);
}

void WowFlutter::setSettings (const WowFlutterSettings& newSettings) noexcept
{
    setEnabled (newSettings.enabled);
    settings = newSettings;
    updateDerived();
}

void WowFlutter::resetState() noexcept
{
    for (auto& line : lines)
        std::fill (line.begin(), line.end(), 0.0f);

    writeIndex = 0;
    wowPhase = 0.0;
    flutterPhase = 0.0;

    wowCommonWander.reset();
    flutterCommonWander.reset();

    for (int side = 0; side < 2; ++side)
    {
        wowSideWander[side].reset();
        flutterSideWander[side].reset();
    }
}

void WowFlutter::updateDerived() noexcept
{
    if (settings.sync)
    {
        const auto tempo = juce::jlimit (minTempoBpm, maxTempoBpm, static_cast<double> (settings.tempoBpm));
        const auto beats = lengthBeats[juce::jlimit (0, wowFlutterLengthCount - 1, settings.lengthIndex)];

        wowRateHz = tempo / 60.0 / beats;
        flutterRateHz = flutterPerWow * wowRateHz;
    }
    else
    {
        wowRateHz = juce::jlimit (minWowRateHz, maxWowRateHz, settings.freeWowRateHz);
        flutterRateHz = juce::jlimit (minFlutterRateHz, maxFlutterRateHz, static_cast<double> (settings.flutterRateHz));
    }

    // A pitch change p (a fraction) at frequency f needs a delay swing of p / (2 pi f) seconds. Setting the swing this
    // way keeps the pitch change at its depth at any rate. The swing is capped, because at slow rates it would grow
    // past the centre delay.
    const auto twoPi = juce::MathConstants<double>::twoPi;
    const auto wowSeconds = static_cast<double> (settings.wowDepth) * maxWowPitch / (twoPi * wowRateHz);
    const auto flutterSeconds = static_cast<double> (settings.flutterDepth) * maxFlutterPitch / (twoPi * flutterRateHz);

    wowSwingSamples = juce::jmin (wowSeconds, maxWowSwingMs * 0.001) * sampleRate;
    flutterSwingSamples = juce::jmin (flutterSeconds, maxFlutterSwingMs * 0.001) * sampleRate;
}

void WowFlutter::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    const auto numSamples = buffer.getNumSamples();
    const auto channelsHere = juce::jmin (buffer.getNumChannels(), 2);

    auto* left = buffer.getWritePointer (0);
    auto* right = channelsHere > 1 ? buffer.getWritePointer (1) : nullptr;

    const auto twoPi = juce::MathConstants<double>::twoPi;
    const auto centre = static_cast<double> (centreSamples);
    const auto maxDelay = 2.0 * centre - minDelaySamples;
    const auto correlation = static_cast<double> (juce::jlimit (0.0f, 1.0f, settings.stereoCorrelation));
    const auto sharedWeight = std::sqrt (correlation);          // the two weights keep the mix at unit variance
    const auto ownWeight = std::sqrt (1.0 - correlation);
    const auto depthPerUnit = depthPerRandomness * static_cast<double> (settings.randomness);
    const auto wowStep = wowRateHz / sampleRate;
    const auto flutterStep = flutterRateHz / sampleRate;

    for (int n = 0; n < numSamples; ++n)
    {
        wowPhase += wowStep;
        flutterPhase += flutterStep;

        if (wowPhase >= 1.0)
            wowPhase -= 1.0;

        if (flutterPhase >= 1.0)
            flutterPhase -= 1.0;

        const auto wowSine = std::sin (twoPi * wowPhase);
        const auto flutterSine = std::sin (twoPi * flutterPhase);

        const auto commonWow = static_cast<double> (wowCommonWander.next());
        const auto commonFlutter = static_cast<double> (flutterCommonWander.next());

        // Each side's depth wanders around 1. The shared and the own parts are mixed by the correlation.
        const auto wowDepthLeft = 1.0 + depthPerUnit * (sharedWeight * commonWow + ownWeight * static_cast<double> (wowSideWander[0].next()));
        const auto flutterDepthLeft = 1.0 + depthPerUnit * (sharedWeight * commonFlutter + ownWeight * static_cast<double> (flutterSideWander[0].next()));
        const auto wowDepthRight = 1.0 + depthPerUnit * (sharedWeight * commonWow + ownWeight * static_cast<double> (wowSideWander[1].next()));
        const auto flutterDepthRight = 1.0 + depthPerUnit * (sharedWeight * commonFlutter + ownWeight * static_cast<double> (flutterSideWander[1].next()));

        const auto leftDelay = sideDelay (centre,
                                          wowSwingSamples * wowSine * wowDepthLeft,
                                          flutterSwingSamples * flutterSine * flutterDepthLeft,
                                          maxDelay);
        const auto inputLeft = left[n];
        left[n] = readDelayed (lines[0], lineMask, writeIndex, leftDelay);
        lines[0][static_cast<size_t> (writeIndex)] = inputLeft;

        if (right != nullptr)
        {
            const auto rightDelay = sideDelay (centre,
                                               wowSwingSamples * wowSine * wowDepthRight,
                                               flutterSwingSamples * flutterSine * flutterDepthRight,
                                               maxDelay);
            const auto inputRight = right[n];
            right[n] = readDelayed (lines[1], lineMask, writeIndex, rightDelay);
            lines[1][static_cast<size_t> (writeIndex)] = inputRight;
        }

        writeIndex = (writeIndex + 1) & lineMask;
    }
}

} // namespace hordak::dsp
