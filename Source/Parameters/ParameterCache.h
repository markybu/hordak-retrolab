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

    // Real-time safe.
    void read (dsp::SignalSettings& settings) const noexcept;

private:
    std::atomic<float>* inputGain = nullptr;
    std::atomic<float>* outputGain = nullptr;
};

} // namespace hordak::params
