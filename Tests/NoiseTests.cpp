// Unit tests for the noise generator (phase 2b). Built into HordakTests with DSPTests.cpp.

#include <JuceHeader.h>

#include <cmath>

#include "DSP/DspCommon.h"
#include "DSP/NoiseEngine.h"
#include "DSP/SignalChain.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testSampleRate = 48000.0;
constexpr int testBlockSize = 512;
constexpr int settleSamples = 24000;     // 0.5 s: the 20 ms on-ramp, the filters and the envelope settle
constexpr int measureSamples = 48000;    // 1 s of measured output
constexpr int totalSamples = settleSamples + measureSamples;

// RMS band for every type at full amount (see typeTrim in NoiseEngine.cpp). The continuous
// types are matched to 0.06; the crackles are sparse and sit lower.
constexpr double minimumLevel = 0.005;
constexpr double maximumLevel = 0.12;
constexpr double commonLevel = 0.06;

// Settings for a module that is on at full amount. Each test changes only what it checks.
dsp::NoiseSettings fullOn (dsp::NoiseType type)
{
    dsp::NoiseSettings settings;
    settings.enabled = true;
    settings.type = type;
    settings.amount = 1.0f;
    return settings;
}

juce::AudioBuffer<float> silence (int channels, int samples)
{
    juce::AudioBuffer<float> buffer (channels, samples);
    buffer.clear();
    return buffer;
}

void fillSine (juce::AudioBuffer<float>& buffer, double frequency, float amplitude)
{
    for (int n = 0; n < buffer.getNumSamples(); ++n)
    {
        const auto phase = juce::MathConstants<double>::twoPi * frequency * static_cast<double> (n) / testSampleRate;
        const auto value = amplitude * static_cast<float> (std::sin (phase));

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.setSample (ch, n, value);
    }
}

// Runs the module over the buffer from a freshly prepared engine. The buffer is processed in place;
// ModuleBase::process splits it into blocks itself.
juce::AudioBuffer<float> runEngine (const dsp::NoiseSettings& settings, juce::AudioBuffer<float> buffer)
{
    dsp::NoiseEngine engine;
    engine.prepare (testSampleRate, testBlockSize, buffer.getNumChannels());
    engine.setSettings (settings);
    engine.process (buffer);
    return buffer;
}

// RMS of one channel over [start, start + count).
double rms (const juce::AudioBuffer<float>& buffer, int channel, int start, int count)
{
    const auto* data = buffer.getReadPointer (channel);
    double sum = 0.0;

    for (int n = start; n < start + count; ++n)
        sum += static_cast<double> (data[n]) * static_cast<double> (data[n]);

    return std::sqrt (sum / count);
}

// RMS of the sample-to-sample change of one channel: a rough measure of high-frequency content.
double roughness (const juce::AudioBuffer<float>& buffer, int channel, int start, int count)
{
    const auto* data = buffer.getReadPointer (channel);
    double sum = 0.0;

    for (int n = start; n < start + count; ++n)
    {
        const double step = static_cast<double> (data[n]) - static_cast<double> (data[n - 1]);
        sum += step * step;
    }

    return std::sqrt (sum / count);
}

// RMS of the difference between two buffers on one channel.
double differenceRms (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b,
                      int channel, int start, int count)
{
    const auto* first = a.getReadPointer (channel);
    const auto* second = b.getReadPointer (channel);
    double sum = 0.0;

    for (int n = start; n < start + count; ++n)
    {
        const double difference = static_cast<double> (first[n]) - static_cast<double> (second[n]);
        sum += difference * difference;
    }

    return std::sqrt (sum / count);
}

// Correlation between the left and right channels.
double correlation (const juce::AudioBuffer<float>& buffer, int start, int count)
{
    const auto* left = buffer.getReadPointer (0);
    const auto* right = buffer.getReadPointer (1);
    double sxy = 0.0;
    double sxx = 0.0;
    double syy = 0.0;

    for (int n = start; n < start + count; ++n)
    {
        const double x = left[n];
        const double y = right[n];
        sxy += x * y;
        sxx += x * x;
        syy += y * y;
    }

    return sxy / std::sqrt (sxx * syy);
}

// True when the two channels are exactly equal, sample for sample.
bool channelsIdentical (const juce::AudioBuffer<float>& buffer, int start, int count)
{
    bool identical = true;

    for (int n = start; n < start + count; ++n)
        identical = identical && juce::exactlyEqual (buffer.getSample (0, n), buffer.getSample (1, n));

    return identical;
}

// Largest absolute sample over all channels.
float loudest (const juce::AudioBuffer<float>& buffer)
{
    return buffer.getMagnitude (0, buffer.getNumSamples());
}

//==============================================================================
class NoiseEngineTests final : public juce::UnitTest
{
public:
    NoiseEngineTests() : juce::UnitTest ("NoiseEngine", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("there are nine noise types, as in the master specification");
        {
            expectEquals (static_cast<int> (dsp::NoiseType::count), 9);
        }

        beginTest ("every type is finite and inside the level band at full amount");
        {
            for (int type = 0; type < static_cast<int> (dsp::NoiseType::count); ++type)
            {
                const auto output = runEngine (fullOn (static_cast<dsp::NoiseType> (type)), silence (2, totalSamples));
                const auto level = rms (output, 0, settleSamples, measureSamples);

                expect (std::isfinite (level), "type " + juce::String (type) + " is not finite");
                expect (level >= minimumLevel && level <= maximumLevel,
                        "type " + juce::String (type) + " is outside the level band");
            }
        }

        beginTest ("the continuous types are level-matched at full amount, within 3 dB of each other");
        {
            // Type 0 (Vinyl Crackle) and type 8 (Dust and Random Transient Crackles) keep their own level.
            for (int type = 1; type <= 7; ++type)
            {
                const auto output = runEngine (fullOn (static_cast<dsp::NoiseType> (type)), silence (2, totalSamples));
                const auto level = rms (output, 0, settleSamples, measureSamples);

                expect (level > commonLevel / 1.42 && level < commonLevel * 1.42,
                        "type " + juce::String (type) + " is more than 3 dB away from the common level");
            }
        }

        beginTest ("amount 0 is exactly silent for every type");
        {
            for (int type = 0; type < static_cast<int> (dsp::NoiseType::count); ++type)
            {
                auto settings = fullOn (static_cast<dsp::NoiseType> (type));
                settings.amount = 0.0f;

                const auto output = runEngine (settings, silence (2, totalSamples));
                expect (! (loudest (output) > 0.0f), "type " + juce::String (type) + " is not silent at amount 0");
            }
        }

        beginTest ("stereo 0 gives identical channels for every type");
        {
            for (int type = 0; type < static_cast<int> (dsp::NoiseType::count); ++type)
            {
                auto settings = fullOn (static_cast<dsp::NoiseType> (type));
                settings.stereo = 0.0f;

                const auto output = runEngine (settings, silence (2, totalSamples));
                expect (channelsIdentical (output, 0, totalSamples),
                        "type " + juce::String (type) + " differs between the channels");
            }
        }

        beginTest ("stereo 1 gives independent channels");
        {
            auto settings = fullOn (dsp::NoiseType::staticNoise);
            settings.stereo = 1.0f;

            const auto output = runEngine (settings, silence (2, totalSamples));
            expect (std::abs (correlation (output, settleSamples, measureSamples)) < 0.05,
                    "the channels are correlated");
        }

        beginTest ("a lower High Cut removes high-frequency content");
        {
            auto fullBand = fullOn (dsp::NoiseType::staticNoise);
            auto cutHigh = fullBand;
            cutHigh.highCutHz = 1000.0f;

            const auto wide = runEngine (fullBand, silence (1, totalSamples));
            const auto narrow = runEngine (cutHigh, silence (1, totalSamples));

            expect (roughness (narrow, 0, settleSamples, measureSamples)
                        < 0.2 * roughness (wide, 0, settleSamples, measureSamples),
                    "the High Cut did not remove high-frequency content");
        }

        beginTest ("Tone below the middle darkens and above it brightens");
        {
            auto flat = fullOn (dsp::NoiseType::staticNoise);
            auto dark = flat;
            dark.tone = 0.0f;
            auto bright = flat;
            bright.tone = 1.0f;

            const auto flatRoughness = roughness (runEngine (flat, silence (1, totalSamples)), 0,
                                                  settleSamples, measureSamples);
            const auto darkRoughness = roughness (runEngine (dark, silence (1, totalSamples)), 0,
                                                  settleSamples, measureSamples);
            const auto brightRoughness = roughness (runEngine (bright, silence (1, totalSamples)), 0,
                                                    settleSamples, measureSamples);

            expect (darkRoughness < 0.5 * flatRoughness, "Tone 0 does not darken the noise");
            expect (brightRoughness > 1.2 * flatRoughness, "Tone 1 does not brighten the noise");
        }

        beginTest ("the electrical hum repeats every 800 samples (60 Hz at 48 kHz) and both channels hear the same mains");
        {
            const auto output = runEngine (fullOn (dsp::NoiseType::electricalHum), silence (2, totalSamples));
            constexpr int period = 800;
            float worst = 0.0f;

            for (int n = settleSamples; n + period < totalSamples; ++n)
                worst = juce::jmax (worst, std::abs (output.getSample (0, n) - output.getSample (0, n + period)));

            expect (worst < 5.0e-3f, "the hum does not repeat every 800 samples");
            expect (channelsIdentical (output, 0, totalSamples), "the hum differs between the channels");
        }

        beginTest ("Follow gives silence on a silent input");
        {
            auto settings = fullOn (dsp::NoiseType::vinylSurface);
            settings.follow = 1.0f;

            const auto output = runEngine (settings, silence (2, totalSamples));
            expect (! (loudest (output) > 0.0f), "noise came out while the input was silent");
        }

        beginTest ("Ducking removes the noise under a loud signal and leaves the signal untouched");
        {
            auto ducked = fullOn (dsp::NoiseType::staticNoise);
            ducked.ducking = 1.0f;

            auto input = silence (2, totalSamples);
            fillSine (input, 1000.0, 1.0f);

            const auto output = runEngine (ducked, input);
            expect (differenceRms (output, input, 0, settleSamples, measureSamples) < 1.0e-6,
                    "the noise was not removed under the loud signal");

            auto unducked = ducked;
            unducked.ducking = 0.0f;
            const auto withNoise = runEngine (unducked, input);
            expect (differenceRms (withNoise, input, 0, settleSamples, measureSamples) > 1.0e-3,
                    "without Ducking the noise was not audible");
        }

        beginTest ("Pre routing is scaled by the output gain and Post routing is not");
        {
            dsp::SignalSettings pre;
            pre.outputGainDb = -20.0f;
            pre.noise = fullOn (dsp::NoiseType::staticNoise);
            pre.noise.afterOutputGain = false;

            dsp::SignalSettings post = pre;
            post.noise.afterOutputGain = true;

            auto preBuffer = silence (1, totalSamples);
            auto postBuffer = silence (1, totalSamples);

            dsp::SignalChain preChain;
            preChain.prepare (testSampleRate, testBlockSize, 1);
            preChain.setSettings (pre);
            preChain.process (preBuffer);

            dsp::SignalChain postChain;
            postChain.prepare (testSampleRate, testBlockSize, 1);
            postChain.setSettings (post);
            postChain.process (postBuffer);

            const auto ratio = rms (postBuffer, 0, settleSamples, measureSamples)
                             / rms (preBuffer, 0, settleSamples, measureSamples);

            // -20 dB at the output is a factor of 0.1, so Post is ten times louder than Pre.
            expectWithinAbsoluteError (ratio, 10.0, 0.05);
        }

        beginTest ("noise off leaves the signal bit-exact");
        {
            dsp::NoiseEngine engine;
            engine.prepare (testSampleRate, testBlockSize, 2);

            auto disabled = fullOn (dsp::NoiseType::vinylCrackle);
            disabled.enabled = false;
            engine.setSettings (disabled);

            juce::AudioBuffer<float> buffer (2, totalSamples);
            dsp::Rng rng (5u);

            for (int ch = 0; ch < 2; ++ch)
                for (int n = 0; n < totalSamples; ++n)
                    buffer.setSample (ch, n, rng.bipolar());

            const juce::AudioBuffer<float> original (buffer);
            engine.process (buffer);

            bool identical = true;

            for (int ch = 0; ch < 2; ++ch)
                for (int n = 0; n < totalSamples; ++n)
                    identical = identical && juce::exactlyEqual (buffer.getSample (ch, n), original.getSample (ch, n));

            expect (identical, "the signal changed while the noise was off");
        }

        beginTest ("the same settings give the same noise");
        {
            const auto first = runEngine (fullOn (dsp::NoiseType::vinylCrackle), silence (2, totalSamples));
            const auto second = runEngine (fullOn (dsp::NoiseType::vinylCrackle), silence (2, totalSamples));

            bool identical = true;

            for (int ch = 0; ch < 2; ++ch)
                for (int n = 0; n < totalSamples; ++n)
                    identical = identical && juce::exactlyEqual (first.getSample (ch, n), second.getSample (ch, n));

            expect (identical, "two engines with the same settings produced different noise");
        }

        beginTest ("a mono buffer gets the noise on its only channel");
        {
            const auto output = runEngine (fullOn (dsp::NoiseType::vinylSurface), silence (1, totalSamples));
            expect (rms (output, 0, settleSamples, measureSamples) > minimumLevel, "no noise on a mono buffer");
        }
    }
};

NoiseEngineTests noiseEngineTests;

} // namespace
