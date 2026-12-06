#pragma once

#include <JuceHeader.h>

namespace hordak::params
{

// Builds the parameter tree for the processor's AudioProcessorValueTreeState.
// Not real-time safe; called once from the processor constructor.
juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

} // namespace hordak::params
