#pragma once

#include <JuceHeader.h>

#include "ControlLayout.h"

namespace hordak::ui
{

// The colours of the interface, as named constants. The panels hold no colour of their own: they ask accentFor and the
// functions below for the page they show. MODULES and TAPE share the copper palette; VINYL has its own sepia palette.
namespace palette
{
inline const juce::Colour background (0xff1f2019);
inline const juce::Colour panel (0xff2a2b25);
inline const juce::Colour panelEdge (0xff3a3b34);
inline const juce::Colour divider (0xff464739);
inline const juce::Colour fieldBackground (0xff1b1c17);
inline const juce::Colour cream (0xffded8c8);
inline const juce::Colour muted (0xff8f8a7c);
inline const juce::Colour knobBody (0xff8a8577);
inline const juce::Colour knobShadow (0xff2b2a24);
inline const juce::Colour knobTrack (0xff3b3932);
inline const juce::Colour copper (0xffc7813f);
inline const juce::Colour tabActive (0xff4d5138);
inline const juce::Colour tabIdle (0xff2a2b25);
inline const juce::Colour ledOn (0xffe0592f);
inline const juce::Colour ledOff (0xff3d2b25);
inline const juce::Colour meterBar (0xff8c9160);
inline const juce::Colour meterHot (0xffd9542f);

// The VINYL page: sepia, copper and burnt orange.
inline const juce::Colour vinylAccentColour (0xffc0692b);
inline const juce::Colour vinylKnobTrack (0xff4a3423);
inline const juce::Colour vinylPanel (0xff2c241d);
inline const juce::Colour vinylTabActive (0xff5a3a22);
inline const juce::Colour vinylBackground (0xff47301f);
} // namespace palette

// The value arc of a page's knobs, and of its lit switches.
juce::Colour accentFor (Page page);

// The unlit track under a value arc.
juce::Colour trackFor (Page page);

// The background of a page's cards.
juce::Colour cardFor (Page page);

// The selected tab of a page.
juce::Colour selectedTabFor (Page page);

// The background behind a page's cards. The tab's colour is not used for it: the tab only marks the selection.
juce::Colour pageBackgroundFor (Page page);

//==============================================================================
// The look of every control. Shared by all pages; the page colours come in through the components' own colour IDs.
class HordakLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    HordakLookAndFeel();

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPosProportional,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider) override;

    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                               bool isMouseOverButton, bool isButtonDown) override;

    void drawButtonText (juce::Graphics& g, juce::TextButton& button, bool isMouseOverButton, bool isButtonDown) override;

    // The tabs of the page strip. The selected tab takes its page's colour with a copper rule along its foot; the others
    // share the idle colour.
    void drawTabButton (juce::TabBarButton& button, juce::Graphics& g, bool isMouseOver, bool isMouseDown) override;

    // A tab is as wide as its name, with room on either side.
    int getTabButtonBestWidth (juce::TabBarButton& button, int tabDepth) override;

    void drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown, int buttonX, int buttonY,
                       int buttonWidth, int buttonHeight, juce::ComboBox& box) override;

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override;
    juce::Font getComboBoxFont (juce::ComboBox& box) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HordakLookAndFeel)
};

} // namespace hordak::ui
