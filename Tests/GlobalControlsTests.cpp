// Unit tests for the global controls of the signal chain (phase 4c): the latency, Dry/Wet, Bypass, Magnitude and
// Output Protection, as the whole chain runs them. Built into HordakTests with the other test files.

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "DSP/SignalChain.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testSampleRate = 48000.0;
constexpr int blockSize = 512;

// A sine of the given frequency and amplitude at 48 kHz, one value per sample.
std::vector<float> makeSine (double frequency, int count, float amplitude)
{
    std::vector<float> sine (static_cast<size_t> (count));

    for (int n = 0; n < count; ++n)
        sine[static_cast<size_t> (n)] = amplitude
            * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * frequency * n / testSampleRate));

    return sine;
}

// A chain prepared at 48 kHz, with the settings applied and the fades already finished.
std::unique_ptr<dsp::SignalChain> makeChain (const dsp::SignalSettings& settings)
{
    auto chain = std::make_unique<dsp::SignalChain>();
    chain->prepare (testSampleRate, blockSize, 2);
    chain->setSettings (settings);
    chain->reset();
    return chain;
}

// Runs the chain over the signal in blocks, as a host would, and returns the left channel.
std::vector<float> runChain (dsp::SignalChain& chain, const std::vector<float>& input)
{
    std::vector<float> output;
    output.reserve (input.size());

    for (size_t start = 0; start < input.size(); start += static_cast<size_t> (blockSize))
    {
        const auto count = static_cast<int> (std::min (input.size() - start, static_cast<size_t> (blockSize)));
        juce::AudioBuffer<float> buffer (2, count);

        for (int ch = 0; ch < 2; ++ch)
            buffer.copyFrom (ch, 0, input.data() + start, count);

        chain.process (buffer);

        for (int n = 0; n < count; ++n)
            output.push_back (buffer.getSample (0, n));
    }

    return output;
}

// The number of samples where the output differs from the input delayed by the latency.
size_t countMismatchesDelayed (const std::vector<float>& output, const std::vector<float>& input, size_t latency)
{
    size_t mismatches = 0;

    for (size_t n = latency; n < output.size(); ++n)
        if (! juce::exactlyEqual (output[n], input[n - latency]))
            ++mismatches;

    return mismatches;
}

// The number of samples where two outputs of the same length differ, from the given position on.
size_t countDifferences (const std::vector<float>& a, const std::vector<float>& b, size_t from)
{
    size_t differences = 0;

    for (size_t n = from; n < a.size(); ++n)
        if (! juce::exactlyEqual (a[n], b[n]))
            ++differences;

    return differences;
}

// The largest absolute value of a signal.
float peakOf (const std::vector<float>& signal)
{
    float largest = 0.0f;

    for (const auto x : signal)
        largest = juce::jmax (largest, std::abs (x));

    return largest;
}

// A saturation that is clearly audible, so a change in its amount or in Dry/Wet shows in the output.
void enableSaturation (dsp::SignalSettings& settings)
{
    settings.saturation.enabled = true;
    settings.saturation.type = dsp::SaturationType::tape;
    settings.saturation.driveDb = 12.0f;
    settings.saturation.amount = 1.0f;
}

//==============================================================================
class GlobalControlsTests final : public juce::UnitTest
{
public:
    GlobalControlsTests() : juce::UnitTest ("Global controls of the chain", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("an idle chain passes the signal delayed by its whole latency, bit for bit");
        {
            auto chain = makeChain ({});
            const auto input = makeSine (1000.0, 48000, 0.4f);
            const auto output = runChain (*chain, input);

            expect (countMismatchesDelayed (output, input, static_cast<size_t> (chain->getLatencySamples())) == 0,
                    "the idle chain changed the signal beyond its latency");
        }

        beginTest ("the total latency is the sum of its parts: 732 samples at 48 kHz");
        {
            // 240 (wow and flutter) + 96 (tape stop) + 6 (saturation) + 6 (master drive) + 48 (output protection)
            // + 336 (vinyl section: 240 wow and flutter + 96 tape stop) = 732.
            expectEquals (makeChain ({})->getLatencySamples(), 732);
        }

        beginTest ("the latency is the same whatever the switches are, the master drive and the protection included");
        {
            dsp::SignalSettings busy;
            enableSaturation (busy);
            busy.space.enabled = true;
            busy.master.drive = 0.5f;
            busy.outputProtection = false;
            busy.dryWet = 0.5f;

            expectEquals (makeChain (busy)->getLatencySamples(), makeChain ({})->getLatencySamples());
        }

        beginTest ("at Dry/Wet zero the output is the input delayed by the whole latency, scaled by the output gain");
        {
            dsp::SignalSettings settings;
            enableSaturation (settings);
            settings.space.enabled = true;
            settings.space.wet = 1.0f;
            settings.master.drive = 1.0f;
            settings.dryWet = 0.0f;
            settings.outputGainDb = -6.0f;

            auto chain = makeChain (settings);
            const auto input = makeSine (1000.0, 48000, 0.4f);
            const auto output = runChain (*chain, input);
            const auto latency = static_cast<size_t> (chain->getLatencySamples());
            const auto gain = juce::Decibels::decibelsToGain (-6.0f);

            float largestError = 0.0f;

            for (size_t n = latency; n < output.size(); ++n)
                largestError = juce::jmax (largestError, std::abs (output[n] - gain * input[n - latency]));

            expect (largestError < 1.0e-5f, "the dry signal differs from the input by " + juce::String (largestError));
        }

        beginTest ("at Dry/Wet one half the output is the average of the dry and the processed signal");
        {
            dsp::SignalSettings processed;
            enableSaturation (processed);

            auto dry = processed;
            dry.dryWet = 0.0f;

            auto half = processed;
            half.dryWet = 0.5f;

            const auto input = makeSine (1000.0, 48000, 0.3f);
            auto dryChain = makeChain (dry);
            auto wetChain = makeChain (processed);
            auto halfChain = makeChain (half);

            const auto dryOutput = runChain (*dryChain, input);
            const auto wetOutput = runChain (*wetChain, input);
            const auto halfOutput = runChain (*halfChain, input);

            float largestError = 0.0f;

            for (size_t n = static_cast<size_t> (halfChain->getLatencySamples()); n < halfOutput.size(); ++n)
                largestError = juce::jmax (largestError,
                                           std::abs (halfOutput[n] - 0.5f * (dryOutput[n] + wetOutput[n])));

            expect (largestError < 1.0e-5f, "the mix is off by " + juce::String (largestError));
        }

        beginTest ("bypass plays the input delayed by the whole latency, and switching it off returns to the processed signal");
        {
            dsp::SignalSettings processed;
            enableSaturation (processed);
            processed.master.drive = 0.5f;
            processed.space.enabled = true;

            auto bypassed = processed;
            bypassed.bypass = true;

            const auto input = makeSine (1000.0, 48000, 0.4f);
            const std::vector<float> first (input.begin(), input.begin() + 14400);
            const std::vector<float> middle (input.begin() + 14400, input.begin() + 28800);
            const std::vector<float> last (input.begin() + 28800, input.end());

            auto reference = makeChain (processed);
            const auto referenceOutput = runChain (*reference, input);

            auto chain = makeChain (processed);
            runChain (*chain, first);
            chain->setSettings (bypassed);
            const auto middleOutput = runChain (*chain, middle);
            chain->setSettings (processed);
            const auto lastOutput = runChain (*chain, last);

            // Bypassed, after the 20 ms fade: the output is the input, delayed by the whole latency.
            const auto latency = static_cast<size_t> (chain->getLatencySamples());
            size_t bypassMismatches = 0;

            for (size_t m = 1440; m < middleOutput.size(); ++m)
                if (! juce::exactlyEqual (middleOutput[m], input[14400 + m - latency]))
                    ++bypassMismatches;

            // Back on, after the fade: the chain has run the whole time, so it matches the reference exactly.
            const auto returnMismatches = countDifferences (lastOutput, std::vector<float> (referenceOutput.begin() + 28800,
                                                                                            referenceOutput.end()), 1440);

            expect (bypassMismatches == 0, "the bypass did not play the delayed input");
            expect (returnMismatches == 0, "the chain did not return to the processed signal after the bypass");
        }

        beginTest ("magnitude at zero switches the intensities off: the chain then matches the same chain with them off");
        {
            dsp::SignalSettings active;
            enableSaturation (active);
            active.space.enabled = true;
            active.space.wet = 0.5f;
            active.magnitude = 0.0f;

            dsp::SignalSettings idle;

            dsp::SignalSettings full = active;
            full.magnitude = 1.0f;

            const auto input = makeSine (1000.0, 48000, 0.4f);
            auto activeChain = makeChain (active);
            auto idleChain = makeChain (idle);
            auto fullChain = makeChain (full);

            const auto activeOutput = runChain (*activeChain, input);
            const auto idleOutput = runChain (*idleChain, input);
            const auto fullOutput = runChain (*fullChain, input);
            const auto latency = static_cast<size_t> (idleChain->getLatencySamples());

            expect (countDifferences (activeOutput, idleOutput, latency) == 0,
                    "magnitude zero did not switch the intensities off");
            expect (countDifferences (fullOutput, idleOutput, latency) > 0,
                    "magnitude one did not leave the saturation working");
        }

        beginTest ("output protection holds a loud chain below full scale, and off it lets the peaks through");
        {
            dsp::SignalSettings loud;
            loud.inputGainDb = 6.0f;

            dsp::SignalSettings unprotected = loud;
            unprotected.outputProtection = false;

            const auto input = makeSine (1000.0, 48000, 0.9f);
            const auto protectedPeak = peakOf (runChain (*makeChain (loud), input));
            const auto unprotectedPeak = peakOf (runChain (*makeChain (unprotected), input));

            expect (protectedPeak <= 1.0f + 1.0e-5f, "the protected chain went above full scale: " + juce::String (protectedPeak));
            expect (protectedPeak > 0.95f, "the protected chain was held too far below full scale");
            expect (unprotectedPeak > 1.5f, "the unprotected chain did not carry the peaks: " + juce::String (unprotectedPeak));
        }
    }
};

//==============================================================================
GlobalControlsTests globalControlsTests;

} // namespace
