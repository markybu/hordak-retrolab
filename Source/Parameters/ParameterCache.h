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
};

} // namespace hordak::params
