// Unit tests for the tape stop (phase 3c). Built into HordakTests with the other test files.

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <vector>

#include "DSP/TapeStop.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testSampleRate = 48000.0;
constexpr int blockSize = 480;          // divides 48000, so the events in the tests fall on block edges
constexpr int stopSamples = 96000;      // a stop of 1 bar at 120 BPM: 2 s at 48 kHz

// The speed of a stop as the module draws it: from 1 down to 0, cosine shaped. x runs from 0 to 1.
double stopCurve (double x)
{
    return 1.0 - 0.5 * (1.0 - std::cos (juce::MathConstants<double>::pi * x));
}

// The 1 kHz test tone at sample n.
float toneAt (double n, double sampleRate, float amplitude)
{
    return amplitude * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * 1000.0 * n / sampleRate));
}

std::vector<float> makeTone (size_t count, double sampleRate, float amplitude)
{
    std::vector<float> tone (count);

    for (size_t n = 0; n < count; ++n)
        tone[n] = toneAt (static_cast<double> (n), sampleRate, amplitude);

    return tone;
}

dsp::TapeStopSettings makeSettings (bool engaged, int lengthIndex = 3, double tempoBpm = 120.0)
{
    dsp::TapeStopSettings settings;
    settings.engaged = engaged;
    settings.lengthIndex = lengthIndex;
    settings.tempoBpm = tempoBpm;
    return settings;
}

// A tape stop prepared at the given rate and channel count. prepare() leaves it at rest.
std::unique_ptr<dsp::TapeStop> makeTape (double sampleRate = testSampleRate, int channels = 2)
{
    auto tape = std::make_unique<dsp::TapeStop>();
    tape->prepare (sampleRate, blockSize, channels);
    return tape;
}

// Processes samples [from, to) of the input, with the same signal on both channels, in blocks, and appends the left
// channel to the output.
void runRange (dsp::TapeStop& tape, const std::vector<float>& input, size_t from, size_t to, std::vector<float>& output)
{
    juce::AudioBuffer<float> buffer (2, blockSize);

    for (size_t start = from; start < to; start += blockSize)
    {
        const auto count = static_cast<int> (std::min (to - start, static_cast<size_t> (blockSize)));

        buffer.setSize (2, count, false, false, true);
        buffer.copyFrom (0, 0, input.data() + start, count);
        buffer.copyFrom (1, 0, input.data() + start, count);

        tape.process (buffer);
        output.insert (output.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + count);
    }
}

// The whole input through the tape, returning the left channel.
std::vector<float> runAll (dsp::TapeStop& tape, const std::vector<float>& input)
{
    std::vector<float> output;
    output.reserve (input.size());
    runRange (tape, input, 0, input.size(), output);
    return output;
}

// True when output[n] is input[n - latency] for every n from 'from' on, bit for bit.
bool isDelayedInputFrom (const std::vector<float>& output, const std::vector<float>& input, size_t latency, size_t from)
{
    for (size_t n = from; n < output.size(); ++n)
        if (! juce::exactlyEqual (output[n], input[n - latency]))
            return false;

    return true;
}

// True when every sample from 'from' to 'to' is exactly zero.
bool isSilentBetween (const std::vector<float>& output, size_t from, size_t to)
{
    for (size_t n = from; n < to; ++n)
        if (! juce::exactlyEqual (output[n], 0.0f))
            return false;

    return true;
}

// The number of sign changes in a signal between two sample positions.
int signChanges (const std::vector<float>& signal, size_t from, size_t to)
{
    int changes = 0;

    for (size_t n = from + 1; n < to; ++n)
        if (signal[n - 1] * signal[n] < 0.0f)
            ++changes;

    return changes;
}

// The RMS of a signal between two sample positions.
double rmsBetween (const std::vector<float>& signal, size_t from, size_t to)
{
    double sum = 0.0;

    for (size_t n = from; n < to; ++n)
        sum += static_cast<double> (signal[n]) * static_cast<double> (signal[n]);

    return std::sqrt (sum / static_cast<double> (to - from));
}

// The sign changes that the 1 kHz tone shows at the speed the tape has in [from, to) of a stop that starts at sample 0:
// two per cycle, and the cycles are the tone's frequency times the time the tape spends moving through the tone.
double expectedSignChanges (size_t from, size_t to)
{
    double cycles = 0.0;

    for (size_t n = from; n < to; ++n)
        cycles += stopCurve (static_cast<double> (n) / stopSamples);

    return 2.0 * 1000.0 * cycles / testSampleRate;
}

// The rate of the tape-stop regression test. Lower than the rest, so that its long holds stay quick.
constexpr double sweepSampleRate = 8000.0;

// A tape at the sweep rate, stopped by a 2 s stop and left stopped, with the stop finished.
std::unique_ptr<dsp::TapeStop> makeStoppedTape()
{
    auto tape = makeTape (sweepSampleRate);
    tape->setSettings (makeSettings (true));

    juce::AudioBuffer<float> stop (2, 16000);   // 2 s at 8 kHz
    stop.clear();
    tape->process (stop);

    return tape;
}

// Holds a stopped tape one sample at a time and returns the lag just before the read point is first moved back.
// Returns -1 if it is never moved back.
double lagBeforeFirstMove (dsp::TapeStop& tape)
{
    juce::AudioBuffer<float> one (2, 1);
    double previous = tape.getLag();

    for (int n = 0; n < 400000; ++n)
    {
        one.clear();
        tape.process (one);

        if (tape.getLag() < previous)
            return previous;

        previous = tape.getLag();
    }

    return -1.0;
}

// Holds a stopped tape until its lag reaches target, then restarts it, and returns the largest fall of the lag while the
// speed is between 10 % and 100 %. While the tape is audibly moving, the read point must not be moved back: that would
// jump the output to other audio that is heard.
double largestAudibleFall (dsp::TapeStop& tape, double target)
{
    juce::AudioBuffer<float> one (2, 1);

    while (tape.getLag() < target)
    {
        one.clear();
        tape.process (one);
    }

    tape.setSettings (makeSettings (false));   // the restart takes 0.5 s, or the stop's length when that is shorter

    const int restartSamples = static_cast<int> (0.5 * sweepSampleRate) + 1000;
    double largest = 0.0;
    double previous = tape.getLag();

    for (int n = 0; n < restartSamples; ++n)
    {
        const auto speedBefore = tape.getSpeed();

        one.clear();
        tape.process (one);

        const auto fall = previous - tape.getLag();

        if (fall > 0.0 && speedBefore >= 0.1 && speedBefore < 1.0)
            largest = juce::jmax (largest, fall);

        previous = tape.getLag();
    }

    return largest;
}

//==============================================================================
class TapeStopTests final : public juce::UnitTest
{
public:
    TapeStopTests() : juce::UnitTest ("TapeStop", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("the latency is 2 ms at each rate, and it is what the tape reports at rest");
        {
            expectEquals (makeTape (48000.0)->getLatencySamples(), 96);
            expectEquals (makeTape (44100.0)->getLatencySamples(), 88);
            expectEquals (makeTape (96000.0)->getLatencySamples(), 192);
        }

        beginTest ("off: the input comes out delayed by the latency, bit-exact, after silence");
        {
            const auto input = makeTone (48000, testSampleRate, 0.4f);
            auto tape = makeTape();
            const auto output = runAll (*tape, input);
            const auto latency = static_cast<size_t> (tape->getLatencySamples());

            expect (isDelayedInputFrom (output, input, latency, latency), "the tape changed the signal while it was off");
            expect (isSilentBetween (output, 0, latency), "the delay did not start from silence");
        }

        beginTest ("the stop follows a cosine curve: half speed at its midpoint and stopped at its end");
        {
            const std::vector<float> silence (stopSamples, 0.0f);
            std::vector<float> scratch;
            auto tape = makeTape();
            tape->setSettings (makeSettings (true));

            runRange (*tape, silence, 0, 24000, scratch);
            expectWithinAbsoluteError (tape->getSpeed(), stopCurve (0.25), 1.0e-9);

            runRange (*tape, silence, 24000, 48000, scratch);
            expectWithinAbsoluteError (tape->getSpeed(), 0.5, 1.0e-9);

            runRange (*tape, silence, 48000, 96000, scratch);
            expectWithinAbsoluteError (tape->getSpeed(), 0.0, 1.0e-12);
        }

        beginTest ("the length choices run from 8 bars (16 s) down to 1/4 bar (0.5 s) at 120 BPM");
        {
            const size_t lengthSamples[] { 768000, 384000, 192000, 96000, 48000, 24000 };
            const std::vector<float> silence (768000, 0.0f);
            std::vector<float> scratch;

            for (int choice = 0; choice < dsp::tapeStopLengthCount; ++choice)
            {
                const auto length = lengthSamples[choice];
                auto tape = makeTape();
                tape->setSettings (makeSettings (true, choice, 120.0));

                runRange (*tape, silence, 0, length - 1, scratch);
                expect (tape->getSpeed() > 0.0, "the stop ended before its length");

                runRange (*tape, silence, length - 1, length, scratch);
                expectWithinAbsoluteError (tape->getSpeed(), 0.0, 1.0e-12);
            }
        }

        beginTest ("the tempo is limited to 60 to 300 BPM, and 0 falls back to 120 BPM");
        {
            const std::vector<float> silence (38400, 0.0f);
            std::vector<float> scratch;

            auto fast = makeTape();
            fast->setSettings (makeSettings (true, 3, 1000.0));   // limited to 300 BPM: 1 bar is 0.8 s
            runRange (*fast, silence, 0, 38400, scratch);
            expectWithinAbsoluteError (fast->getSpeed(), 0.0, 1.0e-12);

            auto slow = makeTape();
            slow->setSettings (makeSettings (true, 3, 10.0));     // limited to 60 BPM: 1 bar is 4 s
            runRange (*slow, silence, 0, 38400, scratch);
            expectWithinAbsoluteError (slow->getSpeed(), stopCurve (0.2), 1.0e-9);

            auto none = makeTape();
            none->setSettings (makeSettings (true, 3, 0.0));      // no tempo: 120 BPM, 1 bar is 2 s
            runRange (*none, silence, 0, 38400, scratch);
            expectWithinAbsoluteError (none->getSpeed(), stopCurve (0.4), 1.0e-9);
        }

        beginTest ("the tempo is taken when the stop starts: a change during the stop does not change its speed");
        {
            const std::vector<float> silence (48000, 0.0f);
            std::vector<float> scratch;
            auto tape = makeTape();
            tape->setSettings (makeSettings (true, 3, 120.0));

            runRange (*tape, silence, 0, 24000, scratch);
            tape->setSettings (makeSettings (true, 3, 60.0));   // the switch is unchanged, so the 2 s length stays
            runRange (*tape, silence, 24000, 48000, scratch);

            expectWithinAbsoluteError (tape->getSpeed(), 0.5, 1.0e-9);
        }

        beginTest ("the pitch follows the speed, and the level holds while the tape is moving");
        {
            const auto input = makeTone (120000, testSampleRate, 0.5f);
            auto tape = makeTape();
            tape->setSettings (makeSettings (true));
            const auto output = runAll (*tape, input);

            // Early in the stop the tape runs at about full speed, so 1 kHz: about 200 sign changes in 0.1 s.
            expectWithinAbsoluteError (static_cast<double> (signChanges (output, 2400, 7200)),
                                       expectedSignChanges (2400, 7200), 3.0);

            // At the midpoint of the 2 s stop the speed is half, so about 100 sign changes in 0.1 s.
            expectWithinAbsoluteError (static_cast<double> (signChanges (output, 45600, 50400)),
                                       expectedSignChanges (45600, 50400), 3.0);

            // The level holds while the speed is above 10 %: the RMS of a 0.5 peak tone is 0.354.
            expectWithinAbsoluteError (rmsBetween (output, 45600, 50400), 0.5 / std::sqrt (2.0), 0.01);
        }

        beginTest ("the output is silent once the tape has stopped");
        {
            const auto input = makeTone (120000, testSampleRate, 0.5f);
            auto tape = makeTape();
            tape->setSettings (makeSettings (true));
            const auto output = runAll (*tape, input);

            expect (isSilentBetween (output, stopSamples, output.size()), "the tape made sound after it stopped");
        }

        beginTest ("a restart brings the speed back to full in 0.5 s, or in the length of the stop when that is shorter");
        {
            const std::vector<float> silence (96000, 0.0f);
            std::vector<float> scratch;

            auto tape = makeTape();
            tape->setSettings (makeSettings (true));
            runRange (*tape, silence, 0, stopSamples, scratch);

            tape->setSettings (makeSettings (false));
            runRange (*tape, silence, 0, 12000, scratch);
            expectWithinAbsoluteError (tape->getSpeed(), 0.5, 1.0e-9);

            runRange (*tape, silence, 0, 12000, scratch);
            expectWithinAbsoluteError (tape->getSpeed(), 1.0, 1.0e-12);

            auto quick = makeTape();
            quick->setSettings (makeSettings (true, 5, 300.0));   // 1/4 bar at 300 BPM: 0.2 s
            runRange (*quick, silence, 0, 9600, scratch);
            quick->setSettings (makeSettings (false, 5, 300.0));
            runRange (*quick, silence, 0, 4800, scratch);
            expectWithinAbsoluteError (quick->getSpeed(), 0.5, 1.0e-9);
            runRange (*quick, silence, 0, 4800, scratch);
            expectWithinAbsoluteError (quick->getSpeed(), 1.0, 1.0e-12);
        }

        beginTest ("the hold is silent, and once the restart has caught up the output is the input delayed, bit-exact");
        {
            const auto input = makeTone (240000, testSampleRate, 0.4f);   // 5 s
            auto tape = makeTape();
            const auto latency = static_cast<size_t> (tape->getLatencySamples());
            std::vector<float> output;

            tape->setSettings (makeSettings (true));                  // stops over 0 to 2 s
            runRange (*tape, input, 0, 144000, output);               // held from 2 s to 3 s
            tape->setSettings (makeSettings (false));                 // restarts over 3 to 3.5 s
            runRange (*tape, input, 144000, 240000, output);

            expect (isSilentBetween (output, stopSamples, 144000), "the held tape made sound");
            expect (isDelayedInputFrom (output, input, latency, 180000), "the restart did not return to the input");
        }

        beginTest ("mono: the delay at rest is exact, and the stop slows the tape");
        {
            auto tape = makeTape (testSampleRate, 1);
            const auto input = makeTone (4800, testSampleRate, 0.4f);

            juce::AudioBuffer<float> buffer (1, 4800);
            buffer.copyFrom (0, 0, input.data(), 4800);
            tape->process (buffer);

            const std::vector<float> output (buffer.getReadPointer (0), buffer.getReadPointer (0) + 4800);
            expect (isDelayedInputFrom (output, input, 96, 96), "the mono delay is not exact");

            juce::AudioBuffer<float> silent (1, 48000);
            silent.clear();
            tape->setSettings (makeSettings (true));
            tape->process (silent);
            expectWithinAbsoluteError (tape->getSpeed(), 0.5, 1.0e-9);
        }

        beginTest ("44.1 kHz and 96 kHz: the delay at rest is exact at each rate");
        {
            const auto input44 = makeTone (4410, 44100.0, 0.4f);
            auto tape44 = makeTape (44100.0);
            const auto output44 = runAll (*tape44, input44);
            expect (isDelayedInputFrom (output44, input44, 88, 88), "the 44.1 kHz delay is not exact");

            const auto input96 = makeTone (9600, 96000.0, 0.4f);
            auto tape96 = makeTape (96000.0);
            const auto output96 = runAll (*tape96, input96);
            expect (isDelayedInputFrom (output96, input96, 192, 192), "the 96 kHz delay is not exact");
        }

        beginTest ("reset puts the tape at rest: full speed, the rest lag, and the exact delay again");
        {
            const std::vector<float> silence (48000, 0.0f);
            std::vector<float> scratch;
            auto tape = makeTape();
            tape->setSettings (makeSettings (true));
            runRange (*tape, silence, 0, 48000, scratch);

            tape->reset();
            expectWithinAbsoluteError (tape->getSpeed(), 1.0, 1.0e-12);
            expectWithinAbsoluteError (tape->getLag(), 96.0, 1.0e-9);

            const auto input = makeTone (4800, testSampleRate, 0.4f);
            const auto output = runAll (*tape, input);
            expect (isDelayedInputFrom (output, input, 96, 96), "the delay after the reset is not exact");
        }

        beginTest ("a 40 s hold after a 32 s stop: the read point stays inside the ring and the output stays finite");
        {
            auto tape = makeTape();
            tape->setSettings (makeSettings (true, 0, 60.0));   // 8 bars at 60 BPM: 32 s
            juce::AudioBuffer<float> buffer (2, blockSize);
            bool inside = true;
            bool finite = true;
            float peak = 0.0f;

            for (int start = 0; start < 72 * 48000; start += blockSize)
            {
                for (int n = 0; n < blockSize; ++n)
                {
                    const auto value = toneAt (static_cast<double> (start + n), testSampleRate, 0.5f);
                    buffer.setSample (0, n, value);
                    buffer.setSample (1, n, value);
                }

                tape->process (buffer);
                inside = inside && tape->getLag() < 17.5 * testSampleRate;

                for (int ch = 0; ch < 2; ++ch)
                    for (int n = 0; n < blockSize; ++n)
                    {
                        const auto sample = buffer.getSample (ch, n);
                        finite = finite && std::isfinite (sample);
                        peak = juce::jmax (peak, std::abs (sample));
                    }
            }

            expect (inside, "the read point went past the end of the ring");
            expect (finite, "the output contains a value that is not finite");
            expect (peak < 0.6f, "the output grew well past the input level");

            tape->setSettings (makeSettings (false, 0, 60.0));
            juce::AudioBuffer<float> restart (2, 24000);
            restart.clear();
            tape->process (restart);
            expectWithinAbsoluteError (tape->getSpeed(), 1.0, 1.0e-12);
        }

        beginTest ("a restart after a long hold does not move the read point while the tape is audibly moving");
        {
            // The read point is moved back when the lag reaches a threshold. Restarts from a range of lags just below
            // that threshold cover the case where the restart's growth of the lag would carry it over the threshold.
            const auto threshold = lagBeforeFirstMove (*makeStoppedTape());
            expect (threshold > 0.0, "the read point was never moved back during a long hold");

            double largest = 0.0;

            for (int step = 0; step <= 16; ++step)
                largest = juce::jmax (largest, largestAudibleFall (*makeStoppedTape(), threshold - 250.0 * step));

            expect (largest < 1.0, "the read point was moved back while the restart was audible");
        }

        beginTest ("tapeStopSeconds gives the length the stop takes: one bar at 120 BPM is 2 s, and the tempo limits are the stop's own");
        {
            expectWithinAbsoluteError (dsp::tapeStopSeconds (3, 120.0), 2.0, 1.0e-12, "one bar at 120 BPM");
            expectWithinAbsoluteError (dsp::tapeStopSeconds (0, 120.0), 16.0, 1.0e-12, "eight bars at 120 BPM");
            expectWithinAbsoluteError (dsp::tapeStopSeconds (5, 120.0), 0.5, 1.0e-12, "a quarter bar at 120 BPM");
            expectWithinAbsoluteError (dsp::tapeStopSeconds (2, 60.0), 8.0, 1.0e-12, "two bars at the slowest tempo, 60 BPM");
            expectWithinAbsoluteError (dsp::tapeStopSeconds (2, 1000.0), 1.6, 1.0e-12, "a tempo above 300 BPM is taken as 300");
            expectWithinAbsoluteError (dsp::tapeStopSeconds (2, 0.0), 4.0, 1.0e-12, "no tempo from the host is 120 BPM");
            expectWithinAbsoluteError (dsp::tapeStopSeconds (9, 120.0), 0.5, 1.0e-12, "a length past the last choice is the last one");
            expectWithinAbsoluteError (dsp::tapeStopRestartSeconds, 0.5, 1.0e-12, "the restart takes half a second");
        }
    }
};

//==============================================================================
TapeStopTests tapeStopTests;

} // namespace
