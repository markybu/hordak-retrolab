#include "PluginState.h"

#include <algorithm>
#include <cmath>

namespace hordak::state
{

namespace
{

juce::ValueTree findParameter (const juce::ValueTree& parameters, const juce::String& parameterId)
{
    for (int i = 0; i < parameters.getNumChildren(); ++i)
    {
        const auto child = parameters.getChild (i);

        if (child.hasType ("PARAM") && child.getProperty ("id").toString() == parameterId)
            return child;
    }

    return {};
}

float plainFromVar (const juce::var& value)
{
    return static_cast<float> (static_cast<double> (value));
}

} // namespace

std::unique_ptr<juce::XmlElement> toXml (const PluginState& state)
{
    auto root = std::make_unique<juce::XmlElement> (rootTag);
    root->setAttribute ("activeSnapshot", juce::jlimit (0, 1, state.activeSnapshot));

    if (auto parameters = state.parameters.createXml())
        root->addChildElement (parameters.release());

    const juce::String slotNames[2] { "A", "B" };

    for (int slot = 0; slot < 2; ++slot)
    {
        auto snapshot = std::make_unique<juce::XmlElement> ("SNAPSHOT");
        snapshot->setAttribute ("slot", slotNames[slot]);

        if (auto parameters = state.snapshots[slot].createXml())
            snapshot->addChildElement (parameters.release());

        root->addChildElement (snapshot.release());
    }

    auto midi = std::make_unique<juce::XmlElement> ("MIDI_CC");

    for (const auto& assignment : state.midi)
    {
        auto element = std::make_unique<juce::XmlElement> ("ASSIGN");
        element->setAttribute ("cc", juce::jlimit (0, 127, assignment.controller));
        element->setAttribute ("parameter", assignment.parameterId);
        midi->addChildElement (element.release());
    }

    root->addChildElement (midi.release());

    auto notes = std::make_unique<juce::XmlElement> ("MIDI_NOTE");

    for (const auto& assignment : state.midiNotes)
    {
        auto element = std::make_unique<juce::XmlElement> ("ASSIGN");
        element->setAttribute ("note", juce::jlimit (0, 127, assignment.note));
        element->setAttribute ("parameter", assignment.parameterId);
        notes->addChildElement (element.release());
    }

    root->addChildElement (notes.release());
    return root;
}

PluginState fromXml (const juce::XmlElement& xml)
{
    PluginState state;

    if (xml.hasTagName (parametersTag))
    {
        // A preset from before phase 5: the parameters alone, copied into both snapshots.
        state.parameters = juce::ValueTree::fromXml (xml);
        state.snapshots[0] = state.parameters;
        state.snapshots[1] = state.parameters;
        return state;
    }

    if (! xml.hasTagName (rootTag))
        return state;

    state.activeSnapshot = juce::jlimit (0, 1, xml.getIntAttribute ("activeSnapshot", 0));

    if (auto* parameters = xml.getChildByName (parametersTag))
        state.parameters = juce::ValueTree::fromXml (*parameters);

    for (auto* element = xml.getFirstChildElement(); element != nullptr; element = element->getNextElement())
    {
        if (element->hasTagName ("SNAPSHOT"))
        {
            const auto slot = element->getStringAttribute ("slot") == "B" ? 1 : 0;

            if (auto* parameters = element->getChildByName (parametersTag))
                state.snapshots[slot] = juce::ValueTree::fromXml (*parameters);
        }
        else if (element->hasTagName ("MIDI_CC"))
        {
            for (auto* assign = element->getFirstChildElement(); assign != nullptr; assign = assign->getNextElement())
            {
                if (! assign->hasTagName ("ASSIGN"))
                    continue;

                const auto controller = assign->getIntAttribute ("cc", -1);
                const auto parameterId = assign->getStringAttribute ("parameter");

                if (controller >= 0 && controller <= 127 && parameterId.isNotEmpty())
                    state.midi.push_back ({ controller, parameterId });
            }
        }
        else if (element->hasTagName ("MIDI_NOTE"))
        {
            for (auto* assign = element->getFirstChildElement(); assign != nullptr; assign = assign->getNextElement())
            {
                if (! assign->hasTagName ("ASSIGN"))
                    continue;

                const auto note = assign->getIntAttribute ("note", -1);
                const auto parameterId = assign->getStringAttribute ("parameter");

                if (note >= 0 && note <= 127 && parameterId.isNotEmpty())
                    state.midiNotes.push_back ({ note, parameterId });
            }
        }
    }

    // A state without snapshots (written by an early phase 5 build) starts both from the live settings.
    if (! state.snapshots[0].isValid())
        state.snapshots[0] = state.parameters;

    if (! state.snapshots[1].isValid())
        state.snapshots[1] = state.parameters;

    return state;
}

std::vector<juce::String> parameterIdsOf (juce::AudioProcessorValueTreeState& apvts)
{
    std::vector<juce::String> ids;
    const auto live = apvts.copyState();

    for (int i = 0; i < live.getNumChildren(); ++i)
    {
        const auto child = live.getChild (i);

        if (child.hasType ("PARAM"))
            ids.push_back (child.getProperty ("id").toString());
    }

    return ids;
}

void applyParameters (juce::AudioProcessorValueTreeState& apvts, const juce::ValueTree& parameters)
{
    for (const auto& parameterId : parameterIdsOf (apvts))
    {
        auto* parameter = apvts.getParameter (parameterId);

        if (parameter == nullptr)
            continue;

        const auto stored = findParameter (parameters, parameterId);

        if (stored.isValid() && stored.hasProperty ("value"))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainFromVar (stored.getProperty ("value"))));
        else
            parameter->setValueNotifyingHost (parameter->getDefaultValue());
    }
}

float plainValueOf (const juce::ValueTree& parameters, const juce::String& parameterId, float fallback)
{
    const auto stored = findParameter (parameters, parameterId);

    if (stored.isValid() && stored.hasProperty ("value"))
        return plainFromVar (stored.getProperty ("value"));

    return fallback;
}

void morphParameters (juce::AudioProcessorValueTreeState& apvts,
                      const juce::ValueTree& from,
                      const juce::ValueTree& to,
                      float amount,
                      const std::vector<juce::String>& excluded)
{
    const auto t = juce::jlimit (0.0f, 1.0f, amount);

    for (const auto& parameterId : parameterIdsOf (apvts))
    {
        if (std::find (excluded.begin(), excluded.end(), parameterId) != excluded.end())
            continue;

        auto* parameter = apvts.getParameter (parameterId);

        if (parameter == nullptr)
            continue;

        // A parameter that neither snapshot holds keeps its live value.
        const auto live = parameter->convertFrom0to1 (parameter->getValue());
        const auto a = plainValueOf (from, parameterId, live);
        const auto b = plainValueOf (to, parameterId, live);

        auto plain = a + t * (b - a);

        if (parameter->isDiscrete())
            plain = std::round (plain);

        parameter->setValueNotifyingHost (parameter->convertTo0to1 (plain));
    }
}

} // namespace hordak::state
