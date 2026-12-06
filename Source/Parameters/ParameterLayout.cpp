#include "ParameterLayout.h"
#include "ParameterIDs.h"

namespace hordak::params
{

namespace
{
    juce::ParameterID makeID (const char* identifier)
    {
        return juce::ParameterID { identifier, 1 };
    }

    std::unique_ptr<juce::AudioParameterFloat> makeGainParameter (const char* identifier, const char* name)
    {
        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name,
                                                            juce::NormalisableRange<float> (-24.0f, 24.0f, 0.01f),
                                                            0.0f,
                                                            juce::AudioParameterFloatAttributes().withLabel ("dB"));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (makeGainParameter (id::inputGain, "Input Gain"));
    layout.add (makeGainParameter (id::outputGain, "Output Gain"));

    return layout;
}

} // namespace hordak::params
