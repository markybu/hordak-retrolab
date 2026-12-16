#pragma once

#include <JuceHeader.h>

#include <vector>

// The factory presets, for the preset browser in the top bar. A preset is a recall of the sound settings: loading one sets
// the parameters it names, and puts every other sound parameter back to its default. Bypass, Magnitude and Dry/Wet are not
// touched, because they are performance controls rather than part of a sound.
//
// The values are plain values in each parameter's own units: a percentage is 0 to 100, a decibel value is in dB, a cutoff
// is in Hz, a pre-delay is in ms, and a choice is its index in the list. The IDs are those of hordak::params::id.
namespace hordak::presets
{

struct Value
{
    const char* parameterId;
    float value;
};

struct Preset
{
    const char* name;           // as the browser shows it
    const char* group;          // the browser section it is listed under: Master, Instruments, Analog tape, Lo-fi or Delay
    std::vector<Value> values;  // the parameters it sets; every other sound parameter is at its default
};

// All the factory presets, in the order the browser lists them.
const std::vector<Preset>& factoryPresets();

// Loads a preset: the sound parameters go back to their defaults, and then the preset's values are set. The changes go
// through the parameters, so the host sees them and its automation follows them.
void applyPreset (juce::AudioProcessorValueTreeState& apvts, const Preset& preset);

} // namespace hordak::presets
