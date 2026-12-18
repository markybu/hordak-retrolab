#pragma once

#include <JuceHeader.h>

#include <memory>
#include <vector>

// The saved state of the plugin, as XML, and the rules for loading it. Pure: no processor, no editor, so the tests can
// round-trip a state and check old presets without a host.
//
// Layout of the XML (phase 5):
//   <HORDAK_STATE activeSnapshot="0">
//     <PARAMETERS .../>                    the live parameters, from AudioProcessorValueTreeState::copyState()
//     <SNAPSHOT slot="A"><PARAMETERS/></SNAPSHOT>
//     <SNAPSHOT slot="B"><PARAMETERS/></SNAPSHOT>
//     <MIDI_CC><ASSIGN cc="7" parameter="vinylWear"/></MIDI_CC>
//     <MIDI_NOTE><ASSIGN note="60" parameter="bypass"/></MIDI_NOTE>
//   </HORDAK_STATE>
//
// A preset saved before the MIDI_NOTE element has no note assignments, and loads with none.
//
// A preset saved before phase 5 has the root PARAMETERS alone. It loads with the parameters it holds, and every other
// parameter goes to its default, so the new vinyl controls start at rest. Its two snapshots both start as its settings.
namespace hordak::state
{

inline constexpr const char* rootTag = "HORDAK_STATE";
inline constexpr const char* parametersTag = "PARAMETERS";

// One controller assignment: the MIDI CC number that drives a knob.
struct MidiAssignment
{
    int controller = 0;   // 0 to 127
    juce::String parameterId;
};

// One note assignment: the MIDI note whose note-on toggles a switch.
struct MidiNoteAssignment
{
    int note = 0;         // 0 to 127
    juce::String parameterId;
};

struct PluginState
{
    juce::ValueTree parameters;               // the live parameters; invalid when the XML holds none
    juce::ValueTree snapshots[2];             // stored A and B settings, each a PARAMETERS tree
    int activeSnapshot = 0;                   // 0 for A, 1 for B
    std::vector<MidiAssignment> midi;
    std::vector<MidiNoteAssignment> midiNotes;
};

// The XML of a state. Never null.
std::unique_ptr<juce::XmlElement> toXml (const PluginState& state);

// A state from XML. Returns a state with no parameters when the XML is not a HORDAK or PARAMETERS state.
PluginState fromXml (const juce::XmlElement& xml);

// Sets each parameter of the live state from the tree. A parameter the tree does not hold is set to its default.
void applyParameters (juce::AudioProcessorValueTreeState& apvts, const juce::ValueTree& parameters);

// The plain value of a parameter in a PARAMETERS tree, or the fallback when the tree does not hold it.
float plainValueOf (const juce::ValueTree& parameters, const juce::String& parameterId, float fallback);

// Moves every parameter of the live state towards the tree "to" by amount (0 keeps the live value, 1 takes "to"). The
// plain values are interpolated, and the values of discrete parameters are rounded. Parameters listed in excluded are not
// touched. The tree "from" gives the starting values, so the result does not depend on the live state.
void morphParameters (juce::AudioProcessorValueTreeState& apvts,
                      const juce::ValueTree& from,
                      const juce::ValueTree& to,
                      float amount,
                      const std::vector<juce::String>& excluded);

// The IDs of all parameters, in the order of the layout.
std::vector<juce::String> parameterIdsOf (juce::AudioProcessorValueTreeState& apvts);

} // namespace hordak::state
