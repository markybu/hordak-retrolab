#include "ParameterCache.h"
#include "ParameterIDs.h"

namespace hordak::params
{

void ParameterCache::bind (juce::AudioProcessorValueTreeState& apvts)
{
    inputGain = apvts.getRawParameterValue (id::inputGain);
    outputGain = apvts.getRawParameterValue (id::outputGain);

    jassert (inputGain != nullptr && outputGain != nullptr);
}

void ParameterCache::read (dsp::SignalSettings& settings) const noexcept
{
    if (inputGain == nullptr || outputGain == nullptr)
        return;

    settings.inputGainDb = inputGain->load (std::memory_order_relaxed);
    settings.outputGainDb = outputGain->load (std::memory_order_relaxed);
}

} // namespace hordak::params
