#pragma once

#include <array>
#include <functional>
#include <utility>

namespace hordak::ui
{

// Two stored states, A and B, for comparing settings. One of them is active at a time; the live state belongs to the
// active slot. Selecting the other slot first stores the live state in the active one, then restores the other.
// Both slots start with the current state, so B begins as a copy of A.
//
// The snapshot type is any copyable value. The plugin uses a ValueTree, the tests use plain integers.
template <typename Snapshot>
class SnapshotSlots
{
public:
    using Capture = std::function<Snapshot()>;
    using Restore = std::function<void (const Snapshot&)>;

    SnapshotSlots (Capture captureLive, Restore restoreLive)
        : capture (std::move (captureLive)), restore (std::move (restoreLive))
    {
    }

    // Both slots take the live state, and A becomes active. Call it when the live state changes outside the slots.
    void reset()
    {
        slots[0] = capture();
        slots[1] = slots[0];
        active = 0;
    }

    // Replaces both stored slots and the active one, without touching the live state. Call it when a saved state is
    // loaded, after the live state has been set from the same file.
    void load (int activeSlot, Snapshot a, Snapshot b)
    {
        slots[0] = std::move (a);
        slots[1] = std::move (b);
        active = activeSlot == 1 ? 1 : 0;
    }

    // The active slot: 0 for A, 1 for B.
    int getActive() const noexcept { return active; }

    // The state a slot holds now: the live state for the active slot, the stored state for the other.
    Snapshot current (int slot) const
    {
        if (slot != 0 && slot != 1)
            return capture();

        if (slot == active)
            return capture();

        return slots[static_cast<size_t> (slot)];
    }

    // The state a slot holds as stored, without reading the live state. The morph takes its two ends from here.
    const Snapshot& stored (int slot) const
    {
        return slots[slot == 1 ? 1 : 0];
    }

    // Stores the live state in the active slot, without changing the active slot or the live state.
    void storeActive()
    {
        slots[static_cast<size_t> (active)] = capture();
    }

    // Makes a slot active without storing or restoring anything. Call it when the live state already equals that slot,
    // which is how a morph ends at either end.
    void adopt (int slot)
    {
        if (slot == 0 || slot == 1)
            active = slot;
    }

    // Makes a slot active. Selecting the active slot does nothing; values outside 0 and 1 are ignored.
    void select (int slot)
    {
        if (slot != 0 && slot != 1)
            return;

        if (slot == active)
            return;

        slots[static_cast<size_t> (active)] = capture();
        active = slot;
        restore (slots[static_cast<size_t> (active)]);
    }

    // Copies one slot into the other. When the live state is the source, it is stored first. When the target is the
    // active slot, the live state becomes the copy.
    void copy (int from, int to)
    {
        if ((from != 0 && from != 1) || (to != 0 && to != 1) || from == to)
            return;

        if (from == active)
            slots[static_cast<size_t> (active)] = capture();

        slots[static_cast<size_t> (to)] = slots[static_cast<size_t> (from)];

        if (to == active)
            restore (slots[static_cast<size_t> (active)]);
    }

private:
    Capture capture;
    Restore restore;
    std::array<Snapshot, 2> slots {};
    int active = 0;
};

} // namespace hordak::ui
