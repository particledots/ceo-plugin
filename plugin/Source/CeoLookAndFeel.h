// The look of the Lexr panel: knobs, buttons and drop-downs in the gold sections look.
// Colours and fonts are in CeoStyle.h; the cached pictures (knob body, dial, display) are in CeoArt.

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "CeoStyle.h"
#include "CeoArt.h"

class CeoLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CeoLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getSliderPopupFont (juce::Slider&) override;
    void drawPopupMenuBackgroundWithOptions (juce::Graphics&, int width, int height, const juce::PopupMenu::Options&) override;

    void drawCornerResizer (juce::Graphics&, int w, int h, bool isMouseOver, bool isMouseDragging) override;

    // The room a closed drop-down leaves for its text: this far in from the left, and for the chevron at the right.
    static constexpr int comboTextLeft = 10, comboTextRight = 16;

private:
    juce::SharedResourcePointer<CeoArt> art;      // the fonts and cached pictures; lives as long as an editor does
};
