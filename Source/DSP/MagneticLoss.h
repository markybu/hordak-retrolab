#pragma once

#include "ModuleBase.h"
#include "ModulationEngine.h"

namespace hordak::dsp
{

//==============================================================================
// Plain values for the magnetic loss. Percentages are fractions (0 to 1).
struct MagneticLossSettings
{
    bool enabled = false;
    float wear = 0.3f;          // head-gap wear: a dip of up to 4 dB in the middle band, at 2.5 kHz
    float dropout = 0.3f;       // how often the dropouts happen: up to 3 a second at full
    float loss = 0.3f;          // level loss: up to 6 dB at full
    float degrade = 0.3f;       // print-through: a faint, dulled copy of the signal 0.6 s later, up to -34 dB
    float randomness = 0.5f;    // spread of the dropouts' lengths (1 to 19 ms) and depths
    float volume = 0.3f;        // volume instability: a random level wander of up to 1.5 dB
    float hfLoss = 0.2f;        // high-frequency loss: the top falls from 20 kHz towards 3 kHz
    float intensity = 0.5f;     // depth of the dropouts: at full, the centre of a dip falls to silence
};

//==============================================================================
// Magnetic loss, a ModuleBase: the losses of magnetic recording as a processor. Each channel has a head-gap dip
// in the middle band (Wear), a level loss (Loss), a print-through copy of the signal (Degrade), a high-frequency
// loss (HF Loss), a random level wander (Volume) and short dropouts (Dropout sets how often, Intensity how deep,
// Randomness the spread). Each channel has its own random sources. The module adds no latency, and at all zero
// it passes the signal unchanged.
class MagneticLoss final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const MagneticLossSettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    struct ChannelState
    {
        Rng rng;
        SmoothRandom wander;            // the volume instability
        Biquad wearPeak;                // the head-gap dip
        Biquad hfLowpass;               // the high-frequency loss
        OnePoleLowpass echoLowpass;     // the print-through is dulled, as it is on the tape
        std::vector<float> echoRing;    // the print-through delay line, 0.6 s long
        int echoIndex = 0;
        int dipRemaining = 0;           // samples left in the current dropout
        int dipLength = 1;              // length of the current dropout, in samples
        int dipPhase = 0;               // position inside the current dropout
        float dipDepth = 0.0f;          // 0 to 1: how far the level falls at the centre of the dip
    };

    void resetState() noexcept;
    void updateDerived() noexcept;
    float nextDropoutGain (ChannelState& state) noexcept;

    static constexpr double wanderRateHz = 3.0;
    static constexpr double echoDelaySeconds = 0.6;

    MagneticLossSettings settings;
    ChannelState channels[2];
    float lossGain = 1.0f;
    float echoGain = 0.0f;
    float volumeScale = 0.0f;           // the wander as a log-level factor
    double dipProbability = 0.0;        // per sample
    bool wearActive = false;
    bool hfActive = false;
    bool volumeActive = false;
    bool echoActive = false;
};

} // namespace hordak::dsp
