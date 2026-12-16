#pragma once

#include "ModuleBase.h"

#include <vector>

namespace hordak::dsp
{

// The three echo characters, in the order of the Type list. 60s is one tape head, bright and steady. 70s adds a second head at half
// the time, which is darker and more worn. Dub feeds the repeats back much further and loses the lows in every pass.
enum class TapeDelayType : int
{
    sixties = 0,
    seventies,
    dub,
    count
};

// The number of note values the Sync choice offers: 1/16, 1/8, 1/8 dotted, 1/4, 1/4 dotted and 1/2.
inline constexpr int tapeDelayDivisionCount = 6;

struct TapeDelaySettings
{
    bool enabled = false;               // the module's switch: on starts the echo, off stops it
    TapeDelayType type = TapeDelayType::sixties;
    float timeMs = 320.0f;              // 20 to 1000 ms; used when Sync is off
    bool sync = false;                  // the time is a note value of the tempo
    int divisionIndex = 3;              // 0 to 5: the note value of Sync, in the order above
    float feedback = 0.35f;             // 0 to 1: the repeats; the type sets how far they can go, and they always decay
    float tone = 0.6f;                  // 0 to 1: how dark the repeats are, a lowpass on a log scale; the type sets the range
    float wobble = 0.2f;                // 0 to 1: the speed wobble of the tape in the delay line
    float drive = 0.25f;                // 0 to 1: how hard the repeats are pushed into saturation
    float mix = 0.35f;                  // 0 to 1: the level of the echoes over the dry signal
    double tempoBpm = 120.0;            // the tempo for Sync. SignalChain puts the host tempo here, or 120 when there is none
};

//==============================================================================
// Tape and vintage echo. The input is written into a delay line with the repeats fed back into it, and the echoes are read from it
// a time behind. The time glides when it changes, as a tape head does, and the tape's wobble moves the time a little all the time.
//
// The repeats are filtered and saturated before they go back in, so the loop cannot grow: the feedback is below one for every type,
// and the filters and the saturation never add level. The second head of the 70s type is taken from the line but not fed back,
// so it cannot make the loop louder either.
//
// The latency is zero: the echoes come after the dry sound, and nothing is held back to line them up.
class TapeDelay final : public ModuleBase
{
public:
    // Real-time safe. Call once per block. Turning the module on clears the line, so that old repeats do not come back.
    void setSettings (const TapeDelaySettings& newSettings) noexcept;

protected:
    void onPrepare() override;
    void onReset() override;
    void onProcess (juce::AudioBuffer<float>& buffer) noexcept override;

private:
    void clearLines() noexcept;

    std::vector<std::vector<float>> lines;    // one delay line per channel, sized for the longest time
    std::vector<float> toneStates;            // the lowpass in the loop, per channel
    std::vector<float> lowStates;             // the lowcut in the loop, per channel
    int writeIndex = 0;
    bool haveSettings = false;                // set by the first call, so that the first time is taken at once

    // The settings, as the processing uses them.
    double secondRatio = 0.0;                 // the second head's time as a fraction of the first; 0 when there is none
    float secondLevel = 0.0f;                 // the second head's level in the output
    double feedbackTarget = 0.0;              // the feedback, already scaled by the type
    double mixTarget = 0.0;
    double targetDelay = 1.0;                 // in samples
    double wobbleDepth = 0.0;                 // the most the time moves, as a fraction of it
    double lfoStep = 0.0;                     // the phase added per sample, in radians
    double toneCoefficient = 1.0;             // the lowpass in the loop, as a one-pole coefficient
    double lowCutCoefficient = 0.0;           // the lowcut in the loop, as a one-pole coefficient
    double driveAmount = 1.0;                 // the gain before the saturation; 1 is no drive

    // The state the processing moves.
    double currentDelay = 1.0;                // in samples; glides to the target
    double feedbackNow = 0.0;
    double mixNow = 0.0;
    double lfoPhase = 0.0;
    double glideCoefficient = 1.0;
    double smoothCoefficient = 1.0;
};

} // namespace hordak::dsp
