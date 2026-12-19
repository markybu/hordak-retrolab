// Unit tests for the interface's data and logic (phase 5): the layout shows each of the 141 parameters once, every control
// has the parameter type it needs, each module fits its rack unit, the value text matches the screenshots, the A and B slots
// keep separate settings, and
// the meters jump up and fall at their set rate. The window itself is checked by eye, against Docs/reference.

#include <JuceHeader.h>

#include <array>
#include <cmath>
#include <set>
#include <string>
#include <vector>

#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"
#include "Presets/FactoryPresets.h"
#include "UI/ControlFormat.h"
#include "UI/ControlLayout.h"
#include "UI/ControlPages.h"
#include "UI/CustomKnob.h"
#include "UI/FactoryPresetBrowser.h"
#include "UI/GlobalBar.h"
#include "UI/MachinePanel.h"
#include "UI/MeterBallistics.h"
#include "UI/ModuleCard.h"
#include "UI/RackLayout.h"
#include "UI/SnapshotSlots.h"

namespace
{

using hordak::ui::ControlKind;
using hordak::ui::ControlSpec;
using hordak::ui::Format;
using hordak::ui::Page;

// Minimal processor, only so that an AudioProcessorValueTreeState can be created.
class UiTestHost final : public juce::AudioProcessor
{
public:
    const juce::String getName() const override { return "UI test host"; }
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

// Stands in for the editor's MIDI learn: no controller is ever assigned, so every knob reports none.
class NoMidi final : public hordak::ui::MidiLearnTarget
{
public:
    void startMidiLearn (const juce::String&) override {}
    void cancelMidiLearn() override {}
    bool isMidiLearning (const juce::String&) const override { return false; }
    int getMidiController (const juce::String&) const override { return -1; }
    int getMidiNote (const juce::String&) const override { return -1; }
    void clearMidiAssignment (const juce::String&) override {}
};

// Every parameter ID the interface shows: the module switches and controls of all three pages, the bottom bar and Bypass.
std::vector<std::string> interfaceIds()
{
    std::vector<std::string> ids;

    const auto addPanels = [&ids] (const std::vector<hordak::ui::PanelSpec>& panels)
    {
        for (const auto& panel : panels)
        {
            if (panel.ledParameterId != nullptr)
                ids.emplace_back (panel.ledParameterId);

            for (const auto& control : panel.controls)
                ids.emplace_back (control.parameterId);
        }
    };

    addPanels (hordak::ui::panelsOf (Page::modules));
    addPanels (hordak::ui::panelsOf (Page::tape));
    addPanels (hordak::ui::panelsOf (Page::vinyl));

    for (const auto& control : hordak::ui::globalControls())
        ids.emplace_back (control.parameterId);

    ids.emplace_back (hordak::ui::bypassControl().parameterId);

    return ids;
}

// A knob takes a float or a whole-number parameter (Year is whole), a combo box a choice and a toggle a boolean.
bool kindMatches (const ControlSpec& control, const juce::RangedAudioParameter* parameter)
{
    switch (control.kind)
    {
        case ControlKind::knob:
            return dynamic_cast<const juce::AudioParameterFloat*> (parameter) != nullptr
                || dynamic_cast<const juce::AudioParameterInt*> (parameter) != nullptr;

        case ControlKind::combo:
            return dynamic_cast<const juce::AudioParameterChoice*> (parameter) != nullptr;

        case ControlKind::toggle:
            return dynamic_cast<const juce::AudioParameterBool*> (parameter) != nullptr;

        case ControlKind::trigger:
            return dynamic_cast<const juce::AudioParameterFloat*> (parameter) != nullptr;
    }

    return false;
}

// The page on each tab, in the order of the tabs.
Page pageOfTab (int tab)
{
    const std::array<Page, 3> tabPages { Page::modules, Page::tape, Page::vinyl };
    return tabPages[static_cast<size_t> (tab)];
}

// The children a page holds. Each module is a unit, and each unit left over holds a blank panel, except on VINYL, where the
// machine spans the six units left over as one component.
int childrenOn (Page page)
{
    if (page == Page::vinyl)
        return static_cast<int> (hordak::ui::panelsOf (page).size()) + 1;

    return hordak::ui::rack::unitsPerPage;
}

bool nearlyEqual (float a, float b)
{
    return std::abs (a - b) < 1.0e-4f;
}

//==============================================================================
class UiTests final : public juce::UnitTest
{
public:
    UiTests() : juce::UnitTest ("Interface data and logic", "Hordak UI") {}

    void runTest() override
    {
        beginTest ("the interface shows each of the 141 parameters exactly once");
        {
            const auto ids = interfaceIds();
            const std::set<std::string> unique (ids.begin(), ids.end());

            expectEquals (static_cast<int> (ids.size()), 141, "the pages, the bottom bar and Bypass");
            expectEquals (static_cast<int> (unique.size()), static_cast<int> (ids.size()), "no ID appears twice");

            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());

            expectEquals (host.getParameters().size(), 141, "the layout registers 141 parameters");

            for (const auto& id : ids)
                expect (apvts.getParameter (juce::String (id)) != nullptr, juce::String (id) + " is in the layout");
        }

        beginTest ("each control has the parameter type it needs");
        {
            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());

            for (const auto page : { Page::modules, Page::tape, Page::vinyl })
            {
                for (const auto& panel : hordak::ui::panelsOf (page))
                {
                    if (panel.ledParameterId != nullptr)
                        expect (dynamic_cast<const juce::AudioParameterBool*> (apvts.getParameter (panel.ledParameterId)) != nullptr,
                                juce::String (panel.ledParameterId) + " is a module switch");

                    for (const auto& control : panel.controls)
                        expect (kindMatches (control, apvts.getParameter (control.parameterId)),
                                juce::String (control.parameterId) + " has the type of its control");
                }
            }

            for (const auto& control : hordak::ui::globalControls())
                expect (kindMatches (control, apvts.getParameter (control.parameterId)),
                        juce::String (control.parameterId) + " has the type of its control");

            expect (kindMatches (hordak::ui::bypassControl(), apvts.getParameter (hordak::ui::bypassControl().parameterId)),
                    "Bypass is a toggle");
        }

        beginTest ("the pages have their modules: eight on MODULES, eight on TAPE, two on VINYL, and each fits its rack");
        {
            expectEquals (static_cast<int> (hordak::ui::panelsOf (Page::modules).size()), 8);
            expectEquals (static_cast<int> (hordak::ui::panelsOf (Page::tape).size()), 8);
            expectEquals (static_cast<int> (hordak::ui::panelsOf (Page::vinyl).size()), 2, "SURFACE and RECORD");
            expectEquals (static_cast<int> (hordak::ui::globalControls().size()), 7);

            for (const auto page : { Page::modules, Page::tape, Page::vinyl })
            {
                // A page has eight units: each module takes one, and the units left over are blank panels.
                expect (static_cast<int> (hordak::ui::panelsOf (page).size()) <= hordak::ui::rack::unitsPerPage,
                        "a page has no more modules than units");

                for (const auto& panel : hordak::ui::panelsOf (page))
                {
                    expect (! panel.controls.empty(), juce::String (panel.title) + " has controls");

                    // A module's row is one unit wide, so its controls share at most twelve parts of it.
                    int shares = 0;

                    for (const auto& control : panel.controls)
                    {
                        expect (control.weight > 0, juce::String (control.parameterId) + " has no weight");
                        shares += control.weight;
                    }

                    expect (shares <= 12, juce::String (panel.title) + " has more than twelve shares in its row");
                }
            }
        }

        beginTest ("a rack unit is 1.75 inch high on a 19-inch panel, at any width");
        {
            for (const int width : { 800, 1000, 1068, 1500 })
                expectWithinAbsoluteError (static_cast<float> (hordak::ui::rack::unitHeightFor (width)) / static_cast<float> (width),
                                           44.45f / 482.6f, 0.001f, "at " + juce::String (width) + " px wide");
        }

        beginTest ("each unit's controls lie inside it and do not overlap, at 100%, 125% and 150%");
        {
            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());
            NoMidi midi;

            const auto checkUnit = [this] (juce::Component& unit, const juce::String& unitName)
            {
                const auto area = unit.getLocalBounds();

                for (int i = 0; i < unit.getNumChildComponents(); ++i)
                {
                    const auto bounds = unit.getChildComponent (i)->getBounds();
                    expect (area.contains (bounds), unitName + ": a control lies outside the unit");

                    for (int j = i + 1; j < unit.getNumChildComponents(); ++j)
                        expect (! bounds.intersects (unit.getChildComponent (j)->getBounds()), unitName + ": two controls overlap");
                }
            };

            for (const double scale : { 1.0, 1.25, 1.5 })
            {
                const auto rackWidth = hordak::ui::rack::rackWidthFor (juce::roundToInt (1200.0 * scale));
                const auto unitHeight = hordak::ui::rack::unitHeightFor (rackWidth);
                const auto label = " at " + juce::String (scale * 100.0) + " %";

                for (const auto page : { Page::modules, Page::tape, Page::vinyl })
                    for (const auto& spec : hordak::ui::panelsOf (page))
                    {
                        hordak::ui::ModuleCard card (apvts, spec, page, midi);
                        card.setBounds (0, 0, rackWidth, unitHeight);
                        checkUnit (card, juce::String (spec.title) + label);
                    }

                hordak::ui::GlobalBar bar (apvts, midi);
                bar.setBounds (0, 0, rackWidth, unitHeight);
                checkUnit (bar, "the global bar" + label);
            }
        }

        beginTest ("each MODULES unit has a VU meter, the tube modules also have a valve lamp, and the TAPE and VINYL units have neither");
        {
            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());
            NoMidi midi;

            // The tube modules: the preamp, the saturation and the tape compressor have a valve lamp beside their VU meter.
            const auto isTubeModule = [] (const char* title)
            {
                return juce::String (title) == "SATURATION" || juce::String (title) == "PREAMP" || juce::String (title) == "COMPRESSOR";
            };

            for (const auto& spec : hordak::ui::panelsOf (Page::modules))
            {
                hordak::ui::ModuleCard card (apvts, spec, Page::modules, midi);
                expect (card.hasMeter(), juce::String (spec.title) + " has a VU meter");
                expect (card.hasValve() == isTubeModule (spec.title),
                        juce::String (spec.title) + (isTubeModule (spec.title) ? " has a valve lamp beside its VU meter" : " has no valve lamp"));
            }

            for (const auto page : { Page::tape, Page::vinyl })
            {
                for (const auto& spec : hordak::ui::panelsOf (page))
                {
                    hordak::ui::ModuleCard card (apvts, spec, page, midi);
                    expect (! card.hasMeter(), juce::String (spec.title) + " has no VU meter");
                }
            }
        }

        beginTest ("the valve lamp and the VU meter follow their module's ON switch and its own stage level");
        {
            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());
            NoMidi midi;

            // A copy of the page's units, so that the pointers to PREAMP, DELAY and SPACE stay valid for the whole test.
            const auto modules = hordak::ui::panelsOf (Page::modules);
            const hordak::ui::PanelSpec* preampSpec = nullptr;
            const hordak::ui::PanelSpec* delaySpec = nullptr;
            const hordak::ui::PanelSpec* spaceSpec = nullptr;

            for (const auto& spec : modules)
            {
                if (spec.meter == hordak::dsp::MeteredStage::preamp)
                    preampSpec = &spec;
                else if (spec.meter == hordak::dsp::MeteredStage::delay)
                    delaySpec = &spec;
                else if (spec.meter == hordak::dsp::MeteredStage::space)
                    spaceSpec = &spec;
            }

            expect (preampSpec != nullptr && delaySpec != nullptr && spaceSpec != nullptr, "PREAMP, DELAY and SPACE are on MODULES");

            if (preampSpec != nullptr && delaySpec != nullptr && spaceSpec != nullptr)
            {
                const auto rackWidth = hordak::ui::rack::rackWidthFor (1200);
                const auto unitHeight = hordak::ui::rack::unitHeightFor (rackWidth);

                hordak::ui::ModuleCard preampCard (apvts, *preampSpec, Page::modules, midi);
                hordak::ui::ModuleCard delayCard (apvts, *delaySpec, Page::modules, midi);
                hordak::ui::ModuleCard spaceCard (apvts, *spaceSpec, Page::modules, midi);
                preampCard.setBounds (0, 0, rackWidth, unitHeight);
                delayCard.setBounds (0, 0, rackWidth, unitHeight);
                spaceCard.setBounds (0, 0, rackWidth, unitHeight);

                auto* preampSwitch = apvts.getParameter (preampSpec->ledParameterId);
                auto* delaySwitch = apvts.getParameter (delaySpec->ledParameterId);
                auto* spaceSwitch = apvts.getParameter (spaceSpec->ledParameterId);

                // The preamp and the delay read 0 VU (a mean square of 10^-1.8, since 0 VU is -18 dBFS). The space has no level in
                // this test, so its meter stays at the bottom: each meter reads its own stage.
                const auto levels = [] (hordak::dsp::MeteredStage stage)
                {
                    return stage == hordak::dsp::MeteredStage::space ? 0.0f : 0.0158489f;
                };

                const auto runTicks = [&] (int ticks)
                {
                    for (int tick = 0; tick < ticks; ++tick)
                    {
                        preampCard.refreshMeter (levels, 1.0 / 30.0);
                        delayCard.refreshMeter (levels, 1.0 / 30.0);
                        spaceCard.refreshMeter (levels, 1.0 / 30.0);
                    }
                };

                // Off: the valve is dark, and the needle rests at the bottom of the scale whatever the level.
                runTicks (30);
                expect (! preampCard.isSwitchedOn(), "a unit is switched off until its ON switch is pressed");
                expectWithinAbsoluteError (preampCard.getNeedleVu(), -20.0f, 0.01f, "off, the needle rests at -20 VU");
                expect (preampCard.getValveGlow() < 0.001f, "off, the valve is dark");

                // On: the needles rise to 0 VU, and the valve lights.
                preampSwitch->setValueNotifyingHost (1.0f);
                delaySwitch->setValueNotifyingHost (1.0f);
                spaceSwitch->setValueNotifyingHost (1.0f);
                runTicks (30);
                expect (preampCard.isSwitchedOn(), "the ON switch lights the unit");
                expectWithinAbsoluteError (preampCard.getNeedleVu(), 0.0f, 0.05f, "on, a 0 VU level reads 0 VU");
                expect (preampCard.getValveGlow() > 0.9f, "on, the valve lights up");
                expectWithinAbsoluteError (delayCard.getNeedleVu(), 0.0f, 0.05f, "DELAY reads its own stage");
                expectWithinAbsoluteError (spaceCard.getNeedleVu(), -20.0f, 0.01f, "SPACE reads its own stage, which is silent");

                // A unit with no valve never lights one.
                expect (! delayCard.hasValve(), "DELAY has no valve");
                expect (delayCard.getValveGlow() < 0.001f, "DELAY has no valve glow");

                // Off again: the valve cools to dark, and the needle falls back.
                preampSwitch->setValueNotifyingHost (0.0f);
                runTicks (30);
                expect (! preampCard.isSwitchedOn(), "the ON switch darkens the unit again");
                expect (preampCard.getValveGlow() < 0.01f, "off again, the valve cools to dark");
                expectWithinAbsoluteError (preampCard.getNeedleVu(), -20.0f, 0.01f, "off again, the needle falls to -20 VU");
            }
        }

        beginTest ("the value text matches the screenshots");
        {
            const auto check = [this] (Format format, double value, const char* expected)
            {
                const auto text = hordak::ui::formatValue (format, value);
                expect (text == expected, "value " + juce::String (value, 3) + " should read \"" + expected
                                              + "\" but reads \"" + text + "\"");
            };

            check (Format::percent, 50.0, "50 %");
            check (Format::percent, 99.96, "100 %");
            check (Format::percent, 0.0, "0 %");
            check (Format::percent, 200.0, "200 %");
            check (Format::percentBipolar, 20.0, "+20 %");
            check (Format::percentBipolar, -20.0, "-20 %");
            check (Format::percentBipolar, 0.0, "0 %");
            check (Format::decibel, 6.0, "6.0 dB");
            check (Format::decibel, 0.0, "0.0 dB");
            check (Format::decibel, -0.01, "0.0 dB");
            check (Format::decibel, -12.345, "-12.3 dB");
            check (Format::hertz, 20.0, "20 Hz");
            check (Format::hertz, 999.0, "999 Hz");
            check (Format::hertz, 1000.0, "1.0 kHz");
            check (Format::hertz, 20000.0, "20.0 kHz");
            check (Format::hertzOneDecimal, 9.0, "9.0 Hz");
            check (Format::kiloHertzRate, 48.0, "48.0 kHz");
            check (Format::milliseconds, 10.0, "10 ms");
            check (Format::millisecondsFine, 0.5, "0.5 ms");
            check (Format::millisecondsFine, 10.0, "10 ms");
            check (Format::millisecondsFine, 200.0, "200 ms");
            check (Format::ratio, 4.0, "4.0:1");
            check (Format::bits, 16.0, "16 bit");
            check (Format::bpm, 120.0, "120 BPM");
            check (Format::tilt, 0.0, "Flat");
            check (Format::tilt, 30.0, "+30 %");
            check (Format::tilt, -30.0, "-30 %");
            check (Format::year, 1957.0, "1957");
            check (Format::year, 1920.0, "1920");
            check (Format::plain, 1.0, "");
        }

        beginTest ("A and B keep separate settings, and B starts as a copy of A");
        {
            int live = 5;
            hordak::ui::SnapshotSlots<int> slots ([&live] { return live; },
                                                  [&live] (const int& value) { live = value; });
            slots.reset();
            expectEquals (slots.getActive(), 0, "A is active after a reset");

            live = 7;           // a change in A
            slots.select (1);   // stores 7 in A and restores B, which is still 5
            expectEquals (live, 5, "B holds the value it started with");
            expectEquals (slots.getActive(), 1);

            live = 9;           // a change in B
            slots.select (0);   // stores 9 in B and restores A, which is 7
            expectEquals (live, 7, "A kept its own change");

            slots.select (1);
            expectEquals (live, 9, "B kept its own change");

            slots.select (1);
            expectEquals (live, 9, "selecting the active slot changes nothing");

            slots.select (2);
            expectEquals (slots.getActive(), 1, "only slots 0 and 1 exist");
            expectEquals (live, 9);

            live = 3;
            slots.reset();
            expectEquals (slots.getActive(), 0);
            live = 4;
            slots.select (1);
            expectEquals (live, 3, "after a reset, B is a copy of the live state");
        }

        beginTest ("the copy buttons and the morph read the slots as they are stored");
        {
            int live = 5;
            hordak::ui::SnapshotSlots<int> slots ([&live] { return live; }, [&live] (const int& value) { live = value; });
            slots.reset();

            live = 8;                       // a change in A
            slots.copy (0, 1);              // copies A to B: the live state is stored in A first
            expectEquals (slots.stored (1), 8, "B takes a copy of A");
            expectEquals (live, 8, "copying onto the inactive slot leaves the live state alone");

            live = 2;
            slots.copy (1, 0);              // copies B into the active A: the live state takes B's value
            expectEquals (live, 8, "copying into the active slot changes the live state");

            slots.select (1);               // stores 8 in A and restores B
            live = 4;                       // a change in B
            slots.copy (1, 0);              // copies B into the inactive A: nothing is restored
            expectEquals (slots.stored (0), 4, "A takes the live B");
            expectEquals (live, 4, "copying from the active slot leaves it lit");

            slots.storeActive();
            expectEquals (slots.current (0), 4, "the inactive slot reads as stored");
            expectEquals (slots.current (1), 4, "the active slot reads the live state");

            slots.load (1, 10, 20);         // a saved state: A is 10, B is 20 and B is active
            expectEquals (slots.getActive(), 1);
            expectEquals (slots.stored (0), 10);
            expectEquals (slots.stored (1), 20);
            expectEquals (live, 4, "loading the slots does not touch the live state");

            slots.adopt (0);                // the live state already equals A: only the active slot moves
            expectEquals (slots.getActive(), 0);
            expectEquals (slots.stored (1), 20, "B is kept");
            expectEquals (live, 4, "adopting changes nothing live");
        }

        beginTest ("TestTabbedComponent_Switch");
        {
            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());
            NoMidi midi;

            hordak::ui::ControlPages pages (apvts, midi, [] { return 0.0; });
            auto& tabs = pages.getTabs();

            juce::StringArray expectedNames;
            expectedNames.add ("MODULES");
            expectedNames.add ("TAPE");
            expectedNames.add ("VINYL");

            expectEquals (tabs.getNumTabs(), 3, "MODULES, TAPE and VINYL");
            expect (tabs.getTabNames() == expectedNames, "the tabs are in that order");
            expectEquals (tabs.getCurrentTabIndex(), 0, "MODULES is selected when the window opens");

            for (const int tab : { 1, 2, 0, 2, 1 })
            {
                tabs.setCurrentTabIndex (tab);
                expectEquals (tabs.getCurrentTabIndex(), tab, "switching to tab " + juce::String (tab));
            }

            // The tab strip and the page never overlap, from 100% up to the 200% zoom. The page is as high as its eight units,
            // and the units of the page on show lie inside it and do not overlap.
            for (const double scale : { 1.0, 1.25, 1.5, 2.0 })
            {
                const auto rackWidth = hordak::ui::rack::rackWidthFor (juce::roundToInt (1200.0 * scale));
                const auto height = hordak::ui::rack::tabBarDepthFor (rackWidth) + 2 * hordak::ui::rack::pageMarginFor (rackWidth)
                                    + hordak::ui::rack::unitsPerPage * hordak::ui::rack::unitHeightFor (rackWidth);
                pages.setBounds (0, 0, rackWidth, height);

                const auto bar = tabs.getTabbedButtonBar().getBounds();
                const auto content = tabs.getCurrentContentComponent()->getBounds();
                const auto label = " at " + juce::String (scale * 100.0) + " %";
                expect (content.getY() >= bar.getBottom(), "no overlap" + label);
                expect (pages.getLocalBounds().contains (content), "the page is inside the window" + label);

                const auto* page = tabs.getCurrentContentComponent();
                expectEquals (page->getNumChildComponents(), hordak::ui::rack::unitsPerPage, "eight units on the page" + label);

                for (int i = 0; i < page->getNumChildComponents(); ++i)
                {
                    const auto unit = page->getChildComponent (i)->getBounds();
                    expect (page->getLocalBounds().contains (unit), "unit " + juce::String (i) + " lies inside the page" + label);

                    for (int j = i + 1; j < page->getNumChildComponents(); ++j)
                        expect (! unit.intersects (page->getChildComponent (j)->getBounds()),
                                "units " + juce::String (i) + " and " + juce::String (j) + " overlap" + label);
                }
            }

            for (int tab = 0; tab < 3; ++tab)
                expectEquals (tabs.getTabContentComponent (tab)->getNumChildComponents(), childrenOn (pageOfTab (tab)),
                              "tab " + juce::String (tab) + " has its units");

            // Bypass dims all three pages together, and lifts them together.
            pages.setBypassed (true);
            for (int tab = 0; tab < 3; ++tab)
                expect (tabs.getTabContentComponent (tab)->getAlpha() < 0.5f, "tab " + juce::String (tab) + " is dimmed");

            pages.setBypassed (false);
            for (int tab = 0; tab < 3; ++tab)
                expect (tabs.getTabContentComponent (tab)->getAlpha() > 0.99f, "tab " + juce::String (tab) + " is lit");
        }

        beginTest ("VINYL keeps SURFACE and RECORD, and the machine fills the six units under them, at 100%, 125% and 150%");
        {
            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());
            NoMidi midi;

            hordak::ui::ControlPages pages (apvts, midi, [] { return 0.0; });
            auto& tabs = pages.getTabs();
            tabs.setCurrentTabIndex (2);

            for (const double scale : { 1.0, 1.25, 1.5 })
            {
                const auto rackWidth = hordak::ui::rack::rackWidthFor (juce::roundToInt (1200.0 * scale));
                const auto unitHeight = hordak::ui::rack::unitHeightFor (rackWidth);
                const auto margin = hordak::ui::rack::pageMarginFor (rackWidth);
                const auto label = " at " + juce::String (scale * 100.0) + " %";

                pages.setBounds (0, 0, rackWidth,
                                 hordak::ui::rack::tabBarDepthFor (rackWidth) + 2 * margin + hordak::ui::rack::unitsPerPage * unitHeight);

                const auto* page = tabs.getCurrentContentComponent();
                expectEquals (page->getNumChildComponents(), 3, "SURFACE, RECORD and the machine" + label);

                const auto* panel = dynamic_cast<const hordak::ui::MachinePanel*> (page->getChildComponent (2));
                expect (panel != nullptr, "the third unit of VINYL is the machine" + label);

                if (panel == nullptr)
                    continue;

                // The machine is six units high, and it begins under RECORD.
                const auto difference = panel->getHeight() - hordak::ui::machine::unitsHeld * unitHeight;
                expect (difference >= -1 && difference <= 1, "the machine is six units high" + label);
                expect (panel->getY() >= page->getChildComponent (1)->getBottom(), "the machine lies under RECORD" + label);
                expect (page->getLocalBounds().contains (panel->getBounds()), "the machine lies inside the page" + label);

                for (int i = 0; i < panel->getNumChildComponents(); ++i)
                {
                    const auto part = panel->getChildComponent (i)->getBounds();
                    expect (panel->getLocalBounds().contains (part), "a part of the machine lies outside it" + label);

                    for (int j = i + 1; j < panel->getNumChildComponents(); ++j)
                        expect (! part.intersects (panel->getChildComponent (j)->getBounds()), "two parts of the machine overlap" + label);
                }
            }
        }

        beginTest ("the tape deck and the turntable lie in the machine, with the titles above their windows, at 100%, 125% and 150%");
        {
            for (const double scale : { 1.0, 1.25, 1.5 })
            {
                const auto rackWidth = hordak::ui::rack::rackWidthFor (juce::roundToInt (1200.0 * scale));
                const auto unitHeight = hordak::ui::rack::unitHeightFor (rackWidth);
                const juce::Rectangle<int> machineArea (0, 0, rackWidth, hordak::ui::machine::unitsHeld * unitHeight);
                const auto layout = hordak::ui::machine::layoutFor (machineArea);
                const auto ear = static_cast<int> (hordak::ui::rack::earWidthFor (static_cast<float> (rackWidth)));
                const auto label = " at " + juce::String (scale * 100.0) + " %";

                expect (machineArea.contains (layout.deckTitle) && machineArea.contains (layout.tableTitle), "the titles lie in the machine" + label);
                expect (machineArea.contains (layout.deckWindow) && machineArea.contains (layout.tableWindow), "the windows lie in the machine" + label);
                expect (layout.deckWindow.contains (layout.counter) && layout.deckWindow.contains (layout.reels),
                        "the counter and the reels lie in the tape deck" + label);
                expect (layout.deckWindow.getRight() <= layout.divider && layout.divider < layout.tableWindow.getX(),
                        "the divider lies between the two sections" + label);
                expect (! layout.counter.intersects (layout.reels) && ! layout.reels.intersects (layout.tableWindow)
                            && ! layout.counter.intersects (layout.tableWindow),
                        "the parts of the machine do not overlap" + label);
                expect (layout.deckTitle.getBottom() <= layout.deckWindow.getY() && layout.tableTitle.getBottom() <= layout.tableWindow.getY(),
                        "each title lies above its window" + label);
                expect (layout.deckWindow.getY() == layout.tableWindow.getY() && layout.deckWindow.getBottom() == layout.tableWindow.getBottom(),
                        "the two windows share their top and foot" + label);
                expect (layout.deckWindow.getX() >= ear && layout.tableWindow.getRight() <= rackWidth - ear,
                        "the machine keeps clear of the ears, where the screws are" + label);
            }
        }

        beginTest ("the turntable and the reels both stop with either switch, and both restart in half a second");
        {
            namespace machine = hordak::ui::machine;

            // At 33 RPM the platter turns 33 times in a minute, and at 78 RPM it turns 78 times. The label shows the speed.
            machine::Inputs playing;

            machine::Motion turn;
            turn.update (playing, 0.0);
            turn.update (playing, 1.0);
            expectWithinAbsoluteError (machine::wrapPi (turn.readout().platterAngle), machine::wrapPi (machine::twoPi * 33.0 / 60.0),
                                       1.0e-9, "33 RPM turns 33 times in 60 s");

            machine::Inputs seventyEight = playing;
            seventyEight.rpm = 78;

            machine::Motion fast;
            fast.update (seventyEight, 0.0);
            fast.update (seventyEight, 1.0);
            expectEquals (fast.readout().rpm, 78, "the label shows 78 RPM");
            expectWithinAbsoluteError (machine::wrapPi (fast.readout().platterAngle), machine::wrapPi (machine::twoPi * 78.0 / 60.0),
                                       1.0e-9, "78 RPM turns 78 times in 60 s");

            // Spin Down: the platter brakes over 4 s on the cosine curve, so it turns two seconds' worth, then stands still.
            // The reels brake with it, over the same four seconds.
            machine::Inputs braking = playing;
            braking.spinDown = true;

            machine::Motion spin;
            spin.update (playing, 0.0);
            const auto before = spin.readout().platterAngle;
            const auto reelsBefore = spin.readout().takeupAngle;
            spin.update (braking, 0.0);

            for (int step = 0; step < 400; ++step)
                spin.update (braking, 0.01);

            const auto stopped = spin.readout().platterAngle;
            expectWithinAbsoluteError (machine::wrapPi (stopped - before - machine::twoPi * 0.55 * 2.0), 0.0, 0.01,
                                       "the platter turns two seconds' worth while it brakes over four");
            expectWithinAbsoluteError (spin.readout().armPosition, 0.0, 1.0e-4, "the tonearm is back on its rest");
            expect (std::abs (machine::wrapPi (spin.readout().takeupAngle - reelsBefore)) > 0.5, "the reels turn while Spin Down brakes them");

            const auto reelsStopped = spin.readout().takeupAngle;
            spin.update (braking, 1.0);
            expectWithinAbsoluteError (machine::wrapPi (spin.readout().platterAngle - stopped), 0.0, 1.0e-9,
                                       "the platter stands still once it has stopped");
            expectWithinAbsoluteError (machine::wrapPi (spin.readout().takeupAngle - reelsStopped), 0.0, 1.0e-9,
                                       "and so do the reels");

            // Released: the platter and the reels come back to speed in half a second. The platter turns a quarter second's worth.
            spin.update (playing, 0.0);
            const auto restartFrom = spin.readout().platterAngle;
            const auto reelsRestartFrom = spin.readout().takeupAngle;

            for (int step = 0; step < 50; ++step)
                spin.update (playing, 0.01);

            expectWithinAbsoluteError (machine::wrapPi (spin.readout().platterAngle - restartFrom - machine::twoPi * 0.55 * 0.25), 0.0, 0.01,
                                       "the restart takes half a second");
            expect (std::abs (machine::wrapPi (spin.readout().takeupAngle - reelsRestartFrom)) > 0.05, "the reels start again with it");

            for (int step = 0; step < 300; ++step)
                spin.update (playing, 0.01);

            expectWithinAbsoluteError (spin.readout().armPosition, 1.0, 1.0e-4, "the tonearm is back on the record");

            // TAPE STOP: the tape runs for three seconds, then stops over one bar, which at 120 BPM is 2 s. The counter counts
            // the tape's travel, so it reads three seconds, then one more while the tape stops, and then it stays. The turntable
            // stops with the tape, over the same two seconds, and its tonearm lifts.
            machine::Motion tape;
            tape.update (playing, 0.0);
            tape.update (playing, 3.0);
            expectWithinAbsoluteError (tape.readout().counterSeconds, 3.0, 1.0e-9, "the counter runs with the tape");

            machine::Inputs tapeStopped = playing;
            tapeStopped.tapeStop = true;
            tapeStopped.tapeStopLength = 3;      // one bar
            tapeStopped.hostTempoBpm = 120.0;    // so the stop is 2 s

            tape.update (tapeStopped, 0.0);

            for (int step = 0; step < 200; ++step)
                tape.update (tapeStopped, 0.01);

            expectWithinAbsoluteError (tape.readout().counterSeconds, 4.0, 0.01, "the counter takes the tape's travel while it stops");

            const auto platterStopped = tape.readout().platterAngle;

            for (int step = 0; step < 100; ++step)
                tape.update (tapeStopped, 0.01);

            expectWithinAbsoluteError (tape.readout().counterSeconds, 4.0, 0.01, "the counter stays while the tape is stopped");
            expectWithinAbsoluteError (machine::wrapPi (tape.readout().platterAngle - platterStopped), 0.0, 1.0e-6,
                                       "TAPE STOP stops the turntable too");
            expectWithinAbsoluteError (tape.readout().armPosition, 0.0, 1.0e-4, "and lifts its tonearm");

            // A reset shows at once, even with the tape stopped, and the counter starts again from zero.
            tape.resetCounter();
            expect (tape.update (tapeStopped, 0.0), "a reset is shown at once");
            expectWithinAbsoluteError (tape.readout().counterSeconds, 0.0, 1.0e-9, "the counter is back at zero");

            // With both switches on, the stop takes the shorter of the two lengths: TAPE STOP's 2 s against Spin Down's 4 s.
            machine::Inputs bothOn = tapeStopped;
            bothOn.spinDown = true;

            machine::Motion both;
            both.update (playing, 0.0);
            both.update (bothOn, 0.0);

            for (int step = 0; step < 200; ++step)
                both.update (bothOn, 0.01);

            const auto bothStopped = both.readout().platterAngle;

            for (int step = 0; step < 100; ++step)
                both.update (bothOn, 0.01);

            expectWithinAbsoluteError (machine::wrapPi (both.readout().platterAngle - bothStopped), 0.0, 1.0e-6,
                                       "with both switches on, the stop takes the shorter length");

            // A machine that starts with Spin Down on is stopped from the first moment, with no ramp, and its tonearm is parked.
            machine::Motion startsStopped;
            startsStopped.update (braking, 0.0);
            const auto restAngle = startsStopped.readout().platterAngle;
            startsStopped.update (braking, 1.0);
            expectWithinAbsoluteError (startsStopped.readout().platterAngle, restAngle, 1.0e-9, "a machine that starts stopped does not turn");
            expectWithinAbsoluteError (startsStopped.readout().armPosition, 0.0, 1.0e-9, "and its tonearm starts parked");
        }

beginTest ("the meter jumps up at once and falls at its set rate, to silence");
        {
            hordak::ui::MeterBallistics meter (30.0f);

            meter.update (-6.0f, 0.0f);
            expect (nearlyEqual (meter.getDb(), -6.0f), "a peak shows at once");

            meter.update (-100.0f, 0.1f);
            expect (nearlyEqual (meter.getDb(), -9.0f), "0.1 s at 30 dB per second is 3 dB");

            meter.update (-100.0f, 1.0f);
            expect (nearlyEqual (meter.getDb(), -39.0f), "a further second takes another 30 dB");

            meter.update (-20.0f, 0.0f);
            expect (nearlyEqual (meter.getDb(), -20.0f), "a new peak above the reading shows at once");

            meter.update (-100.0f, 10.0f);
            expect (nearlyEqual (meter.getDb(), hordak::ui::MeterBallistics::silenceDb), "the reading stops at silence");
        }

        beginTest ("a modulation ring pulses only while its rate is 2 Hz or less");
        {
            expect (hordak::ui::CustomKnob::ringPulses (0.8), "a slow wow ring pulses");
            expect (hordak::ui::CustomKnob::ringPulses (2.0), "2 Hz still pulses");
            expect (! hordak::ui::CustomKnob::ringPulses (2.5), "a faster ring stays steady");
            expect (! hordak::ui::CustomKnob::ringPulses (9.0), "the flutter default, 9 Hz, stays steady");
        }

        beginTest ("the preset browser steps through the presets, wraps at both ends, and ignores a bad index");
        {
            UiTestHost host;
            juce::AudioProcessorValueTreeState apvts (host, nullptr, "PARAMETERS", hordak::params::createLayout());
            hordak::ui::FactoryPresetBrowser browser (apvts);

            const auto count = static_cast<int> (hordak::presets::factoryPresets().size());
            expectEquals (browser.getSelectedIndex(), -1, "nothing is chosen when the browser opens");

            browser.step (-1);
            expectEquals (browser.getSelectedIndex(), count - 1, "back from nothing goes to the last preset");

            browser.step (1);
            expectEquals (browser.getSelectedIndex(), 0, "forward from the last preset wraps to the first");

            browser.step (-1);
            expectEquals (browser.getSelectedIndex(), count - 1, "back from the first wraps to the last");

            // The acoustic guitar preset sets the low-pass to 14 kHz. Its place in the list is found by its name.
            const auto& listed = hordak::presets::factoryPresets();
            int acousticGuitar = -1;

            for (int i = 0; i < count; ++i)
            {
                if (juce::String (listed[static_cast<size_t> (i)].name) == juce::String ("Viol\xc3\xa3o"))
                    acousticGuitar = i;
            }

            expect (acousticGuitar >= 0, "the acoustic guitar preset is in the list");
            browser.select (acousticGuitar);
            expectEquals (browser.getSelectedIndex(), acousticGuitar, "select chooses the preset");
            expectWithinAbsoluteError (apvts.getRawParameterValue (hordak::params::id::tapeFilterLowPass)->load(),
                                       14000.0f, 1.0f, "the preset sets the low-pass");

            browser.select (count);
            browser.select (-1);
            expectEquals (browser.getSelectedIndex(), acousticGuitar, "an index outside the list is ignored");
        }
    }
};

//==============================================================================
UiTests uiTests;

} // namespace
