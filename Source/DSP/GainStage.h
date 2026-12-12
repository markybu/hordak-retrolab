#pragma once

#include <JuceHeader.h>

namespace hordak::dsp
{

//==============================================================================
// Linear gain with a 20 ms ramp, used for the input and output stages. Ramping
// avoids zipper noise when the gain is automated. Real-time safe after prepare().
class GainStage
{
public:
    void prepare (double newSampleRate) noexcept
    {
        gain.reset (newSampleRate, 0.02);
        gain.setCurrentAndTargetValue (targetLinear);
    }

    void setGainDb (float db) noexcept
    {
        const auto newTarget = juce::Decibels::decibelsToGain (db, -100.0f);

        // Retarget only on a change. Setting the same target every block would restart the ramp.
        if (juce::exactlyEqual (newTarget, targetLinear))
            return;

        targetLinear = newTarget;
        gain.setTargetValue (targetLinear);
    }

    void reset() noexcept
    {
        gain.setCurrentAndTargetValue (targetLinear);
    }

    // True while the gain is still ramping. Read by the vinyl section to keep running until the ramp ends.
    bool isSmoothing() const noexcept
    {
        return gain.isSmoothing();
    }

    void process (juce::AudioBuffer<float>& buffer) noexcept
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        if (! gain.isSmoothing())
        {
            const auto g = gain.getCurrentValue();

            if (! juce::exactlyEqual (g, 1.0f))
                buffer.applyGain (g);

            return;
        }

        for (int n = 0; n < numSamples; ++n)
        {
            const auto g = gain.getNextValue();

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.getWritePointer (ch)[n] *= g;
        }
    }

private:
    juce::SmoothedValue<float> gain { 1.0f };
    float targetLinear = 1.0f;
};

} // namespace hordak::dsp
