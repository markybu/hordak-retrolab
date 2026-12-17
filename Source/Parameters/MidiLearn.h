#pragma once

#include <JuceHeader.h>

#include <atomic>
#include <vector>

#include "Parameters/PluginState.h"

// MIDI learn: which MIDI controller (a CC number) drives which parameter. A parameter keeps at most one controller, and a
// controller drives at most one parameter. A learn that takes a controller removes it from the parameter that had it. The
// assignments are saved with the plugin's state (see PluginState).
//
// Threads: the interface calls every method except handle on the message thread. handle runs on the audio thread. It reads and
// writes only atomics, so it never locks or allocates.
namespace hordak::midi
{

inline constexpr int controllerCount = 128;

class MidiLearn
{
public:
    // Builds the table of the parameters that a controller can drive, in the order of the layout. The parameters belong to
    // apvts, so apvts must outlive this object.
    explicit MidiLearn (juce::AudioProcessorValueTreeState& apvts);

    // Audio thread: applies the controller messages of the block to their parameters. A message that completes a learn is
    // assigned first, and then it moves its parameter like any other controller message. Other messages are ignored.
    void handle (const juce::MidiBuffer& midi) noexcept;

    // The next controller message is assigned to the parameter. An unknown parameter cancels the learn.
    void start (const juce::String& parameterId);
    void cancel();
    bool isLearning (const juce::String& parameterId) const;
    bool isLearning() const;

    // The controller that drives the parameter, or -1 when it has none.
    int getController (const juce::String& parameterId) const;
    void clear (const juce::String& parameterId);
    void clearAll();

    // The assignments in the order of their controllers, for saving.
    std::vector<hordak::state::MidiAssignment> assignments() const;

    // Replaces every assignment and cancels a learn. Entries whose parameter is unknown, or whose controller is not 0 to 127,
    // are left out.
    void setAssignments (const std::vector<hordak::state::MidiAssignment>& newAssignments);

private:
    int parameterIndexOf (const juce::String& parameterId) const;

    // The parameters that a controller can drive, in the order of the layout, with their pointers. Built once in the
    // constructor, so the audio thread reads them without a lock.
    std::vector<juce::String> parameterIds;
    std::vector<juce::RangedAudioParameter*> midiParameters;

    std::atomic<int> learningIndex { -1 };                  // the parameter waiting for a controller, or -1
    std::atomic<int> controllerTargets[controllerCount];    // for each controller, the parameter index, or -1

    JUCE_DECLARE_NON_COPYABLE (MidiLearn)
};

} // namespace hordak::midi
