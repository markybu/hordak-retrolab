#include "PluginEditor.h"

#include "Parameters/ParameterIDs.h"

namespace
{
// The layout was designed at this size (Docs/reference/ui-*.png); every other size scales from it.
constexpr int designWidth = 1200;
constexpr int designHeight = 756;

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
      topBar (audioProcessor),
      inMeter ("IN"),
      outMeter ("OUT"),
      pages (audioProcessor.apvts, *this),
      globals (audioProcessor.apvts, *this),
      footer (audioProcessor,
              [this] (int percent) { zoomTo (percent); },
              [this] { fitToWidth(); })
{
    setLookAndFeel (&lookAndFeel);

    addAndMakeVisible (topBar);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);
    addAndMakeVisible (pages);
    addAndMakeVisible (globals);
    addAndMakeVisible (footer);

    setResizable (true, true);
    setResizeLimits (1100, 696, 2400, 1600);
    setSize (designWidth, designHeight);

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
    auto area = getLocalBounds();
    const auto height = static_cast<float> (area.getHeight());
    const auto width = static_cast<float> (area.getWidth());

    auto topArea = area.removeFromTop (juce::roundToInt (height * 0.095f));
    auto footerArea = area.removeFromBottom (juce::roundToInt (height * 0.033f));
    auto globalArea = area.removeFromBottom (juce::roundToInt (height * 0.122f));

    topBar.setBounds (topArea);

    const auto meterWidth = juce::roundToInt (width * 0.055f);
    inMeter.setBounds (area.removeFromLeft (meterWidth).reduced (juce::roundToInt (width * 0.004f), 0));
    outMeter.setBounds (area.removeFromRight (meterWidth).reduced (juce::roundToInt (width * 0.004f), 0));
    pages.setBounds (area);

    globals.setBounds (globalArea.reduced (juce::roundToInt (width * 0.012f), juce::roundToInt (height * 0.004f)));
    footer.setBounds (footerArea.reduced (juce::roundToInt (width * 0.012f), 0));
}

void HordakRetroLabEditor::timerCallback()
{
    constexpr auto interval = 1.0 / 30.0;

    // The window exists only once the editor is shown, so the icon is tried on each tick until it has been set once.
    applyStandaloneWindowIcon();

    inMeter.pushPeak (plugin.takeInputPeak(), interval);
    outMeter.pushPeak (plugin.takeOutputPeak(), interval);

    const auto bypassed = plugin.apvts.getRawParameterValue (hordak::params::id::bypass)->load() > 0.5f;
    pages.setBypassed (bypassed);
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
    const auto scale = static_cast<double> (percent) / 100.0;
    setSize (juce::roundToInt (designWidth * scale), juce::roundToInt (designHeight * scale));
}

void HordakRetroLabEditor::fitToWidth()
{
    // Keeps the width and sets the height to the layout's proportions.
    setSize (getWidth(), juce::roundToInt (static_cast<double> (getWidth()) * designHeight / designWidth));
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

void HordakRetroLabEditor::clearMidiAssignment (const juce::String& parameterId)
{
    plugin.clearMidiAssignment (parameterId);
}
