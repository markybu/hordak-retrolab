// Unit tests for the space reverb (phase 4b). Built into HordakTests with the other test files.

#include <JuceHeader.h>

#include <cmath>
#include <memory>
#include <vector>

#include "DSP/SpaceReverb.h"

namespace
{

// A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;

constexpr double testSampleRate = 48000.0;
constexpr int blockSize = 480;

// The space switched on with the wet alone, so the tests hear the reverberation and nothing else.
dsp::SpaceSettings wetOnly (dsp::SpaceType type = dsp::SpaceType::vintagePlate)
{
    dsp::SpaceSettings settings;
    settings.enabled = true;
    settings.type = type;
    settings.dry = 0.0f;
    settings.wet = 1.0f;
    return settings;
}

// A reverb prepared at the given rate and channel count. reset() after setSettings makes an enabled reverb fully on at
// once, instead of fading it in.
std::unique_ptr<dsp::SpaceReverb> makeReverb (const dsp::SpaceSettings& settings,
                                              double sampleRate = testSampleRate, int channels = 2)
{
    auto reverb = std::make_unique<dsp::SpaceReverb>();
    reverb->prepare (sampleRate, blockSize, channels);
    reverb->setSettings (settings);
    reverb->reset();
    return reverb;
}

// A sine at 48 kHz of the given frequency and amplitude, one value per sample.
std::vector<float> makeSine (double frequency, int count, float amplitude)
{
    std::vector<float> sine (static_cast<size_t> (count));

    for (int n = 0; n < count; ++n)
        sine[static_cast<size_t> (n)] = amplitude
            * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi * frequency * n / testSampleRate));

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

// A two-channel buffer with one full-scale sample at the start, on both channels, and silence after it. Both channels
// carry the same input, so any difference between them comes from the reverberator alone.
juce::AudioBuffer<float> impulse (int count)
{
    juce::AudioBuffer<float> buffer (2, count);
    buffer.clear();
    buffer.setSample (0, 0, 1.0f);
    buffer.setSample (1, 0, 1.0f);
    return buffer;
}

// The root mean square of one channel between two sample positions.
double rmsOf (const juce::AudioBuffer<float>& buffer, int channel, int from, int to)
{
    double sum = 0.0;

    for (int n = from; n < to; ++n)
    {
        const auto x = static_cast<double> (buffer.getSample (channel, n));
        sum += x * x;
    }

    return std::sqrt (sum / static_cast<double> (to - from));
}

// The largest absolute value in one channel.
float peakOf (const juce::AudioBuffer<float>& buffer, int channel)
{
    float largest = 0.0f;

    for (int n = 0; n < buffer.getNumSamples(); ++n)
        largest = juce::jmax (largest, std::abs (buffer.getSample (channel, n)));

    return largest;
}

// True if no sample in any channel is NaN or infinite.
bool allFinite (const juce::AudioBuffer<float>& buffer)
{
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int n = 0; n < buffer.getNumSamples(); ++n)
            if (! std::isfinite (buffer.getSample (ch, n)))
                return false;

    return true;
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

// The number of samples where the left and right channels of a stereo buffer differ.
int countChannelDifferences (const juce::AudioBuffer<float>& buffer)
{
    int differences = 0;

    for (int n = 0; n < buffer.getNumSamples(); ++n)
        if (buffer.getSample (0, n) < buffer.getSample (1, n) || buffer.getSample (0, n) > buffer.getSample (1, n))
            ++differences;

    return differences;
}

// The index of the first sample in channel 0 above the threshold, or -1 if there is none.
int firstAbove (const juce::AudioBuffer<float>& buffer, float threshold)
{
    for (int n = 0; n < buffer.getNumSamples(); ++n)
        if (std::abs (buffer.getSample (0, n)) > threshold)
            return n;

    return -1;
}

//==============================================================================
class SpaceReverbTests final : public juce::UnitTest
{
public:
    SpaceReverbTests() : juce::UnitTest ("Space reverb", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("the latency is zero at 44.1, 48 and 96 kHz");
        {
            for (const double rate : { 44100.0, 48000.0, 96000.0 })
                expectEquals (makeReverb (wetOnly(), rate)->getLatencySamples(), 0);
        }

        beginTest ("off, the reverb passes the signal unchanged, bit for bit");
        {
            auto settings = wetOnly();
            settings.enabled = false;

            const auto input = makeSine (700.0, 48000, 0.5f);
            auto buffer = bufferFrom (input);
            makeReverb (settings)->process (buffer);

            expectEquals (countMismatches (buffer, input), 0);
        }

        beginTest ("with the dry at one and the wet at zero, the reverb passes the signal bit for bit");
        {
            auto settings = wetOnly();
            settings.dry = 1.0f;
            settings.wet = 0.0f;

            const auto input = makeSine (700.0, 48000, 0.5f);
            auto buffer = bufferFrom (input);
            makeReverb (settings)->process (buffer);

            expectEquals (countMismatches (buffer, input), 0);
        }

        beginTest ("the wet is silent until the pre-delay has passed, and sounds after it");
        {
            auto settings = wetOnly();
            settings.preDelayMs = 50.0f;

            auto buffer = impulse (48000);
            makeReverb (settings)->process (buffer);

            const auto first = firstAbove (buffer, 1.0e-7f);
            expect (first >= 2400, "the first wet sample is at " + juce::String (first) + ", before the 50 ms pre-delay");
            expect (rmsOf (buffer, 0, 2400, 48000) > 1.0e-3, "the reverb did not sound after the pre-delay");
        }

        beginTest ("after an impulse the tail fades: 40 dB down two seconds after the first half second");
        {
            auto buffer = impulse (144000);
            makeReverb (wetOnly())->process (buffer);

            const auto early = rmsOf (buffer, 0, 19200, 28800);    // 0.4 s to 0.6 s
            const auto late = rmsOf (buffer, 0, 115200, 124800);   // 2.4 s to 2.6 s

            expect (early > 1.0e-3, "there is no tail at 0.5 s");
            expect (late < early * 0.01, "the tail at 2.5 s is " + juce::String (late) + " against " + juce::String (early));
        }

        beginTest ("a longer decay gives a longer tail: at two seconds the decay at one is far above the decay at zero");
        {
            auto shortTail = wetOnly();
            shortTail.decay = 0.0f;

            auto longTail = wetOnly();
            longTail.decay = 1.0f;

            auto shortBuffer = impulse (144000);
            makeReverb (shortTail)->process (shortBuffer);

            auto longBuffer = impulse (144000);
            makeReverb (longTail)->process (longBuffer);

            const auto shortRms = rmsOf (shortBuffer, 0, 96000, 105600);   // 2.0 s to 2.2 s
            const auto longRms = rmsOf (longBuffer, 0, 96000, 105600);

            expect (longRms > 1.0e-4, "the long decay has no tail at 2 s");
            expect (longRms > 100.0 * shortRms, "the long decay is " + juce::String (longRms) + " and the short "
                                                    + juce::String (shortRms));
        }

        beginTest ("width at zero folds the wet to mono bit for bit, and width at one keeps the two sides apart");
        {
            auto settings = wetOnly();
            settings.width = 0.0f;

            auto folded = impulse (48000);
            makeReverb (settings)->process (folded);

            expectEquals (countChannelDifferences (folded), 0);

            settings.width = 1.0f;

            auto wide = impulse (48000);
            makeReverb (settings)->process (wide);

            double differenceSum = 0.0;
            double leftSum = 0.0;

            for (int n = 4800; n < 24000; ++n)
            {
                const auto left = static_cast<double> (wide.getSample (0, n));
                const auto right = static_cast<double> (wide.getSample (1, n));
                differenceSum += (left - right) * (left - right);
                leftSum += left * left;
            }

            expect (differenceSum > 0.04 * leftSum, "the two sides differ by less than 20 % of the left level");
        }

        beginTest ("the tone at zero darkens the wet: a 10 kHz sine comes out much quieter than at one");
        {
            const auto input = makeSine (10000.0, 48000, 0.5f);

            auto dark = wetOnly();
            dark.tone = 0.0f;

            auto bright = wetOnly();
            bright.tone = 1.0f;

            auto darkBuffer = bufferFrom (input);
            makeReverb (dark)->process (darkBuffer);

            auto brightBuffer = bufferFrom (input);
            makeReverb (bright)->process (brightBuffer);

            const auto darkRms = rmsOf (darkBuffer, 0, 24000, 48000);
            const auto brightRms = rmsOf (brightBuffer, 0, 24000, 48000);

            expect (brightRms > 1.0e-3, "the bright reverb has no level at 10 kHz");
            expect (darkRms < 0.1 * brightRms, "the dark wet is " + juce::String (darkRms) + " against " + juce::String (brightRms));
        }

        beginTest ("the ducking at one makes the wet much quieter while the input is loud");
        {
            const auto input = makeSine (1000.0, 96000, 0.5f);

            auto open = wetOnly();
            auto ducked = wetOnly();
            ducked.ducking = 1.0f;

            auto openBuffer = bufferFrom (input);
            makeReverb (open)->process (openBuffer);

            auto duckedBuffer = bufferFrom (input);
            makeReverb (ducked)->process (duckedBuffer);

            const auto openRms = rmsOf (openBuffer, 0, 48000, 72000);
            const auto duckedRms = rmsOf (duckedBuffer, 0, 48000, 72000);

            expect (openRms > 1.0e-3, "the open wet has no level");
            expect (duckedRms < 0.3 * openRms, "the ducked wet is " + juce::String (duckedRms) + " against " + juce::String (openRms));
        }

        beginTest ("every type stays finite and bounded at the largest settings, in stereo");
        {
            for (int t = 0; t < static_cast<int> (dsp::SpaceType::count); ++t)
            {
                auto settings = wetOnly (static_cast<dsp::SpaceType> (t));
                settings.size = 1.0f;
                settings.decay = 1.0f;
                settings.damping = 1.0f;
                settings.diffusion = 1.0f;
                settings.tone = 1.0f;
                settings.width = 2.0f;

                auto buffer = bufferFrom (makeSine (1000.0, 96000, 0.5f));
                makeReverb (settings)->process (buffer);

                expect (allFinite (buffer), "type " + juce::String (t) + " produced a value that is not finite");
                expect (peakOf (buffer, 0) < 50.0f && peakOf (buffer, 1) < 50.0f,
                        "type " + juce::String (t) + " peaked at " + juce::String (peakOf (buffer, 0)));
                expect (rmsOf (buffer, 0, 72000, 96000) > 1.0e-4, "type " + juce::String (t) + " has no sound at 1.5 s");
            }
        }

        beginTest ("a mono reverb runs through the same path and rings after an impulse");
        {
            juce::AudioBuffer<float> buffer (1, 48000);
            buffer.clear();
            buffer.setSample (0, 0, 1.0f);

            makeReverb (wetOnly(), testSampleRate, 1)->process (buffer);

            expect (allFinite (buffer), "the mono reverb produced a value that is not finite");
            expect (rmsOf (buffer, 0, 24000, 48000) > 1.0e-4, "the mono reverb has no tail at 0.5 s");
        }

        beginTest ("reset clears the reverb, so silence comes out after a loud burst is reset");
        {
            auto reverb = makeReverb (wetOnly());

            auto burst = bufferFrom (makeSine (700.0, 48000, 1.0f));
            reverb->process (burst);

            reverb->reset();

            juce::AudioBuffer<float> silence (2, 48000);
            silence.clear();
            reverb->process (silence);

            expect (peakOf (silence, 0) <= 0.0f && peakOf (silence, 1) <= 0.0f, "the reverb rang after reset");
        }

        beginTest ("switching on again starts with silent reverb memory, so audio from before the switch-off does not ring");
        {
            auto settings = wetOnly();
            auto reverb = makeReverb (settings);

            auto burst = bufferFrom (makeSine (700.0, 48000, 1.0f));
            reverb->process (burst);

            settings.enabled = false;
            reverb->setSettings (settings);

            settings.enabled = true;
            reverb->setSettings (settings);

            juce::AudioBuffer<float> silence (2, 48000);
            silence.clear();
            reverb->process (silence);

            expect (peakOf (silence, 0) <= 0.0f && peakOf (silence, 1) <= 0.0f,
                    "the reverb rang with audio from before the switch-off");
        }

        beginTest ("the level holds at any damping: the wet power of an impulse is within 3 dB with no damping and with full damping");
        {
            // The level is normalised for the power, and that normalisation is approximate, so the tolerance is 3 dB.
            auto open = wetOnly();
            open.damping = 0.0f;
            open.tone = 1.0f;

            auto damped = wetOnly();
            damped.damping = 1.0f;
            damped.tone = 1.0f;

            auto openBuffer = impulse (144000);
            makeReverb (open)->process (openBuffer);

            auto dampedBuffer = impulse (144000);
            makeReverb (damped)->process (dampedBuffer);

            const auto openPower = std::pow (rmsOf (openBuffer, 0, 0, 144000), 2.0);
            const auto dampedPower = std::pow (rmsOf (dampedBuffer, 0, 0, 144000), 2.0);
            const auto ratio = dampedPower / openPower;

            expect (ratio > 0.5 && ratio < 2.0, "the damped wet is " + juce::String (10.0 * std::log10 (ratio), 2)
                                                    + " dB against the open wet");
        }
    }
};

//==============================================================================
SpaceReverbTests spaceReverbTests;

} // namespace
