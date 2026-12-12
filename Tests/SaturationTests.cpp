// Unit tests for the saturation module (phase 2c). Built into HordakTests with the other test files.

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "DSP/Saturation.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testSampleRate = 48000.0;
constexpr int testBlockSize = 512;
constexpr int settleSamples = 24000;     // 0.5 s: the 20 ms on-ramp and the 5 Hz DC blocker settle
constexpr int measureSamples = 48000;    // 1 s: a whole number of cycles of every whole-hertz tone used here
constexpr int totalSamples = settleSamples + measureSamples;

// Settings for a module that is on, at full amount and full mix, with the pure curve of its type.
// Each test changes only what it checks.
dsp::SaturationSettings settingsFor (dsp::SaturationType type)
{
    dsp::SaturationSettings settings;
    settings.enabled = true;
    settings.type = type;
    settings.amount = 1.0f;
    settings.mix = 1.0f;
    settings.harmonics = 0.0f;
    return settings;
}

// A sine at a whole number of hertz, so the measured second holds an exact number of cycles.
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

// A module, prepared at the test rate with the given settings.
std::unique_ptr<dsp::Saturation> makeModule (const dsp::SaturationSettings& settings)
{
    auto module = std::make_unique<dsp::Saturation>();
    module->prepare (testSampleRate, testBlockSize, 2);
    module->setSettings (settings);
    return module;
}

// Runs the module over the signal in host-sized blocks. Returns the left channel.
std::vector<float> run (dsp::Saturation& module, const std::vector<float>& input)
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

// Mean of the measured second.
double meanOfMeasured (const std::vector<float>& output)
{
    double sum = 0.0;

    for (int n = 0; n < measureSamples; ++n)
        sum += static_cast<double> (output[static_cast<size_t> (settleSamples + n)]);

    return sum / measureSamples;
}

// RMS of the difference between the output and the input delayed by the latency, over the measured second.
double residualRms (const std::vector<float>& input, const std::vector<float>& output, int latency)
{
    double sum = 0.0;

    for (int n = 0; n < measureSamples; ++n)
    {
        const auto i = static_cast<size_t> (settleSamples + n);
        const auto difference = static_cast<double> (output[i])
                              - static_cast<double> (input[i - static_cast<size_t> (latency)]);
        sum += difference * difference;
    }

    return std::sqrt (sum / measureSamples);
}

//==============================================================================
class SaturationTests final : public juce::UnitTest
{
public:
    SaturationTests() : juce::UnitTest ("Saturation", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("every type stays finite and below full scale, even far beyond full scale");
        {
            const auto input = makeSine (1000.0, 4.0f);

            for (int t = 0; t < static_cast<int> (dsp::SaturationType::count); ++t)
            {
                auto settings = settingsFor (static_cast<dsp::SaturationType> (t));
                settings.boost = true;
                settings.driveDb = 24.0f;
                settings.bias = 0.5f;
                settings.harmonics = 1.0f;

                const auto output = run (*makeModule (settings), input);
                bool wellBehaved = true;

                // Checked after the 0.5 s settle: while the module switches on, the dry input (amplitude 4.0) passes through.
                for (size_t n = static_cast<size_t> (settleSamples); n < output.size(); ++n)
                    wellBehaved = wellBehaved && std::isfinite (output[n]) && std::abs (output[n]) < 1.0f;

                expect (wellBehaved, "type " + juce::String (t) + " left [-1, 1) or produced a non-finite sample");
            }
        }

        beginTest ("every type reshapes a sine, so the output is audible and differs from the input");
        {
            const auto input = makeSine (1000.0, 0.3f);

            for (int t = 0; t < static_cast<int> (dsp::SaturationType::count); ++t)
            {
                auto settings = settingsFor (static_cast<dsp::SaturationType> (t));
                settings.driveDb = 12.0f;

                auto module = makeModule (settings);
                const auto output = run (*module, input);

                expect (rmsOfMeasured (output) > 0.02, "type " + juce::String (t) + " is silent or too quiet");
                expect (residualRms (input, output, module->getLatencySamples()) > 0.01,
                        "type " + juce::String (t) + " does not change the sine");
            }
        }

        beginTest ("amount 0 passes the clean input through bit-exact, delayed by the latency");
        {
            const auto input = makeSine (1000.0, 0.8f);

            for (int t = 0; t < static_cast<int> (dsp::SaturationType::count); ++t)
            {
                auto settings = settingsFor (static_cast<dsp::SaturationType> (t));
                settings.amount = 0.0f;
                settings.boost = true;
                settings.driveDb = 24.0f;

                auto module = makeModule (settings);
                const auto output = run (*module, input);
                const auto latency = static_cast<size_t> (module->getLatencySamples());
                bool identical = true;

                for (size_t n = latency; n < output.size(); ++n)
                    identical = identical && juce::exactlyEqual (output[n], input[n - latency]);

                expect (identical, "type " + juce::String (t) + " changed the clean signal at amount 0");
            }
        }

        beginTest ("mix 0 passes the clean input through bit-exact, delayed by the latency");
        {
            const auto input = makeSine (1000.0, 0.8f);

            auto settings = settingsFor (dsp::SaturationType::fuzz);
            settings.mix = 0.0f;
            settings.driveDb = 24.0f;

            auto module = makeModule (settings);
            const auto output = run (*module, input);
            const auto latency = static_cast<size_t> (module->getLatencySamples());
            bool identical = true;

            for (size_t n = latency; n < output.size(); ++n)
                identical = identical && juce::exactlyEqual (output[n], input[n - latency]);

            expect (identical, "mix 0 changed the clean signal");
        }

        beginTest ("drive adds harmonics: a quiet tape stage is almost linear, a driven one is not");
        {
            const auto input = makeSine (1000.0, 0.2f);

            auto quiet = settingsFor (dsp::SaturationType::tape);
            quiet.driveDb = 0.0f;

            auto driven = settingsFor (dsp::SaturationType::tape);
            driven.driveDb = 24.0f;

            const auto quietOutput = run (*makeModule (quiet), input);
            const auto drivenOutput = run (*makeModule (driven), input);

            const auto quietThird = amplitudeAt (quietOutput, 3000.0) / amplitudeAt (quietOutput, 1000.0);
            const auto drivenThird = amplitudeAt (drivenOutput, 3000.0) / amplitudeAt (drivenOutput, 1000.0);

            logMessage ("third harmonic: quiet " + juce::String (quietThird, 4)
                        + ", driven " + juce::String (drivenThird, 4));

            expect (quietThird < 0.01, "a quiet signal already has a strong third harmonic");
            expect (drivenThird > 0.1, "the driven signal has no clear third harmonic");
        }

        beginTest ("bias makes a symmetric curve asymmetric, which adds even harmonics");
        {
            const auto input = makeSine (1000.0, 0.3f);

            auto centred = settingsFor (dsp::SaturationType::hardClipping);
            centred.driveDb = 12.0f;

            auto offset = centred;
            offset.bias = 1.0f;

            const auto centredOutput = run (*makeModule (centred), input);
            const auto offsetOutput = run (*makeModule (offset), input);

            expect (amplitudeAt (centredOutput, 2000.0) < 0.001, "a symmetric curve produced even harmonics");
            expect (amplitudeAt (offsetOutput, 2000.0) > 0.01, "bias did not make the curve asymmetric");
        }

        beginTest ("the DC that bias leaves behind is removed");
        {
            const auto input = makeSine (1000.0, 0.3f);

            auto settings = settingsFor (dsp::SaturationType::tape);
            settings.driveDb = 12.0f;
            settings.bias = 1.0f;

            const auto output = run (*makeModule (settings), input);

            expect (std::abs (meanOfMeasured (output)) < 0.001, "a DC offset reached the output");
        }

        beginTest ("Tone darkens the top end below the middle and brightens it above");
        {
            const auto input = makeSine (8000.0, 0.2f);

            const auto atTone = [&input] (float tone)
            {
                auto settings = settingsFor (dsp::SaturationType::tape);
                settings.tone = tone;
                return amplitudeAt (run (*makeModule (settings), input), 8000.0);
            };

            const auto dark = atTone (0.0f);
            const auto flat = atTone (0.5f);
            const auto bright = atTone (1.0f);

            expect (dark < 0.5 * flat, "the dark setting did not cut the top end");
            expect (bright > 1.5 * flat, "the bright setting did not lift the top end");
        }

        beginTest ("oversampling keeps a hard clipper's aliasing at least 10 dB below the same clipper at the base rate");
        {
            const auto input = makeSine (15000.0, 0.5f);

            auto settings = settingsFor (dsp::SaturationType::hardClipping);
            settings.driveDb = 12.0f;

            const auto output = run (*makeModule (settings), input);

            // The same curve at the base rate, with no oversampling. Its 3 kHz content is the 45 kHz
            // third harmonic folded down, which the oversampled path should remove.
            const auto drive = juce::Decibels::decibelsToGain (12.0f);
            const auto stageGain = 1.0f / std::sqrt (drive);
            std::vector<float> direct (input.size());

            for (size_t n = 0; n < input.size(); ++n)
                direct[n] = stageGain * juce::jlimit (-1.0f, 1.0f, drive * input[n]);

            const auto aliasDirect = amplitudeAt (direct, 3000.0);
            const auto aliasOversampled = amplitudeAt (output, 3000.0);

            logMessage ("3 kHz alias: base rate " + juce::String (aliasDirect, 5)
                        + ", oversampled " + juce::String (aliasOversampled, 5));

            expect (aliasOversampled < 0.3162 * aliasDirect, "oversampling did not lower the alias by 10 dB");
        }

        beginTest ("Output scales the processed signal by exactly its gain");
        {
            const auto input = makeSine (1000.0, 0.3f);

            auto unity = settingsFor (dsp::SaturationType::tube);
            auto boosted = unity;
            boosted.outputDb = 6.0f;

            const auto unityOutput = run (*makeModule (unity), input);
            const auto boostedOutput = run (*makeModule (boosted), input);

            expectWithinAbsoluteError (rmsOfMeasured (boostedOutput) / rmsOfMeasured (unityOutput),
                                       juce::Decibels::decibelsToGain (6.0), 1.0e-3);
        }

        beginTest ("the module reports a small, fixed latency from its oversampling filters");
        {
            const auto latency = makeModule (settingsFor (dsp::SaturationType::tape))->getLatencySamples();
            logMessage ("saturation latency: " + juce::String (latency) + " samples");

            expect (latency > 0 && latency <= 32, "latency " + juce::String (latency) + " samples is outside 1 to 32");
        }

        beginTest ("reset clears the oversampler and filter state");
        {
            auto module = makeModule (settingsFor (dsp::SaturationType::fuzz));
            run (*module, makeSine (1000.0, 0.5f));

            module->reset();

            const std::vector<float> silence (static_cast<size_t> (2 * testBlockSize), 0.0f);
            const auto output = run (*module, silence);
            bool allZero = true;

            for (const auto value : output)
                allZero = allZero && juce::exactlyEqual (value, 0.0f);

            expect (allZero, "the tail of the old signal came out after reset()");
        }
    }
};

// The test object registers itself with juce::UnitTest when it is constructed.
SaturationTests saturationTests;

} // namespace
