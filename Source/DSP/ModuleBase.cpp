#include "ModuleBase.h"

namespace hordak::dsp
{

void ModuleBase::prepare (double newSampleRate, int newMaxBlockSize, int newNumChannels)
{
    sampleRate = newSampleRate;
    maxBlockSize = juce::jmax (1, newMaxBlockSize);
    numChannels = juce::jmax (1, newNumChannels);

    dryCopy.setSize (numChannels, maxBlockSize, false, true, false);
    dryCopy.clear();

    mixTargetOn = isEnabled();
    mix.reset (sampleRate, 0.02);
    mix.setCurrentAndTargetValue (mixTargetOn ? 1.0f : 0.0f);

    onPrepare();

    latencySamples = juce::jmax (0, computeLatencySamples());
    dryDelay.prepare (numChannels, latencySamples);
    dryDelay.setDelay (latencySamples);
}

void ModuleBase::reset()
{
    dryCopy.clear();
    dryDelay.reset();

    mixTargetOn = isEnabled();
    mix.setCurrentAndTargetValue (mixTargetOn ? 1.0f : 0.0f);

    onReset();
}

void ModuleBase::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int total = buffer.getNumSamples();
    int start = 0;

    // Split long buffers so the dry copy and the module state never see more than
    // maxBlockSize samples at a time. The view constructor does not allocate.
    while (start < total)
    {
        const int count = juce::jmin (maxBlockSize, total - start);
        juce::AudioBuffer<float> chunk (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), start, count);
        processChunk (chunk);
        start += count;
    }
}

void ModuleBase::processChunk (juce::AudioBuffer<float>& buffer) noexcept
{
    const int count = buffer.getNumSamples();
    const int channelsInUse = juce::jmin (buffer.getNumChannels(), numChannels);

    // The dry copy is taken before the module runs and is delayed by the latency. That keeps
    // bypass and crossfade aligned with the wet path, so switching never causes a jump.
    for (int ch = 0; ch < channelsInUse; ++ch)
        dryCopy.copyFrom (ch, 0, buffer, ch, 0, count);

    dryDelay.process (dryCopy, channelsInUse, count);

    syncMixTarget();

    if (! mix.isSmoothing() && mix.getCurrentValue() <= 0.0f)
    {
        for (int ch = 0; ch < channelsInUse; ++ch)
            buffer.copyFrom (ch, 0, dryCopy, ch, 0, count);

        return;
    }

    onProcess (buffer);

    if (! mix.isSmoothing() && mix.getCurrentValue() >= 1.0f)
        return;

    for (int n = 0; n < count; ++n)
    {
        const auto m = mix.getNextValue();

        for (int ch = 0; ch < channelsInUse; ++ch)
        {
            const auto dry = dryCopy.getSample (ch, n);
            auto* wet = buffer.getWritePointer (ch);
            wet[n] = dry + m * (wet[n] - dry);
        }
    }
}

void ModuleBase::syncMixTarget() noexcept
{
    const bool wantOn = isEnabled();

    // Retarget only on a change. Setting the same target again could restart the ramp.
    if (wantOn == mixTargetOn)
        return;

    mixTargetOn = wantOn;
    mix.setTargetValue (wantOn ? 1.0f : 0.0f);
}

} // namespace hordak::dsp
