#pragma once

#include "GainStage.h"

namespace hordak::dsp
{

//==============================================================================
// Plain values for one block. processBlock fills this from the parameters
// (see params::ParameterCache), so the DSP never touches the parameter tree.
struct SignalSettings
{
    float inputGainDb = 0.0f;
    float outputGainDb = 0.0f;
};

//==============================================================================
// The signal chain. Phase 2 adds the modules in the order given by the master
// specification (INPUT -> NOISE -> DISTORT -> DIGITAL -> OUTPUT). This increment
// has the input and output stages only.
class SignalChain
{
public:
    // Allocates. Not real-time safe. Call from prepareToPlay.
    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    // Real-time safe. Called once per block.
    void setSettings (const SignalSettings& newSettings) noexcept;

    // Real-time safe. Processes the buffer in place.
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    // Total latency of the chain, in samples.
    int getLatencySamples() const noexcept;

private:
    GainStage inputStage;
    GainStage outputStage;
};

} // namespace hordak::dsp
