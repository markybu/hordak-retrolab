// Unit tests for wow and flutter, the stereo module, the global stereo width and analog drift (phase 3b).
// Built into HordakTests with the other test files.

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

#include "DSP/AnalogDrift.h"
#include "DSP/StereoWidth.h"
#include "DSP/WowFlutter.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testSampleRate = 48000.0;
constexpr int testBlockSize = 512;
constexpr size_t settleSamples = 24000;     // 0.5 s: the first half second is left out of the measurements

// A sine at the given frequency and length.
std::vector<float> makeSine (double hz, float amplitude, int count)
{
    std::vector<float> signal (static_cast<size_t> (count));

    for (int n = 0; n < count; ++n)
    {
        const auto phase = juce::MathConstants<double>::twoPi * hz * static_cast<double> (n) / testSampleRate;
        signal[static_cast<size_t> (n)] = amplitude * static_cast<float> (std::sin (phase));
    }

    return signal;
}

// Runs a module, or any processor with process(), over two signals in host-sized blocks, one per channel.
template <typename Processor>
std::pair<std::vector<float>, std::vector<float>> runStereo (Processor& processor,
                                                             const std::vector<float>& left,
                                                             const std::vector<float>& right)
{
    std::pair<std::vector<float>, std::vector<float>> output;
    output.first.reserve (left.size());
    output.second.reserve (left.size());

    juce::AudioBuffer<float> buffer (2, testBlockSize);

    for (size_t start = 0; start < left.size(); start += testBlockSize)
    {
        const auto count = static_cast<int> (std::min (left.size() - start, static_cast<size_t> (testBlockSize)));

        buffer.setSize (2, count, false, false, true);
        buffer.copyFrom (0, 0, left.data() + start, count);
        buffer.copyFrom (1, 0, right.data() + start, count);

        processor.process (buffer);

        output.first.insert (output.first.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + count);
        output.second.insert (output.second.end(), buffer.getReadPointer (1), buffer.getReadPointer (1) + count);
    }

    return output;
}

// A module prepared at the test rate with its settings applied and its state at rest. The reset() matters:
// a module switched on after prepare() fades in over 20 ms, and the tests compare exact outputs.
template <typename Module, typename Settings>
std::unique_ptr<Module> makeModule (const Settings& settings)
{
    auto module = std::make_unique<Module>();
    module->prepare (testSampleRate, testBlockSize, 2);
    module->setSettings (settings);
    module->reset();
    return module;
}

// True when two signals match sample for sample.
bool identicalSignals (const std::vector<float>& first, const std::vector<float>& second)
{
    if (first.size() != second.size())
        return false;

    for (size_t n = 0; n < first.size(); ++n)
        if (! juce::exactlyEqual (first[n], second[n]))
            return false;

    return true;
}

// True when the output is the input delayed by the latency, sample for sample.
bool isDelayedInput (const std::vector<float>& output, const std::vector<float>& input, size_t latency)
{
    if (output.size() != input.size())
        return false;

    for (size_t n = 0; n < output.size(); ++n)
    {
        const auto expected = n < latency ? 0.0f : input[n - latency];

        if (! juce::exactlyEqual (output[n], expected))
            return false;
    }

    return true;
}

// The RMS of a signal between two sample positions.
double rmsBetween (const std::vector<float>& signal, size_t from, size_t to)
{
    double sum = 0.0;

    for (size_t n = from; n < to; ++n)
        sum += static_cast<double> (signal[n]) * static_cast<double> (signal[n]);

    return std::sqrt (sum / static_cast<double> (to - from));
}

// The largest difference between two signals between two sample positions.
double maxDifferenceBetween (const std::vector<float>& first, const std::vector<float>& second, size_t from, size_t to)
{
    double largest = 0.0;

    for (size_t n = from; n < to; ++n)
        largest = juce::jmax (largest, std::abs (static_cast<double> (first[n]) - static_cast<double> (second[n])));

    return largest;
}

//==============================================================================
class WowFlutterTests final : public juce::UnitTest
{
public:
    WowFlutterTests() : juce::UnitTest ("WowFlutter", "Hordak DSP") {}

    void runTest() override
    {
        const auto input = makeSine (1000.0, 0.4f, 2 * 48000);

        beginTest ("the centre delay is 5 ms, and it is the latency reported");
        {
            const auto module = makeModule<dsp::WowFlutter> (dsp::WowFlutterSettings());
            expectEquals (module->getLatencySamples(), 240);
        }

        beginTest ("off: the input comes out delayed by the latency, bit-exact");
        {
            const auto module = makeModule<dsp::WowFlutter> (dsp::WowFlutterSettings());   // enabled is false
            const auto output = runStereo (*module, input, input).first;

            expect (isDelayedInput (output, input, static_cast<size_t> (module->getLatencySamples())),
                    "the module changed the signal while it was off");
        }

        beginTest ("zero depth is a pure delay: the input comes out delayed by the latency, bit-exact");
        {
            dsp::WowFlutterSettings settings;
            settings.enabled = true;
            settings.wowDepth = 0.0f;
            settings.flutterDepth = 0.0f;
            settings.randomness = 1.0f;     // with no depth, the randomness has nothing to act on

            const auto module = makeModule<dsp::WowFlutter> (settings);
            const auto output = runStereo (*module, input, input).first;

            expect (isDelayedInput (output, input, static_cast<size_t> (module->getLatencySamples())),
                    "zero depth changed the signal");
        }

        beginTest ("wow and flutter change the signal and keep its level");
        {
            dsp::WowFlutterSettings settings;
            settings.enabled = true;
            settings.wowDepth = 1.0f;
            settings.flutterDepth = 1.0f;
            settings.randomness = 0.5f;

            const auto module = makeModule<dsp::WowFlutter> (settings);
            const auto output = runStereo (*module, input, input).first;
            const auto latency = static_cast<size_t> (module->getLatencySamples());

            // Against the pure delay, the modulated signal differs by a large amount: the pitch moves the phase.
            double sum = 0.0;

            for (size_t n = settleSamples; n < input.size(); ++n)
            {
                const auto difference = static_cast<double> (output[n]) - static_cast<double> (input[n - latency]);
                sum += difference * difference;
            }

            const auto differenceRms = std::sqrt (sum / static_cast<double> (input.size() - settleSamples));
            expect (differenceRms > 0.05, "wow and flutter did not change the signal");

            const auto ratio = rmsBetween (output, settleSamples, input.size())
                             / rmsBetween (input, settleSamples, input.size());
            expect (ratio > 0.97 && ratio < 1.03, "the level changed by more than 0.3 dB");
        }

        beginTest ("sync: the wow cycle follows the tempo and the length in beats");
        {
            dsp::WowFlutterSettings settings;
            settings.enabled = true;
            settings.sync = true;
            settings.tempoBpm = 120.0f;
            settings.lengthIndex = 1;               // 1 beat

            const auto module = makeModule<dsp::WowFlutter> (settings);
            expectWithinAbsoluteError (module->getWowRateHz(), 2.0, 1.0e-9);
            expectWithinAbsoluteError (module->getFlutterRateHz(), 16.0, 1.0e-9);

            settings.lengthIndex = 3;               // 4 beats
            module->setSettings (settings);
            expectWithinAbsoluteError (module->getWowRateHz(), 0.5, 1.0e-9);
            expectWithinAbsoluteError (module->getFlutterRateHz(), 4.0, 1.0e-9);

            settings.tempoBpm = 60.0f;
            settings.lengthIndex = 1;               // 1 beat at 60 BPM
            module->setSettings (settings);
            expectWithinAbsoluteError (module->getWowRateHz(), 1.0, 1.0e-9);
        }

        beginTest ("free: the wow rate is 0.8 Hz and the flutter follows its Rate");
        {
            dsp::WowFlutterSettings settings;
            settings.enabled = true;
            settings.flutterRateHz = 12.0f;

            const auto module = makeModule<dsp::WowFlutter> (settings);
            expectWithinAbsoluteError (module->getWowRateHz(), 0.8, 1.0e-9);
            expectWithinAbsoluteError (module->getFlutterRateHz(), 12.0, 1.0e-9);
        }

        beginTest ("correlation 100 %: identical sides come out identical");
        {
            dsp::WowFlutterSettings settings;
            settings.enabled = true;
            settings.wowDepth = 1.0f;
            settings.flutterDepth = 1.0f;
            settings.randomness = 1.0f;
            settings.stereoCorrelation = 1.0f;

            const auto module = makeModule<dsp::WowFlutter> (settings);
            const auto output = runStereo (*module, input, input);

            expect (identicalSignals (output.first, output.second), "the sides moved apart at full correlation");
        }

        beginTest ("correlation 0 %: identical sides come out different");
        {
            dsp::WowFlutterSettings settings;
            settings.enabled = true;
            settings.wowDepth = 1.0f;
            settings.flutterDepth = 1.0f;
            settings.randomness = 1.0f;
            settings.stereoCorrelation = 0.0f;

            const auto module = makeModule<dsp::WowFlutter> (settings);
            const auto output = runStereo (*module, input, input);

            expect (maxDifferenceBetween (output.first, output.second, settleSamples, input.size()) > 1.0e-3,
                    "the sides did not move apart at zero correlation");
        }

        beginTest ("the output stays finite and bounded at the fastest settings");
        {
            dsp::WowFlutterSettings settings;
            settings.enabled = true;
            settings.sync = true;
            settings.tempoBpm = 300.0f;
            settings.lengthIndex = 0;               // half a beat: the wow at 10 Hz, the flutter at 80 Hz
            settings.wowDepth = 1.0f;
            settings.flutterDepth = 1.0f;
            settings.randomness = 1.0f;
            settings.stereoCorrelation = 0.0f;

            const auto module = makeModule<dsp::WowFlutter> (settings);
            const auto output = runStereo (*module, input, input).first;

            bool finite = true;
            float peak = 0.0f;

            for (const auto sample : output)
            {
                finite = finite && std::isfinite (sample);
                peak = juce::jmax (peak, std::abs (sample));
            }

            expect (finite, "the output contains a value that is not finite");
            expect (peak < 0.6f, "the output peak grew well past the input peak");
        }
    }
};

//==============================================================================
class StereoWidthTests final : public juce::UnitTest
{
public:
    StereoWidthTests() : juce::UnitTest ("StereoWidth", "Hordak DSP") {}

    void runTest() override
    {
        const auto left = makeSine (1000.0, 0.4f, 24000);
        const auto right = makeSine (300.0, 0.2f, 24000);

        beginTest ("off: the input passes unchanged, whatever the width");
        {
            dsp::StereoSettings settings;          // enabled is false
            settings.width = 0.0f;

            const auto module = makeModule<dsp::StereoWidth> (settings);
            const auto output = runStereo (*module, left, right);

            expect (identicalSignals (output.first, left) && identicalSignals (output.second, right),
                    "the module changed the signal while it was off");
        }

        beginTest ("on at width 100 %: the input passes bit-exact");
        {
            dsp::StereoSettings settings;
            settings.enabled = true;
            settings.width = 1.0f;

            const auto module = makeModule<dsp::StereoWidth> (settings);
            const auto output = runStereo (*module, left, right);

            expect (identicalSignals (output.first, left) && identicalSignals (output.second, right),
                    "width 100 % changed the signal");
        }

        beginTest ("width 0 %: both sides become the mid of the two inputs");
        {
            dsp::StereoSettings settings;
            settings.enabled = true;
            settings.width = 0.0f;

            const auto module = makeModule<dsp::StereoWidth> (settings);
            const auto output = runStereo (*module, left, right);

            bool mono = true;

            for (size_t n = 0; n < left.size(); ++n)
            {
                const auto mid = 0.5f * (left[n] + right[n]);
                mono = mono && juce::approximatelyEqual (output.first[n], mid)
                            && juce::approximatelyEqual (output.second[n], mid);
            }

            expect (mono, "the sides were not the mid at width 0");
        }

        beginTest ("width 200 %: the side signal is doubled");
        {
            const std::vector<float> one (1000, 1.0f);
            const std::vector<float> zero (1000, 0.0f);

            dsp::StereoSettings settings;
            settings.enabled = true;
            settings.width = 2.0f;

            const auto module = makeModule<dsp::StereoWidth> (settings);
            const auto output = runStereo (*module, one, zero);

            // mid = 0.5, side = 0.5 doubled = 1.0: left 1.5, right -0.5.
            expectWithinAbsoluteError (output.first.back(), 1.5f, 1.0e-6f);
            expectWithinAbsoluteError (output.second.back(), -0.5f, 1.0e-6f);
        }

        beginTest ("the global stereo image: 100 % is bit-exact, 0 % gives two equal sides");
        {
            dsp::StereoImage image;
            image.prepare (testSampleRate);
            image.setWidth (1.0f);
            image.reset();

            const auto unity = runStereo (image, left, right);
            expect (identicalSignals (unity.first, left) && identicalSignals (unity.second, right),
                    "the global image changed the signal at 100 %");

            image.setWidth (0.0f);
            image.reset();

            const auto mono = runStereo (image, left, right);
            expect (identicalSignals (mono.first, mono.second), "the global image left the sides different at 0 %");
        }
    }
};

//==============================================================================
class AnalogDriftTests final : public juce::UnitTest
{
public:
    AnalogDriftTests() : juce::UnitTest ("AnalogDrift", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("amount 0 passes the input bit-exact");
        {
            dsp::AnalogDrift drift;
            drift.prepare (testSampleRate);
            drift.setAmount (0.0f);
            drift.reset();

            const auto input = makeSine (1000.0, 0.4f, 24000);
            const auto output = runStereo (drift, input, input);

            expect (identicalSignals (output.first, input) && identicalSignals (output.second, input),
                    "zero drift changed the signal");
        }

        beginTest ("both channels drift alike: identical inputs give identical outputs");
        {
            dsp::AnalogDrift drift;
            drift.prepare (testSampleRate);
            drift.setAmount (1.0f);
            drift.reset();

            const auto input = makeSine (1000.0, 0.4f, 4 * 48000);
            const auto output = runStereo (drift, input, input);

            expect (identicalSignals (output.first, output.second), "the drift moved the two channels apart");
        }

        beginTest ("the level drifts, by about 1.5 dB at most at full amount");
        {
            dsp::AnalogDrift drift;
            drift.prepare (testSampleRate);
            drift.setAmount (1.0f);
            drift.reset();

            const auto input = makeSine (1000.0, 0.3f, 20 * 48000);
            const auto output = runStereo (drift, input, input).first;

            // Half-second windows hold a whole number of cycles at 1 kHz, so each RMS is exact.
            const auto inputRms = 0.3 / std::sqrt (2.0);
            double lowest = 1.0e9;
            double highest = -1.0e9;

            for (size_t start = 0; start + 24000 <= output.size(); start += 24000)
            {
                const auto decibels = juce::Decibels::gainToDecibels (rmsBetween (output, start, start + 24000) / inputRms);
                lowest = juce::jmin (lowest, decibels);
                highest = juce::jmax (highest, decibels);
            }

            expect (highest - lowest > 0.1, "the level did not drift");
            expect (lowest > -2.0 && highest < 2.0, "the level drifted by more than 2 dB");
        }
    }
};

//==============================================================================
WowFlutterTests wowFlutterTests;
StereoWidthTests stereoWidthTests;
AnalogDriftTests analogDriftTests;

} // namespace
