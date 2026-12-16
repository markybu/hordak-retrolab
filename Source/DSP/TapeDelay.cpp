#include "TapeDelay.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace hordak::dsp
{

namespace
{
constexpr double pi = 3.14159265358979323846;
constexpr double twoPi = 2.0 * pi;

// The longest time a line holds, in seconds: a half note at 60 BPM is two seconds, with room for the wobble.
constexpr double maxDelaySeconds = 2.5;

// The note values of Sync, in beats, in the order of the Division list.
constexpr std::array<double, static_cast<size_t> (tapeDelayDivisionCount)> divisionBeats { 0.25, 0.5, 0.75, 1.0, 1.5, 2.0 };

// What each type changes. feedbackMax keeps the repeats below one, so they always decay.
struct Voice
{
    double feedbackMax;     // the most the repeats can be fed back
    double lowCutHz;        // the lows lost in each pass
    double toneLowHz;       // the darkest the repeats can be, at Tone 0
    double toneHighHz;      // the brightest they can be, at Tone 1
    double wobbleRateHz;    // how fast the tape wobbles
    double wobbleDepth;     // how far the time moves at most, as a fraction of it
    double driveScale;      // how far Drive pushes the repeats into saturation
    double secondRatio;     // the second head's time as a fraction of the first; 0 when there is none
    double secondLevel;     // the second head's level in the output
};

constexpr std::array<Voice, 3> voices {
    // 60s: one head, bright, with a gentle wobble.
    Voice { 0.62, 80.0, 1200.0, 12000.0, 0.9, 0.0035, 1.0, 0.0, 0.0 },
    // 70s: a second head at half the time; darker, more worn, with more wobble.
    Voice { 0.72, 140.0, 900.0, 7000.0, 1.6, 0.0060, 1.7, 0.5, 0.55 },
    // Dub: long, heavy repeats, with the lows lost in every pass.
    Voice { 0.93, 260.0, 800.0, 6000.0, 0.5, 0.0040, 2.4, 0.0, 0.0 },
};

// The one-pole coefficient for a cutoff: the share of the way a sample moves towards its input on each sample.
double onePoleCoefficient (double cutoffHz, double sampleRate) noexcept
{
    return 1.0 - std::exp (-twoPi * cutoffHz / sampleRate);
}

// The sample a line holds delaySamples before its write position, interpolated between the two samples around it.
float readLine (const std::vector<float>& line, int writeAt, double delaySamples) noexcept
{
    const auto size = static_cast<int> (line.size());
    auto position = static_cast<double> (writeAt) - delaySamples;

    if (position < 0.0)
        position += static_cast<double> (size);

    const auto whole = static_cast<int> (position);
    const auto first = juce::jlimit (0, size - 1, whole);
    const auto second = first + 1 < size ? first + 1 : 0;
    const auto fraction = static_cast<float> (position - static_cast<double> (whole));

    const auto a = line[static_cast<size_t> (first)];
    const auto b = line[static_cast<size_t> (second)];
    return a + (b - a) * fraction;
}
} // namespace

void TapeDelay::setSettings (const TapeDelaySettings& newSettings) noexcept
{
    const auto switchingOn = newSettings.enabled && ! isEnabled();
    setEnabled (newSettings.enabled);

    if (switchingOn)
        clearLines();

    const auto typeIndex = juce::jlimit (0, static_cast<int> (TapeDelayType::count) - 1, static_cast<int> (newSettings.type));
    const auto& voice = voices[static_cast<size_t> (typeIndex)];

    // The time: a note value of the tempo when Sync is on, otherwise the time in milliseconds. The tempo is kept between 60 and
    // 300 BPM, and a tempo of zero or less is taken as 120 BPM, as the tape stop does.
    const auto tempo = newSettings.tempoBpm > 0.0 ? juce::jlimit (60.0, 300.0, newSettings.tempoBpm) : 120.0;
    const auto divisionIndex = juce::jlimit (0, tapeDelayDivisionCount - 1, newSettings.divisionIndex);
    const auto seconds = newSettings.sync ? divisionBeats[static_cast<size_t> (divisionIndex)] * 60.0 / tempo
                                          : static_cast<double> (newSettings.timeMs) / 1000.0;
    const auto capacity = lines.empty() ? 1.0 : static_cast<double> (lines.front().size());
    targetDelay = juce::jlimit (1.0, capacity - 32.0, seconds * sampleRate);

    // The first time is taken at once, and so is the time when the module is switched on: the line does not glide to them from
    // the shortest time.
    if (switchingOn || ! haveSettings)
        currentDelay = targetDelay;

    haveSettings = true;

    feedbackTarget = juce::jlimit (0.0, 1.0, static_cast<double> (newSettings.feedback)) * voice.feedbackMax;
    mixTarget = juce::jlimit (0.0, 1.0, static_cast<double> (newSettings.mix));

    const auto tone = juce::jlimit (0.0, 1.0, static_cast<double> (newSettings.tone));
    const auto toneHz = voice.toneLowHz * std::pow (voice.toneHighHz / voice.toneLowHz, tone);
    toneCoefficient = onePoleCoefficient (toneHz, sampleRate);
    lowCutCoefficient = onePoleCoefficient (voice.lowCutHz, sampleRate);

    driveAmount = 1.0 + juce::jlimit (0.0, 1.0, static_cast<double> (newSettings.drive)) * voice.driveScale;

    wobbleDepth = juce::jlimit (0.0, 1.0, static_cast<double> (newSettings.wobble)) * voice.wobbleDepth;
    lfoStep = twoPi * voice.wobbleRateHz / sampleRate;

    secondRatio = voice.secondRatio;
    secondLevel = static_cast<float> (voice.secondLevel);
}

void TapeDelay::onPrepare()
{
    const auto capacity = static_cast<size_t> (std::ceil (sampleRate * maxDelaySeconds)) + 64;
    lines.assign (static_cast<size_t> (numChannels), std::vector<float> (capacity, 0.0f));
    toneStates.assign (static_cast<size_t> (numChannels), 0.0f);
    lowStates.assign (static_cast<size_t> (numChannels), 0.0f);

    // The time glides over about 60 ms, as a head moves between two places on the tape, and the mixes move over about 20 ms.
    glideCoefficient = 1.0 - std::exp (-1.0 / (0.06 * sampleRate));
    smoothCoefficient = 1.0 - std::exp (-1.0 / (0.02 * sampleRate));

    clearLines();
    currentDelay = targetDelay;
    feedbackNow = feedbackTarget;
    mixNow = mixTarget;
}

void TapeDelay::onReset()
{
    clearLines();
    currentDelay = targetDelay;
    feedbackNow = feedbackTarget;
    mixNow = mixTarget;
    lfoPhase = 0.0;
}

void TapeDelay::clearLines() noexcept
{
    for (auto& line : lines)
        std::fill (line.begin(), line.end(), 0.0f);

    std::fill (toneStates.begin(), toneStates.end(), 0.0f);
    std::fill (lowStates.begin(), lowStates.end(), 0.0f);
    writeIndex = 0;
}

void TapeDelay::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    if (lines.empty())
        return;

    const auto samples = buffer.getNumSamples();
    const auto channels = juce::jmin (buffer.getNumChannels(), static_cast<int> (lines.size()));
    const auto size = static_cast<int> (lines.front().size());

    for (int sample = 0; sample < samples; ++sample)
    {
        // The time glides towards its target, and the tape's wobble moves it a little on top of that.
        currentDelay += (targetDelay - currentDelay) * glideCoefficient;
        feedbackNow += (feedbackTarget - feedbackNow) * smoothCoefficient;
        mixNow += (mixTarget - mixNow) * smoothCoefficient;

        const auto wobble = wobbleDepth * (0.8 * std::sin (lfoPhase) + 0.2 * std::sin (2.37 * lfoPhase + 1.3));
        lfoPhase += lfoStep;

        if (lfoPhase >= twoPi)
            lfoPhase -= twoPi;

        const auto delay = currentDelay * (1.0 + wobble);

        for (int channel = 0; channel < channels; ++channel)
        {
            const auto index = static_cast<size_t> (channel);
            auto& line = lines[index];
            auto& toneState = toneStates[index];
            auto& lowState = lowStates[index];
            auto* data = buffer.getWritePointer (channel);

            const auto input = data[sample];
            const auto head = readLine (line, writeIndex, delay);

            // The repeats: a lowpass, then the lows lost, then the saturation. Only the first head is fed back, so the
            // loop gain is the feedback alone, and the second head cannot make the loop louder.
            toneState += static_cast<float> (toneCoefficient) * (head - toneState);
            lowState += static_cast<float> (lowCutCoefficient) * (toneState - lowState);
            const auto lowsRemoved = toneState - lowState;
            const auto shaped = static_cast<float> (std::tanh (static_cast<double> (lowsRemoved) * driveAmount) / driveAmount);
            line[static_cast<size_t> (writeIndex)] = input + static_cast<float> (feedbackNow) * shaped;

            auto echo = head;

            if (secondRatio > 0.0)
                echo += secondLevel * readLine (line, writeIndex, delay * secondRatio);

            data[sample] = input + static_cast<float> (mixNow) * echo;
        }

        writeIndex = writeIndex + 1 < size ? writeIndex + 1 : 0;
    }
}

} // namespace hordak::dsp
