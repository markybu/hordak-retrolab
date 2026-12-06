#pragma once

#include "GainStage.h"
#include "NoiseEngine.h"
#include "Saturation.h"

namespace hordak::dsp
{

//==============================================================================
// Plain values for one block. processBlock fills this from the parameters
// (see params::ParameterCache), so the DSP never touches the parameter tree.
struct SignalSettings
{
    float inputGainDb = 0.0f;
    float outputGainDb = 0.0f;
    NoiseSettings noise;
    SaturationSettings saturation;
};

//==============================================================================
// The signal chain, in the order of the master specification as far as it is built:
// input gain, then the noise (routing Pre), then saturation, then output gain, then the
// noise again (routing Post). Only one of the two noise positions is active at a time.
// The other modules join in the order of the master specification.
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
    NoiseEngine noise;
    Saturation saturation;
    bool noiseAfterOutput = false;
};

} // namespace hordak::dsp
