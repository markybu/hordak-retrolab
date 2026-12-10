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
    wowFlutter.prepare (sampleRate, maxBlockSize, numChannels);
    stereo.prepare (sampleRate, maxBlockSize, numChannels);
    wear.prepare (sampleRate, maxBlockSize, numChannels);
    tapeStop.prepare (sampleRate, maxBlockSize, numChannels);
    saturation.prepare (sampleRate, maxBlockSize, numChannels);
    digital.prepare (sampleRate, maxBlockSize, numChannels);
    codec.prepare (sampleRate, maxBlockSize, numChannels);
    magneticLoss.prepare (sampleRate, maxBlockSize, numChannels);
    spaceReverb.prepare (sampleRate, maxBlockSize, numChannels);
    tapeFilter.prepare (sampleRate, maxBlockSize, numChannels);
    globalStereo.prepare (sampleRate);
    analogDrift.prepare (sampleRate);
}

void SignalChain::reset()
{
    inputStage.reset();
    outputStage.reset();
    preamp.reset();
    noise.reset();
    mechanics.reset();
    wowFlutter.reset();
    stereo.reset();
    wear.reset();
    tapeStop.reset();
    saturation.reset();
    digital.reset();
    codec.reset();
    magneticLoss.reset();
    spaceReverb.reset();
    tapeFilter.reset();
    globalStereo.reset();
    analogDrift.reset();
}

void SignalChain::setSettings (const SignalSettings& newSettings) noexcept
{
    inputStage.setGainDb (newSettings.inputGainDb);
    outputStage.setGainDb (newSettings.outputGainDb);
    preamp.setSettings (newSettings.preamp);
    noise.setSettings (newSettings.noise);
    mechanics.setSettings (newSettings.mechanics);

    // Wow and flutter take the host tempo when there is one. The stereo correlation counts only while the Stereo
    // module is on. Otherwise both sides move together, which leaves the image as it was.
    auto wowSettings = newSettings.wowFlutter;

    if (newSettings.hostTempoBpm > 0.0)
        wowSettings.tempoBpm = static_cast<float> (newSettings.hostTempoBpm);

    wowSettings.stereoCorrelation = newSettings.stereo.enabled ? newSettings.stereo.correlation : 1.0f;
    wowFlutter.setSettings (wowSettings);
    stereo.setSettings (newSettings.stereo);

    wear.setSettings (newSettings.wear);

    // The tape stop takes the host tempo when there is one, and 120 BPM when there is none.
    auto tapeSettings = newSettings.tapeStop;
    tapeSettings.tempoBpm = newSettings.hostTempoBpm > 0.0 ? newSettings.hostTempoBpm : 120.0;
    tapeStop.setSettings (tapeSettings);
    saturation.setSettings (newSettings.saturation);
    digital.setSettings (newSettings.digital);
    codec.setSettings (newSettings.codec);
    magneticLoss.setSettings (newSettings.magneticLoss);
    spaceReverb.setSettings (newSettings.space);
    tapeFilter.setSettings (newSettings.tapeFilter);
    globalStereo.setWidth (newSettings.globalStereoWidth);
    analogDrift.setAmount (newSettings.analogDrift);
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
    wowFlutter.process (buffer);
    stereo.process (buffer);
    wear.process (buffer);
    tapeStop.process (buffer);
    saturation.process (buffer);
    digital.process (buffer);
    codec.process (buffer);
    magneticLoss.process (buffer);
    spaceReverb.process (buffer);
    tapeFilter.process (buffer);
    outputStage.process (buffer);

    // Post: the noise is added after the output gain and is not scaled by it.
    if (noiseAfterOutput)
        noise.process (buffer);

    analogDrift.process (buffer);
    globalStereo.process (buffer);
}

int SignalChain::getLatencySamples() const noexcept
{
    return preamp.getLatencySamples() + noise.getLatencySamples() + mechanics.getLatencySamples()
         + wowFlutter.getLatencySamples() + stereo.getLatencySamples() + wear.getLatencySamples()
         + tapeStop.getLatencySamples() + saturation.getLatencySamples() + digital.getLatencySamples() + codec.getLatencySamples()
         + magneticLoss.getLatencySamples() + spaceReverb.getLatencySamples() + tapeFilter.getLatencySamples();
}

} // namespace hordak::dsp
