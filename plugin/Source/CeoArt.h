// The fixed art of the Lexr panel (gold sections look), drawn ONCE into images and reused:
// knob body (skirt, cap and gold range arc), layer dial body, display frame and glass, the panel ground (black panel,
// title and ornaments) and the soft "halo" sprites used by the sparks and lamps.
//
// Images are made at the pixel scale the panel is really shown at (window size times screen scale), rounded to
// quarter steps, so they stay sharp when the window is resized or on a Retina screen, and are only redrawn when
// that scale changes. One CeoArt is shared by every open editor (juce::SharedResourcePointer).

#pragma once

#include "CeoStyle.h"

#include <array>

namespace CeoGeo
{
    // A knob is drawn in an 84 x 84 square around the knob's centre; its parts are the Anamnesis proportions
    // times knobU (a little smaller, so the frame titles clear the arcs).
    constexpr int   knobBox     = 84;
    constexpr float knobCentre  = 42.0f;
    constexpr float knobU       = 0.92f;
    constexpr float knobArc     = 31.0f * knobU;       // the gold range arc
    constexpr float knobSkirt   = 22.0f * knobU;
    constexpr float knobCapR    = 16.0f * knobU;

    // The stream display: the glass keeps its place (560 x 126); the frame is 6 units wide all round.
    constexpr int   displayMargin = 6;
    constexpr int   glassW = 560, glassH = 126;
    constexpr int   displayW = glassW + 2 * displayMargin, displayH = glassH + 2 * displayMargin;

    // The layer dial component (see LayerDial) and where its middle is.
    constexpr int   dialW = 280, dialH = 272;
    constexpr float dialCx = 140.0f, dialCy = 140.0f;

    // Angles of the seven layer sockets, degrees from 12 o'clock, clockwise.
    constexpr float socketAngle[7] = { -135.0f, -90.0f, -45.0f, 0.0f, 45.0f, 90.0f, 135.0f };
    constexpr float socketRadius = 92.0f;
    constexpr float letterRadius = 126.0f;
}

class CeoArt
{
public:
    CeoArt();
    ~CeoArt();

    // The art that is shared right now (null when no editor exists). Used by CeoStyle::font and friends.
    static CeoArt* current() noexcept;

    // Fonts
    juce::Font body (float size, bool medium) const;
    juce::Font title (float size) const;
    juce::Font greek (float size) const;

    // Pixel scale -> the scale the cached images are made at (quarter steps, 0.5 to 3).
    static float quantise (float physicalScale) noexcept;

    // Cached images. 'physicalScale' is what Graphics::getInternalContext().getPhysicalPixelScaleFactor() says.
    // Each image covers its logical size (given in CeoGeo) and is meant to be drawn stretched into that rectangle.
    const juce::Image& knobBody (float physicalScale);                // 84 x 84: range arc with its two dots, skirt, cap
    const juce::Image& dialBody (float physicalScale);                // 280 x 272: housing, cap, seven sockets
    const juce::Image& displayBack (float physicalScale);             // 572 x 138: gold frame and glass

    // Soft round glow sprites (64 x 64). 0..5 = layer colours, 6 = cream (Strike), 7 = blue lamp.
    const juce::Image& halo (int index);

    // The panel ground (black panel, title, ornaments), drawn with 'g' already scaled to the 784 x 672 panel space.
    void paintGround (juce::Graphics& g);

    // The title's glyphs as one path, centred on x = CeoLayout::titleCentre (used by the picture and by CeoCheck).
    static juce::Path titlePath();

private:
    struct Cached
    {
        float scale = 0.0f;
        juce::Image image;
    };

    const juce::Image& ensure (Cached&, float physicalScale, int logicalW, int logicalH,
                               const std::function<void (juce::Graphics&)>& draw);

    void paintKnobBody (juce::Graphics&);
    void paintDialBody (juce::Graphics&);
    void paintDisplayBack (juce::Graphics&);

    juce::Typeface::Ptr bodyRegular, bodyMed, titleFace, greekFace;

    Cached knobBodyCache, dialBodyCache, displayBackCache;
    std::array<juce::Image, 8> halos;
};
