#pragma once

#include "GainStage.h"
#include "VinylSettings.h"
#include "ModulationEngine.h"
#include "VinylEngine.h"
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
#include "TapeDelay.h"
#include "TapeCompressor.h"
#include "TapeFilter.h"
#include "StageLevels.h"
#include "AnalogDrift.h"
#include "MasterSection.h"
#include "OutputProtection.h"

#include <vector>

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
    TapeDelaySettings delay;            // the tape and vintage echo, after the magnetic loss and before the space
    SpaceSettings space;
    TapeFilterSettings tapeFilter;
    TapeCompressorSettings compressor;  // the tape compressor, after the tape filter and before the master section (phase 4e)
    MasterSettings master;              // global drive, tone and cuts (phase 4c)
    bool outputProtection = true;       // the limiter at the output, on by default (phase 4c)
    float globalStereoWidth = 1.0f;     // a factor, 0 to 2
    float analogDrift = 0.0f;           // a fraction, 0 to 1
    float magnitude = 1.0f;             // a fraction, 0 to 1: scales the intensities of the modules (phase 4c)
    float dryWet = 1.0f;                // a fraction, 0 to 1: the wet share; at 1 the output is the processed signal only (phase 4c)
    bool bypass = false;                // plays the input, delayed by the whole latency, in place of the chain (phase 4c)
    VinylSettings vinyl;                // the vinyl section, after the input gain and before the preamp (phase 5)
    float envelopeFollowAmount = 0.0f;  // a fraction, 0 to 1: how far the input level ducks the wet signal and the noise
    double hostTempoBpm = 0.0;          // the host tempo, or 0 when the host gives none
};

//==============================================================================
// The signal chain, in the order of the master specification as far as it is built: input gain, the vinyl section (phase 5),
// tape preamp, noise (routing Pre), tape mechanics, wow and flutter, stereo, tape wear, tape stop, saturation, digital
// degradation, codec, magnetic loss, delay, space, tape filter, the tape compressor, the master section (drive, tone, low cut,
// high cut), output gain, then the noise again (routing Post). Only one of the two noise positions is active at a time.
// Analog drift and the global stereo width come next. Then Dry/Wet mixes in the dry signal, Output Protection limits the result, and
// Bypass replaces it all.
//
// The dry signal is taken after the input gain and before the vinyl section, so the vinyl section affects the wet path
// only. Its gains therefore change the wet level, and at Dry/Wet below one the balance of the mix moves with them. The
// dry signal is delayed by everything before the mix, the vinyl section included, so the two stay sample-aligned.
//
// Envelope follow (phase 5) measures the input level after the input gain, with a block follower that has a 5 ms attack
// and a 200 ms release. The duck gain, 1 - depth * envelope, multiplies the wet share and the noise. It is ramped
// linearly across each block, so it moves without steps. The noise is added to a copy of the block, which isolates it,
// and the noise is then added back scaled by the duck gain. With depth zero and the gain at one, the chunk takes the
// untouched path, so the output is then exactly the output of the chain without the follower.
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

    // Real-time safe, and may be read from any thread. The mean square of a metered stage's output, for its VU meter (see StageLevels).
    float getStageMeanSquare (MeteredStage stage) const noexcept;

    // The rates of the modulation in use, in Hz. The interface pulses its rings at them. Read on the audio thread only,
    // after setSettings, and copied out for the interface.
    struct ModulationRates
    {
        double wowHz = 0.0;
        double flutterHz = 0.0;
        double driftHz = 0.0;
        double warpHz = 0.0;
    };

    ModulationRates getModulationRates() const noexcept;

private:
    // The latency of everything before the Dry/Wet mix. The dry signal is delayed by this much.
    int getPreMixLatencySamples() const noexcept;

    void processChunk (juce::AudioBuffer<float>& buffer) noexcept;
    void mixDryWet (juce::AudioBuffer<float>& buffer, int channels, int numSamples) noexcept;
    void crossfadeBypass (juce::AudioBuffer<float>& buffer, int channels, int numSamples) noexcept;
    void applyNoise (NoiseEngine& engine, juce::AudioBuffer<float>& buffer, int channels, int count) noexcept;
    void rampDuck (float target, int count) noexcept;

    GainStage inputStage;
    GainStage outputStage;
    VinylEngine vinyl;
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
    TapeDelay tapeDelay;
    SpaceReverb spaceReverb;
    TapeFilter tapeFilter;
    TapeCompressor compressor;
    MasterSection master;
    StereoImage globalStereo;
    AnalogDrift analogDrift;
    OutputProtection protection;
    bool noiseAfterOutput = false;

    // The output level of each metered stage, for the VU meters. Written on the audio thread, once per block.
    StageLevels stageLevels;

    // Envelope follow: the input level ducks the wet share and the noise. The duck gain is 1 - depth * envelope.
    EnvelopeFollower inputFollower;
    float envelopeDepth = 0.0f;             // 0 to 1, from the settings
    std::vector<float> duckGains;           // one gain per sample of the chunk, ramped from the last value
    float duckValue = 1.0f;                 // the gain at the end of the last chunk
    bool modulating = false;                // true while the duck gains are applied; false keeps the untouched path
    juce::AudioBuffer<float> noiseCopy;     // the block, with the noise added, to isolate the noise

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
