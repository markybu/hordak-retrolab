#include "ModuleCard.h"

#include "HordakLookAndFeel.h"
#include "RackFaceplate.h"

namespace hordak::ui
{

//==============================================================================
// The ON switch of a module: a lit dot at the top right of the card.
class ModuleCard::LedButton final : public juce::Button
{
public:
    LedButton() : juce::Button ("ON")
    {
        setClickingTogglesState (true);
    }

    void paintButton (juce::Graphics& g, bool, bool) override
    {
        const auto bounds = getLocalBounds().toFloat().reduced (static_cast<float> (getWidth()) * 0.14f);

        if (getToggleState())
        {
            g.setColour (palette::ledOn.withAlpha (0.28f));
            g.fillEllipse (bounds.expanded (bounds.getWidth() * 0.45f));
        }

        g.setColour (getToggleState() ? palette::ledOn : palette::ledOff);
        g.fillEllipse (bounds);
    }
};

//==============================================================================
namespace
{

float pitchFor (Page page)
{
    switch (page)
    {
        case Page::tape:  return 0.22f;
        case Page::vinyl: return 0.2f;
        case Page::modules:
        default:          return 0.2f;
    }
}

} // namespace

ModuleCard::ModuleCard (juce::AudioProcessorValueTreeState& apvts, const PanelSpec& spec, Page pageToShow, MidiLearnTarget& midi)
    : title (spec.title),
      page (pageToShow),
      pitchFraction (pitchFor (pageToShow)),
      rows (spec.rows)
{
    for (int rowIndex = 0; rowIndex < static_cast<int> (rows.size()); ++rowIndex)
    {
        for (const auto& controlSpec : rows[static_cast<size_t> (rowIndex)].controls)
        {
            auto control = std::make_unique<Control>();
            control->spec = controlSpec;
            control->row = rowIndex;

            const juce::String parameterId (controlSpec.parameterId);

            switch (controlSpec.kind)
            {
                case ControlKind::knob:
                    control->knob = std::make_unique<CustomKnob> (apvts, controlSpec, pageToShow, midi);
                    addAndMakeVisible (*control->knob);
                    break;

                case ControlKind::combo:
                {
                    control->combo = std::make_unique<juce::ComboBox> (parameterId);

                    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter (parameterId)))
                        control->combo->addItemList (choice->choices, 1);

                    control->caption = std::make_unique<juce::Label> (parameterId, controlSpec.label);
                    control->caption->setFont (juce::Font (juce::FontOptions (11.0f)));
                    control->caption->setColour (juce::Label::textColourId, palette::muted);
                    control->caption->setJustificationType (juce::Justification::centredLeft);
                    control->caption->setMinimumHorizontalScale (0.7f);

                    addAndMakeVisible (*control->caption);
                    addAndMakeVisible (*control->combo);
                    control->comboAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, parameterId, *control->combo);
                    break;
                }

                case ControlKind::toggle:
                {
                    control->button = std::make_unique<juce::TextButton> (controlSpec.label);
                    control->button->setClickingTogglesState (true);
                    control->button->setColour (juce::TextButton::buttonOnColourId, accentFor (pageToShow));

                    addAndMakeVisible (*control->button);
                    control->buttonAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, parameterId, *control->button);
                    break;
                }

                case ControlKind::trigger:
                {
                    // A switch that stops the turntable when it is on and starts it again when it is off. The
                    // parameter is 1 while the switch is on, 0 when it is off.
                    control->button = std::make_unique<juce::TextButton> (controlSpec.label);
                    control->button->setClickingTogglesState (true);
                    control->button->setColour (juce::TextButton::buttonOnColourId, accentFor (pageToShow));
                    addAndMakeVisible (*control->button);

                    if (auto* parameter = apvts.getParameter (parameterId))
                    {
                        auto* button = control->button.get();
                        control->triggerAttachment = std::make_unique<juce::ParameterAttachment> (*parameter,
                                                                                                  [button] (float value)
                                                                                                  {
                                                                                                      button->setToggleState (value > 0.5f, juce::dontSendNotification);
                                                                                                  });
                        auto* attachment = control->triggerAttachment.get();
                        button->onClick = [button, attachment]
                        {
                            attachment->setValueAsCompleteGesture (button->getToggleState() ? 1.0f : 0.0f);
                        };
                        attachment->sendInitialUpdate();
                    }
                    break;
                }
            }

            controls.push_back (std::move (control));
        }
    }

    if (spec.ledParameterId != nullptr)
    {
        led = std::make_unique<LedButton>();
        addAndMakeVisible (*led);
        ledAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, juce::String (spec.ledParameterId), *led);
    }
}

ModuleCard::~ModuleCard() = default;

void ModuleCard::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    rack::paintFaceplate (g, bounds, cardFor (page), faceplateTexture);

    if (title.isNotEmpty())
    {
        // The title and its rule keep clear of the ears at each side, and of the ON switch at the right.
        const auto ear = rack::earWidthFor (bounds.getWidth());
        const auto left = ear + headerHeight * 0.45f;
        const auto right = bounds.getWidth() - ear - headerHeight * 0.45f;

        g.setColour (palette::cream);
        g.setFont (juce::Font (juce::FontOptions (headerHeight * 0.42f).withStyle ("Bold")));
        g.drawText (title.toUpperCase(), juce::Rectangle<float> (left, 0.0f, bounds.getWidth() - ear - headerHeight * 1.2f - left, headerHeight),
                    juce::Justification::centredLeft, true);

        g.setColour (palette::divider);
        g.drawLine (left, headerHeight, right, headerHeight, 1.0f);
    }
}

void ModuleCard::resized()
{
    auto bounds = getLocalBounds().toFloat();
    headerHeight = juce::jmax (18.0f, bounds.getHeight() * 0.1f);

    // The brushed metal is made for this size once, here, rather than on every paint.
    faceplateTexture = rack::makeBrushedTexture (getWidth(), getHeight());

    auto header = bounds.removeFromTop (headerHeight);

    if (led != nullptr)
    {
        // The ON switch sits just inside the right ear.
        const auto ledSize = headerHeight * 0.52f;
        const auto ledCentre = juce::Point<float> (header.getRight() - rack::earWidthFor (header.getWidth()) - headerHeight * 0.6f,
                                                   header.getCentreY());
        led->setBounds (juce::Rectangle<float> (ledSize, ledSize).withCentre (ledCentre).toNearestInt());
    }

    const auto body = bounds.reduced (bounds.getWidth() * 0.045f, bounds.getHeight() * 0.03f);

    // A fill row takes twice the height of a stacked row.
    float totalWeight = 0.0f;

    for (const auto& row : rows)
        totalWeight += row.fill ? 2.0f : 1.0f;

    auto y = body.getY();

    for (int rowIndex = 0; rowIndex < static_cast<int> (rows.size()); ++rowIndex)
    {
        const auto& row = rows[static_cast<size_t> (rowIndex)];
        const auto height = body.getHeight() * (row.fill ? 2.0f : 1.0f) / totalWeight;

        layoutRow (rowIndex, row, juce::Rectangle<float> (body.getX(), y, body.getWidth(), height));
        y += height;
    }
}

void ModuleCard::layoutRow (int rowIndex, const RowSpec& row, juce::Rectangle<float> area)
{
    std::vector<Control*> inRow;

    for (auto& control : controls)
        if (control->row == rowIndex)
            inRow.push_back (control.get());

    if (inRow.empty())
        return;

    if (row.layout == RowLayout::spread)
    {
        float totalWeight = 0.0f;

        for (auto* control : inRow)
            totalWeight += static_cast<float> (juce::jmax (1, control->spec.weight));

        auto x = area.getX();

        for (auto* control : inRow)
        {
            const auto width = area.getWidth() * static_cast<float> (juce::jmax (1, control->spec.weight)) / totalWeight;
            placeControl (*control, juce::Rectangle<float> (x, area.getY(), width, area.getHeight()));
            x += width;
        }

        return;
    }

    // Pitch: the knobs side by side at the page's pitch, centred as a group. A fill row spreads them over its width.
    const auto count = static_cast<float> (inRow.size());
    const auto fullSlot = area.getWidth() / count;
    const auto slot = row.fill ? fullSlot : juce::jmin (fullSlot, area.getWidth() * pitchFraction);
    const auto startX = area.getX() + (area.getWidth() - slot * count) * 0.5f;

    // A cell is about as tall as it is wide, and no taller than a dial with its label and value, so the three stay together
    // in the middle of the row. The limit grows with the window, as the layout does.
    const auto scale = juce::jmax (0.6f, static_cast<float> (getTopLevelComponent()->getWidth()) / 1200.0f);
    const auto cellHeight = juce::jmin (juce::jmin (area.getHeight(), slot * 1.2f), 92.0f * scale);
    const auto top = area.getCentreY() - cellHeight * 0.5f;

    for (size_t i = 0; i < inRow.size(); ++i)
        placeControl (*inRow[i], juce::Rectangle<float> (startX + slot * static_cast<float> (i), top, slot, cellHeight));
}

void ModuleCard::placeControl (Control& control, juce::Rectangle<float> cell)
{
    switch (control.spec.kind)
    {
        case ControlKind::knob:
            control.knob->setBounds (cell.toNearestInt());
            break;

        case ControlKind::combo:
        {
            // The label sits at the left and the box takes the rest; both are centred on the row.
            const auto boxHeight = juce::jmin (cell.getHeight() * 0.5f, 28.0f);
            const auto top = cell.getCentreY() - boxHeight * 0.5f;
            // The label is as wide as its text needs, within half the cell.
            const auto textWidth = juce::GlyphArrangement::getStringWidth (control.caption->getFont(), control.caption->getText()) + 8.0f;
            const auto labelWidth = juce::jlimit (cell.getWidth() * 0.3f, cell.getWidth() * 0.5f, textWidth);

            control.caption->setBounds (juce::Rectangle<float> (cell.getX(), top, labelWidth, boxHeight).toNearestInt());
            control.combo->setBounds (juce::Rectangle<float> (cell.getX() + labelWidth, top, cell.getWidth() - labelWidth, boxHeight).toNearestInt());
            break;
        }

        case ControlKind::toggle:
        case ControlKind::trigger:
        {
            const auto height = juce::jmin (cell.getHeight() * 0.5f, 28.0f);
            const auto width = cell.getWidth() * 0.92f;
            control.button->setBounds (juce::Rectangle<float> (width, height).withCentre (cell.getCentre()).toNearestInt());
            break;
        }
    }
}

void ModuleCard::forEachKnob (const std::function<void (CustomKnob&)>& visit)
{
    for (auto& control : controls)
        if (control->knob != nullptr)
            visit (*control->knob);
}

} // namespace hordak::ui
