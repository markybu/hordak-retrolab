#pragma once

#include <array>
#include <cmath>

namespace hordak::dsp
{

// The turntable speeds the vinyl section offers, in the order of the vinylRPM choices.
inline constexpr std::array<int, 3> vinylRpmChoices { 33, 45, 78 };

// The spin-down is a tape stop, in bars of the host tempo (vinylSpinLength). Its default, two bars, takes 4 s at 120 BPM, and its
// restart takes 0.5 s (TapeStop.h). The turntable on the screen takes the same times. At or above the trigger, the turntable stops.
inline constexpr int vinylSpinLengthDefault = 2;
inline constexpr float vinylSpinTrigger = 0.5f;

// The vinyl section (phase 5): the surface, the record and the playback. Each field matches one parameter, named in
// brackets. The units are the parameter's own: fractions from 0 to 1, a year, an RPM value and decibels.
struct VinylSettings
{
    float mechanicalNoise = 0.0f;  // 0 to 1: rumble and surface ticks from the platter and the arm (vinylMechNoise)
    float electricalNoise = 0.0f;  // 0 to 1: hum and hiss of the playback chain (vinylElecNoise)
    float wear = 0.0f;             // 0 to 1: groove wear, high-frequency loss and surface noise (vinylWear)
    float dust = 0.0f;             // 0 to 1: density and level of the crackles (vinylDust)
    float scratch = 0.0f;          // 0 to 1: scratches, repeated clicks and short bursts (vinylScratch)
    float warp = 0.0f;             // 0 to 1: slow speed wobble at 0.1 to 0.5 Hz (vinylWarp)
    int year = 2020;               // 1920 to 2020: the pressing year, sets the bandwidth and the noise floor (vinylYear)
    int rpm = 33;                  // 33, 45 or 78: the turntable speed (vinylRPM)
    float spinDown = 0.0f;         // a trigger: above one half the turntable stops, below it spins up (vinylSpinDown)
    float stereo = 0.0f;           // 0 to 1: groove crosstalk between the channels (vinylStereo)
    float inputGainDb = 0.0f;      // -24 to +24 dB, before the vinyl section (vinylInGain)
    float outputGainDb = 0.0f;     // -24 to +24 dB, after the vinyl section (vinylOutGain)
    int spinLength = vinylSpinLengthDefault;   // 0 to 5: the spin-down's length in bars, as the tape stop's choice (vinylSpinLength)
    double spinTempoBpm = 120.0;               // the tempo that sets that length: the host tempo, or 120 BPM when there is none

    // True when every control is at its default, so that the vinyl section changes nothing.
    bool isDefault() const noexcept
    {
        return mechanicalNoise <= 0.0f && electricalNoise <= 0.0f && wear <= 0.0f && dust <= 0.0f
               && scratch <= 0.0f && warp <= 0.0f && year == 2020 && rpm == 33 && spinDown <= 0.5f
               && stereo <= 0.0f && std::abs (inputGainDb) < 0.001f && std::abs (outputGainDb) < 0.001f;
    }
};

} // namespace hordak::dsp
