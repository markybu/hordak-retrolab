// Unit tests for the tape filter (phase 4a). Built into HordakTests with the other test files.

#include <JuceHeader.h>

#include <cmath>
#include <memory>
#include <vector>

#include "DSP/TapeFilter.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testSampleRate = 48000.0;
constexpr int blockSize = 480;

// The defaults, switched on: both cutoffs are at their limits and the tilt is at zero, so nothing is run.
dsp::TapeFilterSettings defaultSettings()
{
    dsp::TapeFilterSettings settings;
    settings.enabled = true;
    return settings;
}

// A filter prepared at the given rate and channel count. reset() after setSettings makes an enabled filter
// fully on at once, instead of fading it in.
std::unique_ptr<dsp::TapeFilter> makeFilter (const dsp::TapeFilterSettings& settings,
                                             double sampleRate = testSampleRate, int channels = 2)
{
    auto filter = std::make_unique<dsp::TapeFilter>();
    filter->prepare (sampleRate, blockSize, channels);
    filter->setSettings (settings);
    filter->reset();
    return filter;
}

// A sine of the given frequency and amplitude, one value per sample.
std::vector<float> makeSine (double frequency, double sampleRate, int count, float amplitude)
{
    std::vector<float> sine (static_cast<size_t> (count));

    for (int n = 0; n < count; ++n)
        sine[static_cast<size_t> (n)] = amplitude * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * frequency * n / sampleRate));

    return sine;
}

// A two-channel buffer with the same signal on both channels.
juce::AudioBuffer<float> bufferFrom (const std::vector<float>& signal)
{
    const auto count = static_cast<int> (signal.size());
    juce::AudioBuffer<float> buffer (2, count);

    for (int ch = 0; ch < 2; ++ch)
        buffer.copyFrom (ch, 0, signal.data(), count);

    return buffer;
}

// The number of samples in channel 0 that differ from the expected signal.
int countMismatches (const juce::AudioBuffer<float>& buffer, const std::vector<float>& expected)
{
    int mismatches = 0;

    for (int n = 0; n < static_cast<int> (expected.size()); ++n)
        if (std::abs (buffer.getSample (0, n) - expected[static_cast<size_t> (n)]) > 0.0f)
            ++mismatches;

    return mismatches;
}

// The gain in dB at one frequency, measured on the second half of one second of a sine, after the filter has settled.
double measureGainDb (const dsp::TapeFilterSettings& settings, double frequency, double sampleRate = testSampleRate)
{
    auto filter = makeFilter (settings, sampleRate);
    const auto count = static_cast<int> (sampleRate);
    const auto input = makeSine (frequency, sampleRate, count, 0.5f);
    auto buffer = bufferFrom (input);

    filter->process (buffer);

    double inputPower = 0.0;
    double outputPower = 0.0;

    for (int n = count / 2; n < count; ++n)
    {
        const auto x = static_cast<double> (input[static_cast<size_t> (n)]);
        const auto y = static_cast<double> (buffer.getSample (0, n));
        inputPower += x * x;
        outputPower += y * y;
    }

    return 10.0 * std::log10 (outputPower / inputPower);
}

//==============================================================================
class TapeFilterTests final : public juce::UnitTest
{
public:
    TapeFilterTests() : juce::UnitTest ("Tape filter", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("the latency is zero at 44.1, 48 and 96 kHz");
        {
            for (const double rate : { 44100.0, 48000.0, 96000.0 })
                expectEquals (makeFilter (defaultSettings(), rate)->getLatencySamples(), 0);
        }

        beginTest ("off, the filter passes the signal unchanged, bit for bit");
        {
            auto settings = defaultSettings();
            settings.enabled = false;
            settings.lowPassHz = 2000.0f;
            settings.highPassHz = 1000.0f;
            settings.resonance = 1.0f;
            settings.tilt = 1.0f;

            const auto input = makeSine (700.0, testSampleRate, 48000, 0.5f);
            auto buffer = bufferFrom (input);
            makeFilter (settings)->process (buffer);

            expectEquals (countMismatches (buffer, input), 0);
        }

        beginTest ("at the default settings the filter is transparent, bit for bit");
        {
            const auto input = makeSine (700.0, testSampleRate, 48000, 0.5f);
            auto buffer = bufferFrom (input);
            makeFilter (defaultSettings())->process (buffer);

            expectEquals (countMismatches (buffer, input), 0);
        }

        beginTest ("the low pass at 2 kHz cuts 8 kHz by about 24 dB and leaves 200 Hz alone, at 44.1, 48 and 96 kHz");
        {
            for (const double rate : { 44100.0, 48000.0, 96000.0 })
            {
                auto settings = defaultSettings();
                settings.lowPassHz = 2000.0f;

                expect (measureGainDb (settings, 8000.0, rate) < -20.0, "8 kHz was not cut at " + juce::String (rate) + " Hz");
                expectWithinAbsoluteError (measureGainDb (settings, 200.0, rate), 0.0, 0.1);
            }
        }

        beginTest ("the low pass is 12 dB per octave: an octave above the cutoff it is about 12 dB down");
        {
            auto settings = defaultSettings();
            settings.lowPassHz = 2000.0f;

            expectWithinAbsoluteError (measureGainDb (settings, 4000.0), -12.3, 0.6);
        }

        beginTest ("the high pass at 1 kHz cuts 100 Hz by about 40 dB and leaves 5 kHz alone");
        {
            auto settings = defaultSettings();
            settings.highPassHz = 1000.0f;

            expect (measureGainDb (settings, 100.0) < -30.0, "100 Hz was not cut");
            expectWithinAbsoluteError (measureGainDb (settings, 5000.0), 0.0, 0.1);
        }

        beginTest ("the high pass is 12 dB per octave: an octave below the cutoff it is about 12 dB down");
        {
            auto settings = defaultSettings();
            settings.highPassHz = 1000.0f;

            expectWithinAbsoluteError (measureGainDb (settings, 500.0), -12.3, 0.6);
        }

        beginTest ("resonance at zero leaves the cutoff 3 dB down, and at full it lifts the cutoff by about 12 dB");
        {
            auto settings = defaultSettings();
            settings.lowPassHz = 2000.0f;

            expectWithinAbsoluteError (measureGainDb (settings, 2000.0), -3.0, 0.2);

            settings.resonance = 1.0f;
            const auto peak = measureGainDb (settings, 2000.0);

            expect (peak > 11.0 && peak < 12.5, "the peak at full resonance is " + juce::String (peak) + " dB");
        }

        beginTest ("the tilt at full lifts 12 kHz by about 6 dB, lowers 100 Hz by about 6 dB, and leaves 1 kHz alone");
        {
            auto settings = defaultSettings();
            settings.tilt = 1.0f;

            const auto high = measureGainDb (settings, 12000.0);
            const auto low = measureGainDb (settings, 100.0);

            expect (high > 4.5 && high < 6.5, "12 kHz moved by " + juce::String (high) + " dB");
            expect (low < -4.5 && low > -6.5, "100 Hz moved by " + juce::String (low) + " dB");
            expectWithinAbsoluteError (measureGainDb (settings, 1000.0), 0.0, 0.3);
        }

        beginTest ("the tilt at minus one is the mirror image: 12 kHz down and 100 Hz up");
        {
            auto settings = defaultSettings();
            settings.tilt = -1.0f;

            expect (measureGainDb (settings, 12000.0) < -4.5, "12 kHz was not lowered");
            expect (measureGainDb (settings, 100.0) > 4.5, "100 Hz was not lifted");
        }

        beginTest ("reset clears the filter state, so silence comes out after a loud burst is reset");
        {
            auto settings = defaultSettings();
            settings.lowPassHz = 2000.0f;
            settings.highPassHz = 500.0f;
            settings.tilt = 0.5f;

            auto filter = makeFilter (settings);
            auto burst = bufferFrom (makeSine (700.0, testSampleRate, 48000, 1.0f));
            filter->process (burst);

            filter->reset();

            juce::AudioBuffer<float> silence (2, 48000);
            silence.clear();
            filter->process (silence);

            float largest = 0.0f;

            for (int n = 0; n < silence.getNumSamples(); ++n)
                largest = juce::jmax (largest, std::abs (silence.getSample (0, n)));

            expect (largest <= 0.0f, "the filter rang after reset");
        }

        beginTest ("switching on again starts with silent filter memory, so audio from before the switch-off does not ring");
        {
            auto settings = defaultSettings();
            settings.lowPassHz = 2000.0f;
            settings.highPassHz = 500.0f;

            auto filter = makeFilter (settings);
            auto burst = bufferFrom (makeSine (700.0, testSampleRate, 48000, 1.0f));
            filter->process (burst);

            settings.enabled = false;
            filter->setSettings (settings);
            settings.enabled = true;
            filter->setSettings (settings);

            juce::AudioBuffer<float> silence (2, 48000);
            silence.clear();
            filter->process (silence);

            float largest = 0.0f;

            for (int n = 0; n < silence.getNumSamples(); ++n)
                largest = juce::jmax (largest, std::abs (silence.getSample (0, n)));

            expect (largest <= 0.0f, "the filter rang with audio from before the switch-off");
        }
    }
};

//==============================================================================
TapeFilterTests tapeFilterTests;

} // namespace
