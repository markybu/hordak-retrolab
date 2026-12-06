#include "ParameterCache.h"
#include "ParameterIDs.h"

#include "../DSP/NoiseEngine.h"
#include "../DSP/Saturation.h"

namespace hordak::params
{

namespace
{
    std::atomic<float>* findRaw (juce::AudioProcessorValueTreeState& apvts, const char* identifier)
    {
        auto* raw = apvts.getRawParameterValue (identifier);
        jassert (raw != nullptr);
        return raw;
    }

    // A choice stores its index as a float. Rounding and clamping keep a stray value
    // from indexing outside its list.
    int readChoice (const std::atomic<float>* raw, int numChoices) noexcept
    {
        return juce::jlimit (0, numChoices - 1, juce::roundToInt (raw->load (std::memory_order_relaxed)));
    }

    // A percentage (0 to 100) as a fraction (0 to 1).
    float readPercent (const std::atomic<float>* raw) noexcept
    {
        return juce::jlimit (0.0f, 1.0f, 0.01f * raw->load (std::memory_order_relaxed));
    }

    // A bipolar percentage (-100 to 100) as a fraction (-1 to 1).
    float readBipolar (const std::atomic<float>* raw) noexcept
    {
        return juce::jlimit (-1.0f, 1.0f, 0.01f * raw->load (std::memory_order_relaxed));
    }

    bool readToggle (const std::atomic<float>* raw) noexcept
    {
        return raw->load (std::memory_order_relaxed) > 0.5f;
    }
}

void ParameterCache::bind (juce::AudioProcessorValueTreeState& apvts)
{
    inputGain = findRaw (apvts, id::inputGain);
    outputGain = findRaw (apvts, id::outputGain);

    noiseOn = findRaw (apvts, id::noiseOn);
    noiseType = findRaw (apvts, id::noiseType);
    noiseRouting = findRaw (apvts, id::noiseRouting);
    noiseAmount = findRaw (apvts, id::noiseAmount);
    noiseTone = findRaw (apvts, id::noiseTone);
    noiseHighCut = findRaw (apvts, id::noiseHighCut);
    noiseLowCut = findRaw (apvts, id::noiseLowCut);
    noiseStereo = findRaw (apvts, id::noiseStereo);
    noiseFollow = findRaw (apvts, id::noiseFollow);
    noiseDucking = findRaw (apvts, id::noiseDucking);
    noiseTexture = findRaw (apvts, id::noiseTexture);
    noiseRandom = findRaw (apvts, id::noiseRandom);

    satOn = findRaw (apvts, id::satOn);
    satType = findRaw (apvts, id::satType);
    satBoost = findRaw (apvts, id::satBoost);
    satDrive = findRaw (apvts, id::satDrive);
    satAmount = findRaw (apvts, id::satAmount);
    satTone = findRaw (apvts, id::satTone);
    satBias = findRaw (apvts, id::satBias);
    satHarmonics = findRaw (apvts, id::satHarmonics);
    satMix = findRaw (apvts, id::satMix);
    satOutput = findRaw (apvts, id::satOutput);

    bound = true;
}

void ParameterCache::read (dsp::SignalSettings& settings) const noexcept
{
    if (! bound)
        return;

    settings.inputGainDb = inputGain->load (std::memory_order_relaxed);
    settings.outputGainDb = outputGain->load (std::memory_order_relaxed);

    auto& noise = settings.noise;
    noise.enabled = readToggle (noiseOn);
    noise.type = static_cast<dsp::NoiseType> (readChoice (noiseType, static_cast<int> (dsp::NoiseType::count)));
    noise.afterOutputGain = readChoice (noiseRouting, 2) == 1;   // 0 = Pre, 1 = Post
    noise.amount = readPercent (noiseAmount);
    noise.tone = readPercent (noiseTone);
    noise.highCutHz = noiseHighCut->load (std::memory_order_relaxed);
    noise.lowCutHz = noiseLowCut->load (std::memory_order_relaxed);
    noise.stereo = readPercent (noiseStereo);
    noise.follow = readPercent (noiseFollow);
    noise.ducking = readPercent (noiseDucking);
    noise.texture = readPercent (noiseTexture);
    noise.randomness = readPercent (noiseRandom);

    auto& sat = settings.saturation;
    sat.enabled = readToggle (satOn);
    sat.type = static_cast<dsp::SaturationType> (readChoice (satType, static_cast<int> (dsp::SaturationType::count)));
    sat.boost = readToggle (satBoost);
    sat.driveDb = satDrive->load (std::memory_order_relaxed);
    sat.amount = readPercent (satAmount);
    sat.tone = readPercent (satTone);
    sat.bias = readBipolar (satBias);
    sat.harmonics = readPercent (satHarmonics);
    sat.mix = readPercent (satMix);
    sat.outputDb = satOutput->load (std::memory_order_relaxed);
}

} // namespace hordak::params
