#pragma once

#include "DspCommon.h"

#include <vector>

namespace hordak::dsp
{

// The choices of the Length control, in the order of the master specification. The names are in ParameterLayout.cpp.
inline constexpr int tapeStopLengthCount = 6;

// A restart takes this long, or the length of the stop when that is shorter. VinylEngine's spin-down restarts the same way.
inline constexpr double tapeStopRestartSeconds = 0.5;

//==============================================================================
// Plain values for the tape stop. SignalChain fills the tempo from the host, or 120 BPM when the host gives none.
struct TapeStopSettings
{
    bool engaged = false;       // the module's switch: on starts the stop, off starts the restart
    int lengthIndex = 3;        // 0 to 5: 8, 4, 2, 1, 1/2 and 1/4 bars
    double tempoBpm = 120.0;    // the tempo that sets the length of the stop, in bars
};

// The length of a stop, in seconds, for a length choice and a tempo. It is the figure TapeStop takes when a stop starts: the
// tempo is kept between 60 and 300 BPM, and a tempo of zero or less (the host gives none) is taken as 120 BPM. The interface
// uses it too, so the reels and the turntable stop in the time the sound does.
double tapeStopSeconds (int lengthIndex, double tempoBpm) noexcept;

//==============================================================================
// Tape stop: the playback slows to a halt and the pitch falls with it, then the tape restarts.
//
// The input is written into a ring buffer all the time, and the output is read from it at the tape speed. At speed 1
// the read point sits a fixed distance behind the write point, which is the latency reported (2 ms). While the tape
// slows down, the read point falls further behind, so the output lags the input. A restart brings the speed back up,
// and at its end the read point catches up with the input at once, in a 20 ms crossfade.
//
// The speed follows a cosine curve, so the deceleration is smooth. The output is faded only below 10 % speed, where
// the tape has effectively stopped. Above that, the change is only in speed and pitch.
//
// It is not a ModuleBase: ModuleBase does not run a module while its switch is off, and the restart needs the module
// to keep running after the switch goes off.
class TapeStop final
{
public:
    // Allocates. Not real-time safe. Call from prepareToPlay.
    void prepare (double newSampleRate, int newMaxBlockSize, int newNumChannels);

    // Clears the buffer and puts the tape at rest. Not real-time safe.
    void reset();

    // Real-time safe. Call once per block. A change of the switch starts a stop or a restart; the length and
    // the tempo are taken at that moment and kept until the next change.
    void setSettings (const TapeStopSettings& newSettings) noexcept;

    // Real-time safe. Processes the buffer in place.
    void process (juce::AudioBuffer<float>& buffer) noexcept;

    // The latency reported, in samples. It stays the same while the tape is stopped or restarting.
    int getLatencySamples() const noexcept { return latencySamples; }

    // The speed the next sample will use: 1 at rest, 0 when stopped. Read by the tests.
    double getSpeed() const noexcept { return speed; }

    // How far the read point is behind the write point, in samples. Read by the tests.
    double getLag() const noexcept { return lag; }

private:
    void startRamp (double target, double seconds) noexcept;
    void beginCrossfade (double targetLag) noexcept;

    double sampleRate = 44100.0;
    int numChannels = 2;
    int latencySamples = 0;
    double restLag = 0.0;               // the latency, in samples, as a lag
    int capacity = 0;                   // samples per channel in the ring buffer
    double relocateAt = 0.0;            // the lag at which the read point is moved back, at any speed (see the .cpp)
    double quietRelocateAt = 0.0;       // the lag at which it is moved back while the tape is nearly stopped
    double spareLag = 0.0;              // room kept between a moved read point and relocateAt, in samples
    std::vector<float> lines[2];        // one ring buffer per channel
    int writeIndex = 0;

    bool engaged = false;               // the switch, as last set
    double stopSeconds = 2.0;           // the length latched when the stop started
    double lag = 0.0;                   // how far the read point is behind the write point
    double stopLag = 0.0;               // the lag at the moment the last stop finished

    double speed = 1.0;                 // the speed of the next sample
    double rampStart = 1.0;
    double rampTarget = 1.0;
    int rampLength = 1;                 // in samples
    int rampPos = 0;
    bool rampActive = false;

    bool catching = false;              // a crossfade between two read points is running
    double catchLag = 0.0;              // the lag the crossfade moves to
    int catchPos = 0;
    int catchLength = 1;
};

} // namespace hordak::dsp
