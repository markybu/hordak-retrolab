#include "SignalChain.h"

namespace hordak::dsp
{

void SignalChain::prepare (double sampleRate, int maxBlockSize, int numChannels)
{
    inputStage.prepare (sampleRate);
    outputStage.prepare (sampleRate);
    preamp.prepare (sampleRate, maxBlockSize, numChannels);
    noise.prepare (sampleRate, maxBlockSize, numChannels);
    mechanics.prepare (sampleRate, maxBlockSize, numChannels);
    wear.prepare (sampleRate, maxBlockSize, numChannels);
    saturation.prepare (sampleRate, maxBlockSize, numChannels);
    digital.prepare (sampleRate, maxBlockSize, numChannels);
    codec.prepare (sampleRate, maxBlockSize, numChannels);
}

void SignalChain::reset()
{
    inputStage.reset();
    outputStage.reset();
    preamp.reset();
    noise.reset();
    mechanics.reset();
    wear.reset();
    saturation.reset();
    digital.reset();
    codec.reset();
}

void SignalChain::setSettings (const SignalSettings& newSettings) noexcept
{
    inputStage.setGainDb (newSettings.inputGainDb);
    outputStage.setGainDb (newSettings.outputGainDb);
    preamp.setSettings (newSettings.preamp);
    noise.setSettings (newSettings.noise);
    mechanics.setSettings (newSettings.mechanics);
    wear.setSettings (newSettings.wear);
    saturation.setSettings (newSettings.saturation);
    digital.setSettings (newSettings.digital);
    codec.setSettings (newSettings.codec);
    noiseAfterOutput = newSettings.noise.afterOutputGain;
}

void SignalChain::process (juce::AudioBuffer<float>& buffer) noexcept
{
    inputStage.process (buffer);
    preamp.process (buffer);

    // Pre: the noise enters before the mechanics, the saturation and the output gain, so all of them act on it.
    if (! noiseAfterOutput)
        noise.process (buffer);

    mechanics.process (buffer);
    wear.process (buffer);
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
    return preamp.getLatencySamples() + noise.getLatencySamples() + mechanics.getLatencySamples()
         + wear.getLatencySamples() + saturation.getLatencySamples()
         + digital.getLatencySamples() + codec.getLatencySamples();
}

} // namespace hordak::dsp
