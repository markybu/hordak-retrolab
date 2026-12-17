#include "Parameters/MidiLearn.h"

namespace hordak::midi
{

MidiLearn::MidiLearn (juce::AudioProcessorValueTreeState& apvts)
{
    parameterIds = hordak::state::parameterIdsOf (apvts);
    midiParameters.reserve (parameterIds.size());

    for (const auto& parameterId : parameterIds)
        midiParameters.push_back (apvts.getParameter (parameterId));

    for (auto& target : controllerTargets)
        target.store (-1);
}

void MidiLearn::handle (const juce::MidiBuffer& midi) noexcept
{
    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();

        if (! message.isController())
            continue;

        const auto controller = juce::jlimit (0, controllerCount - 1, message.getControllerNumber());
        const auto learning = learningIndex.load (std::memory_order_relaxed);

        if (learning >= 0)
        {
            // The learn takes this controller message. The parameter gives up any controller it had.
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
}

int MidiLearn::parameterIndexOf (const juce::String& parameterId) const
{
    for (size_t i = 0; i < parameterIds.size(); ++i)
        if (parameterIds[i] == parameterId)
            return static_cast<int> (i);

    return -1;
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

void MidiLearn::clear (const juce::String& parameterId)
{
    const auto index = parameterIndexOf (parameterId);

    if (index < 0)
        return;

    for (auto& target : controllerTargets)
        if (target.load() == index)
            target.store (-1);
}

void MidiLearn::clearAll()
{
    for (auto& target : controllerTargets)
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

void MidiLearn::setAssignments (const std::vector<hordak::state::MidiAssignment>& newAssignments)
{
    clearAll();
    learningIndex.store (-1);

    for (const auto& assignment : newAssignments)
    {
        const auto index = parameterIndexOf (assignment.parameterId);

        if (index >= 0 && assignment.controller >= 0 && assignment.controller < controllerCount)
            controllerTargets[assignment.controller].store (index);
    }
}

} // namespace hordak::midi
