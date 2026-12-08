#include "TapeStop.h"

#include <algorithm>
#include <cmath>

namespace hordak::dsp
{

namespace
{
    constexpr double restDelayMs = 2.0;              // the latency reported, and the read point's distance at rest
    constexpr double beatsPerBar = 4.0;
    constexpr double minTempoBpm = 60.0;             // the stop length is taken at a tempo between these two limits
    constexpr double maxTempoBpm = 300.0;
    constexpr double fallbackTempoBpm = 120.0;       // SignalChain sends this when the host gives no tempo
    constexpr double longestBars = 8.0;              // the longest stop, at the slowest tempo, sets the buffer size
    constexpr double maxRestartSeconds = 0.5;        // the restart takes this long, or the stop's length if that is shorter
    constexpr double fadeBelowSpeed = 0.1;           // the output is faded only when the speed is below this
    constexpr double crossfadeSeconds = 0.02;        // the read point's jump is crossfaded over this time
    constexpr double spareSeconds = 1.0;             // the read point is moved back this far from the buffer's reach

    constexpr double lengthBars[tapeStopLengthCount] { 8.0, 4.0, 2.0, 1.0, 0.5, 0.25 };

    // Four-point Hermite interpolation, as in WowFlutter. At t = 0 it returns x0 exactly.
    float hermite (float xm1, float x0, float x1, float x2, float t) noexcept
    {
        const auto c1 = 0.5f * (x1 - xm1);
        const auto c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const auto c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);

        return ((c3 * t + c2) * t + c1) * t + x0;
    }

    // An index that may be one step outside the ring, brought back inside it.
    int wrapIndex (int index, int ringSize) noexcept
    {
        if (index < 0)
            return index + ringSize;

        if (index >= ringSize)
            return index - ringSize;

        return index;
    }

    // The sample `delay` samples behind the write position. The ring is not a power of two, so it wraps by subtraction.
    float readBehind (const std::vector<float>& line, int ringSize, int writeAt, double delay) noexcept
    {
        auto position = static_cast<double> (writeAt) - delay;

        if (position < 0.0)
            position += static_cast<double> (ringSize);

        const auto whole = static_cast<int> (std::floor (position));
        const auto fraction = static_cast<float> (position - static_cast<double> (whole));

        return hermite (line[static_cast<size_t> (wrapIndex (whole - 1, ringSize))],
                        line[static_cast<size_t> (wrapIndex (whole, ringSize))],
                        line[static_cast<size_t> (wrapIndex (whole + 1, ringSize))],
                        line[static_cast<size_t> (wrapIndex (whole + 2, ringSize))],
                        fraction);
    }
}

void TapeStop::prepare (double newSampleRate, int, int newNumChannels)
{
    sampleRate = newSampleRate;
    numChannels = juce::jlimit (1, 2, newNumChannels);

    latencySamples = juce::roundToInt (restDelayMs * 0.001 * sampleRate);
    restLag = static_cast<double> (latencySamples);

    // The read point is about half the stop's length behind the input when the stop ends, and a restart adds a little
    // more. The ring holds that, a spare second, and room for the crossfade, so the read point never reaches the write point.
    const double longestStop = longestBars * beatsPerBar * 60.0 / minTempoBpm;
    const auto restartSamples = std::ceil (maxRestartSeconds * sampleRate);
    const auto crossfadeSamples = std::ceil (crossfadeSeconds * sampleRate);

    capacity = static_cast<int> (std::ceil (sampleRate * (0.5 * longestStop + maxRestartSeconds + spareSeconds))) + 64;
    relocateAt = static_cast<double> (capacity) - restartSamples - crossfadeSamples - 32.0;

    // A restart adds at most half its length to the lag, so a restart that starts here stays below relocateAt.
    quietRelocateAt = relocateAt - restartSamples;
    spareLag = spareSeconds * sampleRate;

    for (auto& line : lines)
        line.assign (static_cast<size_t> (capacity), 0.0f);

    reset();
}

void TapeStop::reset()
{
    for (auto& line : lines)
        std::fill (line.begin(), line.end(), 0.0f);

    writeIndex = 0;
    engaged = false;
    stopSeconds = 2.0;   // replaced when a stop starts
    lag = restLag;
    stopLag = restLag;

    speed = 1.0;
    rampStart = 1.0;
    rampTarget = 1.0;
    rampLength = 1;
    rampPos = 0;
    rampActive = false;

    catching = false;
    catchLag = restLag;
    catchPos = 0;
    catchLength = 1;
}

void TapeStop::setSettings (const TapeStopSettings& newSettings) noexcept
{
    if (newSettings.engaged == engaged)
        return;

    engaged = newSettings.engaged;

    if (engaged)
    {
        const auto index = juce::jlimit (0, tapeStopLengthCount - 1, newSettings.lengthIndex);
        const auto tempo = newSettings.tempoBpm > 0.0 ? juce::jlimit (minTempoBpm, maxTempoBpm, newSettings.tempoBpm)
                                                       : fallbackTempoBpm;

        // The length is taken now, so a tempo change during the stop does not change its speed curve.
        stopSeconds = lengthBars[index] * beatsPerBar * 60.0 / tempo;
        startRamp (0.0, stopSeconds);
    }
    else
    {
        startRamp (1.0, juce::jmin (maxRestartSeconds, stopSeconds));
    }
}

void TapeStop::startRamp (double target, double seconds) noexcept
{
    rampStart = speed;
    rampTarget = target;
    rampLength = juce::jmax (1, juce::roundToInt (seconds * sampleRate));
    rampPos = 0;
    rampActive = true;
}

void TapeStop::beginCrossfade (double targetLag) noexcept
{
    catchLag = targetLag;
    catchPos = 0;
    catchLength = juce::jmax (1, juce::roundToInt (crossfadeSeconds * sampleRate));
    catching = true;
}

void TapeStop::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int count = buffer.getNumSamples();
    const int channels = juce::jmin (buffer.getNumChannels(), numChannels);

    if (channels <= 0)
        return;

    float* data[2] { buffer.getWritePointer (0), channels > 1 ? buffer.getWritePointer (1) : nullptr };

    for (int n = 0; n < count; ++n)
    {
        const double current = speed;
        const auto gain = static_cast<float> (juce::jlimit (0.0, 1.0, current / fadeBelowSpeed));

        const auto mix = catching
            ? 0.5 * (1.0 - std::cos (juce::MathConstants<double>::pi * static_cast<double> (catchPos) / static_cast<double> (catchLength)))
            : 0.0;

        for (int ch = 0; ch < channels; ++ch)
        {
            auto& line = lines[ch];
            float wet = readBehind (line, capacity, writeIndex, lag);

            if (catching)
            {
                const auto target = readBehind (line, capacity, writeIndex, catchLag);
                wet = static_cast<float> (1.0 - mix) * wet + static_cast<float> (mix) * target;
            }

            line[static_cast<size_t> (writeIndex)] = data[ch][n];
            data[ch][n] = gain * wet;
        }

        // The write point moves one sample a sample, the read point at the speed, so the lag grows by the slowdown.
        const auto step = 1.0 - current;
        lag += step;

        if (catching)
            catchLag += step;

        if (++writeIndex == capacity)
            writeIndex = 0;

        if (rampActive)
        {
            if (++rampPos >= rampLength)
            {
                rampActive = false;
                speed = rampTarget;

                if (rampTarget <= 0.0)
                    stopLag = lag;
            }
            else
            {
                const auto x = static_cast<double> (rampPos) / static_cast<double> (rampLength);
                speed = rampStart + (rampTarget - rampStart) * 0.5 * (1.0 - std::cos (juce::MathConstants<double>::pi * x));
            }
        }

        if (catching && ++catchPos >= catchLength)
        {
            catching = false;
            lag = catchLag;
        }

        if (! catching)
        {
            // The read point has fallen too far behind for the ring. This happens when the tape is held stopped for a
            // long time, or stopped again and again. It is moved back with a crossfade. The move is made at
            // quietRelocateAt only while the tape is nearly stopped, where the output is silent. It is made at
            // relocateAt at any speed, and a restart from quietRelocateAt never reaches that point.
            if (lag >= relocateAt || (lag >= quietRelocateAt && speed < fadeBelowSpeed))
                beginCrossfade (juce::jmin (stopLag, quietRelocateAt - spareLag));
            else if (! rampActive && speed >= 1.0 && lag > restLag + 0.5)
                beginCrossfade (restLag);   // the restart has finished: catch up with the input at once
        }
    }
}

} // namespace hordak::dsp
