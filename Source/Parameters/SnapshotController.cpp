#include "Parameters/SnapshotController.h"

#include "Parameters/ParameterIDs.h"

namespace hordak::state
{

SnapshotController::SnapshotController (juce::AudioProcessorValueTreeState& tree)
    : apvts (tree),
      // The lambdas read apvts through this, so they never hold the constructor's argument, which ends with the constructor.
      slots ([this] { return apvts.copyState().createCopy(); },
             // A copy, so that the live settings never share nodes with a stored slot.
             [this] (const juce::ValueTree& saved) { apvts.replaceState (saved.createCopy()); })
{
    // Both slots start with the settings the plugin has when it is created, and A is active.
    slots.reset();
}

void SnapshotController::select (int slot)
{
    endMorph();
    slots.select (slot);
}

void SnapshotController::copy (int from, int to)
{
    endMorph();
    slots.copy (from, to);
}

void SnapshotController::morph (float amount)
{
    if (! morphing)
    {
        // The ends of the morph are the stored settings, so the live settings are stored first and then only moved.
        slots.storeActive();
        morphing = true;
    }

    morphParameters (apvts, slots.stored (0), slots.stored (1), amount, { hordak::params::id::bypass });

    // At either end the live settings are exactly that slot, so the slot becomes the active one without a restore.
    if (amount <= 0.0f || amount >= 1.0f)
    {
        slots.adopt (amount <= 0.0f ? 0 : 1);
        morphing = false;
    }
}

void SnapshotController::fillState (PluginState& state) const
{
    state.parameters = settled (slots.getActive());
    state.snapshots[0] = settled (0);
    state.snapshots[1] = settled (1);
    state.activeSnapshot = slots.getActive();
}

bool SnapshotController::restoreState (const PluginState& saved)
{
    if (! saved.parameters.isValid())
        return false;

    morphing = false;
    applyParameters (apvts, saved.parameters);
    slots.load (saved.activeSnapshot, saved.snapshots[0], saved.snapshots[1]);
    return true;
}

void SnapshotController::endMorph()
{
    if (! morphing)
        return;

    // The live settings are a mix while a morph runs. The active slot still holds the settings from before the morph,
    // so they come back before anything else changes.
    morphing = false;
    apvts.replaceState (slots.stored (slots.getActive()).createCopy());
}

juce::ValueTree SnapshotController::settled (int slot) const
{
    // A morph in progress is not saved: while it runs, the active slot is read as it was before the morph, so a file never
    // holds a mix.
    if (morphing && slot == slots.getActive())
        return slots.stored (slot).createCopy();

    return slots.current (slot).createCopy();
}

} // namespace hordak::state
