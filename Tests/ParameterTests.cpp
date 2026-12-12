// Unit tests for the plugin state (phase 5). The twelve vinyl parameters and the envelope follower are saved and restored
// through the XML of the state, a preset from before phase 5 loads with the new controls at rest, the morph between the A
// and B settings interpolates, and the MIDI assignments and snapshots survive a save.

#include <JuceHeader.h>

#include <cmath>
#include <iterator>
#include <vector>

#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"
#include "Parameters/PluginState.h"

namespace
{

using namespace hordak::params;

// Minimal processor, only so that an AudioProcessorValueTreeState can be created.
class ParameterTestHost final : public juce::AudioProcessor
{
public:
    const juce::String getName() const override { return "Parameter test host"; }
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

struct PlainValue
{
    const char* parameterId;
    float plain;
};

// Values away from rest for all twelve vinyl controls, in plain units. The RPM is the index 2, which is 78 RPM.
const PlainValue nonDefaultVinyl[]
{
    { id::vinylMechNoise, 0.3f }, { id::vinylElecNoise, 0.2f }, { id::vinylWear, 0.6f },
    { id::vinylDust, 0.4f },      { id::vinylScratch, 0.5f },   { id::vinylWarp, 0.7f },
    { id::vinylYear, 1957.0f },   { id::vinylRPM, 2.0f },       { id::vinylSpinDown, 1.0f },
    { id::vinylStereo, 0.25f },   { id::vinylInGain, 6.0f },    { id::vinylOutGain, -3.5f }
};

// The rest values of the same controls, and the envelope follower's.
const PlainValue vinylDefaults[]
{
    { id::vinylMechNoise, 0.0f }, { id::vinylElecNoise, 0.0f }, { id::vinylWear, 0.0f },
    { id::vinylDust, 0.0f },      { id::vinylScratch, 0.0f },   { id::vinylWarp, 0.0f },
    { id::vinylYear, 2020.0f },   { id::vinylRPM, 0.0f },       { id::vinylSpinDown, 0.0f },
    { id::vinylStereo, 0.0f },    { id::vinylInGain, 0.0f },    { id::vinylOutGain, 0.0f },
    { id::envFollowAmount, 0.0f }
};

bool nearlyEqual (float a, float b, float tolerance = 1.0e-3f)
{
    return std::abs (a - b) <= tolerance;
}

// Sets a parameter from its plain value, as a host or the editor would.
void setPlain (juce::AudioProcessorValueTreeState& apvts, const char* parameterId, float plainValue)
{
    if (auto* parameter = apvts.getParameter (parameterId))
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (plainValue));
}

float plainOf (juce::AudioProcessorValueTreeState& apvts, const char* parameterId)
{
    return apvts.getRawParameterValue (parameterId)->load();
}

void setAll (juce::AudioProcessorValueTreeState& apvts, const PlainValue* values, size_t count)
{
    for (size_t i = 0; i < count; ++i)
        setPlain (apvts, values[i].parameterId, values[i].plain);
}

void expectAll (juce::UnitTest& test, juce::AudioProcessorValueTreeState& apvts, const PlainValue* values, size_t count, const char* message)
{
    for (size_t i = 0; i < count; ++i)
    {
        const auto actual = plainOf (apvts, values[i].parameterId);
        test.expect (nearlyEqual (actual, values[i].plain),
                     juce::String (message) + ": " + values[i].parameterId + " is " + juce::String (actual)
                         + ", expected " + juce::String (values[i].plain));
    }
}

template <size_t N>
void expectAll (juce::UnitTest& test, juce::AudioProcessorValueTreeState& apvts, const PlainValue (&values)[N], const char* message)
{
    expectAll (test, apvts, values, N, message);
}

class ParameterTests final : public juce::UnitTest
{
public:
    ParameterTests() : juce::UnitTest ("Parameters and state") {}

    void runTest() override
    {
        beginTest ("TestAPVTS_VinylParams");
        {
            ParameterTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());

            setAll (apvts, nonDefaultVinyl, std::size (nonDefaultVinyl));

            // Snapshot A is the live state. Snapshot B differs in one control, so the test can check that each keeps its own.
            hordak::state::PluginState state;
            state.parameters = apvts.copyState().createCopy();
            state.snapshots[0] = state.parameters;

            setPlain (apvts, id::vinylWear, 0.1f);
            state.snapshots[1] = apvts.copyState().createCopy();
            setPlain (apvts, id::vinylWear, 0.6f);

            state.activeSnapshot = 0;

            const auto text = hordak::state::toXml (state)->toString();
            const auto parsed = juce::XmlDocument::parse (text);
            expect (parsed != nullptr, "the saved state parses back as XML");

            if (parsed == nullptr)
                return;

            const auto loaded = hordak::state::fromXml (*parsed);
            expect (loaded.parameters.isValid(), "the loaded state holds the parameters");

            // The XML keeps plain units: 6 dB is stored as 6, not as a fraction of the gain range.
            expect (nearlyEqual (hordak::state::plainValueOf (loaded.parameters, id::vinylInGain, -999.0f), 6.0f),
                    "the input gain is stored in dB");
            expect (nearlyEqual (hordak::state::plainValueOf (loaded.snapshots[0], id::vinylWear, -1.0f), 0.6f),
                    "snapshot A keeps its wear");
            expect (nearlyEqual (hordak::state::plainValueOf (loaded.snapshots[1], id::vinylWear, -1.0f), 0.1f),
                    "snapshot B keeps its own wear");
            expect (loaded.activeSnapshot == 0, "the active snapshot is kept");

            for (const auto& item : vinylDefaults)
                setPlain (apvts, item.parameterId, item.plain);

            hordak::state::applyParameters (apvts, loaded.parameters);
            expectAll (*this, apvts, nonDefaultVinyl, "after loading");
        }

        beginTest ("TestAPVTS_PresetCompatibility");
        {
            ParameterTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());

            setPlain (apvts, id::magnitude, 0.5f);

            // A preset from before phase 5: the same parameters, without the vinyl controls and the envelope follower.
            auto oldPreset = apvts.copyState().createCopy();

            for (int i = oldPreset.getNumChildren() - 1; i >= 0; --i)
            {
                const auto parameterId = oldPreset.getChild (i).getProperty ("id").toString();

                if (parameterId.startsWith ("vinyl") || parameterId == id::envFollowAmount)
                    oldPreset.removeChild (i, nullptr);
            }

            expect (oldPreset.getNumChildren() > 0, "the old preset still holds the older parameters");

            // The new controls are away from rest now, and the old preset must bring them back to rest.
            setAll (apvts, nonDefaultVinyl, std::size (nonDefaultVinyl));
            setPlain (apvts, id::magnitude, 1.0f);
            setPlain (apvts, id::envFollowAmount, 0.8f);

            const auto xml = oldPreset.createXml();
            expect (xml != nullptr, "the old preset is XML");

            if (xml == nullptr)
                return;

            const auto loaded = hordak::state::fromXml (*xml);
            expect (loaded.parameters.isValid(), "a preset from before phase 5 loads");
            expect (loaded.snapshots[0].isValid() && loaded.snapshots[1].isValid(), "both snapshots start from the old settings");

            hordak::state::applyParameters (apvts, loaded.parameters);

            expect (nearlyEqual (plainOf (apvts, id::magnitude), 0.5f), "the old preset's own settings are restored");
            expectAll (*this, apvts, vinylDefaults, "an old preset");
        }

        beginTest ("TestMorph_Interpolates");
        {
            ParameterTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());

            // Settings A: the start of each range. Settings B: the end. Bypass is left out of the morph.
            setPlain (apvts, id::vinylStereo, 0.0f);
            setPlain (apvts, id::vinylYear, 1920.0f);
            setPlain (apvts, id::vinylRPM, 0.0f);
            setPlain (apvts, id::magnitude, 0.2f);
            const auto settingsA = apvts.copyState().createCopy();

            setPlain (apvts, id::vinylStereo, 1.0f);
            setPlain (apvts, id::vinylYear, 2020.0f);
            setPlain (apvts, id::vinylRPM, 2.0f);
            setPlain (apvts, id::magnitude, 1.0f);
            const auto settingsB = apvts.copyState().createCopy();

            const std::vector<juce::String> excluded { id::bypass };

            hordak::state::morphParameters (apvts, settingsA, settingsB, 0.5f, excluded);
            expect (nearlyEqual (plainOf (apvts, id::vinylStereo), 0.5f), "the stereo control is halfway");
            expect (nearlyEqual (plainOf (apvts, id::vinylYear), 1970.0f), "the year is halfway, to the whole year");
            expect (nearlyEqual (plainOf (apvts, id::vinylRPM), 1.0f), "the speed is halfway: 45 RPM");
            expect (nearlyEqual (plainOf (apvts, id::magnitude), 0.6f), "the magnitude is halfway");

            hordak::state::morphParameters (apvts, settingsA, settingsB, 0.0f, excluded);
            expect (nearlyEqual (plainOf (apvts, id::vinylStereo), 0.0f) && nearlyEqual (plainOf (apvts, id::vinylYear), 1920.0f)
                        && nearlyEqual (plainOf (apvts, id::magnitude), 0.2f),
                    "a morph of 0 gives settings A");

            hordak::state::morphParameters (apvts, settingsA, settingsB, 1.0f, excluded);
            expect (nearlyEqual (plainOf (apvts, id::vinylStereo), 1.0f) && nearlyEqual (plainOf (apvts, id::vinylYear), 2020.0f)
                        && nearlyEqual (plainOf (apvts, id::magnitude), 1.0f),
                    "a morph of 1 gives settings B");
        }

        beginTest ("TestState_MidiAndSnapshotIndex_Survive");
        {
            hordak::state::PluginState state;
            state.midi = { { 7, "vinylWear" }, { 74, "magnitude" } };
            state.activeSnapshot = 1;

            const auto parsed = juce::XmlDocument::parse (hordak::state::toXml (state)->toString());
            expect (parsed != nullptr, "a state with MIDI assignments parses back");

            if (parsed == nullptr)
                return;

            const auto loaded = hordak::state::fromXml (*parsed);
            expect (loaded.activeSnapshot == 1, "the active snapshot is kept");
            expect (loaded.midi.size() == 2, "both MIDI assignments are kept");

            if (loaded.midi.size() == 2)
            {
                expect (loaded.midi[0].controller == 7 && loaded.midi[0].parameterId == "vinylWear", "CC 7 drives the vinyl wear");
                expect (loaded.midi[1].controller == 74 && loaded.midi[1].parameterId == "magnitude", "CC 74 drives the magnitude");
            }
        }

        beginTest ("TestState_RejectsOtherXml");
        {
            const auto other = juce::XmlDocument::parse ("<SOMETHING_ELSE/>");
            expect (other != nullptr, "the test XML parses");

            if (other != nullptr)
                expect (! hordak::state::fromXml (*other).parameters.isValid(), "XML that is not a HORDAK state loads nothing");
        }
    }
};

//==============================================================================
ParameterTests parameterTests;

} // namespace
