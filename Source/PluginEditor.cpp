#include "PluginEditor.h"

#include "Parameters/ParameterIDs.h"
#include "UI/RackLayout.h"

namespace
{
namespace rack = hordak::ui::rack;

// The layout was designed at this width (Docs/reference/ui-*.png); every other width scales from it. The height follows from
// the rack at that width (rack::windowHeightFor), so a rack unit keeps its real proportion.
constexpr int designWidth = 1200;

// The Standalone window's icon: the logo at 256 px, the same artwork as the top bar's logo, scaled down.
juce::Image loadWindowIcon()
{
    return juce::ImageFileFormat::loadFrom (BinaryData::hordak_records_icon_256_png,
                                            static_cast<size_t> (BinaryData::hordak_records_icon_256_pngSize));
}
}

HordakRetroLabEditor::HordakRetroLabEditor (HordakRetroLabProcessor& audioProcessor)
    : AudioProcessorEditor (&audioProcessor),
      plugin (audioProcessor),
      tooltips (this, 400),
      topBar (audioProcessor, *this),
      inMeter ("IN"),
      outMeter ("OUT"),
      pages (audioProcessor.apvts, *this, [this] { return static_cast<double> (plugin.getHostTempoBpm()); }),
      globals (audioProcessor.apvts, *this),
      footer (audioProcessor,
              [this] (int percent) { zoomTo (percent); },
              [this] { fitToWidth(); })
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (topBar);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (correlationMeter);
    addAndMakeVisible (pages);
    addAndMakeVisible (globals);
    addAndMakeVisible (footer);

    setResizable (true, true);
    setResizeLimits (1100, rack::windowHeightFor (1100), 2400, rack::windowHeightFor (2400));
    setSize (designWidth, rack::windowHeightFor (designWidth));

    startTimerHz (30);
}

HordakRetroLabEditor::~HordakRetroLabEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void HordakRetroLabEditor::paint (juce::Graphics& g)
{
    g.fillAll (hordak::ui::palette::background);
}

void HordakRetroLabEditor::resized()
{
    const auto width = getWidth();
    const auto height = getHeight();

    // The rack is the width between the two meter columns. Its units and the bottom unit are one rack unit high, as the layout
    // is designed (RackLayout.h). When the window is shorter than that, every unit shrinks by the same amount.
    const auto meterWidth = rack::meterWidthFor (width);
    const auto rackWidth = rack::rackWidthFor (width);
    const auto gap = rack::gapFor (width);
    const auto margin = rack::pageMarginFor (rackWidth);
    const auto tabDepth = rack::tabBarDepthFor (rackWidth);

    const auto room = static_cast<float> (height - rack::topBarHeightFor (width) - rack::footerHeightFor (width) - 2 * gap - tabDepth - 2 * margin);
    const auto unit = juce::roundToInt (juce::jmax (0.0f, juce::jmin (static_cast<float> (rack::unitHeightFor (rackWidth)),
                                                                     room / static_cast<float> (rack::unitsPerPage + 1))));

    auto area = getLocalBounds();
    topBar.setBounds (area.removeFromTop (rack::topBarHeightFor (width)));

    footer.setBounds (area.removeFromBottom (rack::footerHeightFor (width)).reduced (juce::roundToInt (static_cast<float> (width) * 0.012f), 0));
    area.removeFromBottom (gap);
    globals.setBounds (area.removeFromBottom (unit).reduced (meterWidth, 0));
    area.removeFromBottom (gap);

    inMeter.setBounds (area.removeFromLeft (meterWidth).reduced (juce::roundToInt (static_cast<float> (width) * 0.004f), 0));
    // The OUT column ends with the stereo correlation meter, under the OUT meter.
    auto outColumn = area.removeFromRight (meterWidth).reduced (juce::roundToInt (static_cast<float> (width) * 0.004f), 0);
    correlationMeter.setBounds (outColumn.removeFromBottom (rack::correlationHeightFor (width)));
    outMeter.setBounds (outColumn);
    pages.setBounds (area);
}

void HordakRetroLabEditor::timerCallback()
{
    constexpr auto interval = 1.0 / 30.0;

    // The window exists only once the editor is shown, so the icon is tried on each tick until it has been set once.
    applyStandaloneWindowIcon();

    inMeter.pushPeak (plugin.takeInputPeak(), interval);
    outMeter.pushPeak (plugin.takeOutputPeak(), interval);
    correlationMeter.setValue (plugin.getStereoCorrelation());

    const auto bypassed = plugin.apvts.getRawParameterValue (hordak::params::id::bypass)->load() > 0.5f;
    pages.setBypassed (bypassed);

    // The VU meters and valve lamps of the MODULES page follow the stage levels of the DSP, at the same rate as the meters above.
    pages.refreshMeters ([this] (hordak::dsp::MeteredStage stage) { return plugin.getStageMeanSquare (stage); }, interval);

    topBar.refresh();
    footer.refresh();

    // The modulation rings pulse at the rates the DSP is using, while their depth is above zero. A fast ring stays steady
    // (CustomKnob::ringPulses).
    const auto wowRate = plugin.getModulationRateHz (HordakRetroLabProcessor::Modulation::wow);
    const auto flutterRate = plugin.getModulationRateHz (HordakRetroLabProcessor::Modulation::flutter);
    const auto driftRate = plugin.getModulationRateHz (HordakRetroLabProcessor::Modulation::drift);
    const auto warpRate = plugin.getModulationRateHz (HordakRetroLabProcessor::Modulation::warp);

    const auto updateKnob = [&] (hordak::ui::CustomKnob& knob)
    {
        const auto& id = knob.getParameterId();
        const auto active = knob.getValue() > 0.005;

        if (id == hordak::params::id::wowFlutterWow)
            knob.setModulation (active, wowRate);
        else if (id == hordak::params::id::wowFlutterFlutter)
            knob.setModulation (active, flutterRate);
        else if (id == hordak::params::id::analogDrift)
            knob.setModulation (active, driftRate);
        else if (id == hordak::params::id::vinylWarp)
            knob.setModulation (active, warpRate);

        knob.refreshText();
    };

    pages.forEachKnob (updateKnob);
    globals.forEachKnob (updateKnob);
}

void HordakRetroLabEditor::zoomTo (int percent)
{
    // The height follows the rack at the zoomed width, so every unit keeps its proportion at every zoom.
    const auto width = juce::roundToInt (designWidth * static_cast<double> (percent) / 100.0);
    setSize (width, rack::windowHeightFor (width));
}

void HordakRetroLabEditor::fitToWidth()
{
    // Keeps the width and sets the height to the layout's proportions at that width.
    setSize (getWidth(), rack::windowHeightFor (getWidth()));
}

void HordakRetroLabEditor::applyStandaloneWindowIcon()
{
    // Only the Standalone app owns its window; in a host the window belongs to the host, which sets its own icon.
    if (windowIconApplied
        || juce::PluginHostType::getPluginLoadedAs() != juce::AudioProcessor::wrapperType_Standalone)
        return;

    if (auto* peer = getPeer())
    {
        peer->setIcon (loadWindowIcon());
        windowIconApplied = true;
    }
}

void HordakRetroLabEditor::startMidiLearn (const juce::String& parameterId)
{
    plugin.startMidiLearn (parameterId);
}

void HordakRetroLabEditor::cancelMidiLearn()
{
    plugin.cancelMidiLearn();
}

bool HordakRetroLabEditor::isMidiLearning (const juce::String& parameterId) const
{
    return plugin.isMidiLearning (parameterId);
}

int HordakRetroLabEditor::getMidiController (const juce::String& parameterId) const
{
    return plugin.getMidiController (parameterId);
}

int HordakRetroLabEditor::getMidiNote (const juce::String& parameterId) const
{
    return plugin.getMidiNote (parameterId);
}

void HordakRetroLabEditor::clearMidiAssignment (const juce::String& parameterId)
{
    plugin.clearMidiAssignment (parameterId);
}
