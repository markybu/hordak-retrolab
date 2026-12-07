#pragma once

#include "GainStage.h"
#include "NoiseEngine.h"
#include "TapePreamp.h"
#include "TapeMechanics.h"
#include "TapeWear.h"
#include "Saturation.h"
#include "DigitalDegradation.h"
#include "Codec.h"

namespace hordak::dsp
{

//==============================================================================
// Plain values for one block. processBlock fills this from the parameters
// (see params::ParameterCache), so the DSP never touches the parameter tree.
struct SignalSettings
{
    float inputGainDb = 0.0f;
    float outputGainDb = 0.0f;
    PreampSettings preamp;
    NoiseSettings noise;
    MechanicsSettings mechanics;
    WearSettings wear;
    SaturationSettings saturation;
    DigitalSettings digital;
    CodecSettings codec;
};

//==============================================================================
// The signal chain, in the order of the master specification as far as it is built:
// input gain, tape preamp, noise (routing Pre), tape mechanics, tape wear, saturation, digital degradation and codec,
// output gain, then the noise again (routing Post). Only one of the two noise positions is active at a time.
// Wow and flutter join between the mechanics and the wear in phase 3b. The other modules join in the order of the
// master specification.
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
    TapePreamp preamp;
    NoiseEngine noise;
    TapeMechanics mechanics;
    TapeWear wear;
    Saturation saturation;
    DigitalDegradation digital;
    Codec codec;
    bool noiseAfterOutput = false;
};

} // namespace hordak::dsp
