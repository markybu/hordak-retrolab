#pragma once

#include <JuceHeader.h>
#include "../DSP/SignalChain.h"

namespace hordak::params
{

//==============================================================================
// Raw pointers to the parameter values. processBlock reads them without locks or
// lookups. bind() runs once, in the processor constructor.
class ParameterCache
{
public:
    void bind (juce::AudioProcessorValueTreeState& apvts);

    // Real-time safe. Leaves the settings alone until bind() has run.
    void read (dsp::SignalSettings& settings) const noexcept;

private:
    bool bound = false;

    // Input and output stages (phase 2a).
    std::atomic<float>* inputGain = nullptr;
    std::atomic<float>* outputGain = nullptr;

    // Noise generator (phase 2b).
    std::atomic<float>* noiseOn = nullptr;
    std::atomic<float>* noiseType = nullptr;
    std::atomic<float>* noiseRouting = nullptr;
    std::atomic<float>* noiseAmount = nullptr;
    std::atomic<float>* noiseTone = nullptr;
    std::atomic<float>* noiseHighCut = nullptr;
    std::atomic<float>* noiseLowCut = nullptr;
    std::atomic<float>* noiseStereo = nullptr;
    std::atomic<float>* noiseFollow = nullptr;
    std::atomic<float>* noiseDucking = nullptr;
    std::atomic<float>* noiseTexture = nullptr;
    std::atomic<float>* noiseRandom = nullptr;

    // Saturation (phase 2c).
    std::atomic<float>* satOn = nullptr;
    std::atomic<float>* satType = nullptr;
    std::atomic<float>* satBoost = nullptr;
    std::atomic<float>* satDrive = nullptr;
    std::atomic<float>* satAmount = nullptr;
    std::atomic<float>* satTone = nullptr;
    std::atomic<float>* satBias = nullptr;
    std::atomic<float>* satHarmonics = nullptr;
    std::atomic<float>* satMix = nullptr;
    std::atomic<float>* satOutput = nullptr;

    // Digital degradation (phase 2d).
    std::atomic<float>* digitalOn = nullptr;
    std::atomic<float>* digitalInterp = nullptr;
    std::atomic<float>* digitalAmount = nullptr;
    std::atomic<float>* digitalBits = nullptr;
    std::atomic<float>* digitalRate = nullptr;
    std::atomic<float>* digitalCrush = nullptr;
    std::atomic<float>* digitalJitter = nullptr;
    std::atomic<float>* digitalNoise = nullptr;
    std::atomic<float>* digitalTone = nullptr;
    std::atomic<float>* digitalArtifacts = nullptr;
    std::atomic<float>* digitalMix = nullptr;

    // Codec (phase 2d).
    std::atomic<float>* codecOn = nullptr;
    std::atomic<float>* codecAmount = nullptr;
    std::atomic<float>* codecBandwidth = nullptr;
    std::atomic<float>* codecSmear = nullptr;
    std::atomic<float>* codecMix = nullptr;
};

} // namespace hordak::params
