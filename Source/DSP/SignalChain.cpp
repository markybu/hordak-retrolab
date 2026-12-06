#include "SignalChain.h"

namespace hordak::dsp
{

void SignalChain::prepare (double sampleRate, int, int)
{
    inputStage.prepare (sampleRate);
    outputStage.prepare (sampleRate);
}

void SignalChain::reset()
{
    inputStage.reset();
    outputStage.reset();
}

void SignalChain::setSettings (const SignalSettings& newSettings) noexcept
{
    inputStage.setGainDb (newSettings.inputGainDb);
    outputStage.setGainDb (newSettings.outputGainDb);
}

void SignalChain::process (juce::AudioBuffer<float>& buffer) noexcept
{
    inputStage.process (buffer);
    outputStage.process (buffer);
}

int SignalChain::getLatencySamples() const noexcept
{
    return 0;
}

} // namespace hordak::dsp
