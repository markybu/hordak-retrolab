// Unit tests for the tape compressor (phase 8): the gain it takes from a steady sine matches its settings, the makeup and the mix
// work as they say, the two channels share one level, the knee bends the curve, the extremes stay finite and within full scale,
// and the gain comes back after a loud passage. Each test runs a 1 kHz sine through the module and reads the gain from the output.

#include <JuceHeader.h>

#include <cmath>
#include <memory>

#include "DSP/TapeCompressor.h"

namespace
{

using hordak::dsp::CompressorDetector;
using hordak::dsp::TapeCompressor;
using hordak::dsp::TapeCompressorSettings;

constexpr double testRate = 48000.0;
constexpr int testBlock = 512;
constexpr int secondBlocks = 93;        // about one second of blocks (93 x 512 samples, 0.99 s)
constexpr int measuredBlocks = 20;      // the gain is read over the last of a run's blocks, about 0.2 s

// A compressor that is prepared and given its settings, as the chain does before the first block.
std::unique_ptr<TapeCompressor> makeCompressor (const TapeCompressorSettings& settings)
{
    auto compressor = std::make_unique<TapeCompressor>();
    compressor->prepare (testRate, testBlock, 2);
    compressor->setSettings (settings);
    return compressor;
}

// Settings for a plain compressor: 4:1 above -18 dB with the RMS detector, a hard knee, no makeup, no drive and a full mix, so
// that the gain can be read from a sine.
TapeCompressorSettings plainSettings()
{
    TapeCompressorSettings settings;
    settings.enabled = true;
    settings.detector = CompressorDetector::rms;
    settings.thresholdDb = -18.0f;
    settings.ratio = 4.0f;
    settings.attackMs = 10.0f;
    settings.releaseMs = 200.0f;
    settings.kneeDb = 0.0f;
    settings.makeupDb = 0.0f;
    settings.drive = 0.0f;
    settings.mix = 1.0f;
    return settings;
}

// What a run of a sine gave: the gain of each channel over the measured blocks, in dB, whether every sample stayed finite, and the
// largest sample.
struct SineRun
{
    double leftDb = 0.0;
    double rightDb = 0.0;
    bool finite = true;
    float peak = 0.0f;
};

// Runs a 1 kHz sine through the compressor for a number of blocks. The phase carries on from one call to the next, so a test can
// change the level between two calls. The gain is measured over the last measured blocks of the run.
SineRun runSine (TapeCompressor& compressor, double& phase, float leftAmplitude, float rightAmplitude, int blocks, int measured)
{
    const auto increment = juce::MathConstants<double>::twoPi * 1000.0 / testRate;
    juce::AudioBuffer<float> buffer (2, testBlock);

    double inputLeft = 0.0;
    double outputLeft = 0.0;
    double inputRight = 0.0;
    double outputRight = 0.0;
    SineRun run;

    for (int block = 0; block < blocks; ++block)
    {
        for (int n = 0; n < testBlock; ++n)
        {
            const auto sine = std::sin (phase);
            phase += increment;
            buffer.setSample (0, n, static_cast<float> (leftAmplitude * sine));
            buffer.setSample (1, n, static_cast<float> (rightAmplitude * sine));
        }

        const juce::AudioBuffer<float> input (buffer);
        compressor.process (buffer);

        for (int channel = 0; channel < 2; ++channel)
        {
            for (int n = 0; n < testBlock; ++n)
            {
                const auto output = buffer.getSample (channel, n);
                run.finite = run.finite && std::isfinite (output);
                run.peak = juce::jmax (run.peak, std::abs (output));
            }
        }

        if (block >= blocks - measured)
        {
            for (int n = 0; n < testBlock; ++n)
            {
                const auto inL = static_cast<double> (input.getSample (0, n));
                const auto inR = static_cast<double> (input.getSample (1, n));
                const auto outL = static_cast<double> (buffer.getSample (0, n));
                const auto outR = static_cast<double> (buffer.getSample (1, n));

                inputLeft += inL * inL;
                outputLeft += outL * outL;
                inputRight += inR * inR;
                outputRight += outR * outR;
            }
        }
    }

    // A ratio of powers in dB is the gain in dB: 10 log10 (out / in) = 20 log10 (gain).
    run.leftDb = 10.0 * std::log10 (outputLeft / inputLeft);
    run.rightDb = 10.0 * std::log10 (outputRight / inputRight);
    return run;
}

// A steady sine, about one second long, with the gain read over its last 0.2 s, when the attack and the release have settled.
SineRun steadySine (TapeCompressor& compressor, float leftAmplitude, float rightAmplitude)
{
    double phase = 0.0;
    return runSine (compressor, phase, leftAmplitude, rightAmplitude, secondBlocks, measuredBlocks);
}

//==============================================================================
class CompressorTests final : public juce::UnitTest
{
public:
    CompressorTests() : juce::UnitTest ("Tape compressor", "Hordak DSP") {}

    void runTest() override
    {
        beginTest ("the latency is zero, so the dry and the compressed sound stay in step");
        {
            auto compressor = makeCompressor (plainSettings());
            expectEquals (compressor->getLatencySamples(), 0);
        }

        beginTest ("with the module off, the sound passes unchanged");
        {
            auto settings = plainSettings();
            settings.enabled = false;
            auto compressor = makeCompressor (settings);

            const auto run = steadySine (*compressor, 0.5f, 0.5f);
            expectWithinAbsoluteError (static_cast<float> (run.leftDb), 0.0f, 0.001f, "the left channel");
            expectWithinAbsoluteError (static_cast<float> (run.rightDb), 0.0f, 0.001f, "the right channel");
        }

        beginTest ("a 4:1 compressor above -18 dB takes 6.7 dB from a sine at -9 dB RMS");
        {
            auto compressor = makeCompressor (plainSettings());
            const auto run = steadySine (*compressor, 0.5f, 0.5f);

            // The sine's RMS is -9.0 dB, about 9 dB over the threshold, and the ratio takes three quarters of that rise.
            expect (run.finite, "the output stays finite");
            expectWithinAbsoluteError (static_cast<float> (run.leftDb), -6.73f, 0.3f, "the gain on the left");
            expectWithinAbsoluteError (static_cast<float> (run.rightDb), -6.73f, 0.3f, "the gain on the right");
        }

        beginTest ("the makeup gain is added after the compression, in dB");
        {
            auto settings = plainSettings();
            settings.makeupDb = 6.0f;
            auto compressor = makeCompressor (settings);

            // The compressor takes 6.7 dB, and the makeup gives 6.0 dB back: about -0.7 dB in all.
            const auto run = steadySine (*compressor, 0.5f, 0.5f);
            expectWithinAbsoluteError (static_cast<float> (run.leftDb), -0.71f, 0.3f, "the gain with 6 dB of makeup");
        }

        beginTest ("a ratio of 1:1 takes no gain, whatever the level");
        {
            auto settings = plainSettings();
            settings.ratio = 1.0f;
            auto compressor = makeCompressor (settings);

            const auto run = steadySine (*compressor, 0.5f, 0.5f);
            expectWithinAbsoluteError (static_cast<float> (run.leftDb), 0.0f, 0.05f, "the gain at 1:1");
        }

        beginTest ("a mix of 0 gives back the dry sound, whatever the compression");
        {
            auto settings = plainSettings();
            settings.mix = 0.0f;
            auto compressor = makeCompressor (settings);

            const auto run = steadySine (*compressor, 0.5f, 0.5f);
            expectWithinAbsoluteError (static_cast<float> (run.leftDb), 0.0f, 0.01f, "the gain at a mix of 0");
        }

        beginTest ("the two channels share one level, so a quiet channel takes the same gain as a loud one");
        {
            auto compressor = makeCompressor (plainSettings());

            // The pair's average power is (0.125 + 0.00125) / 2, about -12 dB: 6 dB over the threshold, so 4.5 dB of gain on both.
            const auto run = steadySine (*compressor, 0.5f, 0.05f);
            expectWithinAbsoluteError (static_cast<float> (run.leftDb), static_cast<float> (run.rightDb), 0.1f, "the two channels");
            expectWithinAbsoluteError (static_cast<float> (run.leftDb), -4.5f, 0.3f, "the gain on both");
        }

        beginTest ("a soft knee starts to take gain at the threshold, and a hard knee does not");
        {
            // A sine at -18 dB RMS sits on the threshold. The hard knee takes nothing there, and a 12 dB knee takes 1.1 dB.
            const auto amplitude = static_cast<float> (std::sqrt (2.0) * std::pow (10.0, -18.0 / 20.0));

            auto hard = makeCompressor (plainSettings());
            expectWithinAbsoluteError (static_cast<float> (steadySine (*hard, amplitude, amplitude).leftDb), 0.0f, 0.1f, "the hard knee");

            auto settings = plainSettings();
            settings.kneeDb = 12.0f;
            auto soft = makeCompressor (settings);
            expectWithinAbsoluteError (static_cast<float> (steadySine (*soft, amplitude, amplitude).leftDb), -1.125f, 0.3f,
                                       "the 12 dB knee");
        }

        beginTest ("the peak detector takes more gain from a sine than the RMS detector, as a sine's peak is 3 dB above its RMS");
        {
            auto settings = plainSettings();
            settings.detector = CompressorDetector::peak;
            auto peakCompressor = makeCompressor (settings);
            auto rmsCompressor = makeCompressor (plainSettings());

            const auto peakRun = steadySine (*peakCompressor, 0.5f, 0.5f);
            const auto rmsRun = steadySine (*rmsCompressor, 0.5f, 0.5f);

            expect (peakRun.leftDb < rmsRun.leftDb - 1.0, "the peak detector takes more gain: " + juce::String (peakRun.leftDb) + " dB");
            expect (peakRun.leftDb > -10.0, "but not more than the peaks ask for: " + juce::String (peakRun.leftDb) + " dB");
        }

        beginTest ("the extremes stay finite and within full scale, with the drive on");
        {
            TapeCompressorSettings settings;
            settings.enabled = true;
            settings.detector = CompressorDetector::peak;
            settings.thresholdDb = -40.0f;
            settings.ratio = 10.0f;
            settings.attackMs = 0.5f;
            settings.releaseMs = 20.0f;
            settings.kneeDb = 12.0f;
            settings.makeupDb = 24.0f;
            settings.drive = 1.0f;
            settings.mix = 1.0f;
            auto compressor = makeCompressor (settings);

            // A full-scale square wave, which the makeup would push well above full scale without the drive.
            juce::AudioBuffer<float> buffer (2, testBlock);
            bool finite = true;
            float peak = 0.0f;

            for (int block = 0; block < secondBlocks; ++block)
            {
                for (int n = 0; n < testBlock; ++n)
                {
                    const auto sample = ((n / 24) % 2 == 0) ? 1.0f : -1.0f;
                    buffer.setSample (0, n, sample);
                    buffer.setSample (1, n, -sample);
                }

                compressor->process (buffer);

                for (int channel = 0; channel < 2; ++channel)
                {
                    for (int n = 0; n < testBlock; ++n)
                    {
                        const auto output = buffer.getSample (channel, n);
                        finite = finite && std::isfinite (output);
                        peak = juce::jmax (peak, std::abs (output));
                    }
                }
            }

            expect (finite, "the output stays finite");
            expect (peak <= 1.0f, "the drive keeps the output within full scale, its peak is " + juce::String (peak));
        }

        beginTest ("the gain comes back after a loud passage, so a quiet one is not held down");
        {
            auto compressor = makeCompressor (plainSettings());
            double phase = 0.0;

            // Half a second of a loud sine takes the gain down. Then one and a half seconds of a quiet one (about -37 dB, under the
            // threshold) let the release bring it back up.
            const auto loud = runSine (*compressor, phase, 0.5f, 0.5f, 46, measuredBlocks);
            expect (loud.leftDb < -5.0, "the loud passage is compressed: " + juce::String (loud.leftDb) + " dB");

            const auto quiet = runSine (*compressor, phase, 0.02f, 0.02f, 140, measuredBlocks);
            expectWithinAbsoluteError (static_cast<float> (quiet.leftDb), 0.0f, 0.3f, "the quiet passage, after the release");
        }
    }
};

//==============================================================================
CompressorTests compressorTests;

} // namespace
