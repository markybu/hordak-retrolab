// Unit tests for the master section and the output protection (phase 4c). Built into HordakTests with the other test files.

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "DSP/MasterSection.h"
#include "DSP/OutputProtection.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testSampleRate = 48000.0;
constexpr int blockSize = 480;

// A sine of the given frequency and amplitude at 48 kHz, one value per sample.
std::vector<float> makeSine (double frequency, int count, float amplitude)
{
    std::vector<float> sine (static_cast<size_t> (count));

    for (int n = 0; n < count; ++n)
        sine[static_cast<size_t> (n)] = amplitude
            * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * frequency * n / testSampleRate));

    return sine;
}

// Runs a processor over the signal in blocks of blockSize samples, as a host would, and returns the left channel.
template <typename ProcessorType>
std::vector<float> runThrough (ProcessorType& processor, const std::vector<float>& input)
{
    std::vector<float> output;
    output.reserve (input.size());

    for (size_t start = 0; start < input.size(); start += static_cast<size_t> (blockSize))
    {
        const auto count = static_cast<int> (std::min (input.size() - start, static_cast<size_t> (blockSize)));
        juce::AudioBuffer<float> buffer (2, count);

        for (int ch = 0; ch < 2; ++ch)
            buffer.copyFrom (ch, 0, input.data() + start, count);

        processor.process (buffer);

        for (int n = 0; n < count; ++n)
            output.push_back (buffer.getSample (0, n));
    }

    return output;
}

// A master section prepared at the given rate, with the settings applied and the ramps already finished.
std::unique_ptr<dsp::MasterSection> makeMaster (const dsp::MasterSettings& settings, double sampleRate = testSampleRate)
{
    auto master = std::make_unique<dsp::MasterSection>();
    master->prepare (sampleRate, blockSize, 2);
    master->setSettings (settings);
    master->reset();
    return master;
}

// An output protection, switched on or off, with its fade already finished.
std::unique_ptr<dsp::OutputProtection> makeProtection (bool on, int maxBlock = blockSize, double sampleRate = testSampleRate)
{
    auto protection = std::make_unique<dsp::OutputProtection>();
    protection->prepare (sampleRate, maxBlock, 2);
    protection->setEnabled (on);
    protection->reset();
    return protection;
}

// The root mean square of a signal between two sample positions.
double rmsBetween (const std::vector<float>& signal, size_t from, size_t to)
{
    double sum = 0.0;

    for (size_t n = from; n < to; ++n)
    {
        const auto x = static_cast<double> (signal[n]);
        sum += x * x;
    }

    return std::sqrt (sum / static_cast<double> (to - from));
}

// The gain in dB at one frequency, measured on the second half of one second of a sine, after the module has settled.
double gainDb (const dsp::MasterSettings& settings, double frequency)
{
    auto master = makeMaster (settings);
    const auto input = makeSine (frequency, 48000, 0.5f);
    const auto output = runThrough (*master, input);

    return 20.0 * std::log10 (rmsBetween (output, 24000, 48000) / rmsBetween (input, 24000, 48000));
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

// The root mean square of the difference between the output and the delayed input, after the first 50 ms.
double differenceRms (const std::vector<float>& output, const std::vector<float>& input, size_t latency)
{
    double sum = 0.0;
    size_t count = 0;

    for (size_t n = latency + 2400; n < output.size(); ++n)
    {
        const auto difference = static_cast<double> (output[n]) - static_cast<double> (input[n - latency]);
        sum += difference * difference;
        ++count;
    }

    return std::sqrt (sum / static_cast<double> (count));
}

// True if no sample is NaN or infinite.
bool allFinite (const std::vector<float>& signal)
{
    for (const auto x : signal)
        if (! std::isfinite (x))
            return false;

    return true;
}

// The largest absolute value of a signal.
float peakOf (const std::vector<float>& signal)
{
    float largest = 0.0f;

    for (const auto x : signal)
        largest = juce::jmax (largest, std::abs (x));

    return largest;
}

//==============================================================================
class MasterTests final : public juce::UnitTest
{
public:
    MasterTests() : juce::UnitTest ("Master section and output protection", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("the master section has an oversampler latency at 44.1, 48 and 96 kHz");
        {
            for (const double rate : { 44100.0, 48000.0, 96000.0 })
                expect (makeMaster ({}, rate)->getLatencySamples() > 0, "no latency at " + juce::String (rate) + " Hz");
        }

        beginTest ("at its neutral values the master section passes the signal delayed by its latency, bit for bit");
        {
            auto master = makeMaster ({});
            const auto input = makeSine (1000.0, 48000, 0.5f);
            const auto output = runThrough (*master, input);

            expect (countMismatchesDelayed (output, input, static_cast<size_t> (master->getLatencySamples())) == 0,
                    "the neutral master section changed the signal");
        }

        beginTest ("the drive shapes the signal, stays bounded and finite, and more drive changes the signal more");
        {
            const auto input = makeSine (440.0, 48000, 1.0f);

            dsp::MasterSettings light;
            light.drive = 0.25f;

            dsp::MasterSettings heavy;
            heavy.drive = 1.0f;

            auto lightMaster = makeMaster (light);
            const auto lightOutput = runThrough (*lightMaster, input);

            auto heavyMaster = makeMaster (heavy);
            const auto heavyOutput = runThrough (*heavyMaster, input);

            const auto latency = static_cast<size_t> (heavyMaster->getLatencySamples());
            const auto lightChange = differenceRms (lightOutput, input, latency);
            const auto heavyChange = differenceRms (heavyOutput, input, latency);

            expect (allFinite (heavyOutput), "the driven output is not finite");
            expect (peakOf (heavyOutput) <= 1.0f + 1.0e-4f, "the driven output went above full scale");
            expect (lightChange > 0.001, "a light drive changed nothing");
            expect (heavyChange > lightChange, "more drive did not change the signal more");
        }

        beginTest ("tone at one lifts 8 kHz by about 6 dB and lowers 200 Hz by as much, tone at zero is the mirror, and 1 kHz stays put");
        {
            dsp::MasterSettings bright;
            bright.tone = 1.0f;

            dsp::MasterSettings dark;
            dark.tone = 0.0f;

            const auto highBright = gainDb (bright, 8000.0);
            const auto lowBright = gainDb (bright, 200.0);
            const auto highDark = gainDb (dark, 8000.0);
            const auto lowDark = gainDb (dark, 200.0);

            expect (highBright > 4.5 && highBright < 6.5, "8 kHz moved by " + juce::String (highBright) + " dB at tone one");
            expect (lowBright < -4.5 && lowBright > -6.5, "200 Hz moved by " + juce::String (lowBright) + " dB at tone one");
            expect (highDark < -4.5 && highDark > -6.5, "8 kHz moved by " + juce::String (highDark) + " dB at tone zero");
            expect (lowDark > 4.5 && lowDark < 6.5, "200 Hz moved by " + juce::String (lowDark) + " dB at tone zero");
            expectWithinAbsoluteError (gainDb (bright, 1000.0), 0.0, 0.3);
        }

        beginTest ("the low cut at 1 kHz is 12 dB per octave: it cuts 100 Hz by about 40 dB and leaves 5 kHz alone");
        {
            dsp::MasterSettings settings;
            settings.lowCutHz = 1000.0f;

            expect (gainDb (settings, 100.0) < -30.0, "100 Hz was not cut");
            expectWithinAbsoluteError (gainDb (settings, 5000.0), 0.0, 0.1);
        }

        beginTest ("the high cut at 1 kHz is 12 dB per octave: it cuts 8 kHz by about 36 dB and leaves 200 Hz alone");
        {
            dsp::MasterSettings settings;
            settings.highCutHz = 1000.0f;

            expect (gainDb (settings, 8000.0) < -30.0, "8 kHz was not cut");
            expectWithinAbsoluteError (gainDb (settings, 200.0), 0.0, 0.1);
        }

        beginTest ("a cut fades in over 20 ms, so switching the low cut on makes no click");
        {
            // A steady level of 0.5 is DC, which the low cut removes. Switching it on can move the output by at most
            // the fade's share of 0.5 per sample, not by the full level in one step.
            const std::vector<float> dc (48000, 0.5f);

            auto master = makeMaster ({});
            const auto first = runThrough (*master, std::vector<float> (dc.begin(), dc.begin() + 14400));

            dsp::MasterSettings on;
            on.lowCutHz = 100.0f;
            master->setSettings (on);

            const auto second = runThrough (*master, std::vector<float> (dc.begin() + 14400, dc.end()));

            std::vector<float> combined (first);
            combined.insert (combined.end(), second.begin(), second.end());

            float largestStep = 0.0f;

            for (size_t n = 14400; n < 14400 + 4800; ++n)
                largestStep = juce::jmax (largestStep, std::abs (combined[n] - combined[n - 1]));

            expect (largestStep < 0.01f, "the switch stepped the output by " + juce::String (largestStep));
            expect (std::abs (combined.back()) < 0.005f, "the low cut did not remove the DC");
        }

        beginTest ("reset clears the memory: silence after a loud, shaped burst comes out as silence");
        {
            dsp::MasterSettings settings;
            settings.drive = 1.0f;
            settings.tone = 1.0f;
            settings.lowCutHz = 500.0f;
            settings.highCutHz = 3000.0f;

            auto master = makeMaster (settings);
            runThrough (*master, makeSine (700.0, 48000, 1.0f));
            master->reset();

            const auto output = runThrough (*master, std::vector<float> (48000, 0.0f));
            expect (peakOf (output) <= 0.0f, "the master section rang after reset");
        }

        beginTest ("the protection keeps the output at or below full scale, and holds a peak at full scale");
        {
            auto protection = makeProtection (true);
            const auto output = runThrough (*protection, makeSine (1000.0, 48000, 2.0f));

            expect (peakOf (output) <= 1.0f + 1.0e-5f, "the output went above full scale: " + juce::String (peakOf (output)));
            expect (peakOf (output) > 0.95f, "the output was held too far below full scale");
        }

        beginTest ("off, the protection passes the input delayed by its lookahead, bit for bit, even when the input is loud");
        {
            auto protection = makeProtection (false);
            const auto input = makeSine (1000.0, 48000, 2.0f);
            const auto output = runThrough (*protection, input);

            expect (countMismatchesDelayed (output, input, static_cast<size_t> (protection->getLatencySamples())) == 0,
                    "the protection changed the signal while it was off");
        }

        beginTest ("a signal under full scale passes the protection unchanged, delayed by the lookahead, bit for bit");
        {
            auto protection = makeProtection (true);
            const auto input = makeSine (1000.0, 48000, 0.5f);
            const auto output = runThrough (*protection, input);

            expect (countMismatchesDelayed (output, input, static_cast<size_t> (protection->getLatencySamples())) == 0,
                    "the protection changed a signal under full scale");
        }

        beginTest ("the lookahead is 1 ms: 48 samples at 48 kHz and 44 at 44.1 kHz, reported on and off");
        {
            expectEquals (makeProtection (true)->getLatencySamples(), 48);
            expectEquals (makeProtection (false)->getLatencySamples(), 48);
            expectEquals (makeProtection (true, blockSize, 44100.0)->getLatencySamples(), 44);
        }

        beginTest ("after a loud burst the gain recovers within about a second, so a quiet signal comes back unchanged");
        {
            std::vector<float> input (96000);

            for (size_t n = 0; n < input.size(); ++n)
                input[n] = n < 480 ? 2.0f
                                   : 0.5f * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * 1000.0
                                                                          * static_cast<double> (n) / testSampleRate));

            auto protection = makeProtection (true);
            const auto output = runThrough (*protection, input);
            const auto latency = static_cast<size_t> (protection->getLatencySamples());

            float largestError = 0.0f;

            for (size_t n = 72000; n < output.size(); ++n)
                largestError = juce::jmax (largestError, std::abs (output[n] - input[n - latency]));

            expect (largestError < 1.0e-4f, "the gain had not recovered: error " + juce::String (largestError));
        }

        beginTest ("the protection is stereo-linked: a peak in the left channel turns the right channel down too");
        {
            auto protection = makeProtection (true, 4096);

            juce::AudioBuffer<float> buffer (2, 4096);
            buffer.clear();
            buffer.setSample (0, 1000, 2.0f);

            for (int n = 0; n < 4096; ++n)
                buffer.setSample (1, n, 0.5f);

            protection->process (buffer);

            const auto latency = protection->getLatencySamples();
            expectWithinAbsoluteError (buffer.getSample (0, 1000 + latency), 1.0f, 1.0e-4f);
            expectWithinAbsoluteError (buffer.getSample (1, 1000 + latency), 0.25f, 1.0e-4f);
        }
    }
};

//==============================================================================
MasterTests masterTests;

} // namespace
