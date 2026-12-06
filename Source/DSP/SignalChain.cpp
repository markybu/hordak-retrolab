#include "SignalChain.h"

namespace hordak::dsp
{

void SignalChain::prepare (double sampleRate, int maxBlockSize, int numChannels)
{
    inputStage.prepare (sampleRate);
    outputStage.prepare (sampleRate);
    noise.prepare (sampleRate, maxBlockSize, numChannels);
}

void SignalChain::reset()
{
    inputStage.reset();
    outputStage.reset();
    noise.reset();
}

void SignalChain::setSettings (const SignalSettings& newSettings) noexcept
{
    inputStage.setGainDb (newSettings.inputGainDb);
    outputStage.setGainDb (newSettings.outputGainDb);
    noise.setSettings (newSettings.noise);
    noiseAfterOutput = newSettings.noise.afterOutputGain;
}

void SignalChain::process (juce::AudioBuffer<float>& buffer) noexcept
{
    inputStage.process (buffer);

    // Pre: the noise enters before the output gain, so the output gain scales it.
    if (! noiseAfterOutput)
        noise.process (buffer);

    outputStage.process (buffer);

    // Post: the noise is added after the output gain and is not scaled by it.
    if (noiseAfterOutput)
        noise.process (buffer);
}

int SignalChain::getLatencySamples() const noexcept
{
    return noise.getLatencySamples();
}

} // namespace hordak::dsp
