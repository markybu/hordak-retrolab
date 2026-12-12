#pragma once

#include "ModuleBase.h"

namespace hordak::dsp
{

//==============================================================================
// The nine noise types of the master specification, in the order of its type list.
enum class NoiseType : int
{
    vinylCrackle = 0,
    vinylSurface,
    cassetteHiss,
    vhsNoise,
    tapeHiss,
    electricalHum,
    studioRoom,
    staticNoise,
    dustCrackle,
    count
};

//==============================================================================
// Plain values for the noise module. Percentages are fractions here (0 to 1).
struct NoiseSettings
{
    bool enabled = false;
    NoiseType type = NoiseType::vinylCrackle;
    bool afterOutputGain = false;   // routing: false = Pre, true = Post
    float amount = 0.5f;
    float tone = 0.5f;              // 0.5 is flat; below darkens, above brightens
    float highCutHz = 20000.0f;
    float lowCutHz = 20.0f;
    float stereo = 1.0f;            // 0 = identical channels, 1 = independent channels
    float follow = 0.0f;            // 0 = constant level, 1 = noise follows the input level
    float ducking = 0.0f;           // 0 = no ducking, 1 = noise removed under loud input
    float texture = 0.5f;           // crackle density and wobble depth
    float randomness = 0.5f;        // spread of crackle levels and static bursts
};

//==============================================================================
// Noise generator, added to the signal. Everything is generated here; no samples are
// loaded. It is a ModuleBase, so ON/OFF crossfades like the other modules.
class NoiseEngine final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const NoiseSettings& newSettings) noexcept;

    // The number of crackle bursts the left channel has started since the last reset. Each burst is counted once, when it
    // starts, so the tests can measure the click density without a threshold. The DSP does not read it.
    int getCrackleStarts() const noexcept { return channels[0].crackleStarts; }

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    struct ChannelState
    {
        Rng rng;
        float pinkState[7] {};
        float brown = 0.0f;
        float burstAmp = 0.0f;
        float burstEnv = 0.0f;
        float burstDecay = 0.0f;
        float staticLevel = 0.0f;
        float staticTarget = 0.0f;
        float wobblePhase = 0.0f;
        int crackleStarts = 0;
        OnePoleLowpass toneLowpass;
        OnePoleLowpass tiltLowpass;
        Biquad shapeHighpass;
        Biquad shapeLowpass;
        Biquad cutHighpass;
        Biquad cutLowpass;
    };

    void resetState() noexcept;
    void configureShaping (NoiseType newType) noexcept;
    void updateDerived() noexcept;
    float generate (ChannelState& state, float humSample) noexcept;
    float colour (ChannelState& state, float x) noexcept;
    float pinkNoise (ChannelState& state, float white) noexcept;
    float crackle (ChannelState& state, float ratePerSecond) noexcept;

    NoiseSettings settings;
    ChannelState channels[2];

    double humPhase = 0.0;
    double humStep = 0.0;
    float attackCoefficient = 0.0f;
    float releaseCoefficient = 0.0f;
    float envelope = 0.0f;
    float amountGain = 0.0f;
    float stereoNormalisation = 1.0f;
    float crackleRate = 0.0f;
    float dustRate = 0.0f;
    float staticChance = 0.0f;
    float wobbleDepth = 0.0f;
    float brightAmount = 0.0f;
    int toneMode = 0;               // 0 flat, 1 dark, 2 bright
};

} // namespace hordak::dsp
