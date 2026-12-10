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
#include "MasterSection.h"
#include "OutputProtection.h"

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
    MasterSettings master;              // global drive, tone and cuts (phase 4c)
    bool outputProtection = true;       // the limiter at the output, on by default (phase 4c)
    float globalStereoWidth = 1.0f;     // a factor, 0 to 2
    float analogDrift = 0.0f;           // a fraction, 0 to 1
    float magnitude = 1.0f;             // a fraction, 0 to 1: scales the intensities of the modules (phase 4c)
    float dryWet = 1.0f;                // a fraction, 0 to 1: the wet share; at 1 the output is the processed signal only (phase 4c)
    bool bypass = false;                // plays the input, delayed by the whole latency, in place of the chain (phase 4c)
    double hostTempoBpm = 0.0;          // the host tempo, or 0 when the host gives none
};

//==============================================================================
// The signal chain, in the order of the master specification as far as it is built: input gain, tape preamp,
// noise (routing Pre), tape mechanics, wow and flutter, stereo, tape wear, tape stop, saturation, digital degradation,
// codec, magnetic loss, space, tape filter, the master section (drive, tone, low cut, high cut), output gain, then the
// noise again (routing Post). Only one of the two noise positions is active at a time. Analog drift and the global stereo
// width come next. Then Dry/Wet mixes in the dry signal, Output Protection limits the result, and Bypass replaces it all.
//
// Magnitude is applied to a copy of the settings in setSettings, so the stored parameters are not changed.
class SignalChain
{
public:
    // Allocates. Not real-time safe. Call from prepareToPlay.
    void prepare (double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    // Real-time safe. Called once per block.
    void setSettings (const SignalSettings& newSettings) noexcept;

    // Real-time safe. Processes the buffer in place. Buffers longer than maxBlockSize are split.
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    // Total latency of the chain, in samples. It is the same whatever the switches are.
    int getLatencySamples() const noexcept;

private:
    // The latency of everything before the Dry/Wet mix. The dry signal is delayed by this much.
    int getPreMixLatencySamples() const noexcept;

    void processChunk (juce::AudioBuffer<float>& buffer) noexcept;
    void mixDryWet (juce::AudioBuffer<float>& buffer, int channels, int numSamples) noexcept;
    void crossfadeBypass (juce::AudioBuffer<float>& buffer, int channels, int numSamples) noexcept;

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
    MasterSection master;
    StereoImage globalStereo;
    AnalogDrift analogDrift;
    OutputProtection protection;
    bool noiseAfterOutput = false;

    // Dry/Wet: the input after the input gain, delayed by the pre-mix latency, with the output gain matched.
    int maxBlockSize = 512;
    juce::AudioBuffer<float> dryCopy;
    SampleDelay dryDelay;
    GainStage dryGain;
    juce::SmoothedValue<float> wetShare { 1.0f };   // 1 is the processed signal only

    // Bypass: the raw input, delayed by the whole latency, and the crossfade towards it.
    juce::AudioBuffer<float> bypassCopy;
    SampleDelay bypassDelay;
    juce::SmoothedValue<float> bypassAmount { 0.0f };   // 1 is fully bypassed
};

} // namespace hordak::dsp
