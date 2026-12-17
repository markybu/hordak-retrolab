// Unit tests for the A and B snapshots and the morph between them (phase 6). The rules are checked on the controller alone, with
// a stub host and the plugin's parameters: selecting and copying keep the settings of each slot, a morph moves the live settings
// between its two ends without changing the ends, a saved state keeps both slots, and a refused state changes nothing.

#include <JuceHeader.h>

#include <cmath>

#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"
#include "Parameters/PluginState.h"
#include "Parameters/SnapshotController.h"

namespace
{

using namespace hordak::params;

// Minimal processor, only so that an AudioProcessorValueTreeState can be created.
class SnapshotTestHost final : public juce::AudioProcessor
{
public:
    const juce::String getName() const override { return "Snapshot test host"; }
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

// Settings A and B for the morph: the start and the end of each range. The bypass is not in them, because the morph leaves it alone.
const PlainValue settingsA[]
{
    { id::magnitude, 0.2f }, { id::vinylStereo, 0.0f }, { id::vinylYear, 1920.0f }, { id::vinylRPM, 0.0f }
};

const PlainValue settingsB[]
{
    { id::magnitude, 1.0f }, { id::vinylStereo, 1.0f }, { id::vinylYear, 2020.0f }, { id::vinylRPM, 2.0f }
};

// The plugin's parameters with a snapshot controller that reads them. No processor is needed.
struct SnapshotRig
{
    SnapshotTestHost host;
    juce::AudioProcessorValueTreeState apvts { host, nullptr, "PARAMETERS", hordak::params::createLayout() };
    hordak::state::SnapshotController snapshots { apvts };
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

template <size_t N>
void setAll (juce::AudioProcessorValueTreeState& apvts, const PlainValue (&values)[N])
{
    for (const auto& value : values)
        setPlain (apvts, value.parameterId, value.plain);
}

// True when every listed parameter holds its plain value.
template <size_t N>
bool holds (juce::AudioProcessorValueTreeState& apvts, const PlainValue (&values)[N])
{
    for (const auto& value : values)
        if (! nearlyEqual (plainOf (apvts, value.parameterId), value.plain))
            return false;

    return true;
}

// Leaves A holding settings A and B holding settings B, with A active and the live settings equal to A.
void arrangeSlots (juce::AudioProcessorValueTreeState& apvts, hordak::state::SnapshotController& snapshots)
{
    setAll (apvts, settingsA);
    snapshots.select (1);   // A stores settings A; B, which still holds the start settings, becomes live
    setAll (apvts, settingsB);
    snapshots.select (0);   // B stores settings B; A becomes live again
}

class SnapshotTests final : public juce::UnitTest
{
public:
    SnapshotTests() : juce::UnitTest ("Snapshots and morph") {}

    void runTest() override
    {
        beginTest ("TestSnapshots_StartAsA");
        {
            SnapshotRig rig;

            expect (rig.snapshots.getActive() == 0, "A is active at start");
            expect (! rig.snapshots.isMorphing(), "no morph runs at start");

            hordak::state::PluginState state;
            rig.snapshots.fillState (state);

            expect (state.activeSnapshot == 0, "the saved state says A is active");
            expect (state.parameters.isValid() && state.snapshots[0].isValid() && state.snapshots[1].isValid(),
                    "the saved state holds the live settings and both slots");
        }

        beginTest ("TestSnapshots_SelectStoresLiveSettings");
        {
            SnapshotRig rig;
            auto& apvts = rig.apvts;
            auto& snapshots = rig.snapshots;

            const auto start = plainOf (apvts, id::magnitude);   // B starts with the same settings as A
            expect (! nearlyEqual (start, 0.2f), "the test value differs from the start settings");

            setPlain (apvts, id::magnitude, 0.2f);
            snapshots.select (1);   // A keeps 0.2, and B becomes live with its own settings
            expect (snapshots.getActive() == 1, "B is active after it is selected");
            expect (nearlyEqual (plainOf (apvts, id::magnitude), start), "B brings its own settings, not those of A");

            snapshots.select (0);
            expect (nearlyEqual (plainOf (apvts, id::magnitude), 0.2f), "selecting A brings back the settings it kept");

            setPlain (apvts, id::magnitude, 0.9f);
            snapshots.select (0);   // already active: nothing changes
            expect (nearlyEqual (plainOf (apvts, id::magnitude), 0.9f), "selecting the active slot changes nothing");

            snapshots.select (7);   // not a slot
            expect (snapshots.getActive() == 0 && nearlyEqual (plainOf (apvts, id::magnitude), 0.9f),
                    "a slot other than A or B is ignored");
        }

        beginTest ("TestSnapshots_CopyRules");
        {
            SnapshotRig rig;
            auto& apvts = rig.apvts;
            auto& snapshots = rig.snapshots;

            setPlain (apvts, id::magnitude, 0.2f);
            snapshots.copy (0, 1);   // A is active, so its live settings are stored first, then copied into B
            snapshots.select (1);
            expect (nearlyEqual (plainOf (apvts, id::magnitude), 0.2f), "copying A into B gives B the live settings");

            setPlain (apvts, id::magnitude, 0.7f);
            snapshots.copy (1, 0);   // B is active: its live settings are stored, then copied into A
            snapshots.select (0);
            expect (nearlyEqual (plainOf (apvts, id::magnitude), 0.7f), "copying B into A gives A the live settings of B");

            setPlain (apvts, id::magnitude, 0.3f);
            snapshots.select (1);    // A keeps 0.3, and B (0.7) becomes live
            snapshots.copy (0, 1);   // B is active, so the copy of A becomes live
            expect (snapshots.getActive() == 1 && nearlyEqual (plainOf (apvts, id::magnitude), 0.3f),
                    "copying into the active slot makes the copy live");

            snapshots.copy (0, 0);
            snapshots.copy (3, 0);
            snapshots.copy (1, -1);
            expect (snapshots.getActive() == 1 && nearlyEqual (plainOf (apvts, id::magnitude), 0.3f),
                    "a copy from a slot to itself, or to or from a slot that does not exist, changes nothing");
        }

        beginTest ("TestMorph_MixesAndKeepsEnds");
        {
            SnapshotRig rig;
            auto& apvts = rig.apvts;
            auto& snapshots = rig.snapshots;
            arrangeSlots (apvts, snapshots);

            snapshots.morph (0.5f);
            expect (snapshots.isMorphing(), "a morph between the ends is running");
            expect (nearlyEqual (plainOf (apvts, id::magnitude), 0.6f) && nearlyEqual (plainOf (apvts, id::vinylStereo), 0.5f)
                        && nearlyEqual (plainOf (apvts, id::vinylYear), 1970.0f) && nearlyEqual (plainOf (apvts, id::vinylRPM), 1.0f),
                    "halfway, the live settings are the mix of A and B");

            // The first move stored the live settings in A, so the next move mixes from the same two ends.
            snapshots.morph (0.25f);
            expect (nearlyEqual (plainOf (apvts, id::magnitude), 0.4f), "a second move mixes from the same ends");

            snapshots.morph (0.0f);
            expect (! snapshots.isMorphing() && snapshots.getActive() == 0 && holds (apvts, settingsA),
                    "a morph of 0 gives settings A, and A becomes active");

            snapshots.morph (1.0f);
            expect (! snapshots.isMorphing() && snapshots.getActive() == 1 && holds (apvts, settingsB),
                    "a morph of 1 gives settings B, and B becomes active");
        }

        beginTest ("TestMorph_BypassIsNotMorphed");
        {
            SnapshotRig rig;
            auto& apvts = rig.apvts;
            auto& snapshots = rig.snapshots;
            arrangeSlots (apvts, snapshots);
            setPlain (apvts, id::bypass, 1.0f);

            snapshots.morph (0.5f);
            expect (nearlyEqual (plainOf (apvts, id::bypass), 1.0f), "the bypass stays as it was set during a morph");

            snapshots.morph (1.0f);
            expect (nearlyEqual (plainOf (apvts, id::bypass), 1.0f) && holds (apvts, settingsB),
                    "and it stays as it was set at the end of a morph");
        }

        beginTest ("TestSnapshots_SelectAndCopyEndMorph");
        {
            SnapshotRig rig;
            auto& apvts = rig.apvts;
            auto& snapshots = rig.snapshots;
            arrangeSlots (apvts, snapshots);

            snapshots.morph (0.5f);
            snapshots.select (1);
            expect (! snapshots.isMorphing() && snapshots.getActive() == 1, "selecting B ends a morph");
            expect (holds (apvts, settingsB), "B is live after the select, not the mix");

            snapshots.select (0);
            expect (holds (apvts, settingsA), "A kept the settings it had before the morph");

            snapshots.morph (0.5f);
            snapshots.copy (0, 1);
            expect (! snapshots.isMorphing() && holds (apvts, settingsA), "copying ends a morph and keeps the settings of A");

            snapshots.select (1);
            expect (holds (apvts, settingsA), "B is now a copy of A");
        }

        beginTest ("TestSnapshots_SaveAndLoadKeepSlots");
        {
            SnapshotRig rig;
            arrangeSlots (rig.apvts, rig.snapshots);

            hordak::state::PluginState state;
            rig.snapshots.fillState (state);

            const auto parsed = juce::XmlDocument::parse (hordak::state::toXml (state)->toString());
            expect (parsed != nullptr, "the saved state parses back as XML");

            if (parsed != nullptr)
            {
                SnapshotRig loaded;
                expect (loaded.snapshots.restoreState (hordak::state::fromXml (*parsed)), "a saved state loads");
                expect (holds (loaded.apvts, settingsA), "the live settings come back");
                expect (loaded.snapshots.getActive() == 0, "A is active after the load");

                loaded.snapshots.select (1);
                expect (holds (loaded.apvts, settingsB), "B comes back as it was saved");
            }
        }

        beginTest ("TestSnapshots_SaveDuringMorphHoldsEnds");
        {
            SnapshotRig rig;
            arrangeSlots (rig.apvts, rig.snapshots);
            rig.snapshots.morph (0.5f);

            hordak::state::PluginState state;
            rig.snapshots.fillState (state);

            expect (nearlyEqual (hordak::state::plainValueOf (state.parameters, id::magnitude, -1.0f), 0.2f),
                    "a state saved during a morph holds the settings from before it, not the mix");
            expect (nearlyEqual (hordak::state::plainValueOf (state.snapshots[1], id::magnitude, -1.0f), 1.0f),
                    "B is saved as it is stored");
            expect (rig.snapshots.isMorphing(), "saving does not end the morph");
        }

        beginTest ("TestSnapshots_InvalidStateIgnored");
        {
            SnapshotRig rig;
            arrangeSlots (rig.apvts, rig.snapshots);

            hordak::state::PluginState empty;
            expect (! rig.snapshots.restoreState (empty), "a state with no parameters is refused");
            expect (holds (rig.apvts, settingsA) && rig.snapshots.getActive() == 0,
                    "the live settings and the active slot are kept");

            rig.snapshots.morph (0.5f);
            expect (! rig.snapshots.restoreState (empty) && rig.snapshots.isMorphing(), "a refused state leaves a morph running");
        }

        beginTest ("TestSnapshots_RestoreEndsMorph");
        {
            SnapshotRig rig;
            arrangeSlots (rig.apvts, rig.snapshots);
            rig.snapshots.morph (0.5f);

            hordak::state::PluginState state;
            rig.snapshots.fillState (state);   // holds settings A, as they were before the morph

            expect (rig.snapshots.restoreState (state), "a valid state loads during a morph");
            expect (! rig.snapshots.isMorphing(), "loading a state ends the morph");
            expect (holds (rig.apvts, settingsA), "the loaded live settings are A");
        }
    }
};

//==============================================================================
SnapshotTests snapshotTests;

} // namespace
