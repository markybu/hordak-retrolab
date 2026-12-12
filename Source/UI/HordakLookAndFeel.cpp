#include "HordakLookAndFeel.h"

#include <cmath>

namespace hordak::ui
{

juce::Colour accentFor (Page page)
{
    return page == Page::vinyl ? palette::vinylAccentColour : palette::copper;
}

juce::Colour trackFor (Page page)
{
    return page == Page::vinyl ? palette::vinylKnobTrack : palette::knobTrack;
}

juce::Colour cardFor (Page page)
{
    return page == Page::vinyl ? palette::vinylPanel : palette::panel;
}

juce::Colour selectedTabFor (Page page)
{
    return page == Page::vinyl ? palette::vinylTabActive : palette::tabActive;
}

HordakLookAndFeel::HordakLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, palette::background);

    setColour (juce::TooltipWindow::backgroundColourId, palette::fieldBackground);
    setColour (juce::TooltipWindow::textColourId, palette::cream);
    setColour (juce::TooltipWindow::outlineColourId, palette::copper);

    setColour (juce::ComboBox::backgroundColourId, palette::fieldBackground);
    setColour (juce::ComboBox::textColourId, palette::cream);
    setColour (juce::ComboBox::outlineColourId, palette::divider);
    setColour (juce::ComboBox::arrowColourId, palette::copper);

    setColour (juce::PopupMenu::backgroundColourId, palette::panel);
    setColour (juce::PopupMenu::textColourId, palette::cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, palette::copper.withAlpha (0.35f));
    setColour (juce::PopupMenu::highlightedTextColourId, palette::cream);

    setColour (juce::TextButton::buttonColourId, palette::panel);
    setColour (juce::TextButton::buttonOnColourId, palette::copper);
    setColour (juce::TextButton::textColourOffId, palette::cream);
    setColour (juce::TextButton::textColourOnId, palette::cream);
}

void HordakLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPosProportional,
                                          float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider)
{
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height)).reduced (2.0f);
    const auto diameter = juce::jmin (bounds.getWidth(), bounds.getHeight());
    const auto centre = bounds.getCentre();
    const auto radius = diameter * 0.5f;
    const auto stroke = juce::jmax (2.0f, radius * 0.16f);
    const auto arcRadius = radius - stroke * 0.5f;
    const auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);

    const auto strokeType = juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    g.setColour (slider.findColour (juce::Slider::rotarySliderOutlineColourId));
    g.strokePath (track, strokeType);

    g.setColour (slider.findColour (juce::Slider::rotarySliderFillColourId));
    g.strokePath (value, strokeType);

    // The face of the knob: a lit top and a dark bottom, as in the reference screenshots.
    const auto faceRadius = radius - stroke * 1.7f;
    const auto face = juce::ColourGradient (palette::knobBody.brighter (0.12f), centre.x, centre.y - faceRadius * 0.6f,
                                            palette::knobShadow, centre.x, centre.y + faceRadius, false);
    g.setGradientFill (face);
    g.fillEllipse (centre.x - faceRadius, centre.y - faceRadius, faceRadius * 2.0f, faceRadius * 2.0f);

    // The pointer: a short cream line from near the centre to the rim of the face.
    const auto direction = juce::Point<float> (std::sin (angle), -std::cos (angle));
    const auto from = centre + direction * (faceRadius * 0.22f);
    const auto to = centre + direction * (faceRadius * 0.86f);
    g.setColour (palette::cream);
    g.drawLine (juce::Line<float> (from, to), juce::jmax (1.5f, faceRadius * 0.12f));
}

void HordakLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                              bool isMouseOverButton, bool)
{
    const auto bounds = button.getLocalBounds().toFloat().reduced (0.75f);
    const auto corner = bounds.getHeight() * 0.5f;
    const auto on = button.getToggleState();
    const auto accent = button.findColour (juce::TextButton::buttonOnColourId);
    const auto body = button.findColour (juce::TextButton::buttonColourId);

    g.setColour (on ? body.interpolatedWith (accent, 0.18f) : body);
    g.fillRoundedRectangle (bounds, corner);

    if (on)
    {
        g.setColour (accent);
        g.drawRoundedRectangle (bounds, corner, 1.6f);
    }
    else
    {
        g.setColour (isMouseOverButton ? palette::muted : palette::divider);
        g.drawRoundedRectangle (bounds, corner, 1.0f);
    }
}

void HordakLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    const auto on = button.getToggleState();
    const auto accent = button.findColour (juce::TextButton::buttonOnColourId);

    g.setColour (on ? accent.brighter (0.45f) : palette::cream);
    g.setFont (juce::Font (juce::FontOptions (juce::jmax (9.0f, static_cast<float> (button.getHeight()) * 0.42f)).withStyle ("Bold")));
    g.drawFittedText (button.getButtonText(), button.getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
}

void HordakLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (width), static_cast<float> (height)).reduced (0.5f);

    g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle (bounds, 4.0f);

    g.setColour (box.findColour (juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle (bounds, 4.0f, 1.0f);

    // The arrow at the right end, in the page's accent colour.
    const auto side = static_cast<float> (height) * 0.36f;
    const auto right = static_cast<float> (width) - static_cast<float> (height) * 0.5f;
    const auto top = static_cast<float> (height) * 0.42f;

    juce::Path arrow;
    arrow.addTriangle (right - side, top, right + side, top, right, top + side);

    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.fillPath (arrow);
}

void HordakLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (box.getLocalBounds().reduced (static_cast<int> (static_cast<float> (box.getHeight()) * 0.3f), 0));
    label.setFont (getComboBoxFont (box));
    label.setColour (juce::Label::textColourId, box.findColour (juce::ComboBox::textColourId));
}

juce::Font HordakLookAndFeel::getComboBoxFont (juce::ComboBox& box)
{
    return juce::Font (juce::FontOptions (juce::jmax (10.0f, static_cast<float> (box.getHeight()) * 0.5f)));
}

void HordakLookAndFeel::drawTabButton (juce::TabBarButton& button, juce::Graphics& g, bool isMouseOver, bool isMouseDown)
{
    // The tabs sit at the top of the window, so the copper rule runs along the foot of the selected tab.
    auto area = button.getActiveArea();
    const auto selected = button.getToggleState();

    g.setColour (selected ? button.getTabBackgroundColour() : palette::tabIdle);
    g.fillRect (area);

    if (! selected && (isMouseOver || isMouseDown))
    {
        g.setColour (palette::tabActive.withAlpha (0.35f));
        g.fillRect (area);
    }

    g.setColour (selected ? palette::copper : palette::divider);
    g.fillRect (area.removeFromBottom (selected ? 2 : 1));

    // The name, centred in the tab, in the colours of its state.
    g.setColour (selected ? palette::cream : palette::muted);
    g.setFont (juce::Font (juce::FontOptions (static_cast<float> (button.getHeight()) * 0.42f).withStyle ("Bold")));
    g.drawText (button.getButtonText(), area, juce::Justification::centred, false);
}

int HordakLookAndFeel::getTabButtonBestWidth (juce::TabBarButton& button, int tabDepth)
{
    const auto font = juce::Font (juce::FontOptions (static_cast<float> (tabDepth) * 0.42f).withStyle ("Bold"));
    return juce::GlyphArrangement::getStringWidthInt (font, button.getButtonText()) + tabDepth;
}

juce::Colour pageBackgroundFor (Page page)
{
    return page == Page::vinyl ? palette::vinylBackground : palette::background;
}

} // namespace hordak::ui
