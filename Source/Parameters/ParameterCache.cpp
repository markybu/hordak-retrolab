#include "ParameterCache.h"
#include "ParameterIDs.h"

#include "../DSP/NoiseEngine.h"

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
}

} // namespace hordak::params
