#include "MasterSection.h"

#include <cmath>

namespace hordak::dsp
{

namespace
{
    constexpr double tonePivotHz = 1000.0;          // the tilt turns about 1 kHz, so the middle is flat
    constexpr float maxToneDb = 6.0f;               // the tilt at each end of Tone
    constexpr float toneThreshold = 0.001f;         // a tilt smaller than this is treated as flat
    constexpr float maxDriveDb = 12.0f;             // the pre-gain at full Drive
    constexpr double butterworthQ = 0.70710678;     // 12 dB per octave, flat in the passband
    constexpr float lowCutOffHz = 20.0f;            // a high pass at this cutoff is off
    constexpr float highCutOffHz = 20000.0f;        // a low pass at this cutoff is off
    constexpr double rampSeconds = 0.02;            // the drive and the cut ramps
}

void MasterSection::prepare (double newSampleRate, int newMaxBlockSize, int newNumChannels)
{
    jassert (newNumChannels >= 1 && newNumChannels <= 2);
    juce::ignoreUnused (newNumChannels);

    sampleRate = newSampleRate;
    maxBlockSize = juce::jmax (1, newMaxBlockSize);

    // Read the latency after initProcessing(): the fractional-delay compensation is set there.
    oversampling.initProcessing (static_cast<size_t> (maxBlockSize));
    latencySamples = juce::roundToInt (oversampling.getLatencyInSamples());

    dryDelay.prepare (2, latencySamples);
    dryDelay.setDelay (latencySamples);

    dryScratch.setSize (2, maxBlockSize, false, true, false);
    shapedScratch.setSize (2, maxBlockSize, false, true, false);

    const auto size = static_cast<size_t> (maxBlockSize);
    amountScratch.assign (size, 0.0f);
    preGainScratch.assign (size, 1.0f);
    outputScaleScratch.assign (size, 1.0f);

    drive.reset (sampleRate, rampSeconds);
    lowCutWeight.reset (sampleRate, rampSeconds);
    highCutWeight.reset (sampleRate, rampSeconds);

    applySettings (settings, true);
    reset();
}

void MasterSection::reset()
{
    oversampling.reset();
    dryDelay.reset();

    for (auto& state : channelStates)
    {
        state.toneLow.reset();
        state.toneHigh.reset();
        state.highPass.reset();
        state.lowPass.reset();
    }

    drive.setCurrentAndTargetValue (drive.getTargetValue());
    lowCutWeight.setCurrentAndTargetValue (lowCutWeight.getTargetValue());
    highCutWeight.setCurrentAndTargetValue (highCutWeight.getTargetValue());
}

void MasterSection::setSettings (const MasterSettings& newSettings) noexcept
{
    // Switching the drive on from silence starts with clear oversampler memory, so the first samples are not
    // shaped by audio from before. A drive that is still fading out keeps its memory.
    const auto newDrive = juce::jlimit (0.0f, 1.0f, newSettings.drive);

    if (newDrive > 0.0f && drive.getCurrentValue() <= 0.0f)
        oversampling.reset();

    applySettings (newSettings, false);
}

void MasterSection::applySettings (const MasterSettings& newSettings, bool force) noexcept
{
    settings = newSettings;

    // Drive: the target is retargeted only on a change, because a new target restarts the ramp.
    const auto newDrive = juce::jlimit (0.0f, 1.0f, newSettings.drive);

    if (force)
        drive.setCurrentAndTargetValue (newDrive);
    else if (! juce::exactlyEqual (drive.getTargetValue(), newDrive))
        drive.setTargetValue (newDrive);

    // Tone: Tone 0.5 is flat. Below it the low shelf rises and the high shelf falls, and above it the reverse, so the
    // two shelves turn about 1 kHz with equal and opposite gains.
    const auto tilt = juce::jlimit (-1.0f, 1.0f, 2.0f * (newSettings.tone - 0.5f));
    toneActive = std::abs (tilt) > toneThreshold;

    if (force || ! juce::exactlyEqual (tilt, appliedTilt))
    {
        appliedTilt = tilt;
        const auto tiltDb = static_cast<double> (maxToneDb * tilt);

        for (auto& state : channelStates)
        {
            state.toneLow.setLowShelf (sampleRate, tonePivotHz, -tiltDb);
            state.toneHigh.setHighShelf (sampleRate, tonePivotHz, tiltDb);
        }
    }

    // Cuts: the coefficients follow the cutoff, and the output weight moves between the off value and the cut.
    if (force || ! juce::exactlyEqual (newSettings.lowCutHz, appliedLowCut))
    {
        appliedLowCut = newSettings.lowCutHz;

        for (auto& state : channelStates)
            state.highPass.setHighpass (sampleRate, static_cast<double> (newSettings.lowCutHz), butterworthQ);
    }

    if (force || ! juce::exactlyEqual (newSettings.highCutHz, appliedHighCut))
    {
        appliedHighCut = newSettings.highCutHz;

        for (auto& state : channelStates)
            state.lowPass.setLowpass (sampleRate, static_cast<double> (newSettings.highCutHz), butterworthQ);
    }

    const auto lowWeight = newSettings.lowCutHz > lowCutOffHz ? 1.0f : 0.0f;
    const auto highWeight = newSettings.highCutHz < highCutOffHz ? 1.0f : 0.0f;

    if (force)
    {
        lowCutWeight.setCurrentAndTargetValue (lowWeight);
        highCutWeight.setCurrentAndTargetValue (highWeight);
    }
    else
    {
        if (! juce::exactlyEqual (lowCutWeight.getTargetValue(), lowWeight))
            lowCutWeight.setTargetValue (lowWeight);

        if (! juce::exactlyEqual (highCutWeight.getTargetValue(), highWeight))
            highCutWeight.setTargetValue (highWeight);
    }
}

void MasterSection::process (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numSamples = buffer.getNumSamples();
    const int channels = juce::jmin (buffer.getNumChannels(), 2);

    jassert (numSamples <= maxBlockSize);

    // Drive: the clean signal, delayed by the oversampler's latency, is kept for the blend. It is the output when the
    // drive is off, so the output then has the same latency as when the drive is on.
    for (int ch = 0; ch < channels; ++ch)
        dryScratch.copyFrom (ch, 0, buffer, ch, 0, numSamples);

    dryDelay.process (dryScratch, channels, numSamples);

    if (drive.isSmoothing() || drive.getCurrentValue() > 0.0f)
    {
        shapeDrive (buffer, channels, numSamples);
    }
    else
    {
        for (int ch = 0; ch < channels; ++ch)
            buffer.copyFrom (ch, 0, dryScratch, ch, 0, numSamples);
    }

    // Tone: both shelves always run, so their memory is current when Tone moves. The output uses them only when
    // Tone is away from flat.
    for (int ch = 0; ch < channels; ++ch)
    {
        auto& state = channelStates[ch];
        auto* data = buffer.getWritePointer (ch);

        for (int n = 0; n < numSamples; ++n)
        {
            const auto shelved = state.toneHigh.process (state.toneLow.process (data[n]));

            if (toneActive)
                data[n] = shelved;
        }
    }

    // Cuts: both filters always run. Each cut moves between the signal and the filtered signal with its weight, which
    // is exactly 0 or 1 once the 20 ms ramp has finished, so an off cut leaves the signal untouched.
    for (int n = 0; n < numSamples; ++n)
    {
        const auto lowWeight = lowCutWeight.getNextValue();
        const auto highWeight = highCutWeight.getNextValue();

        for (int ch = 0; ch < channels; ++ch)
        {
            auto& state = channelStates[ch];
            auto* data = buffer.getWritePointer (ch);

            const auto x = data[n];
            const auto highPassed = state.highPass.process (x);
            const auto afterLowCut = x + lowWeight * (highPassed - x);
            const auto lowPassed = state.lowPass.process (afterLowCut);
            data[n] = afterLowCut + highWeight * (lowPassed - afterLowCut);
        }
    }
}

void MasterSection::shapeDrive (juce::AudioBuffer<float>& buffer, int channels, int numSamples) noexcept
{
    // One amount and one pre-gain per base-rate sample. The same values serve both channels and the oversampled
    // samples that belong to each base-rate sample. The amount is smoothed here, once per sample.
    for (int n = 0; n < numSamples; ++n)
    {
        const auto amount = drive.getNextValue();
        const auto preGain = std::pow (10.0f, maxDriveDb * amount / 20.0f);

        amountScratch[static_cast<size_t> (n)] = amount;
        preGainScratch[static_cast<size_t> (n)] = preGain;
        outputScaleScratch[static_cast<size_t> (n)] = 1.0f / std::sqrt (preGain);
    }

    const auto channelCount = static_cast<size_t> (channels);
    const juce::dsp::AudioBlock<const float> input (buffer.getArrayOfReadPointers(), channelCount,
                                                    static_cast<size_t> (numSamples));
    auto oversampled = oversampling.processSamplesUp (input);

    // The curve is tanh, divided by the square root of the pre-gain. As in the saturation curves, more drive adds
    // colour more than level.
    const auto factor = static_cast<size_t> (oversampling.getOversamplingFactor());

    for (size_t ch = 0; ch < channelCount; ++ch)
    {
        auto* samples = oversampled.getChannelPointer (ch);

        for (size_t i = 0; i < oversampled.getNumSamples(); ++i)
        {
            const auto n = i / factor;
            samples[i] = outputScaleScratch[n] * std::tanh (preGainScratch[n] * samples[i]);
        }
    }

    juce::dsp::AudioBlock<float> shaped (shapedScratch.getArrayOfWritePointers(), channelCount,
                                         static_cast<size_t> (numSamples));
    oversampling.processSamplesDown (shaped);

    // The blend: the clean signal at amount 0, the shaped signal at amount 1.
    for (int ch = 0; ch < channels; ++ch)
    {
        auto* out = buffer.getWritePointer (ch);
        const auto* clean = dryScratch.getReadPointer (ch);
        const auto* wet = shapedScratch.getReadPointer (ch);

        for (int n = 0; n < numSamples; ++n)
        {
            const auto amount = amountScratch[static_cast<size_t> (n)];
            out[n] = clean[n] + amount * (wet[n] - clean[n]);
        }
    }
}

} // namespace hordak::dsp
