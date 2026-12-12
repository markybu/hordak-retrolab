#pragma once

#include "DspCommon.h"
#include "ModulationEngine.h"

namespace hordak::dsp
{

//==============================================================================
// Analog drift: a slow change in the level and in the tone of the whole signal. Both channels get the same change,
// so the stereo image is not moved. An amount of 0 passes the signal untouched. The control is the amount itself,
// so there is no ON switch. The drift reports no latency.
class AnalogDrift
{
public:
    // The rate of the level change, in Hz. The interface pulses the Drift ring at it. The tone changes at 0.15 Hz.
    static constexpr double levelWanderRateHz = 0.2;

    void prepare (double sampleRate) noexcept;
    void reset() noexcept;
    void setAmount (float newAmount) noexcept;   // a fraction, 0 to 1
    void process (juce::AudioBuffer<float>& buffer) noexcept;

private:
    juce::SmoothedValue<float> amount { 0.0f };
    SmoothRandom levelWander;                    // the slow change in level
    SmoothRandom toneWander;                     // the slow change in tone
    OnePoleLowpass darkTone[2];                  // the darker tone the drift moves towards, one per channel
};

} // namespace hordak::dsp
