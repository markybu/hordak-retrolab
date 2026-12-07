#pragma once

#include "ModuleBase.h"
#include "ModulationEngine.h"

namespace hordak::dsp
{

//==============================================================================
// Plain values for the tape wear. Percentages are fractions (0 to 1).
struct WearSettings
{
    bool enabled = false;
    float amount = 0.5f;           // Wear: scales everything else in the module
    float freqLoss = 0.5f;         // high-frequency loss: at full, the top falls from 20 kHz towards 3 kHz
    float dropouts = 0.3f;         // random short gaps in the level
    float levelVariation = 0.3f;   // slow level wander, up to 2 dB at full
    float tapeAge = 0.3f;          // a second high-frequency loss, towards 8 kHz, and a small level drop
};

//==============================================================================
// Tape wear, a ModuleBase: the tape ageing as a processor. It has a slow level wander, random dropouts (short
// dips of 5 to 40 ms, with smooth edges), a high-frequency loss that is set by Frequency Loss, and a second loss
// and level drop for Tape Age. At Wear 0 the module passes the signal unchanged.
class TapeWear final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const WearSettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    struct ChannelState
    {
        Rng rng;
        SmoothRandom wander;                // the slow level wander
        OnePoleLowpass freqLowpass;         // Frequency Loss
        OnePoleLowpass ageLowpass;          // Tape Age
        int dropoutRemaining = 0;           // samples left in the current dropout
        int dropoutLength = 1;              // length of the current dropout, in samples
        int dropoutPhase = 0;               // position inside the current dropout
        float dropoutDepth = 0.0f;          // 0 to 1: how far the level falls
    };

    void resetState() noexcept;
    void updateDerived() noexcept;
    float nextDropoutGain (ChannelState& state) noexcept;

    static constexpr double wanderRateHz = 0.2;

    WearSettings settings;
    ChannelState channels[2];
    float levelScale = 0.0f;                // wander to log-level factor
    float ageGain = 1.0f;                   // the level drop of Tape Age
    double dropoutProbability = 0.0;        // per sample
    bool freqActive = false;
    bool ageActive = false;
};

} // namespace hordak::dsp
