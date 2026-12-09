// Unit tests for the magnetic loss (phase 4a). Built into HordakTests with the other test files.

#include <JuceHeader.h>

#include <cmath>
#include <memory>
#include <vector>

#include "DSP/MagneticLoss.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testSampleRate = 48000.0;
constexpr int blockSize = 480;

// Every control at zero: the module is on and does nothing. A test sets the one control it measures.
dsp::MagneticLossSettings silentSettings()
{
    dsp::MagneticLossSettings settings;
    settings.enabled = true;
    settings.wear = 0.0f;
    settings.dropout = 0.0f;
    settings.loss = 0.0f;
    settings.degrade = 0.0f;
    settings.randomness = 0.0f;
    settings.volume = 0.0f;
    settings.hfLoss = 0.0f;
    settings.intensity = 0.0f;
    return settings;
}

// A module prepared at the given rate and channel count. reset() after setSettings makes an enabled module
// fully on at once, instead of fading it in.
std::unique_ptr<dsp::MagneticLoss> makeModule (const dsp::MagneticLossSettings& settings,
                                               double sampleRate = testSampleRate, int channels = 2)
{
    auto module = std::make_unique<dsp::MagneticLoss>();
    module->prepare (sampleRate, blockSize, channels);
    module->setSettings (settings);
    module->reset();
    return module;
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

// The gain in dB at one frequency, measured on the second half of one second of a sine, after the module has settled.
double measureGainDb (const dsp::MagneticLossSettings& settings, double frequency, double sampleRate = testSampleRate)
{
    auto module = makeModule (settings, sampleRate);
    const auto count = static_cast<int> (sampleRate);
    const auto input = makeSine (frequency, sampleRate, count, 0.5f);
    auto buffer = bufferFrom (input);

    module->process (buffer);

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
class MagneticLossTests final : public juce::UnitTest
{
public:
    MagneticLossTests() : juce::UnitTest ("Magnetic loss", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("the latency is zero at 44.1, 48 and 96 kHz");
        {
            for (const double rate : { 44100.0, 48000.0, 96000.0 })
                expectEquals (makeModule (silentSettings(), rate)->getLatencySamples(), 0);
        }

        beginTest ("off, the module passes the signal unchanged, bit for bit");
        {
            auto settings = silentSettings();
            settings.enabled = false;
            settings.wear = 1.0f;
            settings.loss = 1.0f;
            settings.hfLoss = 1.0f;

            const auto input = makeSine (1000.0, testSampleRate, 48000, 0.5f);
            auto buffer = bufferFrom (input);
            makeModule (settings)->process (buffer);

            expectEquals (countMismatches (buffer, input), 0);
        }

        beginTest ("with every control at zero, the module is transparent, bit for bit");
        {
            const auto input = makeSine (1000.0, testSampleRate, 48000, 0.5f);
            auto buffer = bufferFrom (input);
            makeModule (silentSettings())->process (buffer);

            expectEquals (countMismatches (buffer, input), 0);
        }

        beginTest ("loss at full takes 6 dB off the level");
        {
            auto settings = silentSettings();
            settings.loss = 1.0f;

            expectWithinAbsoluteError (measureGainDb (settings, 1000.0), -6.0, 0.05);
        }

        beginTest ("the high-frequency loss at full cuts 10 kHz by about 21 dB and leaves 200 Hz alone");
        {
            auto settings = silentSettings();
            settings.hfLoss = 1.0f;

            expect (measureGainDb (settings, 10000.0) < -18.0, "10 kHz was not cut");
            expectWithinAbsoluteError (measureGainDb (settings, 200.0), 0.0, 0.1);
        }

        beginTest ("the wear at full dips 2.5 kHz by 4 dB and leaves 200 Hz nearly alone");
        {
            auto settings = silentSettings();
            settings.wear = 1.0f;

            expectWithinAbsoluteError (measureGainDb (settings, 2500.0), -4.0, 0.2);
            expectWithinAbsoluteError (measureGainDb (settings, 200.0), 0.0, 0.2);
        }

        beginTest ("the print-through is a faint copy of the signal 0.6 s later, and nothing comes before it");
        {
            for (const double rate : { 44100.0, 48000.0, 96000.0 })
            {
                auto settings = silentSettings();
                settings.degrade = 1.0f;
                auto module = makeModule (settings, rate);

                const auto count = static_cast<int> (rate);
                std::vector<float> impulse (static_cast<size_t> (count), 0.0f);
                impulse[0] = 1.0f;

                auto buffer = bufferFrom (impulse);
                module->process (buffer);

                const auto delay = juce::roundToInt (0.6 * rate);

                float before = 0.0f;

                for (int n = 1; n < delay; ++n)
                    before = juce::jmax (before, std::abs (buffer.getSample (0, n)));

                expect (before <= 0.0f, "something came back before the print-through delay");

                int peakAt = delay;
                float peak = 0.0f;

                for (int n = delay - 100; n < delay + 100; ++n)
                {
                    const auto magnitude = std::abs (buffer.getSample (0, n));

                    if (magnitude > peak)
                    {
                        peak = magnitude;
                        peakAt = n;
                    }
                }

                expectEquals (peakAt, delay);

                // The echo is the input at -34 dB, passed through a one-pole lowpass at 3 kHz. Its first sample is the coefficient.
                expectWithinAbsoluteError (static_cast<double> (peak),
                                           0.02 * (1.0 - std::exp (-juce::MathConstants<double>::twoPi * 3000.0 / rate)),
                                           1.0e-5);
            }
        }

        beginTest ("reset clears the print-through, so no echo of earlier audio comes back");
        {
            auto settings = silentSettings();
            settings.degrade = 1.0f;
            auto module = makeModule (settings);

            juce::AudioBuffer<float> first (2, 48000);
            first.clear();
            first.setSample (0, 0, 1.0f);
            first.setSample (1, 0, 1.0f);
            module->process (first);

            module->reset();

            juce::AudioBuffer<float> later (2, 48000);
            later.clear();
            module->process (later);

            float largest = 0.0f;

            for (int n = 0; n < later.getNumSamples(); ++n)
                largest = juce::jmax (largest, std::abs (later.getSample (0, n)));

            expect (largest <= 0.0f, "an echo came back after reset");
        }

        beginTest ("switching on again starts clean: audio from before the switch-off does not come back as print-through");
        {
            auto settings = silentSettings();
            settings.degrade = 1.0f;
            auto module = makeModule (settings);

            // The impulse goes into the delay line while the module is on. Only 1000 samples are processed, so the
            // impulse is still in the line when the module is switched off, and the line is not yet wrapped round.
            juce::AudioBuffer<float> first (2, 1000);
            first.clear();
            first.setSample (0, 0, 1.0f);
            first.setSample (1, 0, 1.0f);
            module->process (first);

            settings.enabled = false;
            module->setSettings (settings);
            settings.enabled = true;
            module->setSettings (settings);

            juce::AudioBuffer<float> later (2, 48000);
            later.clear();
            module->process (later);

            float largest = 0.0f;

            for (int n = 0; n < later.getNumSamples(); ++n)
                largest = juce::jmax (largest, std::abs (later.getSample (0, n)));

            expect (largest <= 0.0f, "audio from before the switch-off came back as print-through");
        }

        beginTest ("at full Dropout the dropouts come about three times a second, and at full Intensity they fall to silence");
        {
            auto settings = silentSettings();
            settings.dropout = 1.0f;
            settings.intensity = 1.0f;

            auto module = makeModule (settings);
            const auto count = 10 * static_cast<int> (testSampleRate);

            juce::AudioBuffer<float> buffer (2, count);

            for (int ch = 0; ch < 2; ++ch)
                juce::FloatVectorOperations::fill (buffer.getWritePointer (ch), 0.5f, count);

            module->process (buffer);

            int dips = 0;
            bool inDip = false;
            float lowest = 1.0f;

            for (int n = static_cast<int> (0.1 * testSampleRate); n < count; ++n)
            {
                const auto y = buffer.getSample (0, n);
                lowest = juce::jmin (lowest, y);

                if (y < 0.05f)
                {
                    if (! inDip)
                        ++dips;

                    inDip = true;
                }
                else
                {
                    inDip = false;
                }
            }

            expect (dips >= 12 && dips <= 48, "the dropouts came " + juce::String (dips) + " times in about 10 s");
            expect (lowest < 0.01f, "the dropouts did not fall to silence");
        }

        beginTest ("volume instability moves the level by up to 1.5 dB either way");
        {
            auto settings = silentSettings();
            settings.volume = 1.0f;

            auto module = makeModule (settings);
            const auto count = 20 * static_cast<int> (testSampleRate);
            const auto input = makeSine (1000.0, testSampleRate, count, 0.5f);
            auto buffer = bufferFrom (input);

            module->process (buffer);

            // The level in 100 ms windows, against the input.
            const int windowSamples = 4800;
            double lowestDb = 100.0;
            double highestDb = -100.0;

            for (int start = 0; start + windowSamples <= count; start += windowSamples)
            {
                double inputPower = 0.0;
                double outputPower = 0.0;

                for (int n = start; n < start + windowSamples; ++n)
                {
                    const auto x = static_cast<double> (input[static_cast<size_t> (n)]);
                    const auto y = static_cast<double> (buffer.getSample (0, n));
                    inputPower += x * x;
                    outputPower += y * y;
                }

                const auto db = 10.0 * std::log10 (outputPower / inputPower);
                lowestDb = juce::jmin (lowestDb, db);
                highestDb = juce::jmax (highestDb, db);
            }

            expect (highestDb - lowestDb > 1.0, "the level did not move");
            expect (highestDb - lowestDb < 3.2, "the level moved by more than 1.5 dB either way");
        }

        beginTest ("with every control at full, the output stays finite and within the input level, in mono and in stereo");
        {
            dsp::MagneticLossSettings settings;
            settings.enabled = true;
            settings.wear = 1.0f;
            settings.dropout = 1.0f;
            settings.loss = 1.0f;
            settings.degrade = 1.0f;
            settings.randomness = 1.0f;
            settings.volume = 1.0f;
            settings.hfLoss = 1.0f;
            settings.intensity = 1.0f;

            for (const int channels : { 1, 2 })
            {
                auto module = makeModule (settings, testSampleRate, channels);
                juce::AudioBuffer<float> buffer (channels, 48000);
                dsp::Rng rng (1234u);

                for (int ch = 0; ch < channels; ++ch)
                    for (int n = 0; n < buffer.getNumSamples(); ++n)
                        buffer.setSample (ch, n, 0.5f * rng.bipolar());

                module->process (buffer);

                bool allFinite = true;
                float peak = 0.0f;

                for (int ch = 0; ch < channels; ++ch)
                    for (int n = 0; n < buffer.getNumSamples(); ++n)
                    {
                        const auto y = buffer.getSample (ch, n);
                        allFinite = allFinite && std::isfinite (y);
                        peak = juce::jmax (peak, std::abs (y));
                    }

                expect (allFinite, "the output is not finite");
                expect (peak < 1.0f, "the output grew past the input level");
            }
        }
    }
};

//==============================================================================
MagneticLossTests magneticLossTests;

} // namespace
