#include "SignalChain.h"

#include <cmath>

namespace hordak::dsp
{

namespace
{
    constexpr double rampSeconds = 0.02;    // the Dry/Wet and Bypass fades

    // Sets a smoothed target only on a change, because a new target restarts the ramp.
    void retarget (juce::SmoothedValue<float>& value, float target) noexcept
    {
        if (! juce::exactlyEqual (value.getTargetValue(), target))
            value.setTargetValue (target);
    }

    // Copies the first channels of the source into the destination, for count samples. Does not allocate.
    void copyChannels (juce::AudioBuffer<float>& destination, const juce::AudioBuffer<float>& source,
                       int channels, int count) noexcept
    {
        for (int ch = 0; ch < channels; ++ch)
            destination.copyFrom (ch, 0, source, ch, 0, count);
    }

    // Magnitude scales the intensities of the modules towards their neutral values. At 1 the settings pass unchanged.
    // Below 1, each intensity is multiplied by the magnitude, and the parameters that are not intensities keep their
    // values. The copy is made here, so the stored parameters are not changed.
    SignalSettings withMagnitude (SignalSettings settings) noexcept
    {
        const auto m = juce::jlimit (0.0f, 1.0f, settings.magnitude);

        if (m >= 1.0f)
            return settings;

        settings.preamp.saturation *= m;
        settings.preamp.noise *= m;
        settings.noise.amount *= m;
        settings.mechanics.amount *= m;
        settings.wowFlutter.wowDepth *= m;
        settings.wowFlutter.flutterDepth *= m;
        settings.wear.amount *= m;
        settings.saturation.amount *= m;
        settings.digital.amount *= m;
        settings.codec.amount *= m;
        settings.magneticLoss.intensity *= m;
        settings.space.wet *= m;
        settings.space.dry += (1.0f - settings.space.dry) * (1.0f - m);     // the dry signal moves towards unity
        settings.master.drive *= m;
        settings.analogDrift *= m;

        // The tape filter's cutoffs move towards open, in octaves, and its tilt and resonance towards flat.
        const auto lowPass = juce::jlimit (20.0f, 20000.0f, settings.tapeFilter.lowPassHz);
        settings.tapeFilter.lowPassHz = lowPass * std::pow (20000.0f / lowPass, 1.0f - m);

        const auto highPass = juce::jlimit (20.0f, 20000.0f, settings.tapeFilter.highPassHz);
        settings.tapeFilter.highPassHz = highPass * std::pow (20.0f / highPass, 1.0f - m);

        settings.tapeFilter.tilt *= m;
        settings.tapeFilter.resonance *= m;

        return settings;
    }
}

void SignalChain::prepare (double sampleRate, int newMaxBlockSize, int numChannels)
{
    maxBlockSize = juce::jmax (1, newMaxBlockSize);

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
    master.prepare (sampleRate, maxBlockSize, numChannels);
    globalStereo.prepare (sampleRate);
    analogDrift.prepare (sampleRate);
    protection.prepare (sampleRate, maxBlockSize, numChannels);

    // The dry path is delayed by everything before the mix, and the bypass path by the whole chain. Both latencies are
    // known only now, because each module has been prepared.
    const auto preMixLatency = getPreMixLatencySamples();
    const auto totalLatency = getLatencySamples();

    dryCopy.setSize (2, maxBlockSize, false, true, false);
    dryDelay.prepare (2, preMixLatency);
    dryDelay.setDelay (preMixLatency);
    dryGain.prepare (sampleRate);

    bypassCopy.setSize (2, maxBlockSize, false, true, false);
    bypassDelay.prepare (2, totalLatency);
    bypassDelay.setDelay (totalLatency);

    wetShare.reset (sampleRate, rampSeconds);
    bypassAmount.reset (sampleRate, rampSeconds);

    reset();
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
    master.reset();
    globalStereo.reset();
    analogDrift.reset();
    protection.reset();

    dryDelay.reset();
    dryGain.reset();
    bypassDelay.reset();

    wetShare.setCurrentAndTargetValue (wetShare.getTargetValue());
    bypassAmount.setCurrentAndTargetValue (bypassAmount.getTargetValue());
}

void SignalChain::setSettings (const SignalSettings& requested) noexcept
{
    const auto newSettings = withMagnitude (requested);

    inputStage.setGainDb (newSettings.inputGainDb);
    outputStage.setGainDb (newSettings.outputGainDb);
    dryGain.setGainDb (newSettings.outputGainDb);     // the dry signal gets the same output gain as the processed one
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
    master.setSettings (newSettings.master);
    protection.setEnabled (newSettings.outputProtection);
    globalStereo.setWidth (newSettings.globalStereoWidth);
    analogDrift.setAmount (newSettings.analogDrift);
    noiseAfterOutput = newSettings.noise.afterOutputGain;

    retarget (wetShare, juce::jlimit (0.0f, 1.0f, newSettings.dryWet));
    retarget (bypassAmount, newSettings.bypass ? 1.0f : 0.0f);
}

void SignalChain::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int total = buffer.getNumSamples();
    int start = 0;

    // Long buffers are split, so the dry and bypass copies never hold more than maxBlockSize samples. The view
    // constructor does not allocate.
    while (start < total)
    {
        const int count = juce::jmin (maxBlockSize, total - start);
        juce::AudioBuffer<float> chunk (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), start, count);
        processChunk (chunk);
        start += count;
    }
}

void SignalChain::processChunk (juce::AudioBuffer<float>& buffer) noexcept
{
    const int count = buffer.getNumSamples();
    const int channels = juce::jmin (buffer.getNumChannels(), 2);

    // Bypass: the raw input, before any stage, delayed by the whole latency. This is what Bypass plays.
    copyChannels (bypassCopy, buffer, channels, count);
    bypassDelay.process (bypassCopy, channels, count);

    inputStage.process (buffer);

    // Dry/Wet: the input after the input gain, delayed by everything before the mix, and given the output gain.
    copyChannels (dryCopy, buffer, channels, count);
    dryDelay.process (dryCopy, channels, count);

    {
        juce::AudioBuffer<float> dryView (dryCopy.getArrayOfWritePointers(), channels, count);
        dryGain.process (dryView);
    }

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
    master.process (buffer);
    outputStage.process (buffer);

    // Post: the noise is added after the output gain and is not scaled by it.
    if (noiseAfterOutput)
        noise.process (buffer);

    analogDrift.process (buffer);
    globalStereo.process (buffer);

    mixDryWet (buffer, channels, count);
    protection.process (buffer);
    crossfadeBypass (buffer, channels, count);
}

void SignalChain::mixDryWet (juce::AudioBuffer<float>& buffer, int channels, int count) noexcept
{
    // The processed signal only: nothing to mix.
    if (! wetShare.isSmoothing() && wetShare.getCurrentValue() >= 1.0f)
        return;

    // The dry signal only.
    if (! wetShare.isSmoothing() && wetShare.getCurrentValue() <= 0.0f)
    {
        copyChannels (buffer, dryCopy, channels, count);
        return;
    }

    for (int n = 0; n < count; ++n)
    {
        const auto wet = wetShare.getNextValue();

        for (int ch = 0; ch < channels; ++ch)
        {
            const auto dry = dryCopy.getSample (ch, n);
            const auto processed = buffer.getSample (ch, n);
            buffer.setSample (ch, n, dry + wet * (processed - dry));
        }
    }
}

void SignalChain::crossfadeBypass (juce::AudioBuffer<float>& buffer, int channels, int count) noexcept
{
    // Not bypassed: the processed signal is left as it is.
    if (! bypassAmount.isSmoothing() && bypassAmount.getCurrentValue() <= 0.0f)
        return;

    // Fully bypassed: the input, delayed by the whole latency.
    if (! bypassAmount.isSmoothing() && bypassAmount.getCurrentValue() >= 1.0f)
    {
        copyChannels (buffer, bypassCopy, channels, count);
        return;
    }

    for (int n = 0; n < count; ++n)
    {
        const auto amount = bypassAmount.getNextValue();

        for (int ch = 0; ch < channels; ++ch)
        {
            const auto processed = buffer.getSample (ch, n);
            const auto raw = bypassCopy.getSample (ch, n);
            buffer.setSample (ch, n, processed + amount * (raw - processed));
        }
    }
}

int SignalChain::getPreMixLatencySamples() const noexcept
{
    return preamp.getLatencySamples() + noise.getLatencySamples() + mechanics.getLatencySamples()
         + wowFlutter.getLatencySamples() + stereo.getLatencySamples() + wear.getLatencySamples()
         + tapeStop.getLatencySamples() + saturation.getLatencySamples() + digital.getLatencySamples() + codec.getLatencySamples()
         + magneticLoss.getLatencySamples() + spaceReverb.getLatencySamples() + tapeFilter.getLatencySamples()
         + master.getLatencySamples();
}

int SignalChain::getLatencySamples() const noexcept
{
    return getPreMixLatencySamples() + protection.getLatencySamples();
}

} // namespace hordak::dsp
