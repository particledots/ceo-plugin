#include "CeoArt.h"

#include "CeoLayout.h"

#include <BinaryData.h>
#include <cmath>
#include <vector>

namespace
{
    CeoArt* gCurrent = nullptr;

    juce::Point<float> polar (float cx, float cy, float r, float degrees)
    {
        const float a = juce::degreesToRadians (degrees);
        return { cx + r * std::sin (a), cy - r * std::cos (a) };
    }
}

//==============================================================================
CeoArt::CeoArt()
{
    // The fonts built into the plugin (see plugin/Fonts and plugin/CMakeLists.txt). To use other fonts,
    // put different files there (or change these four lines).
    bodyRegular = juce::Typeface::createSystemTypefaceFor (BinaryData::SpaceGroteskRegular_ttf, (size_t) BinaryData::SpaceGroteskRegular_ttfSize);
    bodyMed     = juce::Typeface::createSystemTypefaceFor (BinaryData::SpaceGroteskMedium_ttf,  (size_t) BinaryData::SpaceGroteskMedium_ttfSize);
    titleFace   = juce::Typeface::createSystemTypefaceFor (BinaryData::MarcellusRegular_ttf,    (size_t) BinaryData::MarcellusRegular_ttfSize);
    greekFace   = juce::Typeface::createSystemTypefaceFor (BinaryData::DidactGothicRegular_ttf, (size_t) BinaryData::DidactGothicRegular_ttfSize);

    if (gCurrent == nullptr)
        gCurrent = this;
}

CeoArt::~CeoArt()
{
    if (gCurrent == this)
        gCurrent = nullptr;
}

CeoArt* CeoArt::current() noexcept
{
    return gCurrent;
}

static juce::Font makeFont (const juce::Typeface::Ptr& face, float size)
{
    if (face == nullptr)
        return juce::Font (juce::FontOptions (size));

    return juce::Font (juce::FontOptions (face).withPointHeight (size));
}

juce::Font CeoArt::body (float size, bool medium) const { return makeFont (medium ? bodyMed : bodyRegular, size); }
juce::Font CeoArt::title (float size) const                { return makeFont (titleFace, size); }
juce::Font CeoArt::greek (float size) const                { return makeFont (greekFace, size); }

float CeoArt::quantise (float physicalScale) noexcept
{
    return juce::jlimit (0.5f, 3.0f, std::round (physicalScale * 4.0f) / 4.0f);
}

const juce::Image& CeoArt::ensure (Cached& c, float physicalScale, int logicalW, int logicalH,
                                   const std::function<void (juce::Graphics&)>& draw)
{
    const float q = quantise (physicalScale);
    if (c.image.isNull() || c.scale != q)
    {
        const int pw = juce::jmax (1, juce::roundToInt ((float) logicalW * q));
        const int ph = juce::jmax (1, juce::roundToInt ((float) logicalH * q));
        juce::Image img (juce::Image::ARGB, pw, ph, true);
        {
            juce::Graphics g (img);
            g.addTransform (juce::AffineTransform::scale ((float) pw / (float) logicalW, (float) ph / (float) logicalH));
            draw (g);
        }
        c.image = img;
        c.scale = q;
    }
    return c.image;
}

//==============================================================================
const juce::Image& CeoArt::knobBody (float ps)
{
    return ensure (knobBodyCache, ps, CeoGeo::knobBox, CeoGeo::knobBox, [this] (juce::Graphics& g) { paintKnobBody (g); });
}

const juce::Image& CeoArt::dialBody (float ps)
{
    return ensure (dialBodyCache, ps, CeoGeo::dialW, CeoGeo::dialH, [this] (juce::Graphics& g) { paintDialBody (g); });
}

const juce::Image& CeoArt::displayBack (float ps)
{
    return ensure (displayBackCache, ps, CeoGeo::displayW, CeoGeo::displayH, [this] (juce::Graphics& g) { paintDisplayBack (g); });
}

const juce::Image& CeoArt::halo (int index)
{
    index = juce::jlimit (0, 7, index);
    auto& img = halos[(size_t) index];
    if (img.isNull())
    {
        img = juce::Image (juce::Image::ARGB, 64, 64, true);
        juce::Graphics g (img);
        const auto c = index == 7 ? CeoStyle::lamp() : index == 6 ? CeoStyle::text() : CeoStyle::layerColour (index);
        juce::ColourGradient grad (c.withAlpha (0.95f), 32.0f, 32.0f, c.withAlpha (0.0f), 64.0f, 32.0f, true);
        grad.addColour (0.35, c.withAlpha (0.35f));
        g.setGradientFill (grad);
        g.fillRect (0, 0, 64, 64);
    }
    return img;
}

//==============================================================================
void CeoArt::paintKnobBody (juce::Graphics& g)
{
    using namespace CeoGeo;
    const float cx = knobCentre, cy = knobCentre;

    // The gold range arc (7:30 round to 4:30) with a dot at each end
    juce::Path arc;
    arc.addCentredArc (cx, cy, knobArc, knobArc, 0.0f, juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
    g.setColour (CeoStyle::gold());
    g.strokePath (arc, juce::PathStrokeType (0.9f));
    const float d = knobArc * 0.70710678f;
    g.fillEllipse (cx - d - 1.8f, cy + d - 1.8f, 3.6f, 3.6f);
    g.fillEllipse (cx + d - 1.8f, cy + d - 1.8f, 3.6f, 3.6f);

    // Black skirt and cream cap
    g.setColour (CeoStyle::skirt());
    g.fillEllipse (cx - knobSkirt, cy - knobSkirt, knobSkirt * 2.0f, knobSkirt * 2.0f);
    g.setColour (CeoStyle::skirtLine());
    g.drawEllipse (cx - knobSkirt, cy - knobSkirt, knobSkirt * 2.0f, knobSkirt * 2.0f, 1.2f * knobU);
    g.setColour (CeoStyle::cap());
    g.fillEllipse (cx - knobCapR, cy - knobCapR, knobCapR * 2.0f, knobCapR * 2.0f);
    g.setColour (CeoStyle::capLine());
    g.drawEllipse (cx - knobCapR, cy - knobCapR, knobCapR * 2.0f, knobCapR * 2.0f, 0.8f);
}

void CeoArt::paintDialBody (juce::Graphics& g)
{
    using namespace CeoGeo;
    const float cx = dialCx, cy = dialCy;

    // Housing with a gold hairline, a fine inner ring, and the cream cap
    g.setColour (CeoStyle::skirt());
    g.fillEllipse (cx - 66.0f, cy - 66.0f, 132.0f, 132.0f);
    g.setColour (CeoStyle::gold());
    g.drawEllipse (cx - 66.0f, cy - 66.0f, 132.0f, 132.0f, 0.9f);
    g.setColour (CeoStyle::skirtLine());
    g.drawEllipse (cx - 60.0f, cy - 60.0f, 120.0f, 120.0f, 1.2f);
    g.setColour (CeoStyle::cap());
    g.fillEllipse (cx - 48.0f, cy - 48.0f, 96.0f, 96.0f);
    g.setColour (CeoStyle::capLine());
    g.drawEllipse (cx - 48.0f, cy - 48.0f, 96.0f, 96.0f, 0.8f);

    // Seven sockets for the layer jewels: black with a gold ring
    for (int i = 0; i < 7; ++i)
    {
        const auto p = polar (cx, cy, socketRadius, socketAngle[i]);
        g.setColour (CeoStyle::skirt());
        g.fillEllipse (p.x - 12.0f, p.y - 12.0f, 24.0f, 24.0f);
        g.setColour (CeoStyle::gold());
        g.drawEllipse (p.x - 12.0f, p.y - 12.0f, 24.0f, 24.0f, 0.9f);
    }
}

void CeoArt::paintDisplayBack (juce::Graphics& g)
{
    using namespace CeoGeo;
    const juce::Rectangle<float> all (0.0f, 0.0f, (float) displayW, (float) displayH);
    const juce::Rectangle<float> glassRect ((float) displayMargin, (float) displayMargin, (float) glassW, (float) glassH);

    // The section frame of the display: a gold hairline round near-black, then the glass with a fainter hairline
    g.setColour (juce::Colour (0xFF050506));
    g.fillRoundedRectangle (all.reduced (0.5f), 10.0f);
    g.setColour (CeoStyle::gold());
    g.drawRoundedRectangle (all.reduced (0.5f), 10.0f, 0.9f);
    g.setColour (CeoStyle::glass());
    g.fillRoundedRectangle (glassRect, 6.0f);
    g.setColour (CeoStyle::gold().withAlpha (0.6f));
    g.drawRoundedRectangle (glassRect.reduced (0.3f), 6.0f, 0.6f);
}

juce::Path CeoArt::titlePath()
{
    const auto f = CeoStyle::fontTitle();
    const juce::String text ("LEXR");
    juce::GlyphArrangement ga;
    ga.addLineOfText (f, text, 0.0f, 0.0f);
    const auto box = ga.getBoundingBox (0, -1, true);
    juce::GlyphArrangement placed;
    placed.addLineOfText (f, text, CeoLayout::titleCentre - box.getWidth() * 0.5f, CeoLayout::titleBaseline);
    juce::Path p;
    placed.createPath (p);
    return p;
}

void CeoArt::paintGround (juce::Graphics& g)
{
    using namespace CeoLayout;

    g.setColour (CeoStyle::panel());
    g.fillRoundedRectangle (0.0f, 0.0f, (float) panelW, (float) panelH, 14.0f);

    // Title between two gold ornament lines, each ending in a dot
    g.setColour (CeoStyle::goldText());
    g.fillPath (titlePath());
    g.setColour (CeoStyle::gold());
    g.fillRect (ornamentLeftStart, 24.6f, ornamentLeftEnd - ornamentLeftStart, 0.8f);
    g.fillRect (ornamentRightStart, 24.6f, ornamentRightEnd - ornamentRightStart, 0.8f);
    g.fillEllipse (ornamentLeftStart - 1.8f, 23.2f, 3.6f, 3.6f);
    g.fillEllipse (ornamentRightEnd - 1.8f, 23.2f, 3.6f, 3.6f);
}

//==============================================================================
namespace CeoStyle
{
    juce::Font font (float size, bool medium, float spacing)
    {
        juce::Font f = CeoArt::current() != nullptr ? CeoArt::current()->body (size, medium) : juce::Font (juce::FontOptions (size));
        if (spacing > 0.0f)
            f = f.withExtraKerningFactor (spacing / f.getHeight());
        return f;
    }

    juce::Font fontTitle()
    {
        const float size = 24.0f;
        juce::Font f = CeoArt::current() != nullptr ? CeoArt::current()->title (size) : juce::Font (juce::FontOptions (size));
        return f.withExtraKerningFactor (8.0f / f.getHeight());
    }

    juce::Font fontGreek (float size)
    {
        if (auto* art = CeoArt::current()) return art->greek (size);
        return juce::Font (juce::FontOptions (size));
    }

    void drawMixedText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area,
                        const juce::Font& latin, const juce::Font& greekFont)
    {
        struct Run { juce::String s; bool isGreek; };
        std::vector<Run> runs;
        for (auto it = text.getCharPointer(); ! it.isEmpty();)
        {
            const auto c = it.getAndAdvance();
            const bool gk = c >= 0x370 && c <= 0x3ff;
            if (runs.empty() || runs.back().isGreek != gk)
                runs.push_back ({ juce::String(), gk });
            runs.back().s += juce::String::charToString (c);
        }

        auto widthOf = [&]
        {
            float w = 0.0f;
            for (const auto& r : runs)
                w += juce::GlyphArrangement::getStringWidth (r.isGreek ? greekFont : latin, r.s);
            return w;
        };

        if (widthOf() > area.getWidth())
        {
            const auto ellipsis = juce::String::charToString (0x2026);
            const float ellipsisWidth = juce::GlyphArrangement::getStringWidth (latin, ellipsis);
            while (! runs.empty() && widthOf() + ellipsisWidth > area.getWidth())
            {
                runs.back().s = runs.back().s.dropLastCharacters (1);
                if (runs.back().s.isEmpty())
                    runs.pop_back();
            }
            runs.push_back ({ ellipsis, false });
        }

        float x = area.getCentreX() - widthOf() * 0.5f;
        const float baseline = area.getCentreY() + (latin.getAscent() - latin.getDescent()) * 0.5f;
        for (const auto& r : runs)
        {
            const auto& f = r.isGreek ? greekFont : latin;
            juce::GlyphArrangement ga;
            ga.addLineOfText (f, r.s, x, baseline);
            ga.draw (g);
            x += juce::GlyphArrangement::getStringWidth (f, r.s);
        }
    }

    bool prefersReducedMotion()
    {
        return ceoSystemPrefersReducedMotion();
    }
}
