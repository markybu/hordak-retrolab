// Unit tests for the vinyl section (phase 5): the spin-down, the warp, the crackles, the default bypass and the transition
// into and out of it, and the envelope follower that ducks the wet share. Every signal is generated here and every
// engine is seeded, so the results are the same on every run.

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <vector>

#include "DSP/NoiseEngine.h"
#include "DSP/SignalChain.h"
#include "DSP/VinylEngine.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testRate = 48000.0;
constexpr int testBlock = 512;
constexpr size_t testLatency = 336;     // the vinyl latency at 48 kHz: 240 (wow and flutter) + 96 (tape stop)

// A sine of the given frequency and amplitude, one value per sample.
std::vector<float> makeSine (double frequency, size_t count, float amplitude)
{
    std::vector<float> sine (count);

    for (size_t n = 0; n < count; ++n)
        sine[n] = amplitude * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * frequency * static_cast<double> (n) / testRate));

    return sine;
}

// A vinyl engine prepared at 48 kHz, with the settings applied and the state at rest.
std::unique_ptr<dsp::VinylEngine> makeEngine (const dsp::VinylSettings& settings)
{
    auto engine = std::make_unique<dsp::VinylEngine>();
    engine->prepare (testRate, testBlock, 2);
    engine->setSettings (settings);
    engine->reset();
    return engine;
}

// Runs the engine over the signal in blocks, as a host would, and returns the left channel. Before each block the
// schedule is called with the index of the block's first sample, and it may change the settings.
std::vector<float> runVinyl (dsp::VinylEngine& engine, const std::vector<float>& input,
                             const std::function<void (dsp::VinylEngine&, size_t)>& schedule)
{
    std::vector<float> output;
    output.reserve (input.size());

    for (size_t start = 0; start < input.size(); start += static_cast<size_t> (testBlock))
    {
        const auto count = static_cast<int> (std::min (input.size() - start, static_cast<size_t> (testBlock)));
        schedule (engine, start);

        juce::AudioBuffer<float> buffer (2, count);
        buffer.copyFrom (0, 0, input.data() + start, count);
        buffer.copyFrom (1, 0, input.data() + start, count);
        engine.process (buffer);

        for (int n = 0; n < count; ++n)
            output.push_back (buffer.getSample (0, n));
    }

    return output;
}

// A schedule that holds the same settings for the whole run.
std::function<void (dsp::VinylEngine&, size_t)> holdSettings (const dsp::VinylSettings& settings)
{
    return [settings] (dsp::VinylEngine& engine, size_t) { engine.setSettings (settings); };
}

// The largest sample-to-sample step of the signal, between from and to.
float largestStep (const std::vector<float>& signal, size_t from, size_t to)
{
    float largest = 0.0f;

    for (size_t n = std::max<size_t> (from, 1); n < to; ++n)
        largest = juce::jmax (largest, std::abs (signal[n] - signal[n - 1]));

    return largest;
}

// The times, in samples, of the rising zero crossings between from and to, each interpolated between two samples.
std::vector<double> risingCrossings (const std::vector<float>& signal, size_t from, size_t to)
{
    std::vector<double> times;

    for (size_t n = from + 1; n < to; ++n)
    {
        if (signal[n - 1] <= 0.0f && signal[n] > 0.0f)
        {
            const auto fraction = -signal[n - 1] / (signal[n] - signal[n - 1]);
            times.push_back (static_cast<double> (n - 1) + static_cast<double> (fraction));
        }
    }

    return times;
}

// The root mean square of the difference between two signals of the same length, from the given sample on.
double differenceRms (const std::vector<float>& a, const std::vector<float>& b, size_t from)
{
    double sum = 0.0;

    for (size_t n = from; n < a.size(); ++n)
    {
        const auto difference = static_cast<double> (a[n]) - static_cast<double> (b[n]);
        sum += difference * difference;
    }

    return std::sqrt (sum / static_cast<double> (a.size() - from));
}

//==============================================================================
class VinylEngineTests final : public juce::UnitTest
{
public:
    VinylEngineTests() : juce::UnitTest ("Vinyl engine", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("TestVinylEngine_SpinDown");
        {
            // A 1 kHz tone of 0.5. The trigger rises at 0.5 s and stays up. The tape stops over 4 s, so the output must be
            // silent within 3 to 5 s of the trigger, and its pitch must fall smoothly the whole way.
            const auto input = makeSine (1000.0, 8 * 48000, 0.5f);
            const size_t trigger = 24064;               // block 47: the first block boundary after 0.5 s

            dsp::VinylSettings spinning;
            spinning.spinDown = 1.0f;

            auto engine = makeEngine ({});
            const auto output = runVinyl (*engine, input, [&] (dsp::VinylEngine& e, size_t start)
            {
                e.setSettings (start >= trigger ? spinning : dsp::VinylSettings {});
            });

            size_t lastLoud = trigger;

            for (size_t n = trigger; n < output.size(); ++n)
                if (std::abs (output[n]) > 1.0e-4f)
                    lastLoud = n;

            const auto silentAfter = static_cast<double> (lastLoud + 1 - trigger) / testRate;
            expect (silentAfter >= 3.0 && silentAfter <= 5.0, "the output went silent " + juce::String (silentAfter) + " s after the trigger");

            // The pitch of each cycle, from the period between rising zero crossings, over the first 3 s. At 3 s the tape
            // runs at 0.5 * (1 + cos (3 pi / 4)) = 0.146, so the pitch is 146 Hz there.
            const auto times = risingCrossings (output, trigger, trigger + 3 * 48000);
            std::vector<double> pitches;

            for (size_t i = 1; i < times.size(); ++i)
                pitches.push_back (testRate / (times[i] - times[i - 1]));

            expect (pitches.size() > 100, "too few cycles to measure the pitch");

            if (pitches.size() > 1)
            {
                expectWithinAbsoluteError (pitches.front(), 1000.0, 10.0);
                expectWithinAbsoluteError (pitches.back(), 146.4, 8.0);

                bool monotone = true;
                bool jumpFree = true;

                for (size_t i = 1; i < pitches.size(); ++i)
                {
                    monotone = monotone && pitches[i] <= pitches[i - 1] * 1.002;
                    jumpFree = jumpFree && pitches[i - 1] - pitches[i] <= 0.02 * pitches[i - 1];
                }

                expect (monotone, "the pitch rose during the stop");
                expect (jumpFree, "the pitch jumped during the stop");
            }
        }

        beginTest ("TestVinylEngine_SpinDownBarsAndTempo");
        {
            // The stop takes the length choice in bars of the tempo: one bar at 120 BPM is 2 s, and two bars at 60 BPM is 8 s.
            // Each stop is measured as the one above, from the last loud sample after the trigger.
            struct Case
            {
                int lengthIndex;
                double tempoBpm;
                double seconds;
            };

            const Case cases[] { { 3, 120.0, 2.0 }, { 2, 60.0, 8.0 } };

            for (const auto& testCase : cases)
            {
                const auto input = makeSine (1000.0, 12 * 48000, 0.5f);
                const size_t trigger = 24064;               // block 47: the first block boundary after 0.5 s

                dsp::VinylSettings spinning;
                spinning.spinDown = 1.0f;
                spinning.spinLength = testCase.lengthIndex;
                spinning.spinTempoBpm = testCase.tempoBpm;

                auto engine = makeEngine ({});
                const auto output = runVinyl (*engine, input, [&] (dsp::VinylEngine& e, size_t start)
                {
                    e.setSettings (start >= trigger ? spinning : dsp::VinylSettings {});
                });

                size_t lastLoud = trigger;

                for (size_t n = trigger; n < output.size(); ++n)
                    if (std::abs (output[n]) > 1.0e-4f)
                        lastLoud = n;

                const auto silentAfter = static_cast<double> (lastLoud + 1 - trigger) / testRate;
                expect (std::abs (silentAfter - testCase.seconds) < 0.5,
                        "the stop took " + juce::String (silentAfter) + " s, expected " + juce::String (testCase.seconds) + " s");
            }
        }

        beginTest ("TestVinylEngine_Warp");
        {
            // The same 1 kHz tone with and without warp. At full depth the wow moves the pitch by about 0.5 %, so the
            // largest step between samples may grow by that much, and no more. A click would be a much larger step.
            const auto input = makeSine (1000.0, 4 * 48000, 0.5f);

            dsp::VinylSettings plain;
            dsp::VinylSettings warped;
            warped.warp = 1.0f;

            auto plainEngine = makeEngine (plain);
            auto warpedEngine = makeEngine (warped);
            const auto reference = runVinyl (*plainEngine, input, holdSettings (plain));
            const auto output = runVinyl (*warpedEngine, input, holdSettings (warped));

            const size_t settled = 4800;                // the first tenth of a second, while the wow fades in
            const auto referenceStep = largestStep (reference, settled, reference.size());
            const auto warpedStep = largestStep (output, settled, output.size());

            expect (warpedStep <= 1.1f * referenceStep,
                    "the warp made a step of " + juce::String (warpedStep) + ", against " + juce::String (referenceStep) + " without it");
            expect (differenceRms (output, reference, settled) > 0.01, "the warp did not change the tone");
        }

        beginTest ("TestVinylEngine_Crackles");
        {
            // Silence in, so the output is the crackle alone. The density is counted where the clicks start (one count per
            // burst, so the tail of a burst is never counted again), and it must be 2 + 60 dust per second, within 10 %
            // over 60 s. The level is the largest sample. The click level follows dust squared (the NoiseEngine's amount
            // law), so the largest click at dust 1 is four times that at dust 0.5.
            const std::vector<float> silence (60 * 48000, 0.0f);
            const double seconds = static_cast<double> (silence.size()) / testRate;

            double rates[3] {};
            float peaks[3] {};
            const float dusts[3] { 0.25f, 0.5f, 1.0f };

            for (int i = 0; i < 3; ++i)
            {
                dsp::VinylSettings crackling;
                crackling.dust = dusts[i];

                auto engine = makeEngine (crackling);
                const auto output = runVinyl (*engine, silence, holdSettings (crackling));

                for (const auto sample : output)
                    peaks[i] = juce::jmax (peaks[i], std::abs (sample));

                rates[i] = engine->getDustClicks() / seconds;
                logMessage ("dust " + juce::String (dusts[i]) + ": " + juce::String (rates[i]) + " clicks/s, peak " + juce::String (peaks[i]));
            }

            expect (rates[0] < rates[1] && rates[1] < rates[2], "the crackle density did not rise with dust");

            for (int i = 0; i < 3; ++i)
            {
                const double expected = 2.0 + 60.0 * dusts[i];
                expect (std::abs (rates[i] - expected) <= 0.1 * expected,
                        "the density at dust " + juce::String (dusts[i]) + " is " + juce::String (rates[i]) + " clicks/s, expected " + juce::String (expected));
            }

            expect (peaks[0] < peaks[1] && peaks[1] < peaks[2], "the crackle level did not rise with dust");
            expect (peaks[2] / peaks[1] >= 3.0f && peaks[2] / peaks[1] <= 5.0f,
                    "the level ratio between dust 1 and 0.5 is " + juce::String (peaks[2] / peaks[1]));
        }

        beginTest ("TestVinylEngine_Default");
        {
            // At default settings the section passes the input delayed by its latency, bit for bit.
            auto engine = makeEngine ({});
            expectEquals (engine->getLatencySamples(), static_cast<int> (testLatency));

            dsp::VinylSettings active;
            active.warp = 0.5f;
            active.dust = 0.5f;
            expectEquals (makeEngine (active)->getLatencySamples(), static_cast<int> (testLatency));

            const auto input = makeSine (1000.0, 2 * 48000, 0.5f);
            const auto output = runVinyl (*engine, input, holdSettings ({}));

            bool identical = true;

            for (size_t n = 0; n < testLatency; ++n)
                identical = identical && juce::exactlyEqual (output[n], 0.0f);

            for (size_t n = testLatency; n < output.size(); ++n)
                identical = identical && juce::exactlyEqual (output[n], input[n - testLatency]);

            expect (identical, "the default section changed the signal, or its delay");
        }

        beginTest ("TestVinylEngine_Transition");
        {
            // The tone runs with the section at default, then with warp at full depth from 1 s to 1.7 s, then at default
            // again. Each switch is a 20 ms crossfade, with the processing warmed up first, so no step may stand out
            // from the tone's own largest step.
            const auto input = makeSine (1000.0, 3 * 48000, 0.5f);
            const size_t on = 48128;                    // block 94
            const size_t off = 81920;                   // block 160

            dsp::VinylSettings warped;
            warped.warp = 1.0f;

            auto plainEngine = makeEngine ({});
            const auto reference = runVinyl (*plainEngine, input, holdSettings ({}));
            const auto referenceStep = largestStep (reference, 4800, reference.size());

            auto engine = makeEngine ({});
            const auto output = runVinyl (*engine, input, [&] (dsp::VinylEngine& e, size_t start)
            {
                e.setSettings (start >= on && start < off ? warped : dsp::VinylSettings {});
            });

            const auto switchingStep = juce::jmax (largestStep (output, on - 2400, on + 4800),
                                                   largestStep (output, off - 2400, off + 4800));

            expect (switchingStep <= 1.2f * referenceStep,
                    "a switch made a step of " + juce::String (switchingStep) + ", against " + juce::String (referenceStep) + " for the tone");
            expect (largestStep (output, 4800, output.size()) <= 1.2f * referenceStep, "the transition made a click");
        }
    }
};

//==============================================================================
// The chain, prepared at 48 kHz with the settings applied and the state at rest.
std::unique_ptr<dsp::SignalChain> makeChain (const dsp::SignalSettings& settings)
{
    auto chain = std::make_unique<dsp::SignalChain>();
    chain->prepare (testRate, testBlock, 2);
    chain->setSettings (settings);
    chain->reset();
    return chain;
}

// Runs the chain over the signal in blocks and returns the left channel.
std::vector<float> runChain (dsp::SignalChain& chain, const std::vector<float>& input)
{
    std::vector<float> output;
    output.reserve (input.size());

    for (size_t start = 0; start < input.size(); start += static_cast<size_t> (testBlock))
    {
        const auto count = static_cast<int> (std::min (input.size() - start, static_cast<size_t> (testBlock)));
        juce::AudioBuffer<float> buffer (2, count);
        buffer.copyFrom (0, 0, input.data() + start, count);
        buffer.copyFrom (1, 0, input.data() + start, count);
        chain.process (buffer);

        for (int n = 0; n < count; ++n)
            output.push_back (buffer.getSample (0, n));
    }

    return output;
}

// The wet path has saturation and tape hiss on, so the processed signal differs from the dry one.
dsp::SignalSettings wetSettings (float dryWet, float envelopeAmount)
{
    dsp::SignalSettings settings;
    settings.dryWet = dryWet;
    settings.envelopeFollowAmount = envelopeAmount;

    settings.saturation.enabled = true;
    settings.saturation.type = dsp::SaturationType::tape;
    settings.saturation.driveDb = 12.0f;
    settings.saturation.amount = 1.0f;

    settings.noise.enabled = true;
    settings.noise.type = dsp::NoiseType::tapeHiss;
    settings.noise.amount = 0.5f;

    return settings;
}

class EnvelopeFollowerTests final : public juce::UnitTest
{
public:
    EnvelopeFollowerTests() : juce::UnitTest ("Envelope follower", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("TestEnvelopeFollower");
        {
            const auto loud = makeSine (1000.0, 2 * 48000, 0.9f);
            const auto quiet = makeSine (1000.0, 2 * 48000, 0.0001f);
            const size_t settled = 24000;

            // Depth zero: the output is bit-identical to the reference run. The second chain first runs at depth one, so
            // its follower and its noise have state, then it is reset and run at depth zero again.
            auto reference = makeChain (wetSettings (0.5f, 0.0f));
            const auto referenceOutput = runChain (*reference, loud);

            auto used = makeChain (wetSettings (0.5f, 1.0f));
            runChain (*used, loud);
            used->setSettings (wetSettings (0.5f, 0.0f));
            used->reset();
            const auto afterOutput = runChain (*used, loud);

            bool identical = referenceOutput.size() == afterOutput.size();

            for (size_t n = 0; identical && n < referenceOutput.size(); ++n)
                identical = juce::exactlyEqual (referenceOutput[n], afterOutput[n]);

            expect (identical, "depth zero changed the output of the chain");

            // The dry signal alone is the reference for the wet share: the difference from it is the wet part.
            auto dry = makeChain (wetSettings (0.0f, 0.0f));
            const auto dryLoud = runChain (*dry, loud);

            auto steady = makeChain (wetSettings (0.5f, 0.0f));
            const auto steadyLoud = runChain (*steady, loud);

            auto ducked = makeChain (wetSettings (0.5f, 1.0f));
            const auto duckedLoud = runChain (*ducked, loud);

            const auto steadyWet = differenceRms (steadyLoud, dryLoud, settled);
            const auto duckedWet = differenceRms (duckedLoud, dryLoud, settled);
            logMessage ("loud: steady wet part " + juce::String (steadyWet) + ", ducked " + juce::String (duckedWet));
            expect (steadyWet > 1.0e-4, "the wet path did not differ from the dry signal");
            expect (duckedWet < 0.2 * steadyWet, "a loud input did not lower the wet share");

            // A quiet input, far below the follower's range, leaves the wet share as it is.
            auto dryQuiet = makeChain (wetSettings (0.0f, 0.0f));
            const auto dryQuietOutput = runChain (*dryQuiet, quiet);
            auto steadyQuiet = makeChain (wetSettings (0.5f, 0.0f));
            const auto steadyQuietOutput = runChain (*steadyQuiet, quiet);
            auto duckedQuiet = makeChain (wetSettings (0.5f, 1.0f));
            const auto duckedQuietOutput = runChain (*duckedQuiet, quiet);

            const auto steadyQuietWet = differenceRms (steadyQuietOutput, dryQuietOutput, settled);
            const auto duckedQuietWet = differenceRms (duckedQuietOutput, dryQuietOutput, settled);
            logMessage ("quiet: steady wet part " + juce::String (steadyQuietWet) + ", ducked " + juce::String (duckedQuietWet));
            expect (duckedQuietWet > 0.95 * steadyQuietWet, "a quiet input lowered the wet share");
        }
    }
};

//==============================================================================
VinylEngineTests vinylEngineTests;
EnvelopeFollowerTests envelopeFollowerTests;

} // namespace
