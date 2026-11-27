#include "CeoLookAndFeel.h"

#include <cmath>

CeoLookAndFeel::CeoLookAndFeel()
{
    using namespace CeoStyle;

    setColour (juce::ComboBox::backgroundColourId,         panel());
    setColour (juce::ComboBox::textColourId,               text());
    setColour (juce::ComboBox::outlineColourId,            gold());
    setColour (juce::ComboBox::arrowColourId,              gold());
    setColour (juce::ComboBox::focusedOutlineColourId,     goldText());

    setColour (juce::PopupMenu::backgroundColourId,            menu());
    setColour (juce::PopupMenu::textColourId,                  text());
    setColour (juce::PopupMenu::headerTextColourId,            goldText());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, lampFill());
    setColour (juce::PopupMenu::highlightedTextColourId,       text());

    // The value bubble shown while a knob is dragged.
    setColour (juce::BubbleComponent::backgroundColourId,  menu());
    setColour (juce::BubbleComponent::outlineColourId,     gold());
    setColour (juce::TooltipWindow::textColourId,          text());
    setColour (juce::Label::textColourId,                  text());
}

void CeoLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                       float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider)
{
    using namespace CeoStyle;

    const float scale = g.getInternalContext().getPhysicalPixelScaleFactor();
    const auto centre = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).getCentre();
    const juce::Rectangle<float> box (centre.x - CeoGeo::knobCentre, centre.y - CeoGeo::knobCentre, (float) CeoGeo::knobBox, (float) CeoGeo::knobBox);

    // Cached: range arc, skirt and cap (the same for every knob).
    g.drawImage (art->knobBody (scale), box);

    // Only this is drawn live: a faint ring while the mouse is over or on the knob, and the pointer.
    if (slider.isMouseOverOrDragging())
    {
        g.setColour (goldText().withAlpha (slider.isMouseButtonDown() ? 0.60f : 0.28f));
        g.drawEllipse (centre.x - 33.0f, centre.y - 33.0f, 66.0f, 66.0f, 1.0f);
    }

    const float u = CeoGeo::knobU;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
    const float s = std::sin (angle), c = -std::cos (angle);
    juce::Path p;
    p.startNewSubPath (centre.x + s * 5.0f * u,  centre.y + c * 5.0f * u);
    p.lineTo          (centre.x + s * 15.0f * u, centre.y + c * 15.0f * u);
    g.setColour (pointer());
    g.strokePath (p, juce::PathStrokeType (2.0f * u, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

// Buttons. A "lamp" button (a switch that is small: Onset, Follow) has a lamp at its left and lights it when on.
// A big button (Capture, Strike) and any other pill fills with blue while it is on or pressed.
static bool isLampButton (const juce::Button& b)
{
    return b.getClickingTogglesState() && b.getHeight() < 40;
}

void CeoLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                                           bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
    using namespace CeoStyle;

    const bool lampStyle = isLampButton (button);
    const bool filled = ! lampStyle && (button.getToggleState() || shouldDrawButtonAsDown);
    const float alpha = button.isEnabled() ? 1.0f : dimAlpha;       // greyed out when it cannot be used now
    const auto r = button.getLocalBounds().toFloat().reduced (0.5f);
    const float radius = r.getHeight() * 0.5f;

    if (filled)
    {
        g.setColour (lampFill().withMultipliedAlpha (alpha));
        g.fillRoundedRectangle (r, radius);
    }
    else if (shouldDrawButtonAsHighlighted && button.isEnabled())
    {
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillRoundedRectangle (r, radius);
    }
    g.setColour ((filled ? lamp() : gold()).withMultipliedAlpha (alpha));
    g.drawRoundedRectangle (r, radius, filled ? 1.1f : 0.7f);
}

void CeoLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& button, bool, bool)
{
    using namespace CeoStyle;

    const bool lampStyle = isLampButton (button);
    const float alpha = button.isEnabled() ? 1.0f : dimAlpha;
    const auto b = button.getLocalBounds().toFloat();
    float centreX = b.getCentreX();
    if (lampStyle)
    {
        drawLamp (g, b.getX() + 13.0f, b.getCentreY(), button.getToggleState(), 3.0f, alpha);
        centreX += 5.0f;
    }
    const auto bt = buttonText (button.getWidth(), button.getHeight(), lampStyle);
    textAt (g, button.getButtonText(), font (bt.size, false, bt.spacing), centreX, b.getCentreY() + bt.size * 0.36f,
            text().withMultipliedAlpha (alpha));
}

juce::Font CeoLookAndFeel::getTextButtonFont (juce::TextButton& button, int)
{
    const auto bt = CeoStyle::buttonText (button.getWidth(), button.getHeight(), isLampButton (button));
    return CeoStyle::font (bt.size, false, bt.spacing);
}

void CeoLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox& box)
{
    using namespace CeoStyle;

    const float alpha = box.isEnabled() ? 1.0f : dimAlpha;
    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
    g.setColour (gold().withMultipliedAlpha (alpha));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 0.8f);

    juce::Path chevron;
    const float cx = (float) width - 13.0f, cy = (float) height * 0.5f;
    chevron.startNewSubPath (cx - 4.0f, cy - 2.5f);
    chevron.lineTo (cx, cy + 2.5f);
    chevron.lineTo (cx + 4.0f, cy - 2.5f);
    g.strokePath (chevron, juce::PathStrokeType (0.9f));
}

void CeoLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBorderSize (juce::BorderSize<int> (0));
    label.setBounds (comboTextLeft, 0, box.getWidth() - comboTextLeft - comboTextRight, box.getHeight());
    label.setFont (getComboBoxFont (box));
    label.setJustificationType (box.getJustificationType());
}

juce::Font CeoLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return CeoStyle::comboFont();
}

juce::Font CeoLookAndFeel::getPopupMenuFont()
{
    return CeoStyle::popupFont();
}

juce::Font CeoLookAndFeel::getSliderPopupFont (juce::Slider&)
{
    return CeoStyle::font (12.0f, true);
}

void CeoLookAndFeel::drawPopupMenuBackgroundWithOptions (juce::Graphics& g, int width, int height, const juce::PopupMenu::Options&)
{
    using namespace CeoStyle;

    const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height);
    g.setColour (menu());
    g.fillRect (r);
    g.setColour (gold());
    g.drawRect (r.reduced (0.5f), 1.0f);
}

void CeoLookAndFeel::drawCornerResizer (juce::Graphics& g, int w, int h, bool isMouseOver, bool isMouseDragging)
{
    g.setColour (CeoStyle::gold().withAlpha (isMouseOver || isMouseDragging ? 0.9f : 0.45f));
    for (int i = 1; i <= 3; ++i)
    {
        const float d = (float) i * 4.0f;
        g.drawLine ((float) w - d, (float) h - 1.0f, (float) w - 1.0f, (float) h - d, 1.0f);
    }
}
