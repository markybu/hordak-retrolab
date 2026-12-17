// Unit tests for the factory presets (phase 7). The factory presets are listed in the browser's order and groups. Every value
// names a real parameter and sits inside its range. Loading a preset sets its values and puts the other sound controls back
// at their defaults, and leaves Bypass, Magnitude and Dry/Wet alone. Each preset runs a test tone through the signal chain,
// and its output is finite, neither silent nor loud.

#include <JuceHeader.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <memory>

#include "DSP/SignalChain.h"
#include "Parameters/ParameterCache.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"
#include "Presets/FactoryPresets.h"

namespace
{

// Shorter names. A bare "dsp" would clash with juce::dsp, because JuceHeader.h brings in "using namespace juce".
namespace dsp = hordak::dsp;
namespace params = hordak::params;
namespace id = hordak::params::id;

// Minimal processor, only so that an AudioProcessorValueTreeState can be created.
class PresetTestHost final : public juce::AudioProcessor
{
public:
    const juce::String getName() const override { return "Preset test host"; }
    void prepareToPlay (double, int) override {}
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override {}
    using juce::AudioProcessor::processBlock;
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override {}
    void setStateInformation (const void*, int) override {}
};

// Sets a parameter from its plain value, as a host or the editor would.
void setPlain (juce::AudioProcessorValueTreeState& apvts, const char* parameterId, float plainValue)
{
    if (auto* parameter = apvts.getParameter (parameterId))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
}

// The plain value of a parameter, as the processor reads it.
float plainOf (juce::AudioProcessorValueTreeState& apvts, const char* parameterId)
{
    return apvts.getRawParameterValue (parameterId)->load();
}

bool nearlyEqual (float a, float b)
{
    return std::abs (a - b) <= 1.0e-3f * juce::jmax (1.0f, std::abs (b));
}

// The browser's order and groups.
struct ExpectedPreset
{
    const char* name;
    const char* group;
};

const ExpectedPreset expectedOrder[]
{
    { "Clean / Default", "Master" },
    { "Master", "Master" },
    { "Guitarra", "Instruments" },
    { "Viol\xc3\xa3o", "Instruments" },
    { "Baixo", "Instruments" },
    { "Vocal", "Instruments" },
    { "50s analog tape", "Analog tape" },
    { "60s analog tape", "Analog tape" },
    { "70s analog tape", "Analog tape" },
    { "Cola de fita", "Analog tape" },
    { "Voz de telefone", "Lo-fi" },
    { "R\xc3\xa1" "dio AM", "Lo-fi" },
    { "Fita gasta", "Lo-fi" },
    { "Gravador 8 pistas", "Lo-fi" },
    { "Vinil antigo", "Lo-fi" },
    { "Eco 60s", "Delay" },
    { "Eco 70s", "Delay" },
    { "Dub", "Delay" }
};

// The factory preset with this name. The tests look presets up by name, so they do not depend on where a preset sits in the
// list. If the name is missing, the first preset is returned, and the test that checks the browser's order reports the name.
const hordak::presets::Preset& presetNamed (const char* name)
{
    const auto& all = hordak::presets::factoryPresets();

    for (const auto& preset : all)
    {
        if (juce::String (preset.name) == name)
            return preset;
    }

    return all.front();
}

class PresetTests final : public juce::UnitTest
{
public:
    PresetTests() : juce::UnitTest ("Factory presets", "Hordak Presets") {}

    void runTest() override
    {
        const auto& all = hordak::presets::factoryPresets();

        beginTest ("the factory presets are listed in the browser's order, in their groups");
        {
            expectEquals (static_cast<int> (all.size()), static_cast<int> (std::size (expectedOrder)));

            for (size_t i = 0; i < std::min (all.size(), std::size (expectedOrder)); ++i)
            {
                expect (juce::String (all[i].name) == juce::String (expectedOrder[i].name),
                        "preset " + juce::String (static_cast<int> (i)) + " is " + juce::String (all[i].name));
                expect (juce::String (all[i].group) == juce::String (expectedOrder[i].group),
                        juce::String (all[i].name) + " is in the wrong group");
            }
        }

        beginTest ("every value names a real parameter, and sits inside the parameter's range");
        {
            PresetTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            for (const auto& preset : all)
            {
                for (const auto& value : preset.values)
                {
                    const auto where = juce::String (preset.name) + ", " + juce::String (value.parameterId);
                    auto* parameter = apvts.getParameter (value.parameterId);

                    if (parameter == nullptr)
                    {
                        expect (false, where + ": there is no such parameter");
                        continue;
                    }

                    const auto range = apvts.getParameterRange (value.parameterId);
                    expect (value.value >= range.start - 1.0e-4f && value.value <= range.end + 1.0e-4f,
                            where + ": " + juce::String (value.value) + " is outside " + juce::String (range.start)
                                + " to " + juce::String (range.end));

                    if (dynamic_cast<juce::AudioParameterBool*> (parameter) != nullptr)
                        expect (juce::exactlyEqual (value.value, 0.0f) || juce::exactlyEqual (value.value, 1.0f),
                                where + ": a switch takes 0 or 1");
                    else if (dynamic_cast<juce::AudioParameterChoice*> (parameter) != nullptr)
                        expect (juce::exactlyEqual (value.value, std::floor (value.value)),
                                where + ": a choice takes a whole index");
                }
            }
        }

        beginTest ("loading a preset sets its values, and puts the other sound controls back at their defaults");
        {
            PresetTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            // Move away from the defaults: modules and controls that the 70s preset does not set.
            setPlain (apvts, id::spaceOn, 1.0f);
            setPlain (apvts, id::spaceType, 3.0f);
            setPlain (apvts, id::digitalOn, 1.0f);
            setPlain (apvts, id::digitalBits, 8.0f);
            setPlain (apvts, id::codecOn, 1.0f);
            setPlain (apvts, id::codecBandwidth, 25.0f);
            setPlain (apvts, id::masterLowCut, 500.0f);
            setPlain (apvts, id::inputGain, 6.0f);

            hordak::presets::applyPreset (apvts, presetNamed ("70s analog tape"));

            expect (plainOf (apvts, id::spaceOn) < 0.5f, "space, which the preset leaves out, is off");
            expect (nearlyEqual (plainOf (apvts, id::spaceType), 1.0f), "the space type is back at its default");
            expect (plainOf (apvts, id::digitalOn) < 0.5f, "digital degradation, which the preset leaves out, is off");
            expect (nearlyEqual (plainOf (apvts, id::digitalBits), 16.0f), "the bits are back at 16");
            expect (plainOf (apvts, id::codecOn) < 0.5f, "the codec, which the preset leaves out, is off");
            expect (nearlyEqual (plainOf (apvts, id::codecBandwidth), 60.0f), "the codec bandwidth is back at its default");
            expect (nearlyEqual (plainOf (apvts, id::masterLowCut), 20.0f), "the master low cut is back at its default");
            expect (nearlyEqual (plainOf (apvts, id::inputGain), 0.0f), "the input gain is back at 0 dB");

            // The values that the preset sets are there.
            expect (nearlyEqual (plainOf (apvts, id::wowFlutterWow), 15.0f), "the wow is the preset's 15 %");
            expect (nearlyEqual (plainOf (apvts, id::wearAmount), 10.0f), "the wear is the preset's 10 %");
        }

        beginTest ("a preset leaves Bypass, Magnitude and Dry/Wet as they are");
        {
            PresetTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());

            setPlain (apvts, id::bypass, 1.0f);
            setPlain (apvts, id::magnitude, 40.0f);
            setPlain (apvts, id::dryWet, 60.0f);

            hordak::presets::applyPreset (apvts, presetNamed ("Master"));

            expect (plainOf (apvts, id::bypass) > 0.5f, "Bypass was changed by a preset");
            expect (nearlyEqual (plainOf (apvts, id::magnitude), 40.0f), "Magnitude was changed by a preset");
            expect (nearlyEqual (plainOf (apvts, id::dryWet), 60.0f), "Dry/Wet was changed by a preset");
        }

        beginTest ("each preset runs a test tone through the signal chain: finite, not silent, not loud");
        {
            constexpr double sampleRate = 48000.0;
            constexpr int blockSize = 512;
            constexpr int blocks = 200;         // about 2 s of audio
            constexpr int settleBlocks = 50;    // the first 0.5 s is left out of the level, while the filters and the reverb settle

            for (const auto& preset : all)
            {
                PresetTestHost host;
                juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", params::createLayout());
                hordak::presets::applyPreset (apvts, preset);

                params::ParameterCache cache;
                cache.bind (apvts);

                dsp::SignalSettings settings;
                cache.read (settings);

                auto chain = std::make_unique<dsp::SignalChain>();
                chain->prepare (sampleRate, blockSize, 2);
                chain->reset();
                chain->setSettings (settings);

                juce::AudioBuffer<float> buffer (2, blockSize);
                const auto increment = juce::MathConstants<double>::twoPi * 1000.0 / sampleRate;
                double phase = 0.0;
                bool finite = true;
                float peak = 0.0f;
                double sumOfSquares = 0.0;
                int measured = 0;

                for (int block = 0; block < blocks; ++block)
                {
                    for (int n = 0; n < blockSize; ++n)
                    {
                        const auto sample = static_cast<float> (0.25 * std::sin (phase));
                        phase += increment;
                        buffer.setSample (0, n, sample);
                        buffer.setSample (1, n, sample);
                    }

                    chain->process (buffer);

                    for (int channel = 0; channel < 2; ++channel)
                    {
                        for (int n = 0; n < blockSize; ++n)
                        {
                            const auto output = buffer.getSample (channel, n);
                            finite = finite && std::isfinite (output);
                            peak = juce::jmax (peak, std::abs (output));

                            if (block >= settleBlocks)
                            {
                                sumOfSquares += static_cast<double> (output) * static_cast<double> (output);
                                ++measured;
                            }
                        }
                    }
                }

                const auto rms = std::sqrt (sumOfSquares / juce::jmax (1, measured));
                const auto presetName = juce::String (preset.name);

                expect (finite, presetName + ": the output is not finite");
                expect (peak < 2.0f, presetName + ": the peak is " + juce::String (peak));
                expect (rms > 0.01, presetName + ": the output is nearly silent, RMS " + juce::String (rms));
            }
        }
    }
};

//==============================================================================
PresetTests presetTests;

} // namespace
