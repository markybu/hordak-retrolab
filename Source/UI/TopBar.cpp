#include "TopBar.h"

#include <BinaryData.h>

#include "HordakLookAndFeel.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/PresetFile.h"

namespace hordak::ui
{

BypassButton::BypassButton (MidiLearnTarget& target)
    : juce::TextButton ("BYPASS"),
      midi (target)
{
}

void BypassButton::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu())
    {
        // The menu replaces the click: a right click does not toggle the bypass.
        showSwitchMidiMenu (*this, midi, juce::String (hordak::params::id::bypass));
        return;
    }

    juce::TextButton::mouseDown (event);
}

juce::String BypassButton::getTooltip()
{
    return switchMidiTooltip (midi, juce::String (hordak::params::id::bypass));
}

TopBar::TopBar (HordakRetroLabProcessor& processor, MidiLearnTarget& midi)
    : plugin (processor),
      bypass (midi),
      presets (processor),
      factoryPresets (processor.apvts)
{
    title.setText ("HORDAK RETROLAB", juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centred);
    title.setColour (juce::Label::textColourId, palette::cream);

    bypass.setClickingTogglesState (true);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, hordak::params::id::bypass, bypass);

    // The Hordak Records logo, as it is in Resources/hordak_records_logo.png, compiled in by juce_add_binary_data.
    logo = juce::ImageFileFormat::loadFrom (BinaryData::hordak_records_logo_png,
                                            static_cast<size_t> (BinaryData::hordak_records_logo_pngSize));

    addAndMakeVisible (title);
    addAndMakeVisible (bypass);
    addAndMakeVisible (presets);
    addAndMakeVisible (factoryPresets);

    saveButton.setTooltip ("Salvar o som atual num arquivo de preset (.hrpreset)");
    openButton.setTooltip ("Abrir um preset salvo (.hrpreset); o som atual passa a ser o dele");
    saveButton.onClick = [this] { saveClicked(); };
    openButton.onClick = [this] { openClicked(); };
    addAndMakeVisible (saveButton);
    addAndMakeVisible (openButton);
}

void TopBar::paint (juce::Graphics& g)
{
    if (logoArea.isEmpty() || ! logo.isValid())
        return;

    // The logo keeps its own transparent edges. It is scaled, without changing its proportions, into the square at the left.
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageWithin (logo, logoArea.getX(), logoArea.getY(), logoArea.getWidth(), logoArea.getHeight(),
                       juce::RectanglePlacement::centred, false);
}

void TopBar::resized()
{
    auto area = getLocalBounds();
    const auto height = static_cast<float> (area.getHeight());
    const auto width = static_cast<float> (area.getWidth());

    area.reduce (juce::roundToInt (width * 0.012f), juce::roundToInt (height * 0.1f));

    // The buttons are inset from the strip that remains after the reduce, as they were in the single-window layout.
    const auto innerHeight = static_cast<float> (area.getHeight());

    logoArea = area.removeFromLeft (area.getHeight());

    bypass.setBounds (area.removeFromRight (juce::roundToInt (width * 0.085f))
                          .reduced (0, juce::roundToInt (innerHeight * 0.1f)));
    presets.setBounds (area.removeFromRight (juce::roundToInt (width * 0.08f))
                           .reduced (juce::roundToInt (width * 0.004f), juce::roundToInt (innerHeight * 0.1f)));
    factoryPresets.setBounds (area.removeFromRight (juce::roundToInt (width * 0.24f))
                                  .reduced (juce::roundToInt (width * 0.004f), juce::roundToInt (innerHeight * 0.1f)));
    openButton.setBounds (area.removeFromRight (juce::roundToInt (width * 0.05f))
                              .reduced (juce::roundToInt (width * 0.004f), juce::roundToInt (innerHeight * 0.1f)));
    saveButton.setBounds (area.removeFromRight (juce::roundToInt (width * 0.05f))
                              .reduced (juce::roundToInt (width * 0.004f), juce::roundToInt (innerHeight * 0.1f)));
    title.setBounds (area);
    title.setFont (juce::Font (juce::FontOptions (juce::jmax (14.0f, height * 0.316f)).withStyle ("Bold")));
}

void TopBar::refresh()
{
    presets.refresh();
}

namespace
{

// The alert for a preset that could not be opened. The plugin's messages are in Portuguese.
juce::String loadFailureMessage (hordak::state::presetFile::LoadResult result)
{
    using hordak::state::presetFile::LoadResult;

    switch (result)
    {
        case LoadResult::loaded:       return {};
        case LoadResult::unreadable:   return "Não foi possível abrir o arquivo do preset.";
        case LoadResult::notPreset:    return "Este arquivo não é um preset do HORDAK RETROLAB.";
        case LoadResult::newerVersion: return "Este preset foi salvo por uma versão mais nova do HORDAK RETROLAB. Atualize o plugin para abri-lo.";
    }

    return {};
}

} // namespace

void TopBar::saveClicked()
{
    const auto suggested = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Preset.hrpreset");
    fileChooser = std::make_unique<juce::FileChooser> ("Salvar preset", suggested, "*.hrpreset");

    fileChooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting,
                              [safe = juce::Component::SafePointer<TopBar> (this)] (const juce::FileChooser& chooser)
    {
        const auto chosen = chooser.getResult();

        if (safe == nullptr || chosen == juce::File())
            return;

        const auto file = chosen.hasFileExtension (hordak::state::presetFile::fileExtension)
                              ? chosen
                              : chosen.withFileExtension (hordak::state::presetFile::fileExtension);

        if (! hordak::state::presetFile::saveToFile (safe->plugin.apvts, file))
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "HORDAK RETROLAB",
                                                    "Não foi possível salvar o preset. Tente outra pasta ou outro nome.");
    });
}

void TopBar::openClicked()
{
    const auto start = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
    fileChooser = std::make_unique<juce::FileChooser> ("Abrir preset", start, "*.hrpreset");

    fileChooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe = juce::Component::SafePointer<TopBar> (this)] (const juce::FileChooser& chooser)
    {
        const auto chosen = chooser.getResult();

        if (safe == nullptr || chosen == juce::File())
            return;

        const auto message = loadFailureMessage (hordak::state::presetFile::loadFromFile (safe->plugin.apvts, chosen));

        if (message.isNotEmpty())
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "HORDAK RETROLAB", message);
    });
}

} // namespace hordak::ui
