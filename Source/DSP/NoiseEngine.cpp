#include "NoiseEngine.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace hordak::dsp
{

namespace
{
    // Brazil's mains frequency. Europe uses 50 Hz; the Hum type will get a setting later.
    constexpr double humFundamentalHz = 60.0;

    // Seeds of the two channel generators. Different seeds make the channels independent.
    constexpr std::uint32_t seedLeft = 0x2545F491u;
    constexpr std::uint32_t seedRight = 0x9E3779B9u;

    // Level detector: fast attack, slow release (seconds).
    constexpr double attackSeconds = 0.005;
    constexpr double releaseSeconds = 0.100;

    // Input level at which Follow and Ducking reach their full effect.
    constexpr float fullEffectLevel = 0.25f;

    // Level of each type at full amount, relative to the others. The continuous types are set so that
    // each measures about 0.06 RMS at full amount (Tests/NoiseTests.cpp checks this). The crackle types
    // keep their own level: they are sparse clicks, and a higher RMS would make them too loud.
    float typeTrim (NoiseType type) noexcept
    {
        switch (type)
        {
            case NoiseType::vinylCrackle:   return 1.0f;
            case NoiseType::vinylSurface:   return 1.44f;
            case NoiseType::cassetteHiss:   return 0.71f;
            case NoiseType::vhsNoise:       return 0.73f;
            case NoiseType::tapeHiss:       return 0.87f;
            case NoiseType::electricalHum:  return 0.37f;
            case NoiseType::studioRoom:     return 0.78f;
            case NoiseType::staticNoise:    return 0.29f;
            case NoiseType::dustCrackle:    return 1.0f;
            case NoiseType::count:
            default:                        return 0.0f;
        }
    }
}

void NoiseEngine::onPrepare()
{
    attackCoefficient = static_cast<float> (1.0 - std::exp (-1.0 / (attackSeconds * sampleRate)));
    releaseCoefficient = static_cast<float> (1.0 - std::exp (-1.0 / (releaseSeconds * sampleRate)));
    humStep = juce::MathConstants<double>::twoPi * humFundamentalHz / sampleRate;

    for (auto& state : channels)
        state.tiltLowpass.setCutoff (sampleRate, 1000.0);

    resetState();
    configureShaping (settings.type);
    updateDerived();
}

void NoiseEngine::onReset()
{
    resetState();
}

void NoiseEngine::setSettings (const NoiseSettings& newSettings) noexcept
{
    setEnabled (newSettings.enabled);

    // Only a type change resets the colouring filters. Other changes keep their state.
    if (newSettings.type != settings.type)
        configureShaping (newSettings.type);

    settings = newSettings;
    updateDerived();
}

void NoiseEngine::resetState() noexcept
{
    channels[0].rng.setSeed (seedLeft);
    channels[1].rng.setSeed (seedRight);

    for (auto& state : channels)
    {
        std::fill (std::begin (state.pinkState), std::end (state.pinkState), 0.0f);
        state.brown = 0.0f;
        state.burstAmp = 0.0f;
        state.burstEnv = 0.0f;
        state.burstDecay = 0.0f;
        state.staticLevel = 0.0f;
        state.staticTarget = 0.0f;
        state.wobblePhase = 0.0f;
        state.crackleStarts = 0;
        state.toneLowpass.reset();
        state.tiltLowpass.reset();
        state.shapeHighpass.reset();
        state.shapeLowpass.reset();
        state.cutHighpass.reset();
        state.cutLowpass.reset();
    }

    humPhase = 0.0;
    envelope = 0.0f;
}

void NoiseEngine::configureShaping (NoiseType newType) noexcept
{
    // Colouring for the three types that are filtered white noise. The others use a bypass
    // range, so their filters are harmless.
    double lowCutHz = 20.0;
    double highCutHz = 19000.0;

    if (newType == NoiseType::cassetteHiss)
    {
        lowCutHz = 1000.0;
        highCutHz = 19000.0;
    }
    else if (newType == NoiseType::tapeHiss)
    {
        lowCutHz = 800.0;
        highCutHz = 12000.0;
    }
    else if (newType == NoiseType::vhsNoise)
    {
        lowCutHz = 1500.0;
        highCutHz = 8000.0;
    }

    for (auto& state : channels)
    {
        state.shapeHighpass.setHighpass (sampleRate, lowCutHz);
        state.shapeLowpass.setLowpass (sampleRate, highCutHz);
        state.shapeHighpass.reset();
        state.shapeLowpass.reset();
    }
}

void NoiseEngine::updateDerived() noexcept
{
    // Amount 100 % is -6 dB before the per-type trim; the curve is quadratic so the low end is fine-grained.
    amountGain = 0.5f * settings.amount * settings.amount * typeTrim (settings.type);

    // Keeps the level of the right channel constant as Stereo moves between 0 and 1.
    const float s = settings.stereo;
    stereoNormalisation = 1.0f / std::sqrt ((1.0f - s) * (1.0f - s) + s * s);

    // Texture sets how often crackles occur and how deep the VHS wobble is.
    const float texture = settings.texture;
    crackleRate = 2.0f + 60.0f * texture;
    dustRate = 0.5f + 12.0f * texture;
    wobbleDepth = 0.1f + 0.4f * texture;
    staticChance = static_cast<float> ((0.5 + 4.0 * texture) * (0.5 + settings.randomness) / sampleRate);

    // Tone: below 0.5 darkens with a one-pole lowpass, above 0.5 adds high-frequency tilt.
    const float tone = settings.tone;
    toneMode = tone < 0.5f ? 1 : (tone > 0.5f ? 2 : 0);
    brightAmount = 2.0f * (tone - 0.5f);
    const double darkCutoffHz = 800.0 * std::pow (25.0, 2.0 * static_cast<double> (tone));

    for (auto& state : channels)
    {
        state.toneLowpass.setCutoff (sampleRate, toneMode == 1 ? darkCutoffHz : 20000.0);
        state.cutHighpass.setHighpass (sampleRate, settings.lowCutHz);
        state.cutLowpass.setLowpass (sampleRate, settings.highCutHz);
    }
}

void NoiseEngine::onProcess (juce::AudioBuffer<float>& buffer) noexcept
{
    const int numSamples = buffer.getNumSamples();
    float* left = buffer.getWritePointer (0);
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    const bool isHum = settings.type == NoiseType::electricalHum;
    const float stereo = settings.stereo;

    for (int n = 0; n < numSamples; ++n)
    {
        // Follow and Ducking read the level of the dry signal, before the noise is added.
        const float peak = right != nullptr ? juce::jmax (std::abs (left[n]), std::abs (right[n]))
                                            : std::abs (left[n]);
        envelope += (peak > envelope ? attackCoefficient : releaseCoefficient) * (peak - envelope);
        const float level = juce::jmin (1.0f, envelope / fullEffectLevel);
        const float gain = amountGain
                         * ((1.0f - settings.follow) + settings.follow * level)
                         * (1.0f - settings.ducking * level);

        // Mains hum is one shared waveform: both channels hear the same hum.
        float humSample = 0.0f;

        if (isHum)
        {
            const double p = humPhase;
            humSample = static_cast<float> (0.4 * (std::sin (p) + 0.5 * std::sin (2.0 * p)
                                                   + 0.25 * std::sin (3.0 * p) + 0.12 * std::sin (4.0 * p)));

            humPhase += humStep;

            if (humPhase >= juce::MathConstants<double>::twoPi)
                humPhase -= juce::MathConstants<double>::twoPi;
        }

        const float leftNoise = colour (channels[0], generate (channels[0], humSample));

        if (right == nullptr)
        {
            left[n] += gain * leftNoise;
            continue;
        }

        const float rightSource = colour (channels[1], generate (channels[1], humSample));
        const float rightNoise = isHum ? leftNoise
                                       : stereoNormalisation * ((1.0f - stereo) * leftNoise + stereo * rightSource);

        left[n] += gain * leftNoise;
        right[n] += gain * rightNoise;
    }
}

float NoiseEngine::generate (ChannelState& state, float humSample) noexcept
{
    const float white = state.rng.bipolar();

    switch (settings.type)
    {
        case NoiseType::vinylCrackle:
            return 0.2f * pinkNoise (state, white) + crackle (state, crackleRate);

        case NoiseType::vinylSurface:
            return 0.5f * pinkNoise (state, white);

        case NoiseType::cassetteHiss:
            return 0.35f * state.shapeLowpass.process (state.shapeHighpass.process (white));

        case NoiseType::vhsNoise:
        {
            state.wobblePhase += static_cast<float> (juce::MathConstants<double>::twoPi * 0.7 / sampleRate);

            if (state.wobblePhase >= juce::MathConstants<float>::twoPi)
                state.wobblePhase -= juce::MathConstants<float>::twoPi;

            const float wobble = 1.0f - wobbleDepth * (0.5f + 0.5f * std::sin (state.wobblePhase));
            return 0.6f * wobble * state.shapeLowpass.process (state.shapeHighpass.process (white));
        }

        case NoiseType::tapeHiss:
            return 0.35f * state.shapeLowpass.process (state.shapeHighpass.process (white));

        case NoiseType::electricalHum:
            return humSample;

        case NoiseType::studioRoom:
            // Brown noise: a leaky integrator of white noise, which sounds like a quiet room.
            state.brown = (state.brown + 0.02f * white) / 1.02f;
            return 2.8f * state.brown;

        case NoiseType::staticNoise:
            // White noise whose level jumps between random targets, like a static burst.
            if (state.rng.uniform() < staticChance)
                state.staticTarget = 0.2f + 0.8f * state.rng.uniform();

            state.staticLevel += 0.001f * (state.staticTarget - state.staticLevel);
            return state.staticLevel * white;

        case NoiseType::dustCrackle:
            return crackle (state, dustRate);

        case NoiseType::count:
        default:
            return 0.0f;
    }
}

float NoiseEngine::colour (ChannelState& state, float x) noexcept
{
    // Both filters always run so that their states stay current when Tone changes.
    const float dark = state.toneLowpass.process (x);
    const float tilt = state.tiltLowpass.process (x);

    float toned = x;

    if (toneMode == 1)
        toned = dark;
    else if (toneMode == 2)
        toned = x + brightAmount * (x - tilt);

    return state.cutLowpass.process (state.cutHighpass.process (toned));
}

float NoiseEngine::pinkNoise (ChannelState& state, float white) noexcept
{
    // Paul Kellet's economy pink-noise filter: about -3 dB per octave.
    auto& b = state.pinkState;
    b[0] = 0.99886f * b[0] + white * 0.0555179f;
    b[1] = 0.99332f * b[1] + white * 0.0750759f;
    b[2] = 0.96900f * b[2] + white * 0.1538520f;
    b[3] = 0.86650f * b[3] + white * 0.3104856f;
    b[4] = 0.55000f * b[4] + white * 0.5329522f;
    b[5] = -0.7616f * b[5] - white * 0.0168980f;

    const float out = (b[0] + b[1] + b[2] + b[3] + b[4] + b[5] + b[6] + white * 0.5362f) * 0.11f;
    b[6] = white * 0.115926f;
    return out;
}

float NoiseEngine::crackle (ChannelState& state, float ratePerSecond) noexcept
{
    // A crackle starts with probability rate/sampleRate per sample, at a random level and
    // decays in 0.5 to 2.5 ms. Randomness widens the spread of the levels.
    if (state.rng.uniform() < ratePerSecond / static_cast<float> (sampleRate))
    {
        state.burstAmp = std::pow (state.rng.uniform(), 1.0f + 3.0f * settings.randomness);
        state.burstEnv = 1.0f;
        ++state.crackleStarts;

        const float tauSeconds = 0.0005f + 0.002f * state.rng.uniform();
        state.burstDecay = std::exp (-1.0f / (static_cast<float> (sampleRate) * tauSeconds));
    }

    state.burstEnv *= state.burstDecay;
    return state.burstAmp * state.burstEnv * state.rng.bipolar();
}

} // namespace hordak::dsp
