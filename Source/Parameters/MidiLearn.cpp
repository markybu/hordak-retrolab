#include "Parameters/MidiLearn.h"

#include <cmath>

namespace hordak::midi
{

namespace
{

// A switch has two positions: a boolean, or a number from 0 to 1 in steps of 1, as Spin Down is. A boolean has that range too.
bool isSwitchParameter (const juce::RangedAudioParameter& parameter)
{
    const auto& range = parameter.getNormalisableRange();
    return std::abs (range.start) < 1.0e-6f && std::abs (range.end - 1.0f) < 1.0e-6f && std::abs (range.interval - 1.0f) < 1.0e-6f;
}

} // namespace

MidiLearn::MidiLearn (juce::AudioProcessorValueTreeState& apvts)
{
    parameterIds = hordak::state::parameterIdsOf (apvts);
    midiParameters.reserve (parameterIds.size());
    switches.reserve (parameterIds.size());

    for (const auto& parameterId : parameterIds)
    {
        auto* parameter = apvts.getParameter (parameterId);
        midiParameters.push_back (parameter);
        switches.push_back (parameter != nullptr && isSwitchParameter (*parameter));
    }

    for (auto& target : controllerTargets)
        target.store (-1);

    for (auto& target : noteTargets)
        target.store (-1);
}

void MidiLearn::handle (const juce::MidiBuffer& midi) noexcept
{
    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();

        if (message.isController())
        {
            const auto controller = juce::jlimit (0, controllerCount - 1, message.getControllerNumber());
            const auto learning = learningIndex.load (std::memory_order_relaxed);

            // A controller learns a knob. A learn for a switch waits for a note, and the controller goes past it.
            if (learning >= 0 && ! isSwitch (learning))
            {
                // The learn takes this controller message. The knob gives up any controller it had.
                for (auto& target : controllerTargets)
                    if (target.load (std::memory_order_relaxed) == learning)
                        target.store (-1, std::memory_order_relaxed);

                controllerTargets[controller].store (learning, std::memory_order_relaxed);
                learningIndex.store (-1, std::memory_order_relaxed);
            }

            const auto target = controllerTargets[controller].load (std::memory_order_relaxed);

            if (target >= 0 && target < static_cast<int> (midiParameters.size()) && midiParameters[static_cast<size_t> (target)] != nullptr)
                midiParameters[static_cast<size_t> (target)]->setValueNotifyingHost (static_cast<float> (message.getControllerValue()) / 127.0f);
        }
        else if (message.isNoteOn())
        {
            const auto note = juce::jlimit (0, noteCount - 1, message.getNoteNumber());
            const auto learning = learningIndex.load (std::memory_order_relaxed);

            if (learning >= 0 && isSwitch (learning))
            {
                // The learn takes this note, and the note does not toggle the switch. The switch gives up any note it had.
                for (auto& target : noteTargets)
                    if (target.load (std::memory_order_relaxed) == learning)
                        target.store (-1, std::memory_order_relaxed);

                noteTargets[note].store (learning, std::memory_order_relaxed);
                learningIndex.store (-1, std::memory_order_relaxed);
            }
            else
            {
                const auto target = noteTargets[note].load (std::memory_order_relaxed);

                if (target >= 0 && target < static_cast<int> (midiParameters.size()) && isSwitch (target)
                    && midiParameters[static_cast<size_t> (target)] != nullptr)
                {
                    auto* parameter = midiParameters[static_cast<size_t> (target)];
                    parameter->setValueNotifyingHost (parameter->getValue() >= 0.5f ? 0.0f : 1.0f);
                }
            }
        }
    }
}

int MidiLearn::parameterIndexOf (const juce::String& parameterId) const
{
    for (size_t i = 0; i < parameterIds.size(); ++i)
        if (parameterIds[i] == parameterId)
            return static_cast<int> (i);

    return -1;
}

bool MidiLearn::isSwitch (int index) const
{
    return index >= 0 && index < static_cast<int> (switches.size()) && switches[static_cast<size_t> (index)];
}

void MidiLearn::start (const juce::String& parameterId)
{
    learningIndex.store (parameterIndexOf (parameterId));
}

void MidiLearn::cancel()
{
    learningIndex.store (-1);
}

bool MidiLearn::isLearning (const juce::String& parameterId) const
{
    const auto index = parameterIndexOf (parameterId);
    return index >= 0 && learningIndex.load() == index;
}

bool MidiLearn::isLearning() const
{
    return learningIndex.load() >= 0;
}

int MidiLearn::getController (const juce::String& parameterId) const
{
    const auto index = parameterIndexOf (parameterId);

    if (index < 0)
        return -1;

    for (int controller = 0; controller < controllerCount; ++controller)
        if (controllerTargets[controller].load() == index)
            return controller;

    return -1;
}

int MidiLearn::getNote (const juce::String& parameterId) const
{
    const auto index = parameterIndexOf (parameterId);

    if (index < 0)
        return -1;

    for (int note = 0; note < noteCount; ++note)
        if (noteTargets[note].load() == index)
            return note;

    return -1;
}

void MidiLearn::clear (const juce::String& parameterId)
{
    const auto index = parameterIndexOf (parameterId);

    if (index < 0)
        return;

    for (auto& target : controllerTargets)
        if (target.load() == index)
            target.store (-1);

    for (auto& target : noteTargets)
        if (target.load() == index)
            target.store (-1);
}

void MidiLearn::clearAll()
{
    for (auto& target : controllerTargets)
        target.store (-1);

    for (auto& target : noteTargets)
        target.store (-1);
}

std::vector<hordak::state::MidiAssignment> MidiLearn::assignments() const
{
    std::vector<hordak::state::MidiAssignment> result;

    for (int controller = 0; controller < controllerCount; ++controller)
    {
        const auto index = controllerTargets[controller].load();

        if (index >= 0 && index < static_cast<int> (parameterIds.size()))
            result.push_back ({ controller, parameterIds[static_cast<size_t> (index)] });
    }

    return result;
}

std::vector<hordak::state::MidiNoteAssignment> MidiLearn::noteAssignments() const
{
    std::vector<hordak::state::MidiNoteAssignment> result;

    for (int note = 0; note < noteCount; ++note)
    {
        const auto index = noteTargets[note].load();

        if (index >= 0 && index < static_cast<int> (parameterIds.size()))
            result.push_back ({ note, parameterIds[static_cast<size_t> (index)] });
    }

    return result;
}

void MidiLearn::setAssignments (const std::vector<hordak::state::MidiAssignment>& newAssignments)
{
    for (auto& target : controllerTargets)
        target.store (-1);

    learningIndex.store (-1);

    for (const auto& assignment : newAssignments)
    {
        const auto index = parameterIndexOf (assignment.parameterId);

        if (index < 0 || isSwitch (index) || assignment.controller < 0 || assignment.controller >= controllerCount)
            continue;

        for (auto& target : controllerTargets)
            if (target.load() == index)
                target.store (-1);

        controllerTargets[assignment.controller].store (index);
    }
}

void MidiLearn::setNoteAssignments (const std::vector<hordak::state::MidiNoteAssignment>& newAssignments)
{
    for (auto& target : noteTargets)
        target.store (-1);

    learningIndex.store (-1);

    for (const auto& assignment : newAssignments)
    {
        const auto index = parameterIndexOf (assignment.parameterId);

        if (index < 0 || ! isSwitch (index) || assignment.note < 0 || assignment.note >= noteCount)
            continue;

        for (auto& target : noteTargets)
            if (target.load() == index)
                target.store (-1);

        noteTargets[assignment.note].store (index);
    }
}

} // namespace hordak::midi
