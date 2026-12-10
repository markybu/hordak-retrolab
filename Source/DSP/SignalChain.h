#pragma once

#include "GainStage.h"
#include "NoiseEngine.h"
#include "TapePreamp.h"
#include "TapeMechanics.h"
#include "WowFlutter.h"
#include "StereoWidth.h"
#include "TapeWear.h"
#include "TapeStop.h"
#include "Saturation.h"
#include "DigitalDegradation.h"
#include "Codec.h"
#include "MagneticLoss.h"
#include "SpaceReverb.h"
#include "TapeFilter.h"
#include "AnalogDrift.h"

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
    WowFlutterSettings wowFlutter;
    StereoSettings stereo;
    WearSettings wear;
    TapeStopSettings tapeStop;
    SaturationSettings saturation;
    DigitalSettings digital;
    CodecSettings codec;
    MagneticLossSettings magneticLoss;
    SpaceSettings space;
    TapeFilterSettings tapeFilter;
    float globalStereoWidth = 1.0f;     // a factor, 0 to 2
    float analogDrift = 0.0f;           // a fraction, 0 to 1
    double hostTempoBpm = 0.0;          // the host tempo, or 0 when the host gives none
};

//==============================================================================
// The signal chain, in the order of the master specification as far as it is built: input gain, tape preamp,
// noise (routing Pre), tape mechanics, wow and flutter, stereo, tape wear, tape stop, saturation, digital degradation,
// codec, magnetic loss, space and tape filter, output gain, then the noise again (routing Post). Only one of the two
// noise positions is active at a time. Analog drift and the global stereo width come last.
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
    WowFlutter wowFlutter;
    StereoWidth stereo;
    TapeWear wear;
    TapeStop tapeStop;
    Saturation saturation;
    DigitalDegradation digital;
    Codec codec;
    MagneticLoss magneticLoss;
    SpaceReverb spaceReverb;
    TapeFilter tapeFilter;
    StereoImage globalStereo;
    AnalogDrift analogDrift;
    bool noiseAfterOutput = false;
};

} // namespace hordak::dsp
