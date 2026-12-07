#include "SignalChain.h"

namespace hordak::dsp
{

void SignalChain::prepare (double sampleRate, int maxBlockSize, int numChannels)
{
    inputStage.prepare (sampleRate);
    outputStage.prepare (sampleRate);
    noise.prepare (sampleRate, maxBlockSize, numChannels);
    saturation.prepare (sampleRate, maxBlockSize, numChannels);
    digital.prepare (sampleRate, maxBlockSize, numChannels);
    codec.prepare (sampleRate, maxBlockSize, numChannels);
}

void SignalChain::reset()
{
    inputStage.reset();
    outputStage.reset();
    noise.reset();
    saturation.reset();
    digital.reset();
    codec.reset();
}

void SignalChain::setSettings (const SignalSettings& newSettings) noexcept
{
    inputStage.setGainDb (newSettings.inputGainDb);
    outputStage.setGainDb (newSettings.outputGainDb);
    noise.setSettings (newSettings.noise);
    saturation.setSettings (newSettings.saturation);
    digital.setSettings (newSettings.digital);
    codec.setSettings (newSettings.codec);
    noiseAfterOutput = newSettings.noise.afterOutputGain;
}

void SignalChain::process (juce::AudioBuffer<float>& buffer) noexcept
{
    inputStage.process (buffer);

    // Pre: the noise enters before the saturation and the output gain, so both act on it.
    if (! noiseAfterOutput)
        noise.process (buffer);

    saturation.process (buffer);
    digital.process (buffer);
    codec.process (buffer);
    outputStage.process (buffer);

    // Post: the noise is added after the output gain and is not scaled by it.
    if (noiseAfterOutput)
        noise.process (buffer);
}

int SignalChain::getLatencySamples() const noexcept
{
    return noise.getLatencySamples() + saturation.getLatencySamples()
         + digital.getLatencySamples() + codec.getLatencySamples();
}

} // namespace hordak::dsp
