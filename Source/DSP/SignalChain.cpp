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

        settings.vinyl.mechanicalNoise *= m;
        settings.vinyl.electricalNoise *= m;
        settings.vinyl.wear *= m;
        settings.vinyl.dust *= m;
        settings.vinyl.scratch *= m;
        settings.vinyl.warp *= m;
        settings.vinyl.stereo *= m;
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
        settings.delay.mix *= m;
        settings.compressor.mix *= m;
        settings.compressor.drive *= m;
        settings.compressor.makeupDb *= m;
        settings.compressor.ratio = 1.0f + (settings.compressor.ratio - 1.0f) * m;      // 1 is no compression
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
    vinyl.prepare (sampleRate, maxBlockSize, numChannels);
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
    tapeDelay.prepare (sampleRate, maxBlockSize, numChannels);
    spaceReverb.prepare (sampleRate, maxBlockSize, numChannels);
    tapeFilter.prepare (sampleRate, maxBlockSize, numChannels);
    compressor.prepare (sampleRate, maxBlockSize, numChannels);
    stageLevels.prepare (sampleRate);
    master.prepare (sampleRate, maxBlockSize, numChannels);
    globalStereo.prepare (sampleRate);
    analogDrift.prepare (sampleRate);
    protection.prepare (sampleRate, maxBlockSize, numChannels);
    inputFollower.prepare (sampleRate);
    duckGains.assign (static_cast<size_t> (maxBlockSize), 1.0f);
    noiseCopy.setSize (2, maxBlockSize, false, true, false);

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
    vinyl.reset();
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
    tapeDelay.reset();
    spaceReverb.reset();
    tapeFilter.reset();
    compressor.reset();
    stageLevels.reset();
    master.reset();
    globalStereo.reset();
    analogDrift.reset();
    protection.reset();
    inputFollower.reset();
    duckValue = 1.0f;
    modulating = false;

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
    // The spin-down takes the host tempo when there is one, and 120 BPM when there is none, as the tape stop does.
    auto vinylSettings = newSettings.vinyl;
    vinylSettings.spinTempoBpm = newSettings.hostTempoBpm > 0.0 ? newSettings.hostTempoBpm : 120.0;
    vinyl.setSettings (vinylSettings);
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
    // The delay takes the host tempo for Sync when there is one, and 120 BPM when there is none.
    auto delaySettings = newSettings.delay;
    delaySettings.tempoBpm = newSettings.hostTempoBpm > 0.0 ? newSettings.hostTempoBpm : 120.0;
    tapeDelay.setSettings (delaySettings);
    spaceReverb.setSettings (newSettings.space);
    tapeFilter.setSettings (newSettings.tapeFilter);
    compressor.setSettings (newSettings.compressor);
    master.setSettings (newSettings.master);
    protection.setEnabled (newSettings.outputProtection);
    globalStereo.setWidth (newSettings.globalStereoWidth);
    analogDrift.setAmount (newSettings.analogDrift);
    noiseAfterOutput = newSettings.noise.afterOutputGain;
    envelopeDepth = juce::jlimit (0.0f, 1.0f, newSettings.envelopeFollowAmount);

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

    // Envelope follow reads the input after its gain. It runs on every block, so it is current when the depth rises.
    // The duck gain, 1 - depth * envelope, is ramped across the block, so it moves without steps. At rest, with no
    // depth and the gain back at one, the chunk takes the untouched path.
    float peak = 0.0f;

    for (int ch = 0; ch < channels; ++ch)
        peak = juce::jmax (peak, buffer.getMagnitude (ch, 0, count));

    const auto envelope = inputFollower.process (juce::Decibels::gainToDecibels (peak, -120.0f), count);
    modulating = envelopeDepth > 0.0f || ! juce::exactlyEqual (duckValue, 1.0f);

    if (modulating)
        rampDuck (envelopeDepth > 0.0f ? 1.0f - envelopeDepth * envelope : 1.0f, count);

    // Dry/Wet: the input after the input gain, delayed by everything before the mix, and given the output gain.
    copyChannels (dryCopy, buffer, channels, count);
    dryDelay.process (dryCopy, channels, count);

    {
        juce::AudioBuffer<float> dryView (dryCopy.getArrayOfWritePointers(), channels, count);
        dryGain.process (dryView);
    }

    // The vinyl section, on the wet path only: the dry copy above was taken before it.
    vinyl.process (buffer);
    preamp.process (buffer);
    stageLevels.record (MeteredStage::preamp, buffer, channels, count);

    // Pre: the noise enters before the mechanics, the saturation and the output gain, so all of them act on it.
    if (! noiseAfterOutput)
    {
        applyNoise (noise, buffer, channels, count);
        stageLevels.record (MeteredStage::noise, buffer, channels, count);
    }

    mechanics.process (buffer);
    wowFlutter.process (buffer);
    stereo.process (buffer);
    wear.process (buffer);
    tapeStop.process (buffer);
    saturation.process (buffer);
    stageLevels.record (MeteredStage::saturation, buffer, channels, count);
    digital.process (buffer);
    stageLevels.record (MeteredStage::digital, buffer, channels, count);
    codec.process (buffer);
    stageLevels.record (MeteredStage::codec, buffer, channels, count);
    magneticLoss.process (buffer);
    tapeDelay.process (buffer);
    stageLevels.record (MeteredStage::delay, buffer, channels, count);
    spaceReverb.process (buffer);
    stageLevels.record (MeteredStage::space, buffer, channels, count);
    tapeFilter.process (buffer);
    compressor.process (buffer);
    stageLevels.record (MeteredStage::compressor, buffer, channels, count);
    master.process (buffer);
    outputStage.process (buffer);

    // Post: the noise is added after the output gain and is not scaled by it.
    if (noiseAfterOutput)
    {
        applyNoise (noise, buffer, channels, count);
        stageLevels.record (MeteredStage::noise, buffer, channels, count);
    }

    analogDrift.process (buffer);
    globalStereo.process (buffer);

    mixDryWet (buffer, channels, count);
    protection.process (buffer);
    crossfadeBypass (buffer, channels, count);
}

void SignalChain::mixDryWet (juce::AudioBuffer<float>& buffer, int channels, int count) noexcept
{
    // The fast paths need a steady wet share. While the envelope is modulating it, the share is set per sample.
    if (! modulating)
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
    }

    for (int n = 0; n < count; ++n)
    {
        auto wet = wetShare.getNextValue();

        if (modulating)
            wet *= duckGains[static_cast<size_t> (n)];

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

// Adds the noise to the buffer. At rest that is all it does. While the envelope is modulating, the noise is added to a copy
// first, the noise is isolated as the difference, and it is added back scaled by the duck gain of each sample.
void SignalChain::applyNoise (NoiseEngine& engine, juce::AudioBuffer<float>& buffer, int channels, int count) noexcept
{
    if (! modulating)
    {
        engine.process (buffer);
        return;
    }

    copyChannels (noiseCopy, buffer, channels, count);

    {
        juce::AudioBuffer<float> view (noiseCopy.getArrayOfWritePointers(), channels, count);
        engine.process (view);
    }

    for (int n = 0; n < count; ++n)
    {
        const auto gain = duckGains[static_cast<size_t> (n)];

        for (int ch = 0; ch < channels; ++ch)
        {
            const auto dry = buffer.getSample (ch, n);
            const auto withNoise = noiseCopy.getSample (ch, n);
            buffer.setSample (ch, n, dry + gain * (withNoise - dry));
        }
    }
}

// Fills the duck gains for the chunk with a straight line from the last value to the target.
void SignalChain::rampDuck (float target, int count) noexcept
{
    const auto start = duckValue;

    for (int n = 0; n < count; ++n)
        duckGains[static_cast<size_t> (n)] = start + (target - start) * static_cast<float> (n + 1) / static_cast<float> (count);

    duckGains[static_cast<size_t> (count - 1)] = target;
    duckValue = target;
}

int SignalChain::getPreMixLatencySamples() const noexcept
{
    return vinyl.getLatencySamples() + preamp.getLatencySamples() + noise.getLatencySamples() + mechanics.getLatencySamples()
         + wowFlutter.getLatencySamples() + stereo.getLatencySamples() + wear.getLatencySamples()
         + tapeStop.getLatencySamples() + saturation.getLatencySamples() + digital.getLatencySamples() + codec.getLatencySamples()
         + magneticLoss.getLatencySamples() + tapeDelay.getLatencySamples() + spaceReverb.getLatencySamples() + tapeFilter.getLatencySamples()
         + compressor.getLatencySamples() + master.getLatencySamples();
}

SignalChain::ModulationRates SignalChain::getModulationRates() const noexcept
{
    return { wowFlutter.getWowRateHz(), wowFlutter.getFlutterRateHz(), AnalogDrift::levelWanderRateHz, vinyl.getWarpRateHz() };
}

float SignalChain::getStageMeanSquare (MeteredStage stage) const noexcept
{
    return stageLevels.getMeanSquare (stage);
}

int SignalChain::getLatencySamples() const noexcept
{
    return getPreMixLatencySamples() + protection.getLatencySamples();
}

} // namespace hordak::dsp
