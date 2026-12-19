// Unit tests for the Phase 2 DSP infrastructure and the parameter wiring.
// Built as the HordakTests console app. The exit code is 0 only when every test passes.

#include <JuceHeader.h>

#include <cmath>
#include <iostream>
#include <vector>

#include "DSP/DspCommon.h"
#include "DSP/GainStage.h"
#include "DSP/ModuleBase.h"
#include "DSP/Saturation.h"
#include "DSP/DigitalDegradation.h"
#include "DSP/Codec.h"
#include "DSP/SignalChain.h"
#include "Parameters/ParameterCache.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"

namespace
{

// Aliases keep the test code short. The project namespaces are hordak::dsp and hordak::params:
// a bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;
namespace params = hordak::params;

constexpr double testSampleRate = 48000.0;

void fillBuffer (juce::AudioBuffer<float>& buffer, float value) noexcept
{
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int n = 0; n < buffer.getNumSamples(); ++n)
            buffer.setSample (ch, n, value);
}

// Peak output of a filter driven by a unit sine, measured after the transient has settled.
template <typename FilterType>
float steadyStatePeak (FilterType& filter, double frequency)
{
    constexpr int settleSamples = 48000;
    constexpr int measureSamples = 9600;
    float peak = 0.0f;

    for (int i = 0; i < settleSamples + measureSamples; ++i)
    {
        const auto phase = juce::MathConstants<double>::twoPi * frequency * static_cast<double> (i) / testSampleRate;
        const auto y = filter.process (static_cast<float> (std::sin (phase)));

        if (i >= settleSamples)
            peak = juce::jmax (peak, std::abs (y));
    }

    return peak;
}

// Minimal processor, only so that an AudioProcessorValueTreeState can be created.
class HostProcessor final : public juce::AudioProcessor
{
public:
    const juce::String getName() const override { return "Test host"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    using juce::AudioProcessor::processBlock;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
};

// A module whose wet path scales the signal and delays it by the latency it reports,
// as the ModuleBase contract requires.
class ScaleModule final : public dsp::ModuleBase
{
public:
    ScaleModule (float scaleToUse, int latencyToUse)
        : wetScale (scaleToUse), wetLatency (latencyToUse)
    {
    }

    int onProcessCalls = 0;
    int largestChunk = 0;

protected:
    void onPrepare() override
    {
        wetDelay.prepare (numChannels, wetLatency);
        wetDelay.setDelay (wetLatency);
    }

    void onReset() override
    {
        wetDelay.reset();
    }

    int computeLatencySamples() const override
    {
        return wetLatency;
    }

    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override
    {
        const int count = buffer.getNumSamples();

        ++onProcessCalls;
        largestChunk = juce::jmax (largestChunk, count);

        wetDelay.process (buffer, buffer.getNumChannels(), count);

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.applyGain (ch, 0, count, wetScale);
    }

private:
    float wetScale;
    int wetLatency;
    dsp::SampleDelay wetDelay;
};

//==============================================================================
class RngTests final : public juce::UnitTest
{
public:
    RngTests() : juce::UnitTest ("Rng", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("the same seed gives the same sequence");
        {
            dsp::Rng first (1234u);
            dsp::Rng second (1234u);
            bool identical = true;

            for (int i = 0; i < 1000; ++i)
                identical = identical && (first.nextUInt() == second.nextUInt());

            expect (identical, "two generators with the same seed diverged");
        }

        beginTest ("a zero seed is replaced, so the sequence does not stay at zero");
        {
            dsp::Rng rng (0u);
            expect (rng.nextUInt() != 0u, "a zero state would never change");
        }

        beginTest ("uniform stays in [0, 1) and bipolar stays in [-1, 1)");
        {
            dsp::Rng rng (42u);
            float lowest = 1.0f;
            float highest = 0.0f;
            float bipolarLowest = 1.0f;
            float bipolarHighest = -1.0f;

            for (int i = 0; i < 100000; ++i)
            {
                const auto u = rng.uniform();
                lowest = juce::jmin (lowest, u);
                highest = juce::jmax (highest, u);

                const auto b = rng.bipolar();
                bipolarLowest = juce::jmin (bipolarLowest, b);
                bipolarHighest = juce::jmax (bipolarHighest, b);
            }

            expect (lowest >= 0.0f && highest < 1.0f, "uniform left [0, 1)");
            expect (bipolarLowest >= -1.0f && bipolarHighest < 1.0f, "bipolar left [-1, 1)");
            expect (lowest < 0.01f && highest > 0.99f, "uniform does not cover its range");
        }

        beginTest ("chance() matches its probability");
        {
            dsp::Rng rng (7u);
            int hits = 0;

            for (int i = 0; i < 40000; ++i)
                hits += rng.chance (0.25f) ? 1 : 0;

            expectWithinAbsoluteError (static_cast<double> (hits) / 40000.0, 0.25, 0.01);
        }
    }
};

class FilterTests final : public juce::UnitTest
{
public:
    FilterTests() : juce::UnitTest ("Filters", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("one-pole lowpass settles to unity at DC");
        {
            dsp::OnePoleLowpass lowpass;
            lowpass.setCutoff (testSampleRate, 1000.0);

            float y = 0.0f;

            for (int i = 0; i < 20000; ++i)
                y = lowpass.process (1.0f);

            expectWithinAbsoluteError (y, 1.0f, 1.0e-4f);
        }

        beginTest ("one-pole highpass removes DC");
        {
            dsp::OnePoleHighpass highpass;
            highpass.setCutoff (testSampleRate, 100.0);

            float y = 1.0f;

            for (int i = 0; i < 20000; ++i)
                y = highpass.process (1.0f);

            expectWithinAbsoluteError (y, 0.0f, 1.0e-4f);
        }

        beginTest ("biquad lowpass passes DC and rejects Nyquist");
        {
            dsp::Biquad lowpass;
            lowpass.setLowpass (testSampleRate, 1000.0);

            float dc = 0.0f;

            for (int i = 0; i < 4000; ++i)
                dc = lowpass.process (1.0f);

            expectWithinAbsoluteError (dc, 1.0f, 1.0e-3f);

            lowpass.reset();

            float nyquistPeak = 0.0f;

            for (int i = 0; i < 4000; ++i)
            {
                const auto y = lowpass.process ((i & 1) != 0 ? -1.0f : 1.0f);

                if (i >= 2000)
                    nyquistPeak = juce::jmax (nyquistPeak, std::abs (y));
            }

            expect (nyquistPeak < 0.01f, "Nyquist content leaks through the lowpass");
        }

        beginTest ("biquad highpass removes DC");
        {
            dsp::Biquad highpass;
            highpass.setHighpass (testSampleRate, 1000.0);

            float y = 1.0f;

            for (int i = 0; i < 4000; ++i)
                y = highpass.process (1.0f);

            expectWithinAbsoluteError (y, 0.0f, 1.0e-3f);
        }

        beginTest ("biquads are -3 dB at the cutoff (Butterworth Q)");
        {
            dsp::Biquad lowpass;
            lowpass.setLowpass (testSampleRate, 1000.0);
            expectWithinAbsoluteError (steadyStatePeak (lowpass, 1000.0), 0.7071f, 0.01f);

            dsp::Biquad highpass;
            highpass.setHighpass (testSampleRate, 1000.0);
            expectWithinAbsoluteError (steadyStatePeak (highpass, 1000.0), 0.7071f, 0.01f);
        }
    }
};

class SampleDelayTests final : public juce::UnitTest
{
public:
    SampleDelayTests() : juce::UnitTest ("SampleDelay", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("an impulse comes out the delay later, across block boundaries");
        {
            dsp::SampleDelay sampleDelay;
            sampleDelay.prepare (1, 64);
            sampleDelay.setDelay (5);

            std::vector<float> stream;

            for (int block = 0; block < 3; ++block)
            {
                juce::AudioBuffer<float> buffer (1, 4);
                buffer.clear();

                if (block == 0)
                    buffer.setSample (0, 0, 1.0f);

                sampleDelay.process (buffer, 1, 4);

                for (int n = 0; n < 4; ++n)
                    stream.push_back (buffer.getSample (0, n));
            }

            bool onlySampleFiveIsOne = stream.size() == 12u;

            for (size_t i = 0; i < stream.size(); ++i)
                onlySampleFiveIsOne = onlySampleFiveIsOne && juce::exactlyEqual (stream[i], (i == 5u ? 1.0f : 0.0f));

            expect (onlySampleFiveIsOne, "the impulse did not arrive at sample 5 of the stream");
        }

        beginTest ("a zero delay passes the signal through unchanged");
        {
            dsp::SampleDelay sampleDelay;
            sampleDelay.prepare (1, 16);
            sampleDelay.setDelay (0);

            juce::AudioBuffer<float> buffer (1, 8);

            for (int n = 0; n < 8; ++n)
                buffer.setSample (0, n, static_cast<float> (n));

            sampleDelay.process (buffer, 1, 8);

            bool unchanged = true;

            for (int n = 0; n < 8; ++n)
                unchanged = unchanged && juce::exactlyEqual (buffer.getSample (0, n), static_cast<float> (n));

            expect (unchanged, "a zero delay changed the signal");
        }

        beginTest ("the delay is clamped to the storage that prepare() allocated");
        {
            dsp::SampleDelay sampleDelay;
            sampleDelay.prepare (1, 16);
            sampleDelay.setDelay (1000);

            expectEquals (sampleDelay.getDelay(), 16);
        }
    }
};

class GainStageTests final : public juce::UnitTest
{
public:
    GainStageTests() : juce::UnitTest ("GainStage", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("0 dB leaves the signal bit-exact");
        {
            dsp::GainStage stage;
            stage.prepare (testSampleRate);
            stage.setGainDb (0.0f);

            juce::AudioBuffer<float> buffer (2, 512);
            dsp::Rng rng (99u);

            for (int ch = 0; ch < 2; ++ch)
                for (int n = 0; n < 512; ++n)
                    buffer.setSample (ch, n, rng.bipolar());

            const juce::AudioBuffer<float> original (buffer);
            stage.process (buffer);

            bool identical = true;

            for (int ch = 0; ch < 2; ++ch)
                for (int n = 0; n < 512; ++n)
                    identical = identical && juce::exactlyEqual (buffer.getSample (ch, n), original.getSample (ch, n));

            expect (identical, "0 dB changed the signal");
        }

        beginTest ("+6 dB ramps over about 20 ms and then holds the target gain");
        {
            dsp::GainStage stage;
            stage.prepare (testSampleRate);
            stage.setGainDb (6.0f);

            const auto target = juce::Decibels::decibelsToGain (6.0f);
            juce::AudioBuffer<float> buffer (1, 512);

            float previous = 1.0f;
            float firstBlockEnd = 0.0f;
            bool rising = true;

            for (int block = 0; block < 4; ++block)
            {
                fillBuffer (buffer, 1.0f);
                stage.process (buffer);

                if (block == 0)
                    firstBlockEnd = buffer.getSample (0, 511);

                for (int n = 0; n < 512; ++n)
                {
                    const auto y = buffer.getSample (0, n);
                    rising = rising && (y >= previous);
                    previous = y;
                }
            }

            expect (rising, "the ramp is not monotonic");
            expect (firstBlockEnd > 1.0f && firstBlockEnd < target, "the ramp did not start, or reached the target too early");
            expectWithinAbsoluteError (previous, target, 1.0e-4f);
        }

        beginTest ("repeating the same gain every block does not restart the ramp");
        {
            dsp::GainStage stage;
            stage.prepare (testSampleRate);

            const auto target = juce::Decibels::decibelsToGain (6.0f);
            juce::AudioBuffer<float> buffer (1, 512);

            for (int block = 0; block < 4; ++block)
            {
                stage.setGainDb (6.0f);
                fillBuffer (buffer, 1.0f);
                stage.process (buffer);
            }

            expectWithinAbsoluteError (buffer.getSample (0, 511), target, 1.0e-4f);
        }
    }
};

class ModuleBaseTests final : public juce::UnitTest
{
public:
    ModuleBaseTests() : juce::UnitTest ("ModuleBase", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("the declared latency is reported after prepare()");
        {
            ScaleModule scaler (1.0f, 10);
            scaler.prepare (testSampleRate, 64, 2);

            expectEquals (scaler.getLatencySamples(), 10);
        }

        beginTest ("an off module outputs the input delayed by its latency and never runs onProcess");
        {
            ScaleModule scaler (0.0f, 10);   // a running wet path would silence the signal
            scaler.prepare (testSampleRate, 64, 2);

            juce::AudioBuffer<float> buffer (2, 64);
            buffer.clear();
            buffer.setSample (0, 0, 1.0f);
            buffer.setSample (1, 0, -1.0f);

            scaler.process (buffer);

            expectEquals (scaler.onProcessCalls, 0);
            expectWithinAbsoluteError (buffer.getSample (0, 0), 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (buffer.getSample (0, 10), 1.0f, 1.0e-6f);
            expectWithinAbsoluteError (buffer.getSample (1, 10), -1.0f, 1.0e-6f);
        }

        beginTest ("a settled module is latency-aligned: the wet path lands on the same sample as the dry path");
        {
            ScaleModule scaler (2.0f, 10);
            scaler.prepare (testSampleRate, 512, 2);
            scaler.setEnabled (true);

            juce::AudioBuffer<float> buffer (2, 512);

            for (int block = 0; block < 4; ++block)   // 2048 samples of silence settle the crossfade fully on
            {
                buffer.clear();
                scaler.process (buffer);
            }

            buffer.clear();
            buffer.setSample (0, 0, 1.0f);
            buffer.setSample (1, 0, 1.0f);
            scaler.process (buffer);

            expectWithinAbsoluteError (buffer.getSample (0, 0), 0.0f, 1.0e-5f);
            expectWithinAbsoluteError (buffer.getSample (0, 10), 2.0f, 1.0e-5f);
        }

        beginTest ("switching on ramps from dry to wet over about 20 ms, without a jump");
        {
            ScaleModule scaler (2.0f, 0);
            scaler.prepare (testSampleRate, 512, 2);

            juce::AudioBuffer<float> buffer (1, 512);
            float previous = 0.25f;
            float largestStep = 0.0f;
            bool rising = true;

            for (int block = 0; block < 4; ++block)
            {
                scaler.setEnabled (true);   // repeated every block, as a parameter read would do
                fillBuffer (buffer, 0.25f);
                scaler.process (buffer);

                for (int n = 0; n < 512; ++n)
                {
                    const auto y = buffer.getSample (0, n);
                    rising = rising && (y >= previous);
                    largestStep = juce::jmax (largestStep, std::abs (y - previous));
                    previous = y;
                }
            }

            expect (rising, "the crossfade is not monotonic");
            expect (largestStep < 0.0005f, "a sample-to-sample step is larger than the ramp allows");
            expectWithinAbsoluteError (previous, 0.5f, 1.0e-4f);
        }

        beginTest ("switching off ramps back to dry without a step");
        {
            ScaleModule scaler (0.0f, 0);   // wet is silence, so the change is easy to see
            scaler.prepare (testSampleRate, 512, 2);
            scaler.setEnabled (true);

            juce::AudioBuffer<float> buffer (1, 512);

            for (int block = 0; block < 4; ++block)
            {
                fillBuffer (buffer, 1.0f);
                scaler.process (buffer);
            }

            expectWithinAbsoluteError (buffer.getSample (0, 511), 0.0f, 1.0e-4f);

            scaler.setEnabled (false);

            float previous = 0.0f;
            float largestStep = 0.0f;

            for (int block = 0; block < 4; ++block)
            {
                fillBuffer (buffer, 1.0f);
                scaler.process (buffer);

                for (int n = 0; n < 512; ++n)
                {
                    const auto y = buffer.getSample (0, n);
                    largestStep = juce::jmax (largestStep, std::abs (y - previous));
                    previous = y;
                }
            }

            expect (largestStep < 0.002f, "a sample-to-sample step is larger than the 20 ms ramp allows");
            expectWithinAbsoluteError (previous, 1.0f, 1.0e-4f);
        }

        beginTest ("long buffers are processed in chunks of at most maxBlockSize");
        {
            ScaleModule scaler (1.0f, 0);
            scaler.prepare (testSampleRate, 64, 2);
            scaler.setEnabled (true);

            juce::AudioBuffer<float> buffer (2, 300);
            fillBuffer (buffer, 0.1f);
            scaler.process (buffer);

            expect (scaler.largestChunk <= 64, "a chunk was larger than maxBlockSize");
            expectEquals (scaler.onProcessCalls, 5);   // 64 + 64 + 64 + 64 + 44
        }

        beginTest ("reset clears the dry delay line");
        {
            ScaleModule scaler (1.0f, 4);
            scaler.prepare (testSampleRate, 64, 2);

            juce::AudioBuffer<float> first (1, 4);
            first.clear();
            first.setSample (0, 3, 1.0f);   // with a delay of 4 this impulse surfaces in the next block
            scaler.process (first);

            scaler.reset();

            juce::AudioBuffer<float> second (1, 4);
            second.clear();
            scaler.process (second);

            bool silent = true;

            for (int n = 0; n < 4; ++n)
                silent = silent && juce::exactlyEqual (second.getSample (0, n), 0.0f);

            expect (silent, "the impulse survived reset() and came out of the delay line");
        }
    }
};

class SignalChainTests final : public juce::UnitTest
{
public:
    SignalChainTests() : juce::UnitTest ("SignalChain", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("input and output gains combine through the chain");
        {
            dsp::SignalChain chain;
            chain.prepare (testSampleRate, 512, 2);

            dsp::SignalSettings settings;
            settings.inputGainDb = 6.0f;
            settings.outputGainDb = -6.0f;
            chain.setSettings (settings);

            juce::AudioBuffer<float> buffer (2, 512);

            for (int block = 0; block < 4; ++block)
            {
                fillBuffer (buffer, 0.5f);
                chain.process (buffer);
            }

            expectWithinAbsoluteError (buffer.getSample (0, 511), 0.5f, 1.0e-4f);
            expectWithinAbsoluteError (buffer.getSample (1, 511), 0.5f, 1.0e-4f);
        }

        beginTest ("the chain reports the latency of its saturation stage, its wow and flutter delay, its tape stop and the vinyl section");
        {
            // The chain latency is 732 samples at 48 kHz: 240 (wow and flutter) + 96 (tape stop) + 6 (saturation)
            // + 6 (master drive) + 48 (output protection) + 336 (vinyl section: 240 wow and flutter + 96 tape stop).
            dsp::Saturation saturation;
            saturation.prepare (testSampleRate, 512, 2);

            dsp::SignalChain chain;
            chain.prepare (testSampleRate, 512, 2);

            expect (saturation.getLatencySamples() > 0, "the oversampling filters should add some latency");
            dsp::WowFlutter wowFlutter;
            wowFlutter.prepare (testSampleRate, 512, 2);

            expect (wowFlutter.getLatencySamples() > 0, "the wow and flutter delay should add some latency");
            dsp::TapeStop tapeStop;
            tapeStop.prepare (testSampleRate, 512, 2);

            expect (tapeStop.getLatencySamples() > 0, "the tape stop should add some latency");
            // The master drive and the output protection add their latency to the chain, whatever their switches are.
            dsp::MasterSection master;
            master.prepare (testSampleRate, 512, 2);

            dsp::OutputProtection protection;
            protection.prepare (testSampleRate, 512, 2);

            dsp::VinylEngine vinyl;
            vinyl.prepare (testSampleRate, 512, 2);

            expectEquals (chain.getLatencySamples(),
                          saturation.getLatencySamples() + wowFlutter.getLatencySamples() + tapeStop.getLatencySamples()
                              + master.getLatencySamples() + protection.getLatencySamples() + vinyl.getLatencySamples());
        }

        beginTest ("saturation inside the chain changes the signal only when it is on");
        {
            // About 2 s of a 1 kHz sine through a fresh chain, returning the left channel.
            const auto runChain = [] (bool saturationOn)
            {
                dsp::SignalChain chain;
                chain.prepare (testSampleRate, 512, 2);

                dsp::SignalSettings settings;
                settings.saturation.enabled = saturationOn;
                settings.saturation.type = dsp::SaturationType::hardClipping;
                settings.saturation.driveDb = 24.0f;
                settings.saturation.amount = 1.0f;
                settings.saturation.mix = 1.0f;
                settings.saturation.harmonics = 0.0f;
                chain.setSettings (settings);

                std::vector<float> output;
                juce::AudioBuffer<float> buffer (2, 512);

                for (int block = 0; block < 200; ++block)
                {
                    for (int n = 0; n < 512; ++n)
                    {
                        const auto sample = static_cast<double> (block * 512 + n);
                        const auto phase = juce::MathConstants<double>::twoPi * 1000.0 * sample / testSampleRate;
                        const auto value = 0.3f * static_cast<float> (std::sin (phase));

                        buffer.setSample (0, n, value);
                        buffer.setSample (1, n, value);
                    }

                    chain.process (buffer);

                    for (int n = 0; n < 512; ++n)
                        output.push_back (buffer.getSample (0, n));
                }

                return output;
            };

            const auto clean = runChain (false);
            const auto saturated = runChain (true);
            double sum = 0.0;

            for (size_t i = clean.size() - 48000; i < clean.size(); ++i)   // the last second
            {
                const auto difference = static_cast<double> (saturated[i]) - static_cast<double> (clean[i]);
                sum += difference * difference;
            }

            expect (std::sqrt (sum / 48000.0) > 0.05, "saturation did not change the signal inside the chain");
        }

        beginTest ("digital degradation and codec inside the chain change the signal only when on");
        {
            // The same 1 kHz sine as above, through a chain with the digital module and the codec on or off.
            const auto runChain = [] (bool effectsOn)
            {
                dsp::SignalChain chain;
                chain.prepare (testSampleRate, 512, 2);

                dsp::SignalSettings settings;
                settings.digital.enabled = effectsOn;
                settings.digital.bits = 4.0f;
                settings.digital.crush = 1.0f;
                settings.digital.amount = 1.0f;
                settings.digital.mix = 1.0f;
                settings.codec.enabled = effectsOn;
                settings.codec.bandwidth = 0.0f;
                settings.codec.amount = 1.0f;
                settings.codec.mix = 1.0f;
                chain.setSettings (settings);

                std::vector<float> output;
                juce::AudioBuffer<float> buffer (2, 512);

                for (int block = 0; block < 200; ++block)
                {
                    for (int n = 0; n < 512; ++n)
                    {
                        const auto sample = static_cast<double> (block * 512 + n);
                        const auto phase = juce::MathConstants<double>::twoPi * 1000.0 * sample / testSampleRate;
                        const auto value = 0.3f * static_cast<float> (std::sin (phase));

                        buffer.setSample (0, n, value);
                        buffer.setSample (1, n, value);
                    }

                    chain.process (buffer);

                    for (int n = 0; n < 512; ++n)
                        output.push_back (buffer.getSample (0, n));
                }

                return output;
            };

            const auto clean = runChain (false);
            const auto degraded = runChain (true);
            double sum = 0.0;

            for (size_t i = clean.size() - 48000; i < clean.size(); ++i)   // the last second
            {
                const auto difference = static_cast<double> (degraded[i]) - static_cast<double> (clean[i]);
                sum += difference * difference;
            }

            expect (std::sqrt (sum / 48000.0) > 0.01, "the digital module and the codec did not change the signal inside the chain");
        }
    }
};

class ParameterTests final : public juce::UnitTest
{
public:
    ParameterTests() : juce::UnitTest ("Parameters", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("the layout registers the gain parameters, both at 0 dB");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            expect (apvts.getParameter (params::id::inputGain) != nullptr, "the input gain parameter is missing");
            expect (apvts.getParameter (params::id::outputGain) != nullptr, "the output gain parameter is missing");

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            expectWithinAbsoluteError (settings.inputGainDb, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (settings.outputGainDb, 0.0f, 1.0e-6f);
        }

        beginTest ("a value set on the host side reaches the cache");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            auto* input = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::inputGain));
            expect (input != nullptr, "the input gain is not an AudioParameterFloat");

            if (input != nullptr)
                input->setValueNotifyingHost (input->convertTo0to1 (12.0f));

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            expectWithinAbsoluteError (settings.inputGainDb, 12.0f, 0.01f);
        }

        beginTest ("the noise parameters are registered and start off, on Vinyl Crackle, at Pre");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            expect (! settings.noise.enabled, "noise should start off");
            expectEquals (static_cast<int> (settings.noise.type), static_cast<int> (dsp::NoiseType::vinylCrackle));
            expect (! settings.noise.afterOutputGain, "routing should start at Pre");
            expectWithinAbsoluteError (settings.noise.amount, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (settings.noise.tone, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (settings.noise.highCutHz, 20000.0f, 0.01f);
            expectWithinAbsoluteError (settings.noise.lowCutHz, 20.0f, 0.01f);
            expectWithinAbsoluteError (settings.noise.stereo, 1.0f, 1.0e-6f);
            expectWithinAbsoluteError (settings.noise.follow, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (settings.noise.ducking, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (settings.noise.texture, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (settings.noise.randomness, 0.5f, 1.0e-6f);
        }

        beginTest ("noise values set on the host side reach the cache");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            auto* on = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (params::id::noiseOn));
            auto* type = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (params::id::noiseType));
            auto* routing = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (params::id::noiseRouting));
            auto* amount = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::noiseAmount));

            expect (on != nullptr && type != nullptr && routing != nullptr && amount != nullptr,
                    "a noise parameter has an unexpected type");

            if (on != nullptr && type != nullptr && routing != nullptr && amount != nullptr)
            {
                on->setValueNotifyingHost (1.0f);
                type->setValueNotifyingHost (7.0f / 8.0f);     // index 7 of 9: Static Noise
                routing->setValueNotifyingHost (1.0f);         // index 1 of 2: Post
                amount->setValueNotifyingHost (amount->convertTo0to1 (100.0f));
            }

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            expect (settings.noise.enabled, "noise did not switch on");
            expectEquals (static_cast<int> (settings.noise.type), static_cast<int> (dsp::NoiseType::staticNoise));
            expect (settings.noise.afterOutputGain, "routing did not switch to Post");
            expectWithinAbsoluteError (settings.noise.amount, 1.0f, 1.0e-6f);
        }

        beginTest ("the saturation parameters are registered, start off, and sit at the screenshot values");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            const auto& sat = settings.saturation;
            expect (! sat.enabled, "saturation should start off");
            expectEquals (static_cast<int> (sat.type), static_cast<int> (dsp::SaturationType::tape));
            expect (! sat.boost, "boost should start off");
            expectWithinAbsoluteError (sat.driveDb, 6.0f, 1.0e-6f);
            expectWithinAbsoluteError (sat.amount, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (sat.tone, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (sat.bias, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (sat.harmonics, 0.3f, 1.0e-6f);
            expectWithinAbsoluteError (sat.mix, 1.0f, 1.0e-6f);
            expectWithinAbsoluteError (sat.outputDb, 0.0f, 1.0e-6f);
        }

        beginTest ("saturation values set on the host side reach the cache");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            auto* on = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (params::id::satOn));
            auto* type = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (params::id::satType));
            auto* drive = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::satDrive));
            auto* bias = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::satBias));
            auto* output = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::satOutput));

            expect (on != nullptr && type != nullptr && drive != nullptr && bias != nullptr && output != nullptr,
                    "a saturation parameter has an unexpected type");

            if (on != nullptr && type != nullptr && drive != nullptr && bias != nullptr && output != nullptr)
            {
                on->setValueNotifyingHost (1.0f);
                type->setValueNotifyingHost (3.0f / 7.0f);      // index 3 of 8: Analog Console
                drive->setValueNotifyingHost (drive->convertTo0to1 (18.0f));
                bias->setValueNotifyingHost (bias->convertTo0to1 (-50.0f));
                output->setValueNotifyingHost (output->convertTo0to1 (6.0f));
            }

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            expect (settings.saturation.enabled, "saturation did not switch on");
            expectEquals (static_cast<int> (settings.saturation.type), static_cast<int> (dsp::SaturationType::analogConsole));
            expectWithinAbsoluteError (settings.saturation.driveDb, 18.0f, 0.01f);
            expectWithinAbsoluteError (settings.saturation.bias, -0.5f, 0.001f);
            expectWithinAbsoluteError (settings.saturation.outputDb, 6.0f, 0.01f);
        }

        beginTest ("the digital and codec parameters are registered, start off, and sit at their defaults");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            const auto& dig = settings.digital;
            expect (! dig.enabled, "digital degradation should start off");
            expectEquals (static_cast<int> (dig.interpolation), static_cast<int> (dsp::DigitalInterpolation::hold));
            expectWithinAbsoluteError (dig.amount, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (dig.bits, 16.0f, 1.0e-6f);
            expectWithinAbsoluteError (dig.rateHz, 48000.0f, 0.01f);
            expectWithinAbsoluteError (dig.crush, 1.0f, 1.0e-6f);   // Phase 7: starts at 100 %, so Bits works on its own
            expectWithinAbsoluteError (dig.jitter, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (dig.noise, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (dig.tone, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (dig.artifacts, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (dig.mix, 1.0f, 1.0e-6f);

            const auto& codecSettings = settings.codec;
            expect (! codecSettings.enabled, "the codec should start off");
            expectWithinAbsoluteError (codecSettings.amount, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (codecSettings.bandwidth, 0.6f, 1.0e-6f);   // Phase 7: starts at 60 %, so the codec is heard when switched on
            expectWithinAbsoluteError (codecSettings.smear, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (codecSettings.mix, 1.0f, 1.0e-6f);
        }

        beginTest ("digital and codec values set on the host side reach the cache");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            auto* digitalSwitch = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (params::id::digitalOn));
            auto* interp = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (params::id::digitalInterp));
            auto* bits = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::digitalBits));
            auto* rate = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::digitalRate));
            auto* codecSwitch = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (params::id::codecOn));
            auto* bandwidth = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::codecBandwidth));

            expect (digitalSwitch != nullptr && interp != nullptr && bits != nullptr && rate != nullptr
                        && codecSwitch != nullptr && bandwidth != nullptr,
                    "a digital or codec parameter has an unexpected type");

            if (digitalSwitch != nullptr && interp != nullptr && bits != nullptr && rate != nullptr
                && codecSwitch != nullptr && bandwidth != nullptr)
            {
                digitalSwitch->setValueNotifyingHost (1.0f);
                interp->setValueNotifyingHost (1.0f);                                  // index 1: Linear
                bits->setValueNotifyingHost (bits->convertTo0to1 (8.0f));
                rate->setValueNotifyingHost (rate->convertTo0to1 (12.0f));             // kHz
                codecSwitch->setValueNotifyingHost (1.0f);
                bandwidth->setValueNotifyingHost (bandwidth->convertTo0to1 (25.0f));   // percent
            }

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            expect (settings.digital.enabled, "digital degradation did not switch on");
            expectEquals (static_cast<int> (settings.digital.interpolation), static_cast<int> (dsp::DigitalInterpolation::linear));
            expectWithinAbsoluteError (settings.digital.bits, 8.0f, 0.01f);
            expectWithinAbsoluteError (settings.digital.rateHz, 12000.0f, 5.0f);
            expect (settings.codec.enabled, "the codec did not switch on");
            expectWithinAbsoluteError (settings.codec.bandwidth, 0.25f, 0.001f);
        }

        beginTest ("the tape preamp, wear and mechanics are registered, start off, and sit at their defaults");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            const auto& pre = settings.preamp;
            expect (! pre.enabled, "the preamp should start off");
            expect (! pre.boost, "preamp input boost should start off");
            expectWithinAbsoluteError (pre.driveDb, 6.0f, 1.0e-6f);
            expectWithinAbsoluteError (pre.tone, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (pre.saturation, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (pre.noise, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (pre.outputDb, 0.0f, 1.0e-6f);

            const auto& wear = settings.wear;
            expect (! wear.enabled, "wear should start off");
            expectWithinAbsoluteError (wear.amount, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (wear.freqLoss, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (wear.dropouts, 0.3f, 1.0e-6f);
            expectWithinAbsoluteError (wear.levelVariation, 0.3f, 1.0e-6f);
            expectWithinAbsoluteError (wear.tapeAge, 0.3f, 1.0e-6f);

            const auto& mech = settings.mechanics;
            expect (! mech.enabled, "mechanics should start off");
            expectWithinAbsoluteError (mech.amount, 0.3f, 1.0e-6f);
            expectWithinAbsoluteError (mech.motor, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (mech.intensity, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (mech.randomness, 0.5f, 1.0e-6f);
        }

        beginTest ("tape values set on the host side reach the cache");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            auto* preampSwitch = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (params::id::preampOn));
            auto* preampDrive = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::preampDrive));
            auto* wearSwitch = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (params::id::wearOn));
            auto* wearAmount = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::wearAmount));
            auto* mechanicsAmount = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::mechanicsAmount));

            expect (preampSwitch != nullptr && preampDrive != nullptr && wearSwitch != nullptr
                        && wearAmount != nullptr && mechanicsAmount != nullptr,
                    "a tape parameter has an unexpected type");

            if (preampSwitch != nullptr && preampDrive != nullptr && wearSwitch != nullptr
                && wearAmount != nullptr && mechanicsAmount != nullptr)
            {
                preampSwitch->setValueNotifyingHost (1.0f);
                preampDrive->setValueNotifyingHost (preampDrive->convertTo0to1 (12.0f));
                wearSwitch->setValueNotifyingHost (1.0f);
                wearAmount->setValueNotifyingHost (wearAmount->convertTo0to1 (80.0f));
                mechanicsAmount->setValueNotifyingHost (mechanicsAmount->convertTo0to1 (25.0f));
            }

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            expect (settings.preamp.enabled, "the preamp did not switch on");
            expectWithinAbsoluteError (settings.preamp.driveDb, 12.0f, 0.01f);
            expect (settings.wear.enabled, "wear did not switch on");
            expectWithinAbsoluteError (settings.wear.amount, 0.8f, 0.001f);
            expectWithinAbsoluteError (settings.mechanics.amount, 0.25f, 0.001f);
        }

        beginTest ("an unbound cache leaves the settings alone");
        {
            params::ParameterCache cache;

            dsp::SignalSettings settings;
            settings.inputGainDb = 3.0f;
            cache.read (settings);

            expectWithinAbsoluteError (settings.inputGainDb, 3.0f, 1.0e-6f);
        }

        beginTest ("the magnetic loss and tape filter parameters are registered, start off, and have the proposed defaults");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            const auto& magnetic = settings.magneticLoss;
            expect (! magnetic.enabled, "magnetic loss should start off");
            expectWithinAbsoluteError (magnetic.wear, 0.3f, 1.0e-6f);
            expectWithinAbsoluteError (magnetic.dropout, 0.3f, 1.0e-6f);
            expectWithinAbsoluteError (magnetic.loss, 0.3f, 1.0e-6f);
            expectWithinAbsoluteError (magnetic.degrade, 0.3f, 1.0e-6f);
            expectWithinAbsoluteError (magnetic.randomness, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (magnetic.volume, 0.3f, 1.0e-6f);
            expectWithinAbsoluteError (magnetic.hfLoss, 0.2f, 1.0e-6f);
            expectWithinAbsoluteError (magnetic.intensity, 0.5f, 1.0e-6f);

            const auto& filter = settings.tapeFilter;
            expect (! filter.enabled, "the tape filter should start off");
            expectWithinAbsoluteError (filter.lowPassHz, 20000.0f, 0.01f);
            expectWithinAbsoluteError (filter.highPassHz, 20.0f, 0.01f);
            expectWithinAbsoluteError (filter.resonance, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (filter.tilt, 0.0f, 1.0e-6f);
        }

        beginTest ("the tape filter cutoff and tilt set on the host side reach the cache");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            auto* lowPass = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::tapeFilterLowPass));
            auto* tilt = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::tapeFilterTilt));

            expect (lowPass != nullptr && tilt != nullptr, "a tape filter parameter has an unexpected type");

            if (lowPass != nullptr && tilt != nullptr)
            {
                lowPass->setValueNotifyingHost (lowPass->convertTo0to1 (2000.0f));
                tilt->setValueNotifyingHost (tilt->convertTo0to1 (-50.0f));
            }

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            expectWithinAbsoluteError (settings.tapeFilter.lowPassHz, 2000.0f, 0.5f);
            expectWithinAbsoluteError (settings.tapeFilter.tilt, -0.5f, 0.001f);
        }

        beginTest ("the space parameters are registered, start off, and have the proposed defaults");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            const auto& space = settings.space;
            expect (! space.enabled, "space should start off");
            expect (space.type == dsp::SpaceType::vintagePlate, "space should start on Vintage Plate");
            expectWithinAbsoluteError (space.size, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (space.decay, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (space.preDelayMs, 10.0f, 1.0e-6f);
            expectWithinAbsoluteError (space.damping, 0.4f, 1.0e-6f);
            expectWithinAbsoluteError (space.diffusion, 0.7f, 1.0e-6f);
            expectWithinAbsoluteError (space.tone, 0.5f, 1.0e-6f);
            expectWithinAbsoluteError (space.width, 1.0f, 1.0e-6f);
            expectWithinAbsoluteError (space.wet, 0.3f, 1.0e-6f);
            expectWithinAbsoluteError (space.dry, 1.0f, 1.0e-6f);
            expectWithinAbsoluteError (space.ducking, 0.0f, 1.0e-6f);
        }

        beginTest ("the space type and pre-delay set on the host side reach the cache");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            auto* type = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (params::id::spaceType));
            auto* preDelay = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::spacePreDelay));

            expect (type != nullptr && preDelay != nullptr, "a space parameter has an unexpected type");

            if (type != nullptr && preDelay != nullptr)
            {
                type->setValueNotifyingHost (type->convertTo0to1 (3.0f));   // index 3 is Hall
                preDelay->setValueNotifyingHost (preDelay->convertTo0to1 (100.0f));
            }

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            expect (settings.space.type == dsp::SpaceType::hall, "the space type should be Hall");
            expectWithinAbsoluteError (settings.space.preDelayMs, 100.0f, 0.05f);
        }

        beginTest ("the layout registers 141 parameters, the vinyl spin length included");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            expectEquals (host.getParameters().size(), 141);
        }

        beginTest ("the master and global parameters are registered and start at the proposed defaults");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            expect (settings.outputProtection, "output protection should start on");
            expectWithinAbsoluteError (settings.master.drive, 0.0f, 1.0e-6f);
            expectWithinAbsoluteError (settings.master.tone, 0.5f, 1.0e-4f);
            expectWithinAbsoluteError (settings.master.lowCutHz, 20.0f, 1.0e-3f);
            expectWithinAbsoluteError (settings.master.highCutHz, 20000.0f, 1.0e-2f);
            expectWithinAbsoluteError (settings.magnitude, 1.0f, 1.0e-6f);
            expectWithinAbsoluteError (settings.dryWet, 1.0f, 1.0e-6f);
            expect (! settings.bypass, "bypass should start off");
        }

        beginTest ("the master and global values set on the host side reach the cache");
        {
            HostProcessor host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            auto* drive = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::masterDrive));
            auto* lowCut = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::masterLowCut));
            auto* dryWetParameter = dynamic_cast<juce::AudioParameterFloat*> (apvts.getParameter (params::id::dryWet));
            auto* bypassParameter = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (params::id::bypass));

            expect (drive != nullptr && lowCut != nullptr && dryWetParameter != nullptr && bypassParameter != nullptr,
                    "a master or global parameter has an unexpected type");

            if (drive != nullptr && lowCut != nullptr && dryWetParameter != nullptr && bypassParameter != nullptr)
            {
                drive->setValueNotifyingHost (drive->convertTo0to1 (40.0f));
                lowCut->setValueNotifyingHost (lowCut->convertTo0to1 (200.0f));
                dryWetParameter->setValueNotifyingHost (dryWetParameter->convertTo0to1 (25.0f));
                bypassParameter->setValueNotifyingHost (1.0f);
            }

            params::ParameterCache cache;
            cache.bind (apvts);

            dsp::SignalSettings settings;
            cache.read (settings);

            expectWithinAbsoluteError (settings.master.drive, 0.4f, 1.0e-4f);
            expectWithinAbsoluteError (settings.master.lowCutHz, 200.0f, 0.5f);
            expectWithinAbsoluteError (settings.dryWet, 0.25f, 1.0e-4f);
            expect (settings.bypass, "bypass should be on after the host turns it on");
        }
    }
};

// The test objects register themselves with juce::UnitTest when they are constructed.
RngTests rngTests;
FilterTests filterTests;
SampleDelayTests sampleDelayTests;
GainStageTests gainStageTests;
ModuleBaseTests moduleBaseTests;
SignalChainTests signalChainTests;
ParameterTests parameterTests;

} // namespace

int main()
{
    juce::UnitTestRunner runner;
    runner.setAssertOnFailure (false);
    runner.runAllTests();

    int failures = 0;

    for (int i = 0; i < runner.getNumResults(); ++i)
        if (const auto* result = runner.getResult (i))
            failures += result->failures;

    std::cout << "HordakTests: " << runner.getNumResults() << " suites, " << failures << " failures" << std::endl;

    return failures == 0 ? 0 : 1;
}
