#include "PresetFile.h"

#include "ParameterIDs.h"
#include "PluginState.h"

#include <cmath>

namespace hordak::state::presetFile
{

namespace
{

// The performance controls are not part of a sound. Bypass, Magnitude and Dry/Wet are left out as they are for the factory
// presets. TAPE STOP and Spin Down are left out too, so that a preset never stops the platter or the reels when it loads.
bool isPerformanceControl (const juce::String& parameterId)
{
    return parameterId == hordak::params::id::bypass
        || parameterId == hordak::params::id::magnitude
        || parameterId == hordak::params::id::dryWet
        || parameterId == hordak::params::id::tapeStopOn
        || parameterId == hordak::params::id::vinylSpinDown;
}

// The PARAM element of a parameter in the file, or nullptr when the file does not hold it.
const juce::XmlElement* findParameter (const juce::XmlElement& parameters, const juce::String& parameterId)
{
    for (auto* element = parameters.getFirstChildElement(); element != nullptr; element = element->getNextElement())
        if (element->hasTagName (parameterTag) && element->getStringAttribute ("id") == parameterId)
            return element;

    return nullptr;
}

} // namespace

std::unique_ptr<juce::XmlElement> toXml (juce::AudioProcessorValueTreeState& apvts)
{
    auto root = std::make_unique<juce::XmlElement> (rootTag);
    root->setAttribute ("version", currentVersion);

    auto* parameters = root->createNewChildElement (parametersTag);

    for (const auto& parameterId : parameterIdsOf (apvts))
    {
        if (isPerformanceControl (parameterId))
            continue;

        if (const auto* raw = apvts.getRawParameterValue (parameterId))
        {
            auto* element = parameters->createNewChildElement (parameterTag);
            element->setAttribute ("id", parameterId);
            element->setAttribute ("value", static_cast<double> (raw->load (std::memory_order_relaxed)));
        }
    }

    return root;
}

LoadResult applyXml (juce::AudioProcessorValueTreeState& apvts, const juce::XmlElement& xml)
{
    if (! xml.hasTagName (rootTag))
        return LoadResult::notPreset;

    if (xml.getIntAttribute ("version", 1) > currentVersion)
        return LoadResult::newerVersion;

    const auto* parameters = xml.getChildByName (parametersTag);

    if (parameters == nullptr)
        return LoadResult::notPreset;

    for (const auto& parameterId : parameterIdsOf (apvts))
    {
        if (isPerformanceControl (parameterId))
            continue;

        auto* parameter = apvts.getParameter (parameterId);

        if (parameter == nullptr)
            continue;

        const auto* element = findParameter (*parameters, parameterId);

        if (element != nullptr && element->hasAttribute ("value"))
        {
            const auto value = element->getDoubleAttribute ("value");

            if (std::isfinite (value))
            {
                const auto range = apvts.getParameterRange (parameterId);
                const auto clamped = juce::jlimit (range.start, range.end, static_cast<float> (value));
                parameter->setValueNotifyingHost (parameter->convertTo0to1 (clamped));
                continue;
            }
        }

        // The file does not hold the parameter, or holds a value that is not a number: the parameter goes to its default.
        parameter->setValueNotifyingHost (parameter->getDefaultValue());
    }

    return LoadResult::loaded;
}

bool saveToFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
{
    const auto xml = toXml (apvts);
    return xml->writeTo (file);
}

LoadResult loadFromFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file)
{
    if (! file.existsAsFile())
        return LoadResult::unreadable;

    const auto xml = juce::XmlDocument::parse (file);

    if (xml == nullptr)
        return LoadResult::notPreset;

    return applyXml (apvts, *xml);
}

} // namespace hordak::state::presetFile
