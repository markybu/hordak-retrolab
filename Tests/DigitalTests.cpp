// Unit tests for the digital degradation module and the codec (phase 2d). Built into HordakTests with the other test files.

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <vector>

#include "DSP/Codec.h"
#include "DSP/DigitalDegradation.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testSampleRate = 48000.0;
constexpr int testBlockSize = 512;
constexpr int settleSamples = 4800;     // 0.1 s: the 20 ms on-ramp and the filters settle
constexpr int measureSamples = 48000;   // 1 s: a whole number of cycles of every whole-hertz tone used here
constexpr int totalSamples = settleSamples + measureSamples;

// A sine at a whole number of hertz, over the whole signal.
std::vector<float> makeSine (double hz, float amplitude)
{
    std::vector<float> signal (static_cast<size_t> (totalSamples));

    for (int n = 0; n < totalSamples; ++n)
    {
        const auto phase = juce::MathConstants<double>::twoPi * hz * static_cast<double> (n) / testSampleRate;
        signal[static_cast<size_t> (n)] = amplitude * static_cast<float> (std::sin (phase));
    }

    return signal;
}

// A ramp from -1 to 1. Each sample differs from the one before, so any repeat in the output comes from the module.
std::vector<float> makeRamp()
{
    std::vector<float> signal (static_cast<size_t> (totalSamples));

    for (int n = 0; n < totalSamples; ++n)
        signal[static_cast<size_t> (n)] = -1.0f + 2.0f * static_cast<float> (n) / static_cast<float> (totalSamples - 1);

    return signal;
}

// Runs a module over the signal in host-sized blocks, in stereo. Returns the left channel.
template <typename Module>
std::vector<float> run (Module& module, const std::vector<float>& input)
{
    std::vector<float> output;
    output.reserve (input.size());

    juce::AudioBuffer<float> buffer (2, testBlockSize);

    for (size_t start = 0; start < input.size(); start += testBlockSize)
    {
        const auto count = static_cast<int> (std::min (input.size() - start, static_cast<size_t> (testBlockSize)));

        buffer.setSize (2, count, false, false, true);
        buffer.copyFrom (0, 0, input.data() + start, count);
        buffer.copyFrom (1, 0, input.data() + start, count);

        module.process (buffer);

        output.insert (output.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + count);
    }

    return output;
}

// Amplitude of one frequency in the measured second of an output. Exact for whole-hertz tones.
double amplitudeAt (const std::vector<float>& output, double hz)
{
    const auto* measured = output.data() + settleSamples;
    double re = 0.0;
    double im = 0.0;

    for (int n = 0; n < measureSamples; ++n)
    {
        const auto phase = juce::MathConstants<double>::twoPi * hz * static_cast<double> (n) / testSampleRate;
        re += static_cast<double> (measured[n]) * std::cos (phase);
        im += static_cast<double> (measured[n]) * std::sin (phase);
    }

    return 2.0 * std::sqrt (re * re + im * im) / measureSamples;
}

// RMS of the measured second.
double rmsOfMeasured (const std::vector<float>& output)
{
    double sum = 0.0;

    for (int n = 0; n < measureSamples; ++n)
    {
        const auto value = static_cast<double> (output[static_cast<size_t> (settleSamples + n)]);
        sum += value * value;
    }

    return std::sqrt (sum / measureSamples);
}

// Lengths of the runs of equal consecutive values in the measured second. The first run starts at the end of
// the settle, so it is cut short and dropped. The last run is still open when the window ends, so it is not counted.
std::vector<int> runLengths (const std::vector<float>& output)
{
    std::vector<int> lengths;
    int length = 0;

    for (size_t n = settleSamples; n < output.size(); ++n)
    {
        if (length > 0 && juce::exactlyEqual (output[n], output[n - 1]))
        {
            ++length;
        }
        else
        {
            if (length > 0)
                lengths.push_back (length);

            length = 1;
        }
    }

    if (! lengths.empty())
        lengths.erase (lengths.begin());

    return lengths;
}

// Settings for a module that is on, at full amount and full mix, with no degradation.
// Each test changes only the controls it checks.
dsp::DigitalSettings effectSettings()
{
    dsp::DigitalSettings settings;
    settings.enabled = true;
    settings.amount = 1.0f;
    settings.mix = 1.0f;
    return settings;
}

// A module, prepared at the test rate with the given settings.
std::unique_ptr<dsp::DigitalDegradation> makeModule (const dsp::DigitalSettings& settings)
{
    auto module = std::make_unique<dsp::DigitalDegradation>();
    module->prepare (testSampleRate, testBlockSize, 2);
    module->setSettings (settings);
    return module;
}

class DigitalTests final : public juce::UnitTest
{
public:
    DigitalTests() : juce::UnitTest ("DigitalDegradation", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("off, the module passes the signal bit-exact");
        {
            auto settings = effectSettings();
            settings.enabled = false;
            settings.bits = 4.0f;
            settings.crush = 1.0f;
            settings.rateHz = 12000.0f;

            const auto input = makeRamp();
            const auto output = run (*makeModule (settings), input);
            bool identical = true;

            for (size_t n = 0; n < input.size(); ++n)
                identical = identical && juce::exactlyEqual (output[n], input[n]);

            expect (identical, "the signal changed while the module was off");
        }

        beginTest ("on at the default settings, the signal passes unchanged");
        {
            dsp::DigitalSettings settings;     // the defaults, switched on
            settings.enabled = true;

            const auto input = makeSine (1000.0, 0.5f);
            const auto output = run (*makeModule (settings), input);
            float largest = 0.0f;

            for (size_t n = settleSamples; n < output.size(); ++n)   // after the 20 ms on-ramp
                largest = juce::jmax (largest, std::abs (output[n] - input[n]));

            expectWithinAbsoluteError (largest, 0.0f, 1.0e-6f);
        }

        beginTest ("at 16 bits the rounding is off, so Crush changes nothing");
        {
            auto settings = effectSettings();
            settings.bits = 16.0f;
            settings.crush = 1.0f;
            settings.rateHz = 48000.0f;

            const auto input = makeSine (1000.0, 0.5f);
            const auto output = run (*makeModule (settings), input);
            float largest = 0.0f;

            for (size_t n = settleSamples; n < output.size(); ++n)   // after the 20 ms on-ramp
                largest = juce::jmax (largest, std::abs (output[n] - input[n]));

            expectWithinAbsoluteError (largest, 0.0f, 1.0e-6f);
        }

        beginTest ("bit depth quantizes the signal to 2^bits steps");
        {
            auto settings = effectSettings();
            settings.bits = 4.0f;
            settings.crush = 1.0f;

            const auto output = run (*makeModule (settings), makeRamp());
            std::set<long> levels;

            for (size_t n = settleSamples; n < output.size(); ++n)
                levels.insert (std::lround (output[n] * 1.0e4f));

            // 4 bit: eight steps on each side of zero, so 17 levels in [-1, 1].
            expect (levels.size() >= 15 && levels.size() <= 17,
                    "found " + juce::String (static_cast<int> (levels.size())) + " levels, expected 17");
        }

        beginTest ("sample-rate reduction holds each sample for its interval");
        {
            auto settings = effectSettings();
            settings.rateHz = 12000.0f;     // one capture every 4 samples at 48 kHz

            const auto runs = runLengths (run (*makeModule (settings), makeRamp()));
            int wrong = 0;

            for (const auto length : runs)
                wrong += (length != 4) ? 1 : 0;

            expect (runs.size() > 1000, "too few runs to judge");
            expectEquals (wrong, 0);
        }

        beginTest ("linear interpolation changes the output on every sample of a ramp");
        {
            auto settings = effectSettings();
            settings.rateHz = 12000.0f;
            settings.interpolation = dsp::DigitalInterpolation::linear;

            const auto output = run (*makeModule (settings), makeRamp());
            int unchanged = 0;

            for (size_t n = settleSamples + 1; n < output.size(); ++n)
                unchanged += juce::exactlyEqual (output[n], output[n - 1]) ? 1 : 0;

            expect (unchanged <= 10, "the output stayed flat " + juce::String (unchanged) + " times on a ramp");
        }

        beginTest ("jitter makes the intervals irregular");
        {
            auto settings = effectSettings();
            settings.rateHz = 12000.0f;
            settings.jitter = 1.0f;

            const auto runs = runLengths (run (*makeModule (settings), makeRamp()));
            const std::set<int> lengths (runs.begin(), runs.end());

            expect (lengths.size() >= 2, "every interval had the same length");
        }

        beginTest ("digital noise adds hiss to silence, and none at zero noise");
        {
            const std::vector<float> silence (static_cast<size_t> (totalSamples), 0.0f);

            auto noisy = effectSettings();
            noisy.noise = 1.0f;

            const auto hiss = rmsOfMeasured (run (*makeModule (noisy), silence));

            // Uniform noise with a peak of 0.01 has an RMS of 0.01 / sqrt(3), about 0.0058.
            expect (hiss > 0.004 && hiss < 0.008, "hiss RMS " + juce::String (hiss) + " is outside 0.004 to 0.008");

            const auto none = run (*makeModule (effectSettings()), silence);
            bool allZero = true;

            for (const auto value : none)
                allZero = allZero && juce::exactlyEqual (value, 0.0f);

            expect (allZero, "silence came out non-zero with the noise at 0");
        }

        beginTest ("artifacts make short stutters in a ramp");
        {
            auto settings = effectSettings();
            settings.artifacts = 1.0f;

            const auto runs = runLengths (run (*makeModule (settings), makeRamp()));
            int stutters = 0;

            for (const auto length : runs)
                stutters += (length >= 2) ? 1 : 0;

            // The chance is 0.0005 per sample, so about 24 stutters are expected in the measured second.
            expect (stutters > 10, "only " + juce::String (stutters) + " stutters in one second");
        }

        beginTest ("Tone below the middle darkens the highs and keeps the bass");
        {
            auto dark = effectSettings();
            dark.tone = 0.0f;

            const auto flatHigh = amplitudeAt (run (*makeModule (effectSettings()), makeSine (8000.0, 0.5f)), 8000.0);
            const auto darkHigh = amplitudeAt (run (*makeModule (dark), makeSine (8000.0, 0.5f)), 8000.0);
            const auto darkLow = amplitudeAt (run (*makeModule (dark), makeSine (200.0, 0.5f)), 200.0);

            expect (darkHigh < 0.3 * flatHigh, "8 kHz only fell to " + juce::String (darkHigh / flatHigh) + " of flat");
            expect (darkLow > 0.9 * 0.5, "200 Hz fell to " + juce::String (darkLow));
        }

        beginTest ("the module adds no latency");
        {
            expectEquals (makeModule (effectSettings())->getLatencySamples(), 0);
        }

        beginTest ("reset clears the hold, the stutters and the tone filters");
        {
            auto settings = effectSettings();
            settings.rateHz = 12000.0f;
            settings.artifacts = 1.0f;
            settings.tone = 0.0f;

            auto module = makeModule (settings);
            run (*module, makeSine (1000.0, 0.5f));
            module->reset();

            const std::vector<float> silence (static_cast<size_t> (2 * testBlockSize), 0.0f);
            const auto output = run (*module, silence);
            bool allZero = true;

            for (const auto value : output)
                allZero = allZero && juce::exactlyEqual (value, 0.0f);

            expect (allZero, "the old signal came out after reset()");
        }

        beginTest ("the same input gives the same output after reset, so the random parts repeat");
        {
            auto settings = effectSettings();
            settings.rateHz = 12000.0f;
            settings.jitter = 1.0f;
            settings.noise = 1.0f;
            settings.artifacts = 1.0f;
            settings.crush = 0.5f;

            // reset() sets the on/off fade to its target at once. Reset before the first run as well, so both runs
            // start fully on. Otherwise the first run would fade in over its first 20 ms and differ.
            auto module = makeModule (settings);
            module->reset();
            const auto input = makeSine (1000.0, 0.5f);
            const auto first = run (*module, input);
            module->reset();
            const auto second = run (*module, input);

            bool identical = first.size() == second.size();

            for (size_t n = 0; identical && n < first.size(); ++n)
                identical = juce::exactlyEqual (first[n], second[n]);

            expect (identical, "the second run differed from the first");
        }

        beginTest ("a mono buffer is processed without error");
        {
            auto settings = effectSettings();
            settings.bits = 4.0f;
            settings.crush = 1.0f;

            auto module = makeModule (settings);
            juce::AudioBuffer<float> mono (1, testBlockSize);

            for (int n = 0; n < testBlockSize; ++n)
                mono.setSample (0, n, 0.5f * static_cast<float> (std::sin (0.1 * n)));

            module->process (mono);

            bool finite = true;

            for (int n = 0; n < testBlockSize; ++n)
                finite = finite && std::isfinite (mono.getSample (0, n));

            expect (finite, "the mono output contains a non-finite value");
        }
    }
};

// A codec, prepared at the test rate with the given settings.
std::unique_ptr<dsp::Codec> makeCodec (const dsp::CodecSettings& settings)
{
    auto codec = std::make_unique<dsp::Codec>();
    codec->prepare (testSampleRate, testBlockSize, 2);
    codec->setSettings (settings);
    return codec;
}

// Settings for a codec that is on, at full amount and full mix, with no narrowing and no smear.
dsp::CodecSettings codecEffectSettings()
{
    dsp::CodecSettings settings;
    settings.enabled = true;
    settings.amount = 1.0f;
    settings.mix = 1.0f;
    return settings;
}

class CodecTests final : public juce::UnitTest
{
public:
    CodecTests() : juce::UnitTest ("Codec", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("off, the codec passes the signal bit-exact");
        {
            auto settings = codecEffectSettings();
            settings.enabled = false;
            settings.bandwidth = 0.0f;
            settings.smear = 1.0f;

            const auto input = makeSine (1000.0, 0.5f);
            const auto output = run (*makeCodec (settings), input);
            bool identical = true;

            for (size_t n = 0; n < input.size(); ++n)
                identical = identical && juce::exactlyEqual (output[n], input[n]);

            expect (identical, "the signal changed while the codec was off");
        }

        beginTest ("on at the default settings, the signal passes unchanged");
        {
            dsp::CodecSettings settings;     // the defaults, switched on
            settings.enabled = true;

            const auto input = makeSine (1000.0, 0.5f);
            const auto output = run (*makeCodec (settings), input);
            float largest = 0.0f;

            for (size_t n = settleSamples; n < output.size(); ++n)   // after the 20 ms on-ramp
                largest = juce::jmax (largest, std::abs (output[n] - input[n]));

            expectWithinAbsoluteError (largest, 0.0f, 1.0e-6f);
        }

        beginTest ("a narrow bandwidth removes the highs and keeps the lows");
        {
            auto settings = codecEffectSettings();
            settings.bandwidth = 0.0f;      // 1.5 kHz

            const auto high = amplitudeAt (run (*makeCodec (settings), makeSine (8000.0, 0.5f)), 8000.0);
            const auto low = amplitudeAt (run (*makeCodec (settings), makeSine (500.0, 0.5f)), 500.0);

            expect (high < 0.05, "8 kHz only fell to " + juce::String (high));   // 0.5 down by 20 dB is 0.05
            expectWithinAbsoluteError (low, 0.5, 0.02);
        }

        beginTest ("smear spreads an impulse, so its peak falls");
        {
            std::vector<float> impulse (static_cast<size_t> (totalSamples), 0.0f);
            impulse[settleSamples] = 1.0f;

            auto smeared = codecEffectSettings();
            smeared.smear = 1.0f;

            const auto peakOf = [] (const std::vector<float>& output)
            {
                float peak = 0.0f;

                for (size_t n = settleSamples; n < settleSamples + 2000; ++n)
                    peak = juce::jmax (peak, std::abs (output[n]));

                return peak;
            };

            const auto plainPeak = peakOf (run (*makeCodec (codecEffectSettings()), impulse));
            const auto smearedPeak = peakOf (run (*makeCodec (smeared), impulse));

            expect (plainPeak > 0.99f, "the plain impulse peak was " + juce::String (plainPeak));
            expect (smearedPeak < 0.9f, "the smeared peak was " + juce::String (smearedPeak));
        }

        beginTest ("the codec adds no latency");
        {
            expectEquals (makeCodec (codecEffectSettings())->getLatencySamples(), 0);
        }

        beginTest ("reset clears the filter and the smear stages");
        {
            auto settings = codecEffectSettings();
            settings.bandwidth = 0.0f;
            settings.smear = 1.0f;

            auto codec = makeCodec (settings);
            run (*codec, makeSine (1000.0, 0.5f));
            codec->reset();

            const std::vector<float> silence (static_cast<size_t> (2 * testBlockSize), 0.0f);
            const auto output = run (*codec, silence);
            bool allZero = true;

            for (const auto value : output)
                allZero = allZero && juce::exactlyEqual (value, 0.0f);

            expect (allZero, "the old signal came out after reset()");
        }
    }
};

// The test objects register themselves with juce::UnitTest when they are constructed.
DigitalTests digitalTests;
CodecTests codecTests;

} // namespace
