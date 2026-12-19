// Unit tests for the meters of the MODULES page: a stage's level is the mean square of its output and settles at a steady level,
// each stage has its own slot, a level reads in VU with 0 VU at -18 dBFS, the needle has the ballistics of a VU meter, and the
// valve lamp warms up and cools down rather than switching. The stereo correlation of the output reads +1 for two equal channels,
// -1 for two that cancel, about 0 for unrelated noise, and 0 in silence.

#include <JuceHeader.h>

#include <limits>

#include "DSP/StageLevels.h"
#include "DSP/StereoCorrelation.h"
#include "UI/ValveLamp.h"
#include "UI/VuMeter.h"

namespace
{

using hordak::dsp::MeteredStage;
using hordak::dsp::StageLevels;
using hordak::dsp::StereoCorrelation;
using hordak::ui::ValveLamp;
using hordak::ui::VuMeter;

// A stereo block of one level.
juce::AudioBuffer<float> constantBlock (float level, int samples)
{
    juce::AudioBuffer<float> buffer (2, samples);

    for (int channel = 0; channel < 2; ++channel)
        juce::FloatVectorOperations::fill (buffer.getWritePointer (channel), level, samples);

    return buffer;
}

//==============================================================================
class MeterTests final : public juce::UnitTest
{
public:
    MeterTests() : juce::UnitTest ("Stage levels, VU meter, valve lamp and stereo correlation", "Hordak UI") {}

    void runTest() override
    {
        beginTest ("a stage's level is the mean square of its output, and it settles on a steady level");
        {
            StageLevels levels;
            levels.prepare (48000.0);

            const auto block = constantBlock (0.5f, 512);

            for (int i = 0; i < 100; ++i)
                levels.record (MeteredStage::delay, block, 2, 512);

            // A level of 0.5 has a mean square of 0.25.
            expectWithinAbsoluteError (levels.getMeanSquare (MeteredStage::delay), 0.25f, 0.001f, "0.5 squared");
        }

        beginTest ("one block moves a stage's level about a third of the way to the block");
        {
            StageLevels levels;
            levels.prepare (48000.0);

            // The average covers about 30 ms, which is 1440 samples, so one 512-sample block takes about 30 % of the step to 0.25.
            levels.record (MeteredStage::delay, constantBlock (0.5f, 512), 2, 512);
            const auto moved = levels.getMeanSquare (MeteredStage::delay);
            expect (moved > 0.05f && moved < 0.1f, "one block moves the level to " + juce::String (moved));
        }

        beginTest ("each stage has its own level, silence brings a level down, and reset clears them");
        {
            StageLevels levels;
            levels.prepare (48000.0);

            for (int i = 0; i < 100; ++i)
            {
                levels.record (MeteredStage::delay, constantBlock (0.5f, 512), 2, 512);
                levels.record (MeteredStage::space, constantBlock (0.1f, 512), 2, 512);
            }

            expectWithinAbsoluteError (levels.getMeanSquare (MeteredStage::delay), 0.25f, 0.001f, "the delay at 0.5");
            expectWithinAbsoluteError (levels.getMeanSquare (MeteredStage::space), 0.01f, 0.001f, "the space at 0.1, in its own slot");

            for (int i = 0; i < 100; ++i)
                levels.record (MeteredStage::delay, constantBlock (0.0f, 512), 2, 512);

            expectWithinAbsoluteError (levels.getMeanSquare (MeteredStage::delay), 0.0f, 0.001f, "silence brings the delay down");
            expectWithinAbsoluteError (levels.getMeanSquare (MeteredStage::space), 0.01f, 0.001f, "the space is not touched");

            levels.reset();
            expectWithinAbsoluteError (levels.getMeanSquare (MeteredStage::delay), 0.0f, 0.001f, "reset clears the delay");
            expectWithinAbsoluteError (levels.getMeanSquare (MeteredStage::space), 0.0f, 0.001f, "reset clears the space");
        }

        beginTest ("a level reads in VU, with 0 VU at -18 dBFS, and silence or no number reads the bottom of the scale");
        {
            expectWithinAbsoluteError (VuMeter::vuFromMeanSquare (0.0158489f), 0.0f, 0.01f, "-18 dBFS is 0 VU");
            expectWithinAbsoluteError (VuMeter::vuFromMeanSquare (0.0f), VuMeter::minimumVu, 0.001f, "silence is the bottom");
            expectWithinAbsoluteError (VuMeter::vuFromMeanSquare (std::numeric_limits<float>::quiet_NaN()), VuMeter::minimumVu, 0.001f,
                                       "not a number reads as silence");
            expectWithinAbsoluteError (VuMeter::vuFromMeanSquare (1.0f), VuMeter::maximumVu, 0.001f, "0 dBFS is clamped to +6 VU");
        }

        beginTest ("the needle goes most of the way in about 300 ms, and falls back to the bottom when the level stops");
        {
            // Nine steps of a thirtieth of a second is 0.3 s: about 99 % of a step, as the ballistics of a VU meter are.
            float needle = VuMeter::minimumVu;

            for (int i = 0; i < 9; ++i)
                needle = VuMeter::stepTowards (needle, 0.0f, 1.0 / 30.0);

            expect (needle > -0.25f, "after 0.3 s the needle is within 0.25 VU of 0, at " + juce::String (needle));

            VuMeter meter;

            for (int i = 0; i < 15; ++i)
                meter.update (0.0f, true, 1.0 / 30.0);

            expectWithinAbsoluteError (meter.getNeedleVu(), 0.0f, 0.05f, "at 0 VU after half a second");

            // The level stops, and the module is off: the needle falls back to the bottom of the scale.
            for (int i = 0; i < 15; ++i)
                meter.update (VuMeter::minimumVu, false, 1.0 / 30.0);

            expectWithinAbsoluteError (meter.getNeedleVu(), VuMeter::minimumVu, 0.05f, "off, the needle falls back to -20 VU");
        }

        beginTest ("the valve warms up to a bright glow in about half a second, and cools to dark in about half a second");
        {
            float glow = 0.0f;

            for (int i = 0; i < 15; ++i)
                glow = ValveLamp::stepGlow (glow, true, 1.0 / 30.0);

            expect (glow > 0.9f, "lit for half a second, the glow is " + juce::String (glow));

            for (int i = 0; i < 15; ++i)
                glow = ValveLamp::stepGlow (glow, false, 1.0 / 30.0);

            expect (glow < 0.1f, "dark after half a second, the glow is " + juce::String (glow));
        }

        beginTest ("the stereo correlation reads +1 for two equal channels, and -1 for one that is the inverse of the other");
        {
            StereoCorrelation same;
            same.prepare (48000.0);
            StereoCorrelation inverse;
            inverse.prepare (48000.0);

            juce::Random random (7);   // a fixed seed, so the test runs the same way every time
            juce::AudioBuffer<float> equal (2, 512);
            juce::AudioBuffer<float> opposite (2, 512);

            for (int block = 0; block < 100; ++block)   // about one second of noise
            {
                for (int i = 0; i < 512; ++i)
                {
                    const auto sample = random.nextFloat() * 2.0f - 1.0f;
                    equal.setSample (0, i, sample);
                    equal.setSample (1, i, sample);
                    opposite.setSample (0, i, sample);
                    opposite.setSample (1, i, -sample);
                }

                same.process (equal, 512);
                inverse.process (opposite, 512);
            }

            expectWithinAbsoluteError (same.getCorrelation(), 1.0f, 0.001f, "two equal channels");
            expectWithinAbsoluteError (inverse.getCorrelation(), -1.0f, 0.001f, "two inverse channels");
        }

        beginTest ("unrelated noise in the two channels reads about 0");
        {
            StereoCorrelation unrelated;
            unrelated.prepare (48000.0);

            juce::Random leftRandom (11);
            juce::Random rightRandom (23);
            juce::AudioBuffer<float> buffer (2, 512);

            for (int block = 0; block < 200; ++block)   // about two seconds
            {
                for (int i = 0; i < 512; ++i)
                {
                    buffer.setSample (0, i, leftRandom.nextFloat() * 2.0f - 1.0f);
                    buffer.setSample (1, i, rightRandom.nextFloat() * 2.0f - 1.0f);
                }

                unrelated.process (buffer, 512);
            }

            expect (std::abs (unrelated.getCorrelation()) < 0.1f, "unrelated noise reads " + juce::String (unrelated.getCorrelation()));
        }

        beginTest ("silence reads 0 in the first silent block, and one channel alone reads +1 while it plays");
        {
            StereoCorrelation meter;
            meter.prepare (48000.0);

            juce::Random random (5);
            juce::AudioBuffer<float> buffer (2, 512);

            for (int block = 0; block < 10; ++block)
            {
                for (int i = 0; i < 512; ++i)
                {
                    const auto sample = random.nextFloat() * 2.0f - 1.0f;
                    buffer.setSample (0, i, sample);
                    buffer.setSample (1, i, sample);
                }

                meter.process (buffer, 512);
            }

            expectWithinAbsoluteError (meter.getCorrelation(), 1.0f, 0.001f, "equal channels before the silence");

            buffer.clear();
            meter.process (buffer, 512);
            expectWithinAbsoluteError (meter.getCorrelation(), 0.0f, 0.001f, "silence reads 0 at once");

            // One channel alone: the two channels are taken to be the same, so the reading is +1 while the signal plays.
            juce::AudioBuffer<float> mono (1, 512);

            for (int i = 0; i < 512; ++i)
                mono.setSample (0, i, random.nextFloat() * 2.0f - 1.0f);

            meter.process (mono, 512);
            expectWithinAbsoluteError (meter.getCorrelation(), 1.0f, 0.001f, "one channel reads +1");
        }
    }
};

//==============================================================================
MeterTests meterTests;

} // namespace
