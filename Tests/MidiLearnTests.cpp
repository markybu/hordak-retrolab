// Unit tests for the MIDI learn (phases 6 and 7). A learn takes the next controller message for a knob, or the next note-on for a
// switch. A controller moves a knob, a note-on toggles a switch, and a learn takes a controller or a note away from the parameter
// that had it. The assignments are saved and loaded. The learn is tested on its own, with a stub host, because the processor is
// not linked into the test program.

#include <JuceHeader.h>

#include <cmath>
#include <vector>

#include "Parameters/MidiLearn.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"
#include "Parameters/PluginState.h"

namespace
{

using namespace hordak::params;

// Minimal processor, only so that an AudioProcessorValueTreeState can be created.
class MidiTestHost final : public juce::AudioProcessor
{
public:
    const juce::String getName() const override { return "MIDI test host"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    using juce::AudioProcessor::processBlock;
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
};

// The plugin's parameters, and a MIDI learn that reads them. No processor is needed.
struct MidiRig
{
    MidiTestHost host;
    juce::AudioProcessorValueTreeState apvts { host, nullptr, "PARAMETERS", hordak::params::createLayout() };
    hordak::midi::MidiLearn learn { apvts };
};

bool nearlyEqual (float a, float b, float tolerance = 1.0e-3f)
{
    return std::abs (a - b) <= tolerance;
}

// Sets a parameter from its plain value, as a host or the editor would.
void setPlain (juce::AudioProcessorValueTreeState& apvts, const char* parameterId, float plainValue)
{
    if (auto* parameter = apvts.getParameter (parameterId))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
}

float plainOf (juce::AudioProcessorValueTreeState& apvts, const char* parameterId)
{
    return apvts.getRawParameterValue (parameterId)->load();
}

// One controller message on channel 1, as a controller sends it.
void sendController (hordak::midi::MidiLearn& learn, int controller, int value)
{
    juce::MidiBuffer buffer;
    buffer.addEvent (juce::MidiMessage::controllerEvent (1, controller, value), 0);
    learn.handle (buffer);
}

// A note on, which a learn must not take.
void sendNoteOn (hordak::midi::MidiLearn& learn, int note)
{
    juce::MidiBuffer buffer;
    buffer.addEvent (juce::MidiMessage::noteOn (1, note, static_cast<juce::uint8> (100)), 0);
    learn.handle (buffer);
}

bool sameAssignments (const std::vector<hordak::state::MidiAssignment>& a, const std::vector<hordak::state::MidiAssignment>& b)
{
    if (a.size() != b.size())
        return false;

    for (size_t i = 0; i < a.size(); ++i)
        if (a[i].controller != b[i].controller || a[i].parameterId != b[i].parameterId)
            return false;

    return true;
}

bool sameNoteAssignments (const std::vector<hordak::state::MidiNoteAssignment>& a, const std::vector<hordak::state::MidiNoteAssignment>& b)
{
    if (a.size() != b.size())
        return false;

    for (size_t i = 0; i < a.size(); ++i)
        if (a[i].note != b[i].note || a[i].parameterId != b[i].parameterId)
            return false;

    return true;
}

class MidiLearnTests final : public juce::UnitTest
{
public:
    MidiLearnTests() : juce::UnitTest ("MIDI learn") {}

    void runTest() override
    {
        beginTest ("TestMidi_NothingAssignedAtStart");
        {
            MidiRig rig;

            expect (! rig.learn.isLearning(), "no learn runs at start");
            expect (rig.learn.getController (id::vinylWear) == -1, "a parameter has no controller at start");
            expect (rig.learn.assignments().empty(), "there are no assignments at start");
        }

        beginTest ("TestMidi_LearnTakesNextController");
        {
            MidiRig rig;

            rig.learn.start (id::vinylWear);
            expect (rig.learn.isLearning (id::vinylWear) && rig.learn.isLearning(), "the learn waits for a controller");

            sendController (rig.learn, 7, 127);

            expect (! rig.learn.isLearning(), "the controller ends the learn");
            expect (rig.learn.getController (id::vinylWear) == 7, "CC 7 drives the wear");
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylWear), 1.0f), "the learn message moves the parameter to its value");

            const std::vector<hordak::state::MidiAssignment> expected { { 7, id::vinylWear } };
            expect (sameAssignments (rig.learn.assignments(), expected), "the assignment is listed");
        }

        beginTest ("TestMidi_LaterControllerMovesParameter");
        {
            MidiRig rig;

            rig.learn.start (id::vinylWear);
            sendController (rig.learn, 7, 127);

            sendController (rig.learn, 7, 0);
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylWear), 0.0f), "CC 7 at 0 moves the wear to the start of its range");

            sendController (rig.learn, 7, 64);
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylWear), 64.0f / 127.0f, 2.0e-3f), "CC 7 at 64 moves the wear to the middle");
        }

        beginTest ("TestMidi_NoteOnDoesNotLearn");
        {
            MidiRig rig;

            setPlain (rig.apvts, id::vinylWear, 0.3f);
            rig.learn.start (id::vinylWear);
            sendNoteOn (rig.learn, 60);

            expect (rig.learn.isLearning (id::vinylWear), "a note does not end the learn");
            expect (rig.learn.getController (id::vinylWear) == -1, "a note is not assigned");
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylWear), 0.3f), "a note does not move the parameter");
        }

        beginTest ("TestMidi_RelearnReplacesController");
        {
            MidiRig rig;

            rig.learn.start (id::vinylWear);
            sendController (rig.learn, 7, 127);

            rig.learn.start (id::vinylWear);
            sendController (rig.learn, 20, 0);

            expect (rig.learn.getController (id::vinylWear) == 20, "the new learn replaces the controller");
            const std::vector<hordak::state::MidiAssignment> expected { { 20, id::vinylWear } };
            expect (sameAssignments (rig.learn.assignments(), expected), "only the new controller is assigned");

            sendController (rig.learn, 7, 127);
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylWear), 0.0f), "the old controller no longer moves the parameter");
        }

        beginTest ("TestMidi_LearnTakesControllerFromOtherParameter");
        {
            MidiRig rig;

            rig.learn.start (id::vinylWear);
            sendController (rig.learn, 7, 127);

            rig.learn.start (id::vinylDust);
            sendController (rig.learn, 7, 64);

            expect (rig.learn.getController (id::vinylDust) == 7, "the dust takes CC 7");
            expect (rig.learn.getController (id::vinylWear) == -1, "the wear gives up CC 7");
            const std::vector<hordak::state::MidiAssignment> expected { { 7, id::vinylDust } };
            expect (sameAssignments (rig.learn.assignments(), expected), "CC 7 is listed for the dust only");

            sendController (rig.learn, 7, 0);
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylDust), 0.0f), "CC 7 now moves the dust");
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylWear), 1.0f), "and no longer the wear");
        }

        beginTest ("TestMidi_CancelKeepsAssignments");
        {
            MidiRig rig;

            rig.learn.start (id::vinylWear);
            rig.learn.cancel();

            expect (! rig.learn.isLearning(), "cancel ends the learn");
            sendController (rig.learn, 9, 127);
            expect (rig.learn.getController (id::vinylWear) == -1, "a controller after a cancel is not learnt");

            rig.learn.start (id::vinylWear);
            sendController (rig.learn, 7, 127);

            rig.learn.start (id::vinylDust);
            rig.learn.cancel();

            sendController (rig.learn, 7, 0);
            expect (rig.learn.getController (id::vinylWear) == 7 && rig.learn.getController (id::vinylDust) == -1,
                    "a cancelled learn keeps the other assignments");
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylWear), 0.0f), "and CC 7 still moves the wear");
        }

        beginTest ("TestMidi_ClearAndClearAll");
        {
            MidiRig rig;

            rig.learn.start (id::vinylWear);
            sendController (rig.learn, 7, 127);

            rig.learn.start (id::vinylDust);
            sendController (rig.learn, 8, 127);

            rig.learn.clear (id::vinylWear);
            expect (rig.learn.getController (id::vinylWear) == -1 && rig.learn.getController (id::vinylDust) == 8,
                    "clear removes one parameter's controller only");

            sendController (rig.learn, 7, 0);
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylWear), 1.0f), "the cleared controller no longer moves the parameter");

            rig.learn.clearAll();
            expect (rig.learn.assignments().empty(), "clearAll removes every assignment");

            sendController (rig.learn, 8, 0);
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylDust), 1.0f), "and CC 8 moves nothing");
        }

        beginTest ("TestMidi_UnknownParameterIgnored");
        {
            MidiRig rig;

            rig.learn.start (id::vinylWear);
            sendController (rig.learn, 7, 127);

            rig.learn.start ("noSuchParameter");
            expect (! rig.learn.isLearning() && ! rig.learn.isLearning ("noSuchParameter"), "an unknown parameter cannot be learnt");

            sendController (rig.learn, 9, 127);
            expect (rig.learn.getController ("noSuchParameter") == -1, "an unknown parameter has no controller");
            expect (rig.learn.getController (id::vinylWear) == 7, "and the controller of the wear is kept");

            rig.learn.clear ("noSuchParameter");
            expect (rig.learn.getController (id::vinylWear) == 7, "clearing an unknown parameter changes nothing");
        }

        beginTest ("TestMidi_AssignmentsRoundTrip");
        {
            MidiRig rig;

            rig.learn.start (id::vinylDust);
            sendController (rig.learn, 3, 127);   // an earlier assignment, which loading must replace

            rig.learn.start (id::vinylWear);      // a learn in progress, which loading must cancel

            const std::vector<hordak::state::MidiAssignment> loaded
            {
                { 7, id::vinylWear }, { 74, id::magnitude }, { 200, id::vinylScratch }, { -1, id::vinylDust }, { 9, "noSuchParameter" }
            };
            rig.learn.setAssignments (loaded);

            expect (! rig.learn.isLearning(), "loading assignments cancels a learn");
            expect (rig.learn.getController (id::vinylDust) == -1, "loading replaces the earlier assignments");
            expect (rig.learn.getController (id::vinylScratch) == -1, "a controller above 127 is left out");
            expect (rig.learn.getController (id::vinylWear) == 7 && rig.learn.getController (id::magnitude) == 74,
                    "the valid entries are kept");

            const std::vector<hordak::state::MidiAssignment> expected { { 7, id::vinylWear }, { 74, id::magnitude } };
            expect (sameAssignments (rig.learn.assignments(), expected), "only the valid entries are listed, in the order of their controllers");

            hordak::midi::MidiLearn restored (rig.apvts);
            restored.setAssignments (rig.learn.assignments());
            expect (sameAssignments (restored.assignments(), expected), "the assignments survive a save and a load");
        }

        beginTest ("TestMidi_SwitchLearnsNoteNotController");
        {
            MidiRig rig;

            rig.learn.start (id::vinylSpinDown);
            sendController (rig.learn, 7, 127);
            expect (rig.learn.isLearning (id::vinylSpinDown), "a controller does not learn a switch");
            expect (rig.learn.getController (id::vinylSpinDown) == -1, "and a switch takes no controller");

            sendNoteOn (rig.learn, 60);
            expect (! rig.learn.isLearning(), "a note ends the learn of a switch");
            expect (rig.learn.getNote (id::vinylSpinDown) == 60, "the note is assigned to the switch");
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylSpinDown), 0.0f), "the note that completes the learn does not toggle the switch");
        }

        beginTest ("TestMidi_NoteToggleSwitch");
        {
            MidiRig rig;

            rig.learn.start (id::bypass);
            sendNoteOn (rig.learn, 36);

            sendNoteOn (rig.learn, 36);
            expect (nearlyEqual (plainOf (rig.apvts, id::bypass), 1.0f), "the next note-on turns the switch on");
            sendNoteOn (rig.learn, 36);
            expect (nearlyEqual (plainOf (rig.apvts, id::bypass), 0.0f), "and the one after turns it off");

            juce::MidiBuffer release;
            release.addEvent (juce::MidiMessage::noteOff (1, 36), 0);
            rig.learn.handle (release);
            expect (nearlyEqual (plainOf (rig.apvts, id::bypass), 0.0f), "a note-off does nothing");
        }

        beginTest ("TestMidi_KindsStayApart");
        {
            MidiRig rig;

            rig.learn.start (id::vinylWear);
            sendController (rig.learn, 7, 127);

            rig.learn.start (id::bypass);
            sendNoteOn (rig.learn, 36);

            sendNoteOn (rig.learn, 36);
            expect (nearlyEqual (plainOf (rig.apvts, id::bypass), 1.0f), "the note toggles the switch");
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylWear), 1.0f), "and leaves the knob where it was");

            sendController (rig.learn, 7, 0);
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylWear), 0.0f), "the controller moves the knob");
            expect (nearlyEqual (plainOf (rig.apvts, id::bypass), 1.0f), "and leaves the switch where it was");

            const auto notes = rig.learn.noteAssignments();
            expect (notes.size() == 1 && notes[0].note == 36 && notes[0].parameterId == id::bypass, "the note list holds the switch only");
            expect (rig.learn.assignments().size() == 1, "the controller list holds the knob only");
        }

        beginTest ("TestMidi_NoteRelearnReplacesNote");
        {
            MidiRig rig;

            rig.learn.start (id::bypass);
            sendNoteOn (rig.learn, 36);

            rig.learn.start (id::bypass);
            sendNoteOn (rig.learn, 37);
            expect (rig.learn.getNote (id::bypass) == 37, "the new note replaces the old one");

            sendNoteOn (rig.learn, 36);
            expect (nearlyEqual (plainOf (rig.apvts, id::bypass), 0.0f), "the old note no longer toggles the switch");
            sendNoteOn (rig.learn, 37);
            expect (nearlyEqual (plainOf (rig.apvts, id::bypass), 1.0f), "the new note does");
        }

        beginTest ("TestMidi_NoteMovesToOtherSwitch");
        {
            MidiRig rig;

            rig.learn.start (id::bypass);
            sendNoteOn (rig.learn, 36);

            rig.learn.start (id::vinylSpinDown);
            sendNoteOn (rig.learn, 36);
            expect (rig.learn.getNote (id::vinylSpinDown) == 36 && rig.learn.getNote (id::bypass) == -1, "the note moves to the other switch");

            sendNoteOn (rig.learn, 36);
            expect (nearlyEqual (plainOf (rig.apvts, id::vinylSpinDown), 1.0f) && nearlyEqual (plainOf (rig.apvts, id::bypass), 0.0f),
                    "and it toggles the switch that has it now");
        }

        beginTest ("TestMidi_NoteCancelAndClear");
        {
            MidiRig rig;

            rig.learn.start (id::bypass);
            rig.learn.cancel();
            sendNoteOn (rig.learn, 36);
            expect (rig.learn.getNote (id::bypass) == -1, "a cancelled learn takes no note");

            rig.learn.start (id::bypass);
            sendNoteOn (rig.learn, 36);
            rig.learn.clear (id::bypass);
            expect (rig.learn.getNote (id::bypass) == -1 && rig.learn.noteAssignments().empty(), "clear removes the note");

            sendNoteOn (rig.learn, 36);
            expect (nearlyEqual (plainOf (rig.apvts, id::bypass), 0.0f), "a cleared note toggles nothing");

            rig.learn.start (id::vinylSpinDown);
            sendNoteOn (rig.learn, 61);
            rig.learn.clearAll();
            expect (rig.learn.noteAssignments().empty() && rig.learn.assignments().empty(), "clearAll removes the notes too");
        }

        beginTest ("TestMidi_SwitchesAreNotControllerTargets");
        {
            MidiRig rig;

            const std::vector<hordak::state::MidiAssignment> loaded { { 7, id::bypass }, { 8, id::vinylWear } };
            rig.learn.setAssignments (loaded);

            expect (rig.learn.getController (id::bypass) == -1, "a controller entry for a switch is left out");
            expect (rig.learn.getController (id::vinylWear) == 8, "the knob entry is kept");

            sendController (rig.learn, 7, 127);
            expect (nearlyEqual (plainOf (rig.apvts, id::bypass), 0.0f), "so CC 7 does not move the switch");
        }

        beginTest ("TestMidi_NoteAssignmentsRoundTrip");
        {
            MidiRig rig;

            const std::vector<hordak::state::MidiNoteAssignment> loaded
            {
                { 36, id::bypass }, { 61, id::vinylSpinDown }, { 62, id::vinylWear }, { 200, id::vinylSpinDown },
                { 63, "noSuchParameter" }, { 40, id::bypass }
            };
            rig.learn.setNoteAssignments (loaded);

            expect (rig.learn.getNote (id::bypass) == 40, "the last note of a switch is kept");
            expect (rig.learn.getNote (id::vinylSpinDown) == 61, "Spin Down takes its note");
            expect (rig.learn.getNote (id::vinylWear) == -1, "a knob takes no note");

            const std::vector<hordak::state::MidiNoteAssignment> expected { { 40, id::bypass }, { 61, id::vinylSpinDown } };
            expect (sameNoteAssignments (rig.learn.noteAssignments(), expected), "only the valid entries are listed, in the order of their notes");

            hordak::state::PluginState state;
            state.midi = rig.learn.assignments();
            state.midiNotes = rig.learn.noteAssignments();
            const auto restored = hordak::state::fromXml (*hordak::state::toXml (state));
            expect (sameNoteAssignments (restored.midiNotes, expected), "the note assignments survive the XML of the state");
        }
    }
};

//==============================================================================
MidiLearnTests midiLearnTests;

} // namespace
