#include "MeterComponent.h"

#include "HordakLookAndFeel.h"

namespace hordak::ui
{

namespace
{
constexpr float scaleTopDb = 0.0f;
constexpr float scaleBottomDb = -60.0f;
}

MeterComponent::MeterComponent (juce::String name)
    : caption (std::move (name))
{
}

void MeterComponent::pushPeak (float linearPeak, double elapsedSeconds)
{
    ballistics.update (juce::Decibels::gainToDecibels (linearPeak, MeterBallistics::silenceDb), static_cast<float> (elapsedSeconds));
    repaint();
}

void MeterComponent::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();

    const auto captionHeight = juce::jmax (10.0f, area.getHeight() * 0.035f);
    const auto captionArea = area.removeFromBottom (captionHeight * 1.8f);

    const auto scaleWidth = juce::jmax (30.0f, area.getWidth() * 0.45f);
    const auto scaleArea = area.removeFromRight (scaleWidth);
    const auto bar = area.reduced (area.getWidth() * 0.08f, area.getHeight() * 0.02f);

    g.setColour (palette::fieldBackground);
    g.fillRoundedRectangle (bar, 3.0f);

    // The level, from the bottom up. The top 6 dB are drawn hot.
    const auto level = juce::jlimit (0.0f, 1.0f, (ballistics.getDb() - scaleBottomDb) / (scaleTopDb - scaleBottomDb));

    if (level > 0.0f)
    {
        const auto height = bar.getHeight() * level;
        const auto fill = juce::Rectangle<float> (bar.getX(), bar.getBottom() - height, bar.getWidth(), height);
        const auto hot = ballistics.getDb() > -6.0f;

        g.setColour (hot ? palette::meterHot : palette::meterBar);
        g.fillRoundedRectangle (fill, 3.0f);
    }

    // The scale: each mark at its height on the linear dB axis. The text grows with the window, within limits.
    const float marks[] { 0.0f, -6.0f, -12.0f, -24.0f, -36.0f, -48.0f, -60.0f };
    const auto markHeight = juce::jlimit (8.0f, 12.0f, static_cast<float> (getHeight()) * 0.016f);
    g.setFont (juce::Font (juce::FontOptions (markHeight)));
    g.setColour (palette::muted);

    for (const auto mark : marks)
    {
        const auto y = bar.getY() + bar.getHeight() * (mark - scaleTopDb) / (scaleBottomDb - scaleTopDb);
        g.drawText (juce::String (juce::roundToInt (mark)),
                    juce::Rectangle<float> (scaleArea.getX() + 3.0f, y - markHeight * 0.6f, scaleArea.getWidth() - 3.0f, markHeight * 1.2f),
                    juce::Justification::centredLeft, false);
    }

    g.setColour (palette::cream);
    g.setFont (juce::Font (juce::FontOptions (captionHeight).withStyle ("Bold")));
    g.drawText (caption, captionArea, juce::Justification::centred, false);
}

} // namespace hordak::ui
