// Colours, fonts and text helpers of the Lexr panel: the "gold sections" look of the Anamnesis plugin
// (black panel, gold hairline frames and flow lines, cream knob caps on black skirts, blue lamps).
// The layer colours are kept: they say which layer is which (dial jewels, display ribbon, sparks).

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace CeoStyle
{
    inline juce::Colour panel()       { return juce::Colour (0xFF0B0B0C); }
    inline juce::Colour window()      { return juce::Colour (0xFF0B0B0C); }   // behind the rounded panel corners
    inline juce::Colour gold()        { return juce::Colour (0xFFB08D57); }   // frames, lines, outlines
    inline juce::Colour goldText()    { return juce::Colour (0xFFD4B27A); }   // the title, section titles, layer letters
    inline juce::Colour text()        { return juce::Colour (0xFFE8E1D0); }   // labels, chosen settings
    inline juce::Colour soft()        { return juce::Colour (0xFFB5AC98); }
    inline juce::Colour muted()       { return juce::Colour (0xFFA39886); }   // secondary text, lamps that are off
    inline juce::Colour lamp()        { return juce::Colour (0xFF4C9BFF); }   // lit lamps, the Scan needle
    inline juce::Colour lampText()    { return juce::Colour (0xFF7DB6FF); }
    inline juce::Colour lampFill()    { return juce::Colour (0xFF1B3A66); }   // a lit or pressed button
    inline juce::Colour skirt()       { return juce::Colour (0xFF121212); }   // knob skirts
    inline juce::Colour skirtLine()   { return juce::Colour (0xFF2E2A22); }
    inline juce::Colour cap()         { return juce::Colour (0xFFE9E2D2); }   // knob caps
    inline juce::Colour capLine()     { return juce::Colour (0xFFBFB6A2); }
    inline juce::Colour pointer()     { return juce::Colour (0xFF161514); }
    inline juce::Colour menu()        { return juce::Colour (0xFF16161A); }   // pop-up menus, value bubble
    inline juce::Colour glass()       { return juce::Colour (0xFF08080A); }   // the stream display
    inline juce::Colour amber()       { return juce::Colour (0xFFE0B050); }   // a status that needs attention
    inline juce::Colour red()         { return juce::Colour (0xFFD9776F); }   // a status that is wrong

    inline constexpr float dimAlpha = 0.4f;           // a control that cannot be used at the moment

    // Layer colours: alpha, beta, gamma, delta, epsilon, zeta, then Omega (index 6).
    inline juce::Colour layerColour (int index)
    {
        static const juce::uint32 argb[7] = { 0xFF5BA3E8, 0xFFE0679A, 0xFFD98A2B, 0xFFF2D04B, 0xFF3FC49A, 0xFF9A93F0, 0xFFE8E2D0 };
        return juce::Colour (argb[juce::jlimit (0, 6, index)]);
    }

    // The Greek letters on the layer dial (UTF-8 so they survive any compiler setting).
    inline juce::String layerName (int index)
    {
        static const char* const utf8[7] = { "\xce\xb1", "\xce\xb2", "\xce\xb3", "\xce\xb4", "\xce\xb5", "\xce\xb6", "\xce\xa9" };
        return juce::String::fromUTF8 (utf8[juce::jlimit (0, 6, index)]);
    }

    // Fonts (built into the plugin, see CeoArt). Sizes are in panel units. spacing = extra letter spacing in units.
    juce::Font font (float size, bool medium = false, float spacing = 0.0f);   // Space Grotesk: all text
    juce::Font fontTitle();                                                    // Marcellus: the title
    juce::Font fontGreek (float size);                                         // Didact Gothic, Greek letters only

    inline float widthOf (const juce::String& s, const juce::Font& f)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, s, 0.0f, 0.0f);
        return ga.getBoundingBox (0, -1, true).getWidth();
    }
    inline float textWidth (const juce::String& s, float size, bool medium = false, float spacing = 0.0f)
    {
        return widthOf (s, font (size, medium, spacing));
    }

    // Text with y as its baseline (x = the left end, the middle or the right end, as 'just' says).
    inline void textAt (juce::Graphics& g, const juce::String& s, const juce::Font& f, float x, float y, juce::Colour c,
                        juce::Justification just = juce::Justification::centred)
    {
        g.setColour (c);
        g.setFont (f);
        const float asc = f.getAscent(), h = f.getHeight(), w = 600.0f;
        juce::Rectangle<float> r;
        if (just == juce::Justification::centredLeft)       r = { x, y - asc, w, h };
        else if (just == juce::Justification::centredRight) r = { x - w, y - asc, w, h };
        else                                                 r = { x - w * 0.5f, y - asc, w, h };
        g.drawText (s, r, just, false);
    }

    // A lamp: lit = blue with a soft halo ('level' 0..1 dims it); off = a thin ring.
    inline void drawLamp (juce::Graphics& g, float cx, float cy, bool lit, float r = 3.2f, float level = 1.0f)
    {
        if (lit)
        {
            g.setColour (lamp().withAlpha (0.22f * level));
            g.fillEllipse (cx - r * 2.2f, cy - r * 2.2f, r * 4.4f, r * 4.4f);
            g.setColour (lamp().withAlpha (level));
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        }
        else
        {
            g.setColour (muted());
            g.drawEllipse (cx - r + 0.3f, cy - r + 0.3f, r * 2.0f - 0.6f, r * 2.0f - 0.6f, 0.9f);
        }
    }

    // The font of a button's text, from its size (used by the look and by CeoCheck's text-fit check).
    // Big buttons (Capture, Strike): 12 units; narrow ones (Erase, Undo): 10; lamp buttons (Onset, Follow): 10; the rest 10.5.
    struct ButtonText { float size; float spacing; };
    inline ButtonText buttonText (int width, int height, bool lampStyle)
    {
        if (height >= 40) return { 12.0f, 1.4f };
        if (lampStyle)    return { 10.0f, 1.0f };
        if (width <= 60)  return { 10.0f, 0.6f };
        return { 10.5f, 1.0f };
    }

    // Drop-down box text (closed): 11 units. Long choices are cut with "..." by the box.
    inline juce::Font comboFont() { return font (11.0f, false, 0.4f); }
    inline juce::Font popupFont() { return font (12.0f, false, 0.3f); }
    inline juce::Font knobLabelFont() { return font (10.0f, false, 0.8f); }
    inline juce::Font frameTitleFont() { return font (11.0f, false, 2.0f); }

    // Draws one line of text centred in 'area'. Greek letters (the layer names in the status line) are drawn
    // with the Greek font, everything else with 'latin'. If the line is too wide it is cut with "...".
    void drawMixedText (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area,
                        const juce::Font& latin, const juce::Font& greek);

    // True when the system asks for less motion (macOS: System Settings > Accessibility > Display > Reduce motion).
    bool prefersReducedMotion();
}

// Implemented per platform in ReduceMotion.cpp.
bool ceoSystemPrefersReducedMotion();
