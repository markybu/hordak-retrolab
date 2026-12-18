#pragma once

#include <JuceHeader.h>

namespace hordak::ui
{

// What a control's right-click menu asks of the plugin. The editor implements it through the processor; the tests use a stub.
// A knob learns a controller and a switch learns a note, so the same learn serves both.
class MidiLearnTarget
{
public:
    virtual ~MidiLearnTarget() = default;
    virtual void startMidiLearn (const juce::String& parameterId) = 0;
    virtual void cancelMidiLearn() = 0;
    virtual bool isMidiLearning (const juce::String& parameterId) const = 0;
    virtual int getMidiController (const juce::String& parameterId) const = 0;   // -1 when none
    virtual int getMidiNote (const juce::String& parameterId) const = 0;         // -1 when none
    virtual void clearMidiAssignment (const juce::String& parameterId) = 0;
};

// The tooltip of a switch: the learn in progress, or the note that toggles the switch. Empty when it has neither.
inline juce::String switchMidiTooltip (const MidiLearnTarget& midi, const juce::String& parameterId)
{
    if (midi.isMidiLearning (parameterId))
        return "MIDI Learn: press a pad or key";

    const auto note = midi.getMidiNote (parameterId);
    return note >= 0 ? "MIDI note " + juce::MidiMessage::getMidiNoteName (note, true, true, 3) : juce::String();
}

// The right-click menu of a switch: learn its note, cancel the learn, or clear the note. The menu shows the note the switch has.
inline void showSwitchMidiMenu (juce::Component& owner, MidiLearnTarget& midi, const juce::String& parameterId)
{
    const auto note = midi.getMidiNote (parameterId);
    const auto learning = midi.isMidiLearning (parameterId);

    juce::PopupMenu menu;
    menu.addItem (1, learning ? "Cancel MIDI Learn" : "MIDI Learn");
    menu.addItem (2, "Clear MIDI", note >= 0);
    menu.addSeparator();
    menu.addItem (3, note >= 0 ? "Mapped to note " + juce::MidiMessage::getMidiNoteName (note, true, true, 3) : "No note assigned", false, false);

    juce::Component::SafePointer<juce::Component> safeOwner (&owner);
    auto* target = &midi;

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&owner), [safeOwner, target, parameterId] (int result)
    {
        if (safeOwner == nullptr)
            return;

        if (result == 1)
        {
            if (target->isMidiLearning (parameterId))
                target->cancelMidiLearn();
            else
                target->startMidiLearn (parameterId);
        }
        else if (result == 2)
        {
            target->clearMidiAssignment (parameterId);
        }
    });
}

} // namespace hordak::ui
