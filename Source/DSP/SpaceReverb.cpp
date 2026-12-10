#include "SpaceReverb.h"

#include <iterator>

namespace hordak::dsp
{

namespace
{
    // Freeverb's line lengths at 44.1 kHz. The right channel adds stereoSpread samples to each line.
    constexpr double baseRate = 44100.0;
    constexpr int combLengths[] { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
    constexpr int allpassLengths[] { 556, 441, 341, 225 };
    constexpr double stereoSpread = 23.0;

    constexpr double maxSizeFactor = 2.5;       // the longest a line can be, relative to its base, for the allocation
    constexpr double sizeLow = 0.5;             // the size control at zero scales the lengths of the type by this...
    constexpr double sizeHigh = 1.5;            // ...and at one by this
    constexpr double decayMinSeconds = 0.4;     // the reverberation time at a decay of zero...
    constexpr double decayRange = 25.0;         // ...and 25 times that at a decay of one: 0.4 s to 10 s
    constexpr double maxDamping = 0.92;         // the damping is kept below this, so the highs always fade
    constexpr double glideSeconds = 0.1;        // how long a change of size or pre-delay takes to glide
    constexpr double maxPreDelaySeconds = 0.25;
    constexpr double maxEchoSeconds = 0.4;
    constexpr double echoTapSeconds[] { 0.11, 0.23, 0.37 };
    constexpr float echoTapGains[] { 0.5f, 0.35f, 0.2f };
    constexpr double echoCutoffHz = 3000.0;
    constexpr double toneLowHz = 800.0;         // the tone at zero
    constexpr double toneTopHz = 20000.0;       // the tone at one: the lowpass is off there
    constexpr double topLimitHz = 19999.0;      // a lowpass at this cutoff or above is not run
    constexpr double butterworthQ = 0.70710678;
    constexpr float combSum = 0.35355339f;      // 1 / sqrt(8): eight uncorrelated combs keep the level
    constexpr float maxDuckDb = 18.0f;
    constexpr float duckFullLevel = 0.1f;       // an input level of -20 dBFS makes the ducking full
    constexpr double duckAttackSeconds = 0.005;
    constexpr double duckReleaseSeconds = 0.25;
    constexpr double dispersiveFeedback = 0.6;  // allpass feedback per unit of diffusion, for the dispersive type
    constexpr double plainFeedback = 0.5;       // and for the others

    struct SpaceProfile
    {
        double size;        // scales the line lengths
        double damping;     // scales the damping
        double decay;       // scales the reverberation time
        bool dispersive;    // more allpass feedback, so the reflections are smeared further
        bool tapeEcho;      // a layer of three fixed echoes
        double lowPassHz;   // a lowpass on the wet, or 0 for none
    };

    // In the order of SpaceType.
    constexpr SpaceProfile profiles[] {
        { 0.45, 1.3, 0.6, false, false, 0.0 },     // Small Room
        { 1.0, 0.7, 1.0, false, false, 0.0 },      // Vintage Plate
        { 0.8, 1.0, 0.8, true, false, 0.0 },       // Spring-inspired
        { 1.6, 0.8, 1.0, false, false, 0.0 },      // Hall
        { 1.2, 1.4, 0.9, false, true, 0.0 },       // Tape Echo-inspired Ambience
        { 0.6, 1.2, 0.7, false, false, 4000.0 },   // Lo-Fi Room
        { 1.3, 2.0, 1.0, false, false, 2500.0 }    // Dark Space
    };

    static_assert (std::size (profiles) == static_cast<size_t> (SpaceType::count), "one profile per space type");
    static_assert (std::size (combLengths) == 8 && std::size (allpassLengths) == 4,
                   "the line counts must match SpaceReverb");

    const SpaceProfile& profileFor (SpaceType type) noexcept
    {
        return profiles[juce::jlimit (0, static_cast<int> (SpaceType::count) - 1, static_cast<int> (type))];
    }
}

void SpaceReverb::onPrepare()
{
    // The processing is set up for one or two channels, and the per-channel state has two slots.
    jassert (numChannels >= 1 && numChannels <= 2);

    const auto rateScale = sampleRate / baseRate;
    int longestLine = 0;

    for (const int length : combLengths)
        longestLine = juce::jmax (longestLine, length);

    // The longest line is the largest base, with the stereo spread, at the largest size.
    const auto lineCapacity = static_cast<int> (std::ceil ((static_cast<double> (longestLine) + stereoSpread)
                                                           * rateScale * maxSizeFactor));

    for (auto& state : channels)
    {
        for (auto& comb : state.combs)
            comb.line.prepare (lineCapacity, sampleRate, glideSeconds);

        for (auto& allpass : state.allpasses)
            allpass.prepare (lineCapacity, sampleRate, glideSeconds);
    }

    preDelay.prepare (static_cast<int> (std::ceil (maxPreDelaySeconds * sampleRate)), sampleRate, glideSeconds);
    echoLine.prepare (static_cast<int> (std::ceil (maxEchoSeconds * sampleRate)), sampleRate, glideSeconds);
    echoLowpass.setCutoff (sampleRate, echoCutoffHz);

    duckAttack = static_cast<float> (std::exp (-1.0 / (duckAttackSeconds * sampleRate)));
    duckRelease = static_cast<float> (std::exp (-1.0 / (duckReleaseSeconds * sampleRate)));

    updateDerived();
    onReset();
}

void SpaceReverb::onReset()
{
    for (auto& state : channels)
    {
        for (auto& comb : state.combs)
        {
            comb.line.reset();
            comb.dampState = 0.0f;
        }

        for (auto& allpass : state.allpasses)
            allpass.reset();

        state.tone.reset();
    }

    preDelay.reset();
    echoLine.reset();
    echoLowpass.reset();
    duckEnvelope = 0.0f;
}

void SpaceReverb::setSettings (const SpaceSettings& newSettings) noexcept
{
    // Switching on starts with silent memory, so the tail is not made of audio from before the switch-off. The targets
    // are set first, so the lines start at their new lengths.
    const bool switchingOn = newSettings.enabled && ! isEnabled();

    setEnabled (newSettings.enabled);
    settings = newSettings;
    updateDerived();

    if (switchingOn)
        onReset();
}

void SpaceReverb::updateDerived() noexcept
{
    const auto& profile = profileFor (settings.type);
    const auto rateScale = sampleRate / baseRate;
    const auto sizeScale = profile.size * (sizeLow + static_cast<double> (settings.size) * (sizeHigh - sizeLow));
    const auto rt60 = decayMinSeconds * std::pow (decayRange, static_cast<double> (settings.decay)) * profile.decay;

    dampCoefficient = static_cast<float> (juce::jlimit (0.0, maxDamping,
                                                        static_cast<double> (settings.damping) * profile.damping));
    allpassFeedback = static_cast<float> (static_cast<double> (settings.diffusion)
                                          * (profile.dispersive ? dispersiveFeedback : plainFeedback));
    allpassActive = settings.diffusion > 0.001f;
    echoActive = profile.tapeEcho;

    // The tone runs from 800 Hz at zero to 20 kHz at one, on a log scale. A type's own lowpass, if it has one, takes
    // the lower of the two cutoffs.
    const auto toneHz = toneLowHz * std::pow (toneTopHz / toneLowHz, static_cast<double> (settings.tone));
    const auto lowPassHz = profile.lowPassHz > 0.0 ? juce::jmin (toneHz, profile.lowPassHz) : toneHz;
    toneActive = lowPassHz < topLimitHz;

    for (int ch = 0; ch < 2; ++ch)
    {
        const auto spread = ch == 1 ? stereoSpread : 0.0;
        auto& state = channels[ch];

        for (int c = 0; c < numCombs; ++c)
        {
            auto& comb = state.combs[c];
            comb.line.setTarget ((static_cast<double> (combLengths[c]) + spread) * rateScale * sizeScale);

            // The feedback gives the reverberation time that the decay asks for. It follows the target, not the glide.
            const auto seconds = comb.line.getTarget() / sampleRate;
            comb.feedback = static_cast<float> (std::pow (10.0, -3.0 * seconds / rt60));

            // The level keeps the power of the reverberation close to one at any damping. The lowpass in the loop passes, on
            // average, the fraction (1 - d) / (1 + d) of the power of each recirculation, and the level makes up for that.
            // With no damping that fraction is one, and the level is the familiar square root of 1 - feedback squared.
            const auto damp = static_cast<double> (dampCoefficient);
            const auto loopPower = (1.0 - damp) / (1.0 + damp);
            comb.level = static_cast<float> (std::sqrt (1.0 - static_cast<double> (comb.feedback * comb.feedback) * loopPower));
        }

        for (int a = 0; a < numAllpasses; ++a)
            state.allpasses[a].setTarget ((static_cast<double> (allpassLengths[a]) + spread) * rateScale * sizeScale);

        state.tone.setLowpass (sampleRate, lowPassHz, butterworthQ);
    }

    preDelay.setTarget (static_cast<double> (settings.preDelayMs) * 0.001 * sampleRate);
}

float SpaceReverb::processComb (Comb& comb, float input, float damp) noexcept
{
    const auto delayed = comb.line.read();

    // The feedback passes through a one-pole lowpass, so the tail loses its highs first.
    comb.dampState = delayed * (1.0f - damp) + comb.dampState * damp;
    comb.line.write (input + comb.dampState * comb.feedback);
    return delayed * comb.level;
}

float SpaceReverb::processAllpass (GlidingDelay& allpass, float input, float feedback) noexcept
{
    // An allpass with a feedback of g: the output is the delayed stored value minus g times the stored value.
    const auto buffered = allpass.read();
    const auto stored = input + feedback * buffered;

    allpass.write (stored);
    return buffered - feedback * stored;
}

void SpaceReverb::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    if (buffer.getNumChannels() < 1)
        return;

    const auto numSamples = buffer.getNumSamples();
    const bool stereo = buffer.getNumChannels() >= 2;
    auto* left = buffer.getWritePointer (0);
    auto* right = stereo ? buffer.getWritePointer (1) : left;
    const auto dryGain = settings.dry;
    const auto wetGain = settings.wet;
    const auto width = settings.width;
    const auto ducking = settings.ducking;

    for (int n = 0; n < numSamples; ++n)
    {
        const auto inLeft = left[n];
        const auto inRight = right[n];
        const auto mono = 0.5f * (inLeft + inRight);

        // The envelope follows the input on every sample, so it is ready when the ducking is turned up.
        const auto level = std::abs (mono);
        const auto smoothing = level > duckEnvelope ? duckAttack : duckRelease;
        duckEnvelope = smoothing * duckEnvelope + (1.0f - smoothing) * level;

        auto duckGain = 1.0f;

        if (ducking > 0.0f)
        {
            const auto reductionDb = ducking * maxDuckDb * juce::jlimit (0.0f, 1.0f, duckEnvelope / duckFullLevel);
            duckGain = std::pow (10.0f, -reductionDb / 20.0f);
        }

        const auto predelayed = preDelay.read();
        preDelay.write (mono);

        // The echo layer reads three fixed taps of the input, and is lowpassed.
        auto echoSample = 0.0f;

        if (echoActive)
        {
            for (int tap = 0; tap < static_cast<int> (std::size (echoTapSeconds)); ++tap)
                echoSample += echoTapGains[tap] * echoLine.readAt (echoTapSeconds[tap] * sampleRate);

            echoLine.write (mono);
            echoSample = echoLowpass.process (echoSample);
        }

        // The combs are summed and scaled, then the allpass stages run in series.
        auto wetLeft = 0.0f;
        auto wetRight = 0.0f;

        for (auto& comb : channels[0].combs)
            wetLeft += processComb (comb, predelayed, dampCoefficient);

        wetLeft *= combSum;

        if (stereo)
        {
            for (auto& comb : channels[1].combs)
                wetRight += processComb (comb, predelayed, dampCoefficient);

            wetRight *= combSum;
        }

        if (allpassActive)
        {
            for (auto& allpass : channels[0].allpasses)
                wetLeft = processAllpass (allpass, wetLeft, allpassFeedback);

            if (stereo)
            {
                for (auto& allpass : channels[1].allpasses)
                    wetRight = processAllpass (allpass, wetRight, allpassFeedback);
            }
        }

        wetLeft += echoSample;
        wetRight += echoSample;

        if (toneActive)
        {
            wetLeft = channels[0].tone.process (wetLeft);

            if (stereo)
                wetRight = channels[1].tone.process (wetRight);
        }

        // Width works on mid and side: 0 folds the wet to mono, and 2 doubles the side.
        if (stereo)
        {
            const auto mid = 0.5f * (wetLeft + wetRight);
            const auto side = 0.5f * (wetLeft - wetRight);
            wetLeft = mid + width * side;
            wetRight = mid - width * side;
        }

        const auto wetScale = wetGain * duckGain;
        left[n] = dryGain * inLeft + wetScale * wetLeft;

        if (stereo)
            right[n] = dryGain * inRight + wetScale * wetRight;
    }
}

} // namespace hordak::dsp
