#include "ParameterLayout.h"
#include "ParameterIDs.h"

#include "../DSP/NoiseEngine.h"

#include <cstddef>
#include <iterator>

namespace hordak::params
{

namespace
{
    // Choice lists, in the order of the master specification. The type list must match dsp::NoiseType.
    constexpr const char* const noiseTypeNames[] {
        "Vinyl Crackle", "Vinyl Surface Noise", "Cassette Hiss", "VHS Noise", "Analog Tape Hiss",
        "Electrical Hum", "Studio Room Noise", "Static Noise", "Dust and Random Transient Crackles"
    };

    constexpr const char* const noiseRoutingNames[] { "Pre", "Post" };

    static_assert (std::size (noiseTypeNames) == static_cast<std::size_t> (dsp::NoiseType::count),
                   "the choice list must match dsp::NoiseType");

    juce::ParameterID makeID (const char* identifier)
    {
        return juce::ParameterID { identifier, 1 };
    }

    template <std::size_t N>
    juce::StringArray toStringArray (const char* const (&names)[N])
    {
        juce::StringArray choices;

        for (const char* name : names)
            choices.add (name);

        return choices;
    }

    std::unique_ptr<juce::AudioParameterFloat> makeGainParameter (const char* identifier, const char* name)
    {
        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name,
                                                            juce::NormalisableRange<float> (-24.0f, 24.0f, 0.01f),
                                                            0.0f,
                                                            juce::AudioParameterFloatAttributes().withLabel ("dB"));
    }

    std::unique_ptr<juce::AudioParameterBool> makeToggleParameter (const char* identifier, const char* name,
                                                                   bool defaultOn)
    {
        return std::make_unique<juce::AudioParameterBool> (makeID (identifier), name, defaultOn);
    }

    std::unique_ptr<juce::AudioParameterChoice> makeChoiceParameter (const char* identifier, const char* name,
                                                                     const juce::StringArray& choices, int defaultIndex)
    {
        return std::make_unique<juce::AudioParameterChoice> (makeID (identifier), name, choices, defaultIndex);
    }

    // A percentage from 0 to 100, shown with a % sign. The DSP takes fractions; ParameterCache divides by 100.
    std::unique_ptr<juce::AudioParameterFloat> makePercentParameter (const char* identifier, const char* name,
                                                                     float defaultPercent)
    {
        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name,
                                                            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f),
                                                            defaultPercent,
                                                            juce::AudioParameterFloatAttributes().withLabel ("%"));
    }

    // A cutoff from 20 Hz to 20 kHz. The skew puts 1 kHz in the middle of the knob's travel.
    std::unique_ptr<juce::AudioParameterFloat> makeFrequencyParameter (const char* identifier, const char* name,
                                                                       float defaultHz)
    {
        juce::NormalisableRange<float> range (20.0f, 20000.0f);
        range.setSkewForCentre (1000.0f);

        return std::make_unique<juce::AudioParameterFloat> (makeID (identifier), name, range, defaultHz,
                                                            juce::AudioParameterFloatAttributes().withLabel ("Hz"));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Input and output stages (phase 2a).
    layout.add (makeGainParameter (id::inputGain, "Input Gain"));
    layout.add (makeGainParameter (id::outputGain, "Output Gain"));

    // Noise generator (phase 2b). Defaults are the screenshot values; the owner confirms them (Docs/PARAMETERS.md).
    layout.add (makeToggleParameter (id::noiseOn, "Noise On", false));
    layout.add (makeChoiceParameter (id::noiseType, "Noise Type", toStringArray (noiseTypeNames), 0));
    layout.add (makeChoiceParameter (id::noiseRouting, "Noise Routing", toStringArray (noiseRoutingNames), 0));
    layout.add (makePercentParameter (id::noiseAmount, "Noise Amount", 50.0f));
    layout.add (makePercentParameter (id::noiseTone, "Noise Tone", 50.0f));
    layout.add (makeFrequencyParameter (id::noiseHighCut, "Noise High Cut", 20000.0f));
    layout.add (makeFrequencyParameter (id::noiseLowCut, "Noise Low Cut", 20.0f));
    layout.add (makePercentParameter (id::noiseStereo, "Noise Stereo", 100.0f));
    layout.add (makePercentParameter (id::noiseFollow, "Noise Follow", 0.0f));
    layout.add (makePercentParameter (id::noiseDucking, "Noise Ducking", 0.0f));
    layout.add (makePercentParameter (id::noiseTexture, "Noise Texture", 50.0f));
    layout.add (makePercentParameter (id::noiseRandom, "Noise Random", 50.0f));

    return layout;
}

} // namespace hordak::params
