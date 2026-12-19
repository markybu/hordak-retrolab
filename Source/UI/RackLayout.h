#pragma once

#include <JuceHeader.h>

// The sizes of the rack layout, in pixels, for a window of a given width. Everything scales with the width, so the window keeps
// its proportions when it is zoomed, and a rack unit keeps its real proportion: 44.45 mm (1.75 inch) high on a 19-inch (482.6 mm)
// panel. The layout was designed at 1200 px wide (PluginEditor.cpp).
//
// The window, from the top: the top bar; the page (the tabs, a margin, and eight units of rack, with the meters at its sides);
// a gap; the global unit, under the width of the rack; a gap; and the footer.
namespace hordak::ui::rack
{

// The units on a page. The tallest page, TAPE, has eight modules; the other pages fill their remaining units with blank panels.
constexpr int unitsPerPage = 8;

// One unit's height over the panel's width: 44.45 mm over 482.6 mm.
constexpr float unitRatio = 44.45f / 482.6f;

// The meter columns at each side of the window.
inline int meterWidthFor (int windowWidth) noexcept
{
    return juce::roundToInt (static_cast<float> (windowWidth) * 0.055f);
}

// The height of the stereo correlation meter, at the foot of the OUT column. It scales with the window, as the meter columns do.
inline int correlationHeightFor (int windowWidth) noexcept
{
    return juce::roundToInt (static_cast<float> (windowWidth) * 0.05f);
}

// The rack is the width between the two meter columns. Its faceplates are as wide as the rack, ears included.
inline int rackWidthFor (int windowWidth) noexcept
{
    return windowWidth - 2 * meterWidthFor (windowWidth);
}

// One unit's height for a rack of this width, in whole pixels.
inline int unitHeightFor (int rackWidth) noexcept
{
    return juce::roundToInt (static_cast<float> (rackWidth) * unitRatio);
}

// The tab strip above the units.
inline int tabBarDepthFor (int rackWidth) noexcept
{
    return juce::jmax (18, juce::roundToInt (static_cast<float> (rackWidth) * 0.026f));
}

// The space above the first unit and below the last one on a page.
inline int pageMarginFor (int rackWidth) noexcept
{
    return juce::jmax (4, juce::roundToInt (static_cast<float> (rackWidth) * 0.0112f));
}

inline int topBarHeightFor (int windowWidth) noexcept
{
    return juce::roundToInt (static_cast<float> (windowWidth) * 0.06f);
}

inline int footerHeightFor (int windowWidth) noexcept
{
    return juce::roundToInt (static_cast<float> (windowWidth) * 0.021f);
}

// The gap between the rack and the global unit, and between the global unit and the footer.
inline int gapFor (int windowWidth) noexcept
{
    return juce::jmax (4, juce::roundToInt (static_cast<float> (windowWidth) * 0.005f));
}

// The height the layout is designed for at this width, with every unit at its full proportion.
inline int windowHeightFor (int windowWidth) noexcept
{
    const auto rackWidth = rackWidthFor (windowWidth);
    const auto unit = unitHeightFor (rackWidth);
    const auto gap = gapFor (windowWidth);

    return topBarHeightFor (windowWidth)
           + tabBarDepthFor (rackWidth) + 2 * pageMarginFor (rackWidth) + unitsPerPage * unit
           + gap + unit + gap
           + footerHeightFor (windowWidth);
}

} // namespace hordak::ui::rack
