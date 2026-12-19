#pragma once

#include <JuceHeader.h>

#include <memory>

namespace hordak::state::presetFile
{

//==============================================================================
// A user preset: the sound of the plugin saved to a file, so that it can be kept and opened again. Pure: it reads and writes the
// parameters of an AudioProcessorValueTreeState and no other state, so the tests can round-trip a preset without a host.
//
// Layout of the file (version 1):
//   <HORDAK_PRESET version="1">
//     <PARAMETERS>
//       <PARAM id="vinylWear" value="0.4"/>      one per sound parameter, as its plain value
//     </PARAMETERS>
//   </HORDAK_PRESET>
//
// The file holds the sound parameters only. The performance controls are neither saved nor loaded: Bypass, Magnitude and
// Dry/Wet as for the factory presets, and TAPE STOP and Spin Down, so that a preset never stops the platter or the reels.
// A parameter the file does not hold goes to its default, so a file from an older version loads as a whole sound.
// Unknown parameters are ignored, and every value is clamped to the range of its parameter.
inline constexpr const char* rootTag = "HORDAK_PRESET";
inline constexpr const char* parametersTag = "PARAMETERS";
inline constexpr const char* parameterTag = "PARAM";
inline constexpr int currentVersion = 1;
inline constexpr const char* fileExtension = ".hrpreset";

enum class LoadResult
{
    loaded,         // the parameters were set from the file
    unreadable,     // the file does not exist, or cannot be read
    notPreset,      // the file is not a HORDAK RETROLAB preset
    newerVersion    // the file was saved by a later version of the plugin
};

// The XML of the sound parameters, as a preset file holds them. Never null.
std::unique_ptr<juce::XmlElement> toXml (juce::AudioProcessorValueTreeState& apvts);

// Sets the sound parameters from the XML of a preset. A notPreset or newerVersion result changes nothing.
LoadResult applyXml (juce::AudioProcessorValueTreeState& apvts, const juce::XmlElement& xml);

// Writes the sound parameters to the file. Returns false when the file cannot be written.
bool saveToFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file);

// Reads a preset from the file, and sets the sound parameters from it.
LoadResult loadFromFile (juce::AudioProcessorValueTreeState& apvts, const juce::File& file);

} // namespace hordak::state::presetFile
