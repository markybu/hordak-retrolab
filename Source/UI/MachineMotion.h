#pragma once

#include <algorithm>
#include <cmath>
#include <utility>

#include "../DSP/TapeStop.h"
#include "../DSP/VinylSettings.h"

namespace hordak::ui::machine
{

// The motion of the VINYL machine: the reels, the platter, the tonearm and the tape counter. It is only what the screen shows.
// The machine reads the switches and the host tempo, as the DSP does, and turns its parts on the same curves and times, so the
// picture follows the sound. Nothing here reaches the audio. The arithmetic is kept apart from the painting, so the tests can
// check it without a window.

constexpr double pi = 3.14159265358979323846;
constexpr double twoPi = 2.0 * pi;

// The reels turn at these speeds at full tape speed, in turns a second. The supply roll is the larger, so at the same tape speed
// it turns more slowly: its radius is 1 and the takeup roll's is 0.72, and 0.42 x 1 = 0.58 x 0.72 carries the tape at one speed.
constexpr double supplyTurnsPerSecond = 0.42;
constexpr double takeupTurnsPerSecond = 0.58;

// The tonearm moves to the record, or back to its rest, with this time constant in seconds. It stops when it is within 1e-4 of
// its end, so that the screen stops redrawing it.
constexpr double armTimeConstant = 0.3;

// An angle folded into the range from minus pi to pi.
inline double wrapPi (double angle) noexcept
{
    auto folded = std::fmod (angle + pi, twoPi);

    if (folded < 0.0)
        folded += twoPi;

    return folded - pi;
}

//==============================================================================
// A speed that moves from one value to another over a time, on the cosine curve that TapeStop uses: slowest at its ends and
// fastest in the middle. A ramp starts from the speed the machine has, so a restart that comes before a stop has finished
// begins where the stop left off.
class SpeedRamp
{
public:
    // Sets the speed at once, with no ramp.
    void jumpTo (double value) noexcept
    {
        speed = value;
        ramping = false;
    }

    // Starts a ramp to the target. The time is taken now and kept to the end, as TapeStop keeps the length of a stop.
    void rampTo (double newTarget, double seconds) noexcept
    {
        from = speed;
        to = newTarget;
        length = std::max (seconds, minLength);
        elapsed = 0.0;
        ramping = true;
    }

    // Moves the ramp on by a time, in seconds.
    void advance (double dt) noexcept
    {
        if (! ramping)
            return;

        elapsed += dt;

        if (elapsed >= length)
        {
            speed = to;
            ramping = false;
            return;
        }

        const auto fraction = elapsed / length;
        speed = from + (to - from) * 0.5 * (1.0 - std::cos (pi * fraction));
    }

    double getSpeed() const noexcept { return speed; }
    bool isRamping() const noexcept { return ramping; }

private:
    static constexpr double minLength = 1.0e-6;

    double speed = 1.0;
    double from = 1.0;
    double to = 1.0;
    double length = 1.0;
    double elapsed = 0.0;
    bool ramping = false;
};

//==============================================================================
// The switches and values that the machine reads each time it moves on.
struct Inputs
{
    bool spinDown = false;       // the RECORD's Spin Down switch: on stops the turntable and the reels
    int rpm = 33;                // the turntable's speed: 33, 45 or 78
    bool tapeStop = false;       // the TAPE STOP switch: on stops the reels and the turntable
    int tapeStopLength = 3;      // the TAPE STOP length choice
    int spinLengthIndex = 2;     // the Spin Down length choice, in bars of the host tempo (vinylSpinLength)
    double hostTempoBpm = 0.0;   // the host tempo, or 0 when the host gives none
};

// What the machine shows at one moment.
struct Readout
{
    double platterAngle = 0.0;   // radians, turning clockwise on the screen
    double supplyAngle = 0.0;    // radians; the supply roll turns counter-clockwise, as the tape runs to the right
    double takeupAngle = 0.0;    // radians; the takeup roll turns clockwise
    double armPosition = 0.0;    // 0 for the tonearm at its rest, 1 for it on the record
    double counterSeconds = 0.0; // the tape counter, in seconds
    int rpm = 33;                // the speed the platter's label shows
};

//==============================================================================
// The machine's motion. update moves it on by a time, reading the inputs as they are then.
//
// Either switch stops the whole machine on the screen: Spin Down brakes the turntable and TAPE STOP brakes the reels, and each
// one brakes the other part too, so that the picture reacts to the switch that is on. A stop takes the length of the switch that
// is on, or the shorter of the two when both are on; a restart takes half a second. The sound keeps its own timing, and the
// picture only shows the switches.
class Motion
{
public:
    // Moves the machine on by dt seconds. Returns true when anything on the screen has changed, so that the painting is only
    // done when it has to be. The first call sets the machine to the switches as they are, with no ramp.
    bool update (const Inputs& inputs, double dt) noexcept
    {
        const auto step = std::max (0.0, dt);
        auto changed = std::exchange (counterReset, false);
        const auto stopWanted = inputs.spinDown || inputs.tapeStop;

        if (! started)
        {
            started = true;
            stopEngaged = stopWanted;

            if (stopEngaged)
                stopSeconds = stopLengthFor (inputs);

            platter.jumpTo (stopEngaged ? 0.0 : 1.0);
            reels.jumpTo (stopEngaged ? 0.0 : 1.0);
            arm = stopEngaged ? 0.0 : 1.0;
            shownRpm = inputs.rpm;
            changed = true;
        }

        if (stopWanted != stopEngaged)
        {
            stopEngaged = stopWanted;
            changed = true;

            if (stopEngaged)
            {
                // The length is taken when the stop starts, as the tape takes it.
                stopSeconds = stopLengthFor (inputs);
                platter.rampTo (0.0, stopSeconds);
                reels.rampTo (0.0, stopSeconds);
            }
            else
            {
                const auto restartSeconds = std::min (hordak::dsp::tapeStopRestartSeconds, stopSeconds);
                platter.rampTo (1.0, restartSeconds);
                reels.rampTo (1.0, restartSeconds);
            }
        }

        if (inputs.rpm != shownRpm)
        {
            shownRpm = inputs.rpm;
            changed = true;
        }

        const auto platterBefore = platter.getSpeed();
        const auto reelsBefore = reels.getSpeed();
        platter.advance (step);
        reels.advance (step);

        // The speeds averaged over the step. For a step this short the average is close to the curve's own, so the angles
        // and the counter follow the curve.
        const auto platterSpeed = 0.5 * (platterBefore + platter.getSpeed());
        const auto reelSpeed = 0.5 * (reelsBefore + reels.getSpeed());

        platterAngle = std::fmod (platterAngle + twoPi * (static_cast<double> (inputs.rpm) / 60.0) * platterSpeed * step, twoPi);
        supplyAngle = std::fmod (supplyAngle - twoPi * supplyTurnsPerSecond * reelSpeed * step, twoPi);
        takeupAngle = std::fmod (takeupAngle + twoPi * takeupTurnsPerSecond * reelSpeed * step, twoPi);

        // The counter counts the tape's travel: it runs only while the tape moves.
        counter += reelSpeed * step;

        // The tonearm comes off the record when the machine stops, and goes back on when it starts again.
        const auto armTarget = stopEngaged ? 0.0 : 1.0;
        const auto armBefore = arm;
        arm += (armTarget - arm) * (1.0 - std::exp (-step / armTimeConstant));

        if (std::abs (armTarget - arm) < 1.0e-4)
            arm = armTarget;

        const auto armMoved = std::abs (arm - armBefore) > 0.0;
        const auto turning = platterSpeed > 0.0 || reelSpeed > 0.0 || platter.isRamping() || reels.isRamping();

        return changed || turning || armMoved;
    }

    // Sets the counter to zero. The next update shows it, even when the tape is stopped.
    void resetCounter() noexcept
    {
        counter = 0.0;
        counterReset = true;
    }

    Readout readout() const noexcept
    {
        Readout out;
        out.platterAngle = platterAngle;
        out.supplyAngle = supplyAngle;
        out.takeupAngle = takeupAngle;
        out.armPosition = arm;
        out.counterSeconds = counter;
        out.rpm = shownRpm;
        return out;
    }

private:
    // The length of the stop that the switches which are on start: Spin Down's length, TAPE STOP's length, or the shorter of the
    // two when both are on. It is zero when neither is on, which does not happen when a stop starts.
    static double stopLengthFor (const Inputs& inputs) noexcept
    {
        auto seconds = 0.0;

        if (inputs.spinDown)
            seconds = hordak::dsp::tapeStopSeconds (inputs.spinLengthIndex, inputs.hostTempoBpm);

        if (inputs.tapeStop)
        {
            const auto tapeSeconds = hordak::dsp::tapeStopSeconds (inputs.tapeStopLength, inputs.hostTempoBpm);
            seconds = inputs.spinDown ? std::min (seconds, tapeSeconds) : tapeSeconds;
        }

        return seconds;
    }

    SpeedRamp platter;
    SpeedRamp reels;

    bool started = false;
    bool stopEngaged = false;
    bool counterReset = false;

    double stopSeconds = 4.0;   // the length of the stop in progress, or of the last one

    double platterAngle = 0.0;
    double supplyAngle = 0.0;
    double takeupAngle = 0.0;
    double arm = 0.0;
    double counter = 0.0;
    int shownRpm = 33;
};

} // namespace hordak::ui::machine
