// Unit tests for the user presets saved to a file: a preset comes back as it was saved, the performance controls stay out of it,
// a file that is not a preset changes nothing, unknown parameters are ignored, and out-of-range values are clamped.

#include <JuceHeader.h>

#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"
#include "Parameters/PresetFile.h"

namespace
{

namespace params = hordak::params;
namespace presetFile = hordak::state::presetFile;

// Minimal processor, only so that an AudioProcessorValueTreeState can be created (the same as in DSPTests.cpp).
class HostProcessor final : public juce::AudioProcessor
{
public:
    const juce::String getName() const override { return "Test host"; }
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

// A file name that does not exist yet, removed when the test is done with it.
struct TemporaryPreset
{
    TemporaryPreset()
        : file (juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("hordak-preset-test", presetFile::fileExtension))
    {
    }

    ~TemporaryPreset()
    {
        file.deleteFile();
    }

    juce::File file;
};

// Sets a parameter to a plain value, in its own units.
void setPlain (juce::AudioProcessorValueTreeState& apvts, const juce::String& parameterId, float value)
{
    auto* parameter = apvts.getParameter (parameterId);
    parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

float plainOf (juce::AudioProcessorValueTreeState& apvts, const juce::String& parameterId)
{
    return apvts.getRawParameterValue (parameterId)->load();
}

//==============================================================================
class PresetFileTests final : public juce::UnitTest
{
public:
    PresetFileTests() : juce::UnitTest ("User presets in a file", "Hordak Parameters") {}

    void runTest() override
    {
        beginTest ("a preset comes back as it was saved");
        {
            HostProcessor sourceHost;
            HostProcessor targetHost;
            juce::AudioProcessorValueTreeState source (sourceHost, nullptr, "PARAMETERS", params::createLayout());
            juce::AudioProcessorValueTreeState target (targetHost, nullptr, "PARAMETERS", params::createLayout());

            setPlain (source, params::id::vinylWear, 0.7f);
            setPlain (source, params::id::vinylYear, 1960.0f);
            setPlain (source, params::id::vinylRPM, 1.0f);   // the choice index: 45 RPM

            TemporaryPreset preset;
            expect (presetFile::saveToFile (source, preset.file), "the preset is written");
            expect (presetFile::loadFromFile (target, preset.file) == presetFile::LoadResult::loaded, "the preset loads");

            expectWithinAbsoluteError (plainOf (target, params::id::vinylWear), 0.7f, 0.0001f, "the wear comes back");
            expectWithinAbsoluteError (plainOf (target, params::id::vinylYear), 1960.0f, 0.001f, "the year comes back");
            expectWithinAbsoluteError (plainOf (target, params::id::vinylRPM), 1.0f, 0.001f, "the RPM choice comes back");
        }

        beginTest ("the performance controls are neither saved nor loaded");
        {
            HostProcessor sourceHost;
            HostProcessor targetHost;
            juce::AudioProcessorValueTreeState source (sourceHost, nullptr, "PARAMETERS", params::createLayout());
            juce::AudioProcessorValueTreeState target (targetHost, nullptr, "PARAMETERS", params::createLayout());

            setPlain (source, params::id::bypass, 1.0f);
            setPlain (source, params::id::magnitude, 30.0f);
            setPlain (source, params::id::dryWet, 20.0f);
            setPlain (source, params::id::tapeStopOn, 1.0f);
            setPlain (source, params::id::vinylSpinDown, 1.0f);

            const auto xml = presetFile::toXml (source);
            const auto* parameters = xml->getChildByName (presetFile::parametersTag);

            expect (parameters != nullptr, "the preset holds a PARAMETERS element");

            if (parameters != nullptr)
            {
                expect (parameters->getChildByAttribute ("id", params::id::bypass) == nullptr, "Bypass is not written");
                expect (parameters->getChildByAttribute ("id", params::id::magnitude) == nullptr, "Magnitude is not written");
                expect (parameters->getChildByAttribute ("id", params::id::dryWet) == nullptr, "Dry/Wet is not written");
                expect (parameters->getChildByAttribute ("id", params::id::tapeStopOn) == nullptr, "TAPE STOP is not written");
                expect (parameters->getChildByAttribute ("id", params::id::vinylSpinDown) == nullptr, "Spin Down is not written");
            }

            TemporaryPreset preset;
            expect (presetFile::saveToFile (source, preset.file), "the preset is written");

            setPlain (target, params::id::dryWet, 90.0f);
            setPlain (target, params::id::magnitude, 55.0f);
            setPlain (target, params::id::tapeStopOn, 1.0f);
            setPlain (target, params::id::vinylSpinDown, 1.0f);
            expect (presetFile::loadFromFile (target, preset.file) == presetFile::LoadResult::loaded, "the preset loads");

            expectWithinAbsoluteError (plainOf (target, params::id::dryWet), 90.0f, 0.001f, "Dry/Wet keeps its value");
            expectWithinAbsoluteError (plainOf (target, params::id::magnitude), 55.0f, 0.001f, "Magnitude keeps its value");
            expectWithinAbsoluteError (plainOf (target, params::id::bypass), 0.0f, 0.001f, "Bypass stays off");
            expectWithinAbsoluteError (plainOf (target, params::id::tapeStopOn), 1.0f, 0.001f, "TAPE STOP is left as it was");
            expectWithinAbsoluteError (plainOf (target, params::id::vinylSpinDown), 1.0f, 0.001f, "Spin Down is left as it was");
        }

        beginTest ("a file that is not a preset, or is from a later version, changes nothing");
        {
            HostProcessor targetHost;
            juce::AudioProcessorValueTreeState target (targetHost, nullptr, "PARAMETERS", params::createLayout());
            setPlain (target, params::id::vinylWear, 0.4f);

            TemporaryPreset other;
            other.file.replaceWithText ("<SOMETHING_ELSE/>");
            expect (presetFile::loadFromFile (target, other.file) == presetFile::LoadResult::notPreset, "another XML is refused");

            other.file.replaceWithText ("this is not XML at all");
            expect (presetFile::loadFromFile (target, other.file) == presetFile::LoadResult::notPreset, "text that is not XML is refused");

            TemporaryPreset future;
            future.file.replaceWithText ("<HORDAK_PRESET version=\"2\"><PARAMETERS><PARAM id=\"vinylWear\" value=\"0.9\"/></PARAMETERS></HORDAK_PRESET>");
            expect (presetFile::loadFromFile (target, future.file) == presetFile::LoadResult::newerVersion, "a later version is refused");

            TemporaryPreset missing;
            expect (presetFile::loadFromFile (target, missing.file) == presetFile::LoadResult::unreadable, "a missing file is unreadable");

            expectWithinAbsoluteError (plainOf (target, params::id::vinylWear), 0.4f, 0.0001f, "the wear is unchanged by every refusal");
        }

        beginTest ("unknown parameters are ignored, values out of range are clamped, and a missing parameter goes to its default");
        {
            HostProcessor targetHost;
            juce::AudioProcessorValueTreeState target (targetHost, nullptr, "PARAMETERS", params::createLayout());
            setPlain (target, params::id::vinylStereo, 0.5f);

            TemporaryPreset edited;
            edited.file.replaceWithText ("<HORDAK_PRESET version=\"1\"><PARAMETERS>"
                                         "<PARAM id=\"noSuchParameter\" value=\"5\"/>"
                                         "<PARAM id=\"vinylYear\" value=\"3000\"/>"
                                         "<PARAM id=\"vinylWear\" value=\"7.5\"/>"
                                         "</PARAMETERS></HORDAK_PRESET>");

            expect (presetFile::loadFromFile (target, edited.file) == presetFile::LoadResult::loaded, "the edited preset loads");
            expectWithinAbsoluteError (plainOf (target, params::id::vinylYear), 2020.0f, 0.001f, "a year above the range is clamped to 2020");
            expectWithinAbsoluteError (plainOf (target, params::id::vinylWear), 1.0f, 0.0001f, "a wear above 1 is clamped to 1");
            expectWithinAbsoluteError (plainOf (target, params::id::vinylStereo), 0.0f, 0.0001f, "a parameter the file does not hold is at its default");
        }
    }
};

//==============================================================================
PresetFileTests presetFileTests;

} // namespace
