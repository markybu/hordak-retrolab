#pragma once

#include "ModuleBase.h"
#include "ModulationEngine.h"

#include <vector>

namespace hordak::dsp
{

// The choices of the Length control: the length of one wow cycle in beats, used when Sync is on.
// The names are in ParameterLayout.cpp, in the same order.
inline constexpr int wowFlutterLengthCount = 5;

//==============================================================================
// Plain values for wow and flutter. Percentages are fractions (0 to 1).
struct WowFlutterSettings
{
    bool enabled = false;
    bool sync = false;                  // on: the wow follows the tempo, and Length sets its cycle
    int lengthIndex = 1;                // 0 to wowFlutterLengthCount - 1
    float wowDepth = 0.5f;              // the peak pitch change of the wow at full depth (0.6 %)
    float flutterDepth = 0.3f;          // the peak pitch change of the flutter at full depth (0.3 %)
    float flutterRateHz = 9.0f;         // the flutter rate when Sync is off
    double freeWowRateHz = 0.8;         // the wow rate when Sync is off, 0.05 to 10 Hz (the vinyl warp uses 0.4)
    float randomness = 0.5f;            // how much the depth of the wow and the flutter wanders
    float tempoBpm = 120.0f;            // the tempo for Sync. SignalChain replaces it with the host tempo when there is one
    float stereoCorrelation = 1.0f;     // 0 to 1: how much the two sides move together. SignalChain sets it
};

//==============================================================================
// Tape wow and flutter, a ModuleBase. The tape speed changes slowly (wow) and quickly (flutter), so the pitch rises
// and falls. A delay line that swings around a fixed centre does the same: the slope of the delay is the pitch change.
// The centre is the latency the module reports, which keeps the delay from going negative.
//
// Each side has its own depth wander. Stereo correlation mixes a part that both sides share with a part of their
// own: at 100 % the sides move together, at 0 % they move apart.
class WowFlutter final : public ModuleBase
{
public:
    // Real-time safe. Call once per block.
    void setSettings (const WowFlutterSettings& newSettings) noexcept;

    // The rates in use, in Hz. Read by the tests.
    double getWowRateHz() const noexcept { return wowRateHz; }
    double getFlutterRateHz() const noexcept { return flutterRateHz; }

protected:
    void onPrepare() override;
    void onReset() override;
    int computeLatencySamples() const override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    void resetState() noexcept;
    void updateDerived() noexcept;

    WowFlutterSettings settings;
    std::vector<float> lines[2];        // one delay line per side, allocated in onPrepare()
    int lineMask = 0;                   // the line length is a power of two, so the index wraps with a mask
    int writeIndex = 0;
    int centreSamples = 0;
    double wowRateHz = 0.8;
    double flutterRateHz = 9.0;
    double wowPhase = 0.0;              // in cycles, from 0 to 1
    double flutterPhase = 0.0;
    double wowSwingSamples = 0.0;       // the delay swing of the wow, before randomness
    double flutterSwingSamples = 0.0;

    SmoothRandom wowCommonWander;       // the part of the wander that both sides share
    SmoothRandom flutterCommonWander;
    SmoothRandom wowSideWander[2];      // the part that each side has on its own
    SmoothRandom flutterSideWander[2];
};

} // namespace hordak::dsp
