#include "VinylEngine.h"

#include <algorithm>
#include <cmath>

namespace hordak::dsp
{

namespace
{
    constexpr double crossfadeSeconds = 0.02;       // default to processed, and back, over this time (as ModuleBase)

    // Warp: a slow wobble. The wow runs at 0.4 Hz, and its depth wanders at random (WowFlutter's SmoothRandom).
    constexpr double warpRateHz = 0.4;
    constexpr float warpRandomness = 0.5f;

    // Spin-down: index 2 of the TapeStop lengths is two bars. At 120 BPM that is 4 s, and the restart takes 0.5 s.
    constexpr int spinLengthIndex = 2;
    constexpr double spinTempoBpm = 120.0;
    constexpr float spinTrigger = 0.5f;

    constexpr float maxCrosstalk = 0.2f;            // at stereo 1, each channel takes this much of the other

    constexpr double wearTopHz = 20000.0;           // the high cut at no wear, and at full wear it is a quarter of that
    constexpr double wearCutFactorAtFull = 0.25;

    // The pressing's bandwidth. Year buckets run from 1920 in steps of 10 years, up to 2020.
    constexpr int firstYear = 1920;
    constexpr int yearStep = 10;
    constexpr double pressingQ = 0.70710678;        // a Butterworth response for each section

    // The speed changes the bandwidth: a faster groove carries more treble and less bass rolloff.
    constexpr std::array<double, 3> highCutSpeedFactor { 1.0, 1.2, 1.5 };
    constexpr std::array<double, 3> lowCutSpeedFactor { 1.0, 0.8, 0.5 };

    // Table helpers: the cutoffs of a pressing, in Hz. The high cut falls from 4 kHz in 1920 to 20 kHz in 2020, the low
    // cut from 120 Hz to 20 Hz, both geometrically.
    double yearHighCutHz (double year) noexcept
    {
        return 4000.0 * std::pow (5.0, (year - firstYear) / 100.0);
    }

    double yearLowCutHz (double year) noexcept
    {
        return 120.0 * std::pow (1.0 / 6.0, (year - firstYear) / 100.0);
    }

    // The coefficients of an RBJ cookbook lowpass or highpass, normalised with a0 = 1. The cutoff is kept inside the
    // band the filter can use, so a setting near the edges does not break the design.
    std::array<float, 5> sectionCoefficients (double sampleRate, double cutoffHz, bool lowpass) noexcept
    {
        const auto hz = juce::jlimit (5.0, 0.45 * sampleRate, cutoffHz);
        const auto w0 = juce::MathConstants<double>::twoPi * hz / sampleRate;
        const auto cosW = std::cos (w0);
        const auto alpha = std::sin (w0) / (2.0 * pressingQ);
        const auto a0 = 1.0 + alpha;
        const auto b0 = lowpass ? 0.5 * (1.0 - cosW) : 0.5 * (1.0 + cosW);
        const auto b1 = lowpass ? (1.0 - cosW) : -(1.0 + cosW);

        return { static_cast<float> (b0 / a0), static_cast<float> (b1 / a0), static_cast<float> (b0 / a0),
                 static_cast<float> (-2.0 * cosW / a0), static_cast<float> ((1.0 - alpha) / a0) };
    }

    NoiseSettings noiseFor (NoiseType type, float amount, float texture, float randomness) noexcept
    {
        NoiseSettings noise;
        noise.enabled = amount > 0.0f;
        noise.type = type;
        noise.amount = amount;
        noise.texture = texture;
        noise.randomness = randomness;
        return noise;
    }

    int speedIndexFor (int rpm) noexcept
    {
        for (int i = 0; i < static_cast<int> (vinylRpmChoices.size()); ++i)
            if (vinylRpmChoices[static_cast<size_t> (i)] == rpm)
                return i;

        return 0;
    }
}

void VinylEngine::prepare (double newSampleRate, int newMaximumBlockSize, int)
{
    sampleRate = newSampleRate;
    maxBlockSize = juce::jmax (1, newMaximumBlockSize);

    // The modules are always set up for two channels. The section processes one or two channels of the buffer.
    warp.prepare (sampleRate, maxBlockSize, 2);
    spin.prepare (sampleRate, maxBlockSize, 2);
    surface.prepare (sampleRate, maxBlockSize, 2);
    hum.prepare (sampleRate, maxBlockSize, 2);
    dustCrackle.prepare (sampleRate, maxBlockSize, 2);
    scratchCrackle.prepare (sampleRate, maxBlockSize, 2);
    inputGain.prepare (sampleRate);
    outputGain.prepare (sampleRate);

    latencySamples = warp.getLatencySamples() + spin.getLatencySamples();

    for (auto& line : ring)
        line.assign (static_cast<size_t> (latencySamples), 0.0f);

    dryCopy.setSize (2, maxBlockSize, false, true, false);
    warmBuffer.setSize (2, juce::jmax (latencySamples, maxBlockSize), false, true, false);

    // The coefficient table: for each year bucket and speed, the high cut and the low cut.
    for (int bucket = 0; bucket < yearBuckets; ++bucket)
    {
        const auto year = static_cast<double> (firstYear + yearStep * bucket);

        for (int speed = 0; speed < speeds; ++speed)
        {
            table[static_cast<size_t> (bucket)][static_cast<size_t> (speed)][0]
                = sectionCoefficients (sampleRate, yearHighCutHz (year) * highCutSpeedFactor[static_cast<size_t> (speed)], true);
            table[static_cast<size_t> (bucket)][static_cast<size_t> (speed)][1]
                = sectionCoefficients (sampleRate, yearLowCutHz (year) * lowCutSpeedFactor[static_cast<size_t> (speed)], false);
        }
    }

    appliedYear = -1;
    appliedSpeed = -1;
    appliedWear = -1.0f;

    mix.reset (sampleRate, crossfadeSeconds);
    setSettings (VinylSettings {});
    reset();
}

void VinylEngine::reset() noexcept
{
    warp.reset();
    spin.reset();
    surface.reset();
    hum.reset();
    dustCrackle.reset();
    scratchCrackle.reset();
    inputGain.reset();
    outputGain.reset();

    highCut.reset();
    lowCut.reset();
    wearCut.reset();

    for (auto& line : ring)
        std::fill (line.begin(), line.end(), 0.0f);

    ringPosition = 0;
    dryCopy.clear();
    warmBuffer.clear();

    // The engine follows the settings it already holds. The spin-down trigger is applied again by the next setSettings,
    // because the tape stop starts at rest after a reset.
    engineOn = wantsProcessing();
    mix.setCurrentAndTargetValue (engineOn ? 1.0f : 0.0f);
}

void VinylEngine::setSettings (const VinylSettings& newSettings) noexcept
{
    settings = newSettings;
    spinEngaged = newSettings.spinDown >= spinTrigger;

    inputGain.setGainDb (newSettings.inputGainDb);
    outputGain.setGainDb (newSettings.outputGainDb);

    // Warp: a WowFlutter with only the wow, at a slow rate, and its depth from the warp control.
    WowFlutterSettings wow;
    wow.enabled = newSettings.warp > 0.0f;
    wow.wowDepth = juce::jlimit (0.0f, 1.0f, newSettings.warp);
    wow.flutterDepth = 0.0f;
    wow.freeWowRateHz = warpRateHz;
    wow.randomness = warpRandomness;
    wow.stereoCorrelation = 1.0f;
    warp.setSettings (wow);

    // Spin-down: the trigger rising starts the stop, and falling starts the restart. TapeStop sees the change of state.
    TapeStopSettings tape;
    tape.engaged = spinEngaged;
    tape.lengthIndex = spinLengthIndex;
    tape.tempoBpm = spinTempoBpm;
    spin.setSettings (tape);

    // Surface: mechanical noise, and half of the wear. Hum: electrical noise. Crackle: dust for the density and the
    // level; scratch for a sparser crackle with widely spread levels.
    const auto mechanical = juce::jlimit (0.0f, 1.0f, newSettings.mechanicalNoise);
    const auto electrical = juce::jlimit (0.0f, 1.0f, newSettings.electricalNoise);
    const auto dust = juce::jlimit (0.0f, 1.0f, newSettings.dust);
    const auto scratch = juce::jlimit (0.0f, 1.0f, newSettings.scratch);

    surface.setSettings (noiseFor (NoiseType::vinylSurface, juce::jlimit (0.0f, 1.0f, mechanical + 0.5f * newSettings.wear),
                                   0.5f, 0.5f));
    hum.setSettings (noiseFor (NoiseType::electricalHum, electrical, 0.5f, 0.5f));
    dustCrackle.setSettings (noiseFor (NoiseType::vinylCrackle, dust, dust, 0.5f));
    scratchCrackle.setSettings (noiseFor (NoiseType::vinylCrackle, 0.5f * scratch, 0.1f + 0.4f * scratch, 1.0f));

    setYearAndSpeed (newSettings.year, newSettings.rpm);
    setWear (juce::jlimit (0.0f, 1.0f, newSettings.wear));
}

void VinylEngine::setYearAndSpeed (int year, int rpm) noexcept
{
    const auto speed = speedIndexFor (rpm);
    const auto clampedYear = juce::jlimit (firstYear, firstYear + yearStep * (yearBuckets - 1), year);

    if (clampedYear == appliedYear && speed == appliedSpeed)
        return;

    appliedYear = clampedYear;
    appliedSpeed = speed;

    // Between two buckets, the coefficients move linearly. Two stable sections stay stable on the straight line
    // between them, because the stable region of a second-order section is convex.
    const auto position = static_cast<double> (clampedYear - firstYear) / yearStep;
    const auto bucket = juce::jmin (static_cast<int> (std::floor (position)), yearBuckets - 2);
    const auto fraction = static_cast<float> (position - bucket);
    const auto s = static_cast<size_t> (speed);

    for (int k = 0; k < 2; ++k)
    {
        const auto& low = table[static_cast<size_t> (bucket)][s][static_cast<size_t> (k)];
        const auto& high = table[static_cast<size_t> (bucket + 1)][s][static_cast<size_t> (k)];
        auto& section = k == 0 ? highCut : lowCut;

        for (size_t i = 0; i < 5; ++i)
            section.c[i] = low[i] + (high[i] - low[i]) * fraction;
    }
}

void VinylEngine::setWear (float wear) noexcept
{
    if (juce::exactlyEqual (wear, appliedWear))
        return;

    appliedWear = wear;
    const auto cutoff = wearTopHz * std::pow (wearCutFactorAtFull, static_cast<double> (wear));
    wearCut.c = sectionCoefficients (sampleRate, cutoff, true);
}

bool VinylEngine::spinStillMoving() const noexcept
{
    // Moving while the speed is below one, or while the read point is still catching up with the input after a restart.
    return spin.getSpeed() < 1.0 || spin.getLag() > spin.getLatencySamples() + 0.5;
}

bool VinylEngine::wantsProcessing() const noexcept
{
    return ! settings.isDefault() || spinEngaged || spinStillMoving()
        || inputGain.isSmoothing() || outputGain.isSmoothing();
}

void VinylEngine::process (juce::AudioBuffer<float>& buffer) noexcept
{
    juce::ScopedNoDenormals noDenormals;

    if (buffer.getNumChannels() == 0)
        return;

    const int channels = juce::jmin (buffer.getNumChannels(), 2);
    const int total = buffer.getNumSamples();
    int start = 0;

    // Long buffers are split, so the copies never hold more than maxBlockSize samples. The view constructor does not allocate.
    while (start < total)
    {
        const int count = juce::jmin (maxBlockSize, total - start);
        juce::AudioBuffer<float> chunk (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), start, count);
        processChunk (chunk, channels, count);
        start += count;
    }
}

void VinylEngine::processChunk (juce::AudioBuffer<float>& buffer, int channels, int count) noexcept
{
    const bool wanted = wantsProcessing();

    if (wanted != engineOn)
    {
        // Switching on from rest: the processing starts from the input of the last latency samples, not from silence.
        if (wanted && ! mix.isSmoothing() && mix.getCurrentValue() <= 0.0f)
            warmUp (channels);

        engineOn = wanted;
        mix.setTargetValue (wanted ? 1.0f : 0.0f);
    }

    // The delayed input is always kept current: it is the bypassed signal, and the other side of every crossfade.
    delayInput (buffer, channels, count);

    const bool fullyOff = ! engineOn && ! mix.isSmoothing() && mix.getCurrentValue() <= 0.0f;

    if (fullyOff)
    {
        for (int ch = 0; ch < channels; ++ch)
            buffer.copyFrom (ch, 0, dryCopy, ch, 0, count);

        return;
    }

    runChain (buffer, channels);

    if (engineOn && ! mix.isSmoothing() && mix.getCurrentValue() >= 1.0f)
        return;

    for (int n = 0; n < count; ++n)
    {
        const auto m = mix.getNextValue();

        for (int ch = 0; ch < channels; ++ch)
        {
            const auto dry = dryCopy.getSample (ch, n);
            const auto wet = buffer.getSample (ch, n);
            buffer.setSample (ch, n, dry + m * (wet - dry));
        }
    }
}

void VinylEngine::delayInput (const juce::AudioBuffer<float>& buffer, int channels, int count) noexcept
{
    for (int ch = 0; ch < channels; ++ch)
    {
        const auto* in = buffer.getReadPointer (ch);
        auto* out = dryCopy.getWritePointer (ch);
        auto& line = ring[static_cast<size_t> (ch)];
        int position = ringPosition;

        for (int n = 0; n < count; ++n)
        {
            out[n] = line[static_cast<size_t> (position)];
            line[static_cast<size_t> (position)] = in[n];

            if (++position == latencySamples)
                position = 0;
        }
    }

    ringPosition = (ringPosition + count) % latencySamples;
}

void VinylEngine::warmUp (int channels) noexcept
{
    // The ring, read in order from its oldest sample, is the last latencySamples inputs.
    for (int ch = 0; ch < channels; ++ch)
    {
        auto* history = warmBuffer.getWritePointer (ch);
        const auto& line = ring[static_cast<size_t> (ch)];

        for (int k = 0; k < latencySamples; ++k)
        {
            auto index = ringPosition + k;

            if (index >= latencySamples)
                index -= latencySamples;

            history[k] = line[static_cast<size_t> (index)];
        }
    }

    // Run the chain over that history, in blocks of at most maxBlockSize. The output is discarded.
    for (int start = 0; start < latencySamples; start += maxBlockSize)
    {
        const auto count = juce::jmin (maxBlockSize, latencySamples - start);
        juce::AudioBuffer<float> view (warmBuffer.getArrayOfWritePointers(), channels, start, count);
        runChain (view, channels);
    }
}

void VinylEngine::runChain (juce::AudioBuffer<float>& buffer, int channels) noexcept
{
    const int count = buffer.getNumSamples();

    // The playback first: gain, wow, spin-down. Then the surface and crackle noise, which the record does not wobble.
    inputGain.process (buffer);
    warp.process (buffer);
    spin.process (buffer);
    surface.process (buffer);
    hum.process (buffer);
    dustCrackle.process (buffer);
    scratchCrackle.process (buffer);

    // The pressing's bandwidth and the wear.
    for (int ch = 0; ch < channels; ++ch)
    {
        auto* data = buffer.getWritePointer (ch);

        for (int n = 0; n < count; ++n)
        {
            auto x = highCut.process (ch, data[n]);
            x = lowCut.process (ch, x);
            data[n] = wearCut.process (ch, x);
        }
    }

    // Groove crosstalk. At zero the two channels are left untouched.
    const auto leak = juce::jlimit (0.0f, 1.0f, settings.stereo) * maxCrosstalk;

    if (channels == 2 && leak > 0.0f)
    {
        auto* left = buffer.getWritePointer (0);
        auto* right = buffer.getWritePointer (1);

        for (int n = 0; n < count; ++n)
        {
            const auto l = left[n];
            const auto r = right[n];
            left[n] = (1.0f - leak) * l + leak * r;
            right[n] = (1.0f - leak) * r + leak * l;
        }
    }

    outputGain.process (buffer);
}

} // namespace hordak::dsp
