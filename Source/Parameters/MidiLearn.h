#pragma once

#include <JuceHeader.h>

#include <atomic>
#include <vector>

#include "Parameters/PluginState.h"

// MIDI learn: which MIDI message drives which parameter. A knob is driven by a controller (a CC number), and a switch by a note:
// a note-on toggles it. A switch is a parameter with two positions, a boolean or a number from 0 to 1 in steps of 1, so a
// parameter never has both kinds. A parameter keeps at most one controller or note, and a controller or note drives at most one
// parameter. A learn takes the next message that fits its parameter, and removes that controller or note from the parameter that
// had it. The assignments are saved with the plugin's state (see PluginState).
//
// The message that completes a learn is only assigned, so a note that learns a switch does not toggle it. A controller that
// learns a knob also moves it, as every controller message does.
//
// Threads: the interface calls every method except handle on the message thread. handle runs on the audio thread. It reads and
// writes only atomics, so it never locks or allocates.
namespace hordak::midi
{

inline constexpr int controllerCount = 128;
inline constexpr int noteCount = 128;

class MidiLearn
{
public:
    // Builds the table of the parameters that MIDI can drive, in the order of the layout. The parameters belong to apvts, so
    // apvts must outlive this object.
    explicit MidiLearn (juce::AudioProcessorValueTreeState& apvts);

    // Audio thread: applies the messages of the block. A controller moves the knob it drives, and a note-on toggles the switch it
    // drives. A message that completes a learn is assigned, as described above. Other messages are ignored.
    void handle (const juce::MidiBuffer& midi) noexcept;

    // The next message that fits the parameter is assigned to it: a controller for a knob, a note-on for a switch. An unknown
    // parameter cancels the learn.
    void start (const juce::String& parameterId);
    void cancel();
    bool isLearning (const juce::String& parameterId) const;
    bool isLearning() const;

    // The controller that drives the knob, or -1 when it has none.
    int getController (const juce::String& parameterId) const;

    // The note that toggles the switch, or -1 when it has none.
    int getNote (const juce::String& parameterId) const;

    // Removes the controller and the note of the parameter.
    void clear (const juce::String& parameterId);
    void clearAll();

    // The controller assignments, in the order of their controllers, for saving.
    std::vector<hordak::state::MidiAssignment> assignments() const;

    // The note assignments, in the order of their notes, for saving.
    std::vector<hordak::state::MidiNoteAssignment> noteAssignments() const;

    // Replace the controller assignments, or the note assignments, and cancel a learn. Entries whose parameter is unknown or of the
    // other kind, or whose controller or note is not 0 to 127, are left out. A parameter that appears twice keeps its last entry.
    void setAssignments (const std::vector<hordak::state::MidiAssignment>& newAssignments);
    void setNoteAssignments (const std::vector<hordak::state::MidiNoteAssignment>& newAssignments);

private:
    int parameterIndexOf (const juce::String& parameterId) const;
    bool isSwitch (int index) const;

    // The parameters that MIDI can drive, in the order of the layout, with their pointers and their kind. Built once in the
    // constructor, so the audio thread reads them without a lock.
    std::vector<juce::String> parameterIds;
    std::vector<juce::RangedAudioParameter*> midiParameters;
    std::vector<bool> switches;                             // true for a switch, false for a knob

    std::atomic<int> learningIndex { -1 };                  // the parameter waiting for a message, or -1
    std::atomic<int> controllerTargets[controllerCount];    // for each controller, the knob's index, or -1
    std::atomic<int> noteTargets[noteCount];                // for each note, the switch's index, or -1

    JUCE_DECLARE_NON_COPYABLE (MidiLearn)
};

} // namespace hordak::midi
