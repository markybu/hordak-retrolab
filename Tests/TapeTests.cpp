// Unit tests for the tape preamp, mechanics and wear (phase 3a), and for the chain with the three of them.
// Built into HordakTests with the other test files.

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "DSP/ModulationEngine.h"
#include "DSP/SignalChain.h"
#include "DSP/TapeMechanics.h"
#include "DSP/TapePreamp.h"
#include "DSP/TapeWear.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testSampleRate = 48000.0;
constexpr int testBlockSize = 512;
constexpr int settleSamples = 24000;     // 0.5 s: the 20 ms on-ramp and the slow filters settle
constexpr int measureSamples = 48000;    // 1 s: a whole number of cycles of every whole-hertz tone used here
constexpr int totalSamples = settleSamples + measureSamples;

// A sine at a whole number of hertz, so the measured second holds an exact number of cycles.
std::vector<float> makeSine (double hz, float amplitude, int count = totalSamples)
{
    std::vector<float> signal (static_cast<size_t> (count));

    for (int n = 0; n < count; ++n)
    {
        const auto phase = juce::MathConstants<double>::twoPi * hz * static_cast<double> (n) / testSampleRate;
        signal[static_cast<size_t> (n)] = amplitude * static_cast<float> (std::sin (phase));
    }

    return signal;
}

// Runs a module or the chain over the signal in host-sized blocks, on both channels. Returns the left channel.
template <typename Processor>
std::vector<float> run (Processor& processor, const std::vector<float>& input)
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

        processor.process (buffer);

        output.insert (output.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + count);
    }

    return output;
}

// A module prepared at the test rate, with its settings applied and its state at rest. The reset() matters:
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

// Amplitude of one frequency in the measured second. Exact for whole-hertz tones.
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

// The largest absolute sample in each window of the given length.
std::vector<float> windowPeaks (const std::vector<float>& output, size_t window)
{
    std::vector<float> peaks;

    for (size_t start = 0; start + window <= output.size(); start += window)
    {
        float peak = 0.0f;

        for (size_t n = 0; n < window; ++n)
            peak = juce::jmax (peak, std::abs (output[start + n]));

        peaks.push_back (peak);
    }

    return peaks;
}

// The RMS of each window of the given length.
std::vector<double> windowRms (const std::vector<float>& output, size_t window)
{
    std::vector<double> rms;

    for (size_t start = 0; start + window <= output.size(); start += window)
    {
        double sum = 0.0;

        for (size_t n = 0; n < window; ++n)
            sum += static_cast<double> (output[start + n]) * static_cast<double> (output[start + n]);

        rms.push_back (std::sqrt (sum / static_cast<double> (window)));
    }

    return rms;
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

//==============================================================================
class SmoothRandomTests final : public juce::UnitTest
{
public:
    SmoothRandomTests() : juce::UnitTest ("SmoothRandom", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("the same seed gives the same sequence, and reset() restarts it");
        {
            dsp::SmoothRandom first;
            dsp::SmoothRandom second;
            first.prepare (testSampleRate, 2.0, 77u);
            second.prepare (testSampleRate, 2.0, 77u);

            std::vector<float> a (10000);
            std::vector<float> b (10000);
            std::vector<float> c (10000);

            for (auto& value : a)
                value = first.next();

            for (auto& value : b)
                value = second.next();

            first.reset();

            for (auto& value : c)
                value = first.next();

            expect (identicalSignals (a, b), "two generators with the same seed diverged");
            expect (identicalSignals (a, c), "reset() did not restart the sequence");
        }

        beginTest ("values stay in [-1, 1] and change smoothly");
        {
            dsp::SmoothRandom random;
            random.prepare (testSampleRate, 2.0, 5u);

            float largest = 0.0f;
            float largestStep = 0.0f;
            float previous = random.next();

            for (int n = 0; n < 10 * 48000; ++n)
            {
                const auto value = random.next();
                largest = juce::jmax (largest, std::abs (value));
                largestStep = juce::jmax (largestStep, std::abs (value - previous));
                previous = value;
            }

            expect (largest <= 1.0f, "a value left [-1, 1]");
            expect (largestStep < 0.0002f, "the sequence has a step too large for a smooth curve");
        }

        beginTest ("a faster rate moves the value about proportionally faster");
        {
            const auto largestStepAt = [] (double rateHz)
            {
                dsp::SmoothRandom random;
                random.prepare (testSampleRate, rateHz, 9u);

                float largestStep = 0.0f;
                float previous = random.next();

                for (int n = 0; n < 10 * 48000; ++n)
                {
                    const auto value = random.next();
                    largestStep = juce::jmax (largestStep, std::abs (value - previous));
                    previous = value;
                }

                return largestStep;
            };

            const auto slow = largestStepAt (1.0);
            const auto fast = largestStepAt (10.0);

            expect (slow > 0.0f && fast > 5.0f * slow, "a 10 Hz rate did not move the value about ten times faster than 1 Hz");
        }
    }
};

//==============================================================================
class TapePreampTests final : public juce::UnitTest
{
public:
    TapePreampTests() : juce::UnitTest ("TapePreamp", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("off, the preamp passes the signal bit-exact");
        {
            const auto input = makeSine (1000.0, 0.5f);

            dsp::PreampSettings settings;   // enabled is false by default
            settings.saturation = 1.0f;
            settings.driveDb = 24.0f;

            const auto output = run (*makeModule<dsp::TapePreamp> (settings), input);
            expect (identicalSignals (output, input), "the off preamp changed the signal");
        }

        beginTest ("saturation at 0, with no noise and no tone or output change, passes the signal bit-exact");
        {
            const auto input = makeSine (1000.0, 0.5f);

            dsp::PreampSettings settings;
            settings.enabled = true;
            settings.saturation = 0.0f;
            settings.driveDb = 24.0f;
            settings.boost = true;

            const auto output = run (*makeModule<dsp::TapePreamp> (settings), input);
            expect (identicalSignals (output, input), "saturation 0 changed the clean signal");
        }

        beginTest ("drive adds harmonics: a quiet preamp is almost linear, a driven one is not");
        {
            const auto input = makeSine (1000.0, 0.2f);

            dsp::PreampSettings quiet;
            quiet.enabled = true;
            quiet.saturation = 1.0f;
            quiet.driveDb = 0.0f;

            dsp::PreampSettings driven = quiet;
            driven.driveDb = 24.0f;

            const auto quietOutput = run (*makeModule<dsp::TapePreamp> (quiet), input);
            const auto drivenOutput = run (*makeModule<dsp::TapePreamp> (driven), input);

            const auto quietThird = amplitudeAt (quietOutput, 3000.0) / amplitudeAt (quietOutput, 1000.0);
            const auto drivenThird = amplitudeAt (drivenOutput, 3000.0) / amplitudeAt (drivenOutput, 1000.0);

            logMessage ("preamp third harmonic: quiet " + juce::String (quietThird, 4)
                        + ", driven " + juce::String (drivenThird, 4));

            expect (quietThird < 0.01, "a quiet preamp already has a strong third harmonic");
            expect (drivenThird > 0.05, "the driven preamp has no clear third harmonic");
        }

        beginTest ("Tone darkens the top end below the middle and brightens it above");
        {
            const auto input = makeSine (8000.0, 0.2f);

            const auto atTone = [&input] (float tone)
            {
                dsp::PreampSettings settings;
                settings.enabled = true;
                settings.saturation = 0.0f;   // the clean path, so only Tone acts
                settings.tone = tone;

                return amplitudeAt (run (*makeModule<dsp::TapePreamp> (settings), input), 8000.0);
            };

            const auto dark = atTone (0.0f);
            const auto flat = atTone (0.5f);
            const auto bright = atTone (1.0f);

            expect (dark < 0.5 * flat, "the dark setting did not cut the top end");
            expect (bright > 1.5 * flat, "the bright setting did not lift the top end");
        }

        beginTest ("the DC that the curve's asymmetry leaves behind is removed");
        {
            const auto input = makeSine (1000.0, 0.3f);

            dsp::PreampSettings settings;
            settings.enabled = true;
            settings.saturation = 1.0f;
            settings.driveDb = 18.0f;

            const auto output = run (*makeModule<dsp::TapePreamp> (settings), input);

            double sum = 0.0;

            for (int n = 0; n < measureSamples; ++n)
                sum += static_cast<double> (output[static_cast<size_t> (settleSamples + n)]);

            expect (std::abs (sum / measureSamples) < 0.001, "a DC offset reached the output");
        }

        beginTest ("Output scales the processed signal by exactly its gain");
        {
            const auto input = makeSine (1000.0, 0.3f);

            dsp::PreampSettings unity;
            unity.enabled = true;
            unity.saturation = 1.0f;
            unity.driveDb = 12.0f;

            auto boosted = unity;
            boosted.outputDb = 6.0f;

            const auto unityOutput = run (*makeModule<dsp::TapePreamp> (unity), input);
            const auto boostedOutput = run (*makeModule<dsp::TapePreamp> (boosted), input);

            expectWithinAbsoluteError (rmsOfMeasured (boostedOutput) / rmsOfMeasured (unityOutput),
                                       juce::Decibels::decibelsToGain (6.0), 1.0e-3);
        }

        beginTest ("preamp noise at 100 % is a faint hiss, about -55 dBFS RMS");
        {
            const std::vector<float> silence (static_cast<size_t> (totalSamples), 0.0f);

            dsp::PreampSettings settings;
            settings.enabled = true;
            settings.saturation = 0.0f;
            settings.noise = 1.0f;

            const auto rms = rmsOfMeasured (run (*makeModule<dsp::TapePreamp> (settings), silence));
            logMessage ("preamp hiss RMS: " + juce::String (rms, 6));

            expect (rms > 0.001 && rms < 0.0025, "the hiss is outside the expected level");
        }

        beginTest ("the preamp adds no latency");
        {
            const auto module = makeModule<dsp::TapePreamp> (dsp::PreampSettings());
            expectEquals (module->getLatencySamples(), 0);
        }

        beginTest ("reset clears the filter and DC blocker state");
        {
            dsp::PreampSettings settings;
            settings.enabled = true;
            settings.saturation = 1.0f;
            settings.driveDb = 18.0f;
            settings.tone = 0.0f;

            auto module = makeModule<dsp::TapePreamp> (settings);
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

//==============================================================================
class TapeMechanicsTests final : public juce::UnitTest
{
public:
    TapeMechanicsTests() : juce::UnitTest ("TapeMechanics", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("off, the mechanics pass the signal bit-exact");
        {
            const auto input = makeSine (1000.0, 0.5f);

            dsp::MechanicsSettings settings;   // enabled is false by default
            settings.amount = 1.0f;
            settings.motor = 1.0f;
            settings.intensity = 1.0f;

            const auto output = run (*makeModule<dsp::TapeMechanics> (settings), input);
            expect (identicalSignals (output, input), "the off mechanics changed the signal");
        }

        beginTest ("Amount 0 passes the signal bit-exact");
        {
            const auto input = makeSine (1000.0, 0.5f);

            dsp::MechanicsSettings settings;
            settings.enabled = true;
            settings.amount = 0.0f;
            settings.motor = 1.0f;
            settings.intensity = 1.0f;

            const auto output = run (*makeModule<dsp::TapeMechanics> (settings), input);
            expect (identicalSignals (output, input), "Amount 0 changed the signal");
        }

        beginTest ("the motor rumble is about -48 dBFS RMS at full amount and motor");
        {
            const std::vector<float> silence (static_cast<size_t> (totalSamples), 0.0f);

            dsp::MechanicsSettings settings;
            settings.enabled = true;
            settings.amount = 1.0f;
            settings.motor = 1.0f;
            settings.intensity = 0.0f;     // no clicks, so only the rumble is measured
            settings.randomness = 0.0f;    // no wobble

            const auto rms = rmsOfMeasured (run (*makeModule<dsp::TapeMechanics> (settings), silence));
            logMessage ("motor rumble RMS: " + juce::String (rms, 6));

            expect (rms > 0.003 && rms < 0.0055, "the rumble is outside the expected level");
        }

        beginTest ("clicks come with intensity, and none come without it");
        {
            const std::vector<float> silence (static_cast<size_t> (4 * 48000), 0.0f);

            dsp::MechanicsSettings clicky;
            clicky.enabled = true;
            clicky.amount = 1.0f;
            clicky.motor = 0.0f;
            clicky.intensity = 1.0f;

            dsp::MechanicsSettings quiet = clicky;
            quiet.intensity = 0.0f;

            const auto clickOutput = run (*makeModule<dsp::TapeMechanics> (clicky), silence);
            const auto quietOutput = run (*makeModule<dsp::TapeMechanics> (quiet), silence);

            float clickPeak = 0.0f;
            float quietPeak = 0.0f;

            for (const auto value : clickOutput)
                clickPeak = juce::jmax (clickPeak, std::abs (value));

            for (const auto value : quietOutput)
                quietPeak = juce::jmax (quietPeak, std::abs (value));

            expect (clickPeak > 0.001f, "full intensity produced no clicks");
            expect (juce::exactlyEqual (quietPeak, 0.0f), "zero intensity still produced clicks");
        }

        beginTest ("the two channels carry different noise");
        {
            dsp::MechanicsSettings settings;
            settings.enabled = true;
            settings.amount = 1.0f;
            settings.motor = 1.0f;

            auto module = makeModule<dsp::TapeMechanics> (settings);

            juce::AudioBuffer<float> buffer (2, testBlockSize);
            buffer.clear();
            module->process (buffer);

            double difference = 0.0;

            for (int n = 0; n < testBlockSize; ++n)
            {
                const auto d = static_cast<double> (buffer.getSample (0, n)) - static_cast<double> (buffer.getSample (1, n));
                difference += d * d;
            }

            expect (difference > 0.0, "both channels carry identical noise");
        }

        beginTest ("reset restarts the sequence, so the same settings give the same output");
        {
            const std::vector<float> silence (static_cast<size_t> (totalSamples), 0.0f);

            dsp::MechanicsSettings settings;
            settings.enabled = true;
            settings.amount = 1.0f;
            settings.motor = 1.0f;
            settings.intensity = 1.0f;

            auto module = makeModule<dsp::TapeMechanics> (settings);
            const auto first = run (*module, silence);

            module->reset();
            const auto second = run (*module, silence);

            expect (identicalSignals (first, second), "reset() did not restart the sequence");
        }
    }
};

//==============================================================================
class TapeWearTests final : public juce::UnitTest
{
public:
    TapeWearTests() : juce::UnitTest ("TapeWear", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("off, or at Wear 0, the module passes the signal bit-exact");
        {
            const auto input = makeSine (1000.0, 0.5f);

            dsp::WearSettings off;   // enabled is false by default
            off.amount = 1.0f;
            off.freqLoss = 1.0f;
            off.dropouts = 1.0f;
            off.levelVariation = 1.0f;
            off.tapeAge = 1.0f;

            dsp::WearSettings zero = off;
            zero.enabled = true;
            zero.amount = 0.0f;

            const auto offOutput = run (*makeModule<dsp::TapeWear> (off), input);
            const auto zeroOutput = run (*makeModule<dsp::TapeWear> (zero), input);

            expect (identicalSignals (offOutput, input), "the off module changed the signal");
            expect (identicalSignals (zeroOutput, input), "Wear 0 changed the signal");
        }

        beginTest ("Frequency Loss rolls off the top and leaves the bottom alone");
        {
            dsp::WearSettings settings;
            settings.enabled = true;
            settings.amount = 1.0f;
            settings.freqLoss = 1.0f;
            settings.dropouts = 0.0f;
            settings.levelVariation = 0.0f;
            settings.tapeAge = 0.0f;

            const auto top = run (*makeModule<dsp::TapeWear> (settings), makeSine (8000.0, 0.2f));
            const auto bottom = run (*makeModule<dsp::TapeWear> (settings), makeSine (200.0, 0.2f));

            expect (amplitudeAt (top, 8000.0) < 0.5 * 0.2, "the top end was not rolled off");
            expect (amplitudeAt (bottom, 200.0) > 0.95 * 0.2, "the bottom end was reduced too");
        }

        beginTest ("Tape Age drops the level by about 1.5 dB at full");
        {
            dsp::WearSettings settings;
            settings.enabled = true;
            settings.amount = 1.0f;
            settings.tapeAge = 1.0f;
            settings.freqLoss = 0.0f;
            settings.dropouts = 0.0f;
            settings.levelVariation = 0.0f;

            const auto ratio = amplitudeAt (run (*makeModule<dsp::TapeWear> (settings), makeSine (1000.0, 0.2f)), 1000.0) / 0.2;
            logMessage ("tape age level at 1 kHz: " + juce::String (ratio, 4));

            expect (ratio > 0.80 && ratio < 0.87, "the level drop is outside 0.80 to 0.87");
        }

        beginTest ("dropouts make short dips in the level");
        {
            dsp::WearSettings settings;
            settings.enabled = true;
            settings.amount = 1.0f;
            settings.dropouts = 1.0f;
            settings.freqLoss = 0.0f;
            settings.levelVariation = 0.0f;
            settings.tapeAge = 0.0f;

            const auto output = run (*makeModule<dsp::TapeWear> (settings), makeSine (1000.0, 0.3f, 8 * 48000));

            // One window per cycle of the 1 kHz tone, so each window's peak follows the level.
            const auto peaks = windowPeaks (output, 48);

            float highest = 0.0f;
            float lowest = 1.0f;

            for (const auto peak : peaks)
            {
                highest = juce::jmax (highest, peak);
                lowest = juce::jmin (lowest, peak);
            }

            expect (lowest < 0.85f * highest, "no dropout dipped the level");
        }

        beginTest ("level variation wanders within about 2 dB and does change over time");
        {
            dsp::WearSettings settings;
            settings.enabled = true;
            settings.amount = 1.0f;
            settings.levelVariation = 1.0f;
            settings.freqLoss = 0.0f;
            settings.dropouts = 0.0f;
            settings.tapeAge = 0.0f;

            const auto output = run (*makeModule<dsp::TapeWear> (settings), makeSine (1000.0, 0.2f, 20 * 48000));
            const auto levels = windowRms (output, 48000);   // one second per window

            double lowest = 1.0e9;
            double highest = 0.0;

            for (const auto level : levels)
            {
                lowest = juce::jmin (lowest, level);
                highest = juce::jmax (highest, level);
            }

            // The RMS of the 0.2 sine is 0.2 / sqrt(2), so the ratios are gains. Two dB is a gain of 0.79 to 1.26.
            const auto scale = std::sqrt (2.0) / 0.2;
            expect (lowest * scale > 0.78 && highest * scale < 1.28, "the level left the 2 dB band");
            expect (highest > 1.05 * lowest, "the level did not wander");
        }

        beginTest ("reset restarts the random sequence, so the same settings give the same output");
        {
            dsp::WearSettings settings;
            settings.enabled = true;
            settings.amount = 1.0f;
            settings.levelVariation = 1.0f;
            settings.dropouts = 1.0f;
            settings.freqLoss = 0.5f;
            settings.tapeAge = 0.5f;

            const auto input = makeSine (1000.0, 0.3f, 4 * 48000);

            auto module = makeModule<dsp::TapeWear> (settings);
            const auto first = run (*module, input);

            module->reset();
            const auto second = run (*module, input);

            expect (identicalSignals (first, second), "reset() did not restart the wear sequence");
        }
    }
};

//==============================================================================
class TapeChainTests final : public juce::UnitTest
{
public:
    TapeChainTests() : juce::UnitTest ("TapeChain", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("with every module off, the chain passes the input delayed by its latency, bit-exact");
        {
            dsp::SignalSettings settings;   // every module is off by default; set explicitly so the test says so
            settings.preamp.enabled = false;
            settings.noise.enabled = false;
            settings.mechanics.enabled = false;
            settings.wear.enabled = false;
            settings.saturation.enabled = false;
            settings.digital.enabled = false;
            settings.codec.enabled = false;

            dsp::SignalChain chain;
            chain.prepare (testSampleRate, testBlockSize, 2);
            chain.setSettings (settings);
            chain.reset();

            const auto input = makeSine (1000.0, 0.4f);
            const auto output = run (chain, input);
            const auto latency = static_cast<size_t> (chain.getLatencySamples());

            bool identical = true;

            for (size_t n = latency; n < output.size(); ++n)
                identical = identical && juce::exactlyEqual (output[n], input[n - latency]);

            expect (identical, "the idle chain changed the signal beyond its latency");
        }

        beginTest ("the preamp, mechanics and wear change the signal only when they are on");
        {
            const auto input = makeSine (1000.0, 0.3f, 4 * 48000);

            const auto runWith = [&input] (bool tapeOn)
            {
                dsp::SignalSettings settings;
                settings.preamp.enabled = tapeOn;
                settings.preamp.driveDb = 12.0f;
                settings.preamp.saturation = 1.0f;
                settings.mechanics.enabled = tapeOn;
                settings.mechanics.amount = 1.0f;
                settings.mechanics.motor = 1.0f;
                settings.wear.enabled = tapeOn;
                settings.wear.amount = 1.0f;
                settings.wear.freqLoss = 1.0f;
                settings.wear.dropouts = 1.0f;
                settings.wear.levelVariation = 1.0f;
                settings.wear.tapeAge = 1.0f;

                dsp::SignalChain chain;
                chain.prepare (testSampleRate, testBlockSize, 2);
                chain.setSettings (settings);
                chain.reset();

                return run (chain, input);
            };

            const auto clean = runWith (false);
            const auto treated = runWith (true);

            double sum = 0.0;
            const auto compared = clean.size() - static_cast<size_t> (settleSamples);

            for (size_t i = static_cast<size_t> (settleSamples); i < clean.size(); ++i)
            {
                const auto difference = static_cast<double> (treated[i]) - static_cast<double> (clean[i]);
                sum += difference * difference;
            }

            expect (std::sqrt (sum / static_cast<double> (compared)) > 0.01,
                    "the tape modules did not change the signal inside the chain");
        }
    }
};

// The test objects register themselves with juce::UnitTest when they are constructed.
SmoothRandomTests smoothRandomTests;
TapePreampTests tapePreampTests;
TapeMechanicsTests tapeMechanicsTests;
TapeWearTests tapeWearTests;
TapeChainTests tapeChainTests;

} // namespace
