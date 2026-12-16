#include <JuceHeader.h>

#include <cmath>
#include <memory>

#include "DSP/TapeDelay.h"

namespace
{
using hordak::dsp::TapeDelay;
using hordak::dsp::TapeDelaySettings;
using hordak::dsp::TapeDelayType;

constexpr double testRate = 48000.0;
constexpr int testBlock = 512;
constexpr int oneSecond = 48000;

// A delay that is prepared and given its settings, as the chain does before the first block.
std::unique_ptr<TapeDelay> makeDelay (const TapeDelaySettings& settings)
{
    auto delay = std::make_unique<TapeDelay>();
    delay->prepare (testRate, testBlock, 2);
    delay->setSettings (settings);
    return delay;
}

// The settings for a clean echo: on, no feedback, full mix, no wobble, a bright tone and no drive, so one impulse gives one echo.
TapeDelaySettings cleanEcho (TapeDelayType type, float timeMs)
{
    TapeDelaySettings settings;
    settings.enabled = true;
    settings.type = type;
    settings.timeMs = timeMs;
    settings.feedback = 0.0f;
    settings.mix = 1.0f;
    settings.wobble = 0.0f;
    settings.tone = 1.0f;
    settings.drive = 0.0f;
    return settings;
}

// The index of the largest sample in a range of one channel, and its value.
std::pair<int, float> peakIn (const juce::AudioBuffer<float>& buffer, int channel, int from, int to)
{
    int index = from;
    float peak = 0.0f;

    for (int sample = from; sample < to; ++sample)
    {
        const auto value = std::abs (buffer.getSample (channel, sample));

        if (value > peak)
        {
            peak = value;
            index = sample;
        }
    }

    return { index, peak };
}

// A buffer of two channels, silent except for one impulse after 200 ms, which lets the switch fade in first.
juce::AudioBuffer<float> impulseBuffer (int length, int impulseAt)
{
    juce::AudioBuffer<float> buffer (2, length);
    buffer.clear();
    buffer.setSample (0, impulseAt, 1.0f);
    buffer.setSample (1, impulseAt, 1.0f);
    return buffer;
}

constexpr int impulseAt = 9600;   // 200 ms

class TapeDelayTests final : public juce::UnitTest
{
public:
    TapeDelayTests() : juce::UnitTest ("Tape delay", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("the latency is zero, so the echoes come after the dry sound and nothing is held back");
        {
            auto delay = makeDelay (cleanEcho (TapeDelayType::sixties, 100.0f));
            expectEquals (delay->getLatencySamples(), 0);
        }

        beginTest ("with the module off, the sound passes unchanged");
        {
            TapeDelaySettings off = cleanEcho (TapeDelayType::sixties, 100.0f);
            off.enabled = false;
            auto delay = makeDelay (off);

            auto buffer = impulseBuffer (oneSecond, impulseAt);
            const auto before = buffer;
            delay->process (buffer);

            bool same = true;

            for (int channel = 0; channel < 2; ++channel)
                for (int sample = 0; sample < oneSecond; ++sample)
                    same = same && std::abs (buffer.getSample (channel, sample) - before.getSample (channel, sample)) <= 0.0f;

            expect (same, "the output equals the input sample for sample");
        }

        beginTest ("the 60s echo comes back once, at the time that is set");
        {
            auto delay = makeDelay (cleanEcho (TapeDelayType::sixties, 100.0f));
            auto buffer = impulseBuffer (oneSecond, impulseAt);
            delay->process (buffer);

            const auto [index, value] = peakIn (buffer, 0, impulseAt + 1, oneSecond);
            expectWithinAbsoluteError (static_cast<double> (index), static_cast<double> (impulseAt + 4800), 1.0,
                                       "100 ms at 48 kHz is 4800 samples after the impulse");
            expectWithinAbsoluteError (static_cast<double> (value), 1.0, 0.02, "the echo is as loud as the impulse at full mix");
        }

        beginTest ("the 70s type adds a second head at half the time, a little quieter, and the first head is unchanged");
        {
            auto delay = makeDelay (cleanEcho (TapeDelayType::seventies, 200.0f));
            auto buffer = impulseBuffer (oneSecond, impulseAt);
            delay->process (buffer);

            const auto [halfIndex, halfValue] = peakIn (buffer, 0, impulseAt + 4700, impulseAt + 4900);
            const auto [fullIndex, fullValue] = peakIn (buffer, 0, impulseAt + 9500, impulseAt + 9700);

            expectWithinAbsoluteError (static_cast<double> (halfIndex), static_cast<double> (impulseAt + 4800), 2.0,
                                       "the second head is at half the time");
            expectWithinAbsoluteError (static_cast<double> (halfValue), 0.55, 0.03, "and it is at 55 %");
            expectWithinAbsoluteError (static_cast<double> (fullIndex), static_cast<double> (impulseAt + 9600), 2.0,
                                       "the first head is at the full time");
            expectWithinAbsoluteError (static_cast<double> (fullValue), 1.0, 0.03, "and it is at full level");
        }

        beginTest ("Sync takes the note value of the tempo, and a tempo of zero is taken as 120 BPM");
        {
            TapeDelaySettings synced = cleanEcho (TapeDelayType::sixties, 100.0f);
            synced.sync = true;
            synced.divisionIndex = 3;     // 1/4
            synced.tempoBpm = 0.0;        // the host gives none
            auto delay = makeDelay (synced);

            auto buffer = impulseBuffer (oneSecond + oneSecond / 2, impulseAt);
            delay->process (buffer);

            const auto [index, value] = peakIn (buffer, 0, impulseAt + 1, buffer.getNumSamples());
            expectWithinAbsoluteError (static_cast<double> (index), static_cast<double> (impulseAt + 24000), 2.0,
                                       "a quarter note at 120 BPM is half a second, 24000 samples");
            expectWithinAbsoluteError (static_cast<double> (value), 1.0, 0.03, "and the echo is at full level");
        }

        beginTest ("Dub at its most feeds back without growing, and the repeats die away when the input stops");
        {
            TapeDelaySettings dub;
            dub.enabled = true;
            dub.type = TapeDelayType::dub;
            dub.timeMs = 150.0f;
            dub.feedback = 1.0f;
            dub.mix = 1.0f;
            dub.wobble = 0.5f;
            dub.tone = 1.0f;
            dub.drive = 1.0f;
            auto delay = makeDelay (dub);

            const int playing = 6 * oneSecond;
            const int tail = 16 * oneSecond;
            juce::AudioBuffer<float> buffer (2, playing + tail);
            buffer.clear();

            for (int sample = 0; sample < playing; ++sample)
            {
                const auto value = static_cast<float> (0.5 * std::sin (2.0 * juce::MathConstants<double>::pi * 220.0 * sample / testRate));
                buffer.setSample (0, sample, value);
                buffer.setSample (1, sample, value);
            }

            delay->process (buffer);

            bool finite = true;
            float highest = 0.0f;

            for (int channel = 0; channel < 2; ++channel)
                for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
                {
                    const auto value = buffer.getSample (channel, sample);
                    finite = finite && std::isfinite (value);
                    highest = juce::jmax (highest, std::abs (value));
                }

            expect (finite, "every sample is a finite number");
            expect (highest < 2.0f, "the level stays under 2, with the feedback at its most");

            float tailPeak = 0.0f;

            for (int channel = 0; channel < 2; ++channel)
                tailPeak = juce::jmax (tailPeak, peakIn (buffer, channel, buffer.getNumSamples() - 2 * oneSecond, buffer.getNumSamples()).second);

            expect (tailPeak < 0.01f, "the last two seconds of the tail are nearly silent");
        }

        beginTest ("with the mix at zero the sound is unchanged, however the time is set");
        {
            TapeDelaySettings none = cleanEcho (TapeDelayType::seventies, 300.0f);
            none.mix = 0.0f;
            auto delay = makeDelay (none);

            auto buffer = impulseBuffer (oneSecond, impulseAt);
            delay->process (buffer);

            const auto [index, value] = peakIn (buffer, 0, impulseAt + 1, oneSecond);
            expectWithinAbsoluteError (static_cast<double> (value), 0.0, 1.0e-6, "no echo at all");
            expectEquals (index, impulseAt + 1, "the peak is the silence after the impulse");
        }
    }
};

TapeDelayTests tapeDelayTests;
} // namespace
