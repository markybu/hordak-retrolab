#pragma once

#include <JuceHeader.h>

#include "Parameters/PluginState.h"
#include "UI/SnapshotSlots.h"

// The A and B settings of the plugin and the morph between them. A snapshot is a complete set of parameters, saved with the
// plugin's state. The live settings belong to the active slot: selecting the other slot stores the live settings in the slot
// being left. A morph moves the live settings between its two stored ends, and the bypass is never morphed.
//
// Message thread only. The interface and the host's state calls reach it there, never the audio thread.
namespace hordak::state
{

class SnapshotController
{
public:
    // Both slots start with the live settings of apvts, and A is active. apvts must outlive this object.
    explicit SnapshotController (juce::AudioProcessorValueTreeState& apvts);

    // The active slot: 0 for A, 1 for B.
    int getActive() const noexcept { return slots.getActive(); }

    // True while the morph is between its two ends. The live settings are a mix then.
    bool isMorphing() const noexcept { return morphing; }

    // Makes a slot active, storing the live settings in the slot being left. Ends a morph first. Values other than 0 and 1 are
    // ignored.
    void select (int slot);

    // Copies one slot into the other. Ends a morph first. When the active slot is the target, its live settings become the copy.
    void copy (int from, int to);

    // Moves the live settings between the two ends: 0 is A and 1 is B. The first move stores the live settings in the active
    // slot, so the ends stay fixed while the morph runs. At either end, that slot becomes active and the morph ends.
    void morph (float amount);

    // Writes the snapshots into a state: the live parameters, both slots and the active slot. The MIDI assignments are not
    // written here. A morph in progress is saved without the mix: the active slot is written as it was before the morph.
    void fillState (PluginState& state) const;

    // Loads the live parameters and both slots from a state, and ends a morph. Returns false, and changes nothing, when the state
    // holds no parameters.
    bool restoreState (const PluginState& saved);

private:
    // What a slot holds for saving: the live settings for the active slot, unless a morph runs.
    juce::ValueTree settled (int slot) const;

    // Ends a morph. The active slot's stored settings come back first, before anything else changes.
    void endMorph();

    juce::AudioProcessorValueTreeState& apvts;
    hordak::ui::SnapshotSlots<juce::ValueTree> slots;
    bool morphing = false;

    JUCE_DECLARE_NON_COPYABLE (SnapshotController)
};

} // namespace hordak::state
