// CeoCheck: runs the plugin layer without a host, and draws pictures of the panel.
//
//   1. The list of controls (ids, order, versions, names, ranges, defaults, menu lists) is exactly the one in
//      golden/layout-0.13.0.txt, so saved projects and automation keep working. Anything added later goes at the end.
//   2. Saved projects: the state comes back exactly; an empty or damaged state does not crash.
//   3. Hosting like Logic: mono and stereo, common sample rates, odd block sizes, bypass, preparing again.
//      The output stays finite and bounded, also with Capture, Strike, Erase and Undo used.
//   4. The panel: opens at 784 x 672, every control of the plugin has a control on the panel, it draws at several
//      window sizes (not blank), and the panel's own list of controls matches the plugin's.
//   5. The title "LEXR" fits its place between the two ornament lines (measured, and in the drawn pixels at three sizes).
//   6. Text fit: knob labels, frame titles, button texts, drop-down texts, the Scene / Load boxes and the status lines
//      fit the room they are drawn in (measured with the panel's own fonts; also no text on the frame lines in the pixels).
//   7. Drawing cost: one 30-a-second update of the live parts against drawing the whole panel, and the cached pictures
//      are not made again while nothing changes.
//
// The build workflow runs it on every push and fails if any check fails.
// "--snapshot <folder>" writes pictures of the panel. "--write-golden" rewrites the control list file.

#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "CeoLayout.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <set>
#include <vector>

static int checks = 0, failures = 0;

#define CHECK(cond, ...)                                                   \
    do {                                                                   \
        ++checks;                                                          \
        if (! (cond)) {                                                    \
            std::printf ("FAIL line %d: %s   ", __LINE__, #cond);          \
            std::printf (__VA_ARGS__);                                     \
            std::printf ("\n");                                            \
            ++failures;                                                    \
        }                                                                  \
    } while (0)

static constexpr double kPi = 3.14159265358979323846;

static std::vector<juce::RangedAudioParameter*> allParams (CeoAudioProcessor& proc)
{
    std::vector<juce::RangedAudioParameter*> v;
    for (auto* base : proc.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (base))
            v.push_back (p);
    return v;
}

static juce::RangedAudioParameter* param (CeoAudioProcessor& proc, const char* id)
{
    return dynamic_cast<juce::RangedAudioParameter*> (proc.getValueTreeState().getParameter (id));
}

static void setReal (juce::RangedAudioParameter* p, float v) { p->setValueNotifyingHost (p->convertTo0to1 (v)); }
static float realValue (juce::RangedAudioParameter* p)       { return p->convertFrom0to1 (p->getValue()); }

// Runs the processor like a host does.
struct Runner
{
    CeoAudioProcessor proc;
    double rate;
    int channels;
    bool finite = true;
    float peak = 0.0f;
    long done = 0;

    Runner (double sr, int ch = 2, int block = 512) : rate (sr), channels (ch)
    {
        juce::AudioProcessor::BusesLayout layout;
        const auto set = ch == 1 ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
        layout.inputBuses.add (set);
        layout.outputBuses.add (set);
        const bool ok = proc.setBusesLayout (layout);
        CHECK (ok, "buses layout with %d channel(s) is accepted", ch);
        proc.setPlayConfigDetails (ch, ch, sr, block);
        proc.prepareToPlay (sr, block);
    }

    // The input is a decaying burst train, so there is something to capture and to play back.
    static float input (long i, double sr)
    {
        const double t = (double) i / sr;
        return (float) (0.4 * std::fabs (std::sin (t * 1.7)) * std::sin (2.0 * kPi * 220.0 * t));
    }

    void run (double seconds, int block = 512, const std::function<void (long)>& before = {}, bool bypassed = false)
    {
        const long total = (long) (seconds * rate);
        juce::AudioBuffer<float> buf (channels, 8192);
        juce::MidiBuffer midi;
        long left = total;
        while (left > 0)
        {
            const int n = (int) std::min<long> (block, left);
            if (before) before (done);
            buf.setSize (channels, n, false, false, true);
            for (int i = 0; i < n; ++i)
            {
                const float x = input (done + i, rate);
                for (int c = 0; c < channels; ++c) buf.setSample (c, i, x);
            }
            if (bypassed) proc.processBlockBypassed (buf, midi);
            else proc.processBlock (buf, midi);
            for (int c = 0; c < channels; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float y = buf.getSample (c, i);
                    if (! std::isfinite (y)) finite = false;
                    peak = std::max (peak, std::fabs (y));
                }
            done += n;
            left -= n;
        }
    }
};

// ------------------------------------------------------------------------------------------------ 1. the list of controls

static juce::String describeControls (CeoAudioProcessor& proc)
{
    juce::String out;
    int index = 0;
    for (auto* p : allParams (proc))
    {
        out << index++ << " | " << p->paramID << " | v" << p->getVersionHint() << " | " << p->getName (64) << " | "
            << juce::String (p->getNormalisableRange().start, 4) << ".." << juce::String (p->getNormalisableRange().end, 4)
            << " | default " << juce::String (p->convertFrom0to1 (p->getDefaultValue()), 4);
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p))
            out << " | " << c->choices.joinIntoString (",");
        else if (dynamic_cast<juce::AudioParameterBool*> (p) != nullptr)
            out << " | switch";
        out << "\n";
    }
    return out;
}

static void testControlList (CeoAudioProcessor& proc, const juce::File& goldenDir, bool writeGolden)
{
    const auto text = describeControls (proc);
    const auto file = goldenDir.getChildFile ("layout-0.13.0.txt");
    if (writeGolden)
    {
        file.replaceWithText (text, false, false, "\n");
        std::printf ("wrote %s\n", file.getFullPathName().toRawUTF8());
        return;
    }
    CHECK (file.existsAsFile(), "the control list file %s exists", file.getFullPathName().toRawUTF8());
    const auto golden = file.loadFileAsString().replace ("\r\n", "\n");
    const bool same = golden == text;
    CHECK (same, "the plugin's list of controls is exactly the one in %s", file.getFileName().toRawUTF8());
    if (! same)
    {
        auto a = juce::StringArray::fromLines (golden), b = juce::StringArray::fromLines (text);
        for (int i = 0; i < std::max (a.size(), b.size()); ++i)
            if (a[i] != b[i])
                std::printf ("  line %d\n    expected: %s\n    found:    %s\n", i + 1, a[i].toRawUTF8(), b[i].toRawUTF8());
    }
    CHECK (allParams (proc).size() == 26, "26 controls (found %d)", (int) allParams (proc).size());
    std::printf ("control list: %d controls, same as the file\n", (int) allParams (proc).size());
}

// ------------------------------------------------------------------------------------------------ 2. saved projects

static void testSavedProjects()
{
    CeoAudioProcessor a;
    int k = 0;
    for (auto* p : allParams (a))
        p->setValueNotifyingHost (std::fmod (0.137f + 0.211f * (float) (++k), 1.0f));
    juce::MemoryBlock block;
    a.getStateInformation (block);
    CHECK (block.getSize() > 50, "a saved project has content (%d bytes)", (int) block.getSize());

    CeoAudioProcessor b;
    b.setStateInformation (block.getData(), (int) block.getSize());
    int different = 0;
    const auto pa = allParams (a), pb = allParams (b);
    for (size_t i = 0; i < pa.size(); ++i)
    {
        // compared as real values (a switch or menu is stored as its whole-number position)
        const float va = pa[i]->convertFrom0to1 (pa[i]->getValue()), vb = pb[i]->convertFrom0to1 (pb[i]->getValue());
        if (std::fabs (va - vb) > 1.0e-4f) { ++different; std::printf ("  %s: saved %.4f, loaded %.4f\n", pa[i]->paramID.toRawUTF8(), va, vb); }
    }
    CHECK (different == 0, "a saved project comes back with every control as saved (%d differ)", different);

    juce::MemoryBlock again;
    b.getStateInformation (again);
    CHECK (again.getSize() == block.getSize(), "saving the loaded project gives the same size (%d / %d)", (int) again.getSize(), (int) block.getSize());

    // empty and damaged states must not crash
    CeoAudioProcessor c;
    c.setStateInformation (nullptr, 0);
    const char junk[] = "this is not a saved project";
    c.setStateInformation (junk, (int) sizeof (junk));
    CHECK (true, "an empty and a damaged state do not crash");
    std::printf ("saved projects: state comes back exactly\n");
}

// ------------------------------------------------------------------------------------------------ 3. hosting

static void testHosting()
{
    for (double sr : { 44100.0, 48000.0, 96000.0 })
        for (int ch : { 1, 2 })
        {
            Runner r (sr, ch);
            r.run (2.0);
            CHECK (r.finite && r.peak < 8.0f, "%.0f Hz, %d channel(s): output finite and bounded (peak %.2f)", sr, ch, r.peak);
        }

    {
        Runner r (48000.0, 2, 37);                 // an odd block size
        r.run (1.0, 37);
        CHECK (r.finite, "block size 37: output finite");
    }
    {
        Runner r (48000.0);
        r.run (0.5);
        r.run (0.5, 512, {}, true);                // bypassed
        r.run (0.5);
        CHECK (r.finite, "bypass on and off: output finite");
        r.proc.prepareToPlay (44100.0, 256);       // prepared again at another rate
        r.run (0.5, 256);
        CHECK (r.finite, "prepared again at another sample rate: output finite");
    }
    {
        // Capture, Strike, Erase and Undo used while sound plays; every control moved by hand.
        Runner r (48000.0);
        r.run (0.1);                               // (a switch that is on at the very first block is ignored by design)
        setReal (param (r.proc, CeoParams::capture), 1.0f);
        r.run (3.0);
        CHECK (r.proc.getEngine().isRecording(), "Capture on: the plugin is recording");
        setReal (param (r.proc, CeoParams::capture), 0.0f);
        r.run (0.2);
        CHECK (r.proc.getEngine().layerState (0) == ceo::Engine::LayerFilled, "Capture then off: layer alpha is filled (state %d)", (int) r.proc.getEngine().layerState (0));
        for (int round = 0; round < 6; ++round)
        {
            r.run (0.4, 512, [&] (long) {});
            for (const char* id : { CeoParams::strike, CeoParams::erase, CeoParams::undo })
            {
                auto* p = param (r.proc, id);
                setReal (p, realValue (p) > 0.5f ? 0.0f : 1.0f);
                r.run (0.2);
            }
        }
        for (int k = 0; k < 8; ++k)
        {
            int j = 0;
            for (auto* p : allParams (r.proc))
                p->setValueNotifyingHost (std::fmod (0.31f * (float) (++j + 3 * k) + 0.17f * (float) k, 1.0f));
            r.run (0.5);
        }
        CHECK (r.finite && r.peak < 8.0f, "capture, strike, erase, undo and every control moved: output finite and bounded (peak %.2f)", r.peak);
    }
    std::printf ("hosting: mono and stereo, 44.1/48/96 kHz, odd blocks, bypass, prepare again: finite\n");
}

// ------------------------------------------------------------------------------------------------ 4. the panel

static int litPixels (const juce::Image& img, float minBrightness)
{
    int n = 0;
    for (int y = 0; y < img.getHeight(); ++y)
        for (int x = 0; x < img.getWidth(); ++x)
            if (img.getPixelAt (x, y).getBrightness() > minBrightness) ++n;
    return n;
}

static void testPanel()
{
    CeoAudioProcessor proc;
    std::unique_ptr<juce::AudioProcessorEditor> edBase (proc.createEditor());
    auto* ed = dynamic_cast<CeoEditor*> (edBase.get());
    CHECK (ed != nullptr, "the panel opens");
    if (ed == nullptr) return;
    CHECK (ed->getWidth() == CeoPanel::kWidth && ed->getHeight() == CeoPanel::kHeight,
           "the panel opens at %d x %d (found %d x %d)", CeoPanel::kWidth, CeoPanel::kHeight, ed->getWidth(), ed->getHeight());

    // every control of the plugin has a control on the panel, and the panel has none that the plugin does not know
    std::set<juce::String> onPanel (ed->controlledParameterIds().begin(), ed->controlledParameterIds().end());
    int missing = 0, unknown = 0;
    for (auto* p : allParams (proc))
        if (onPanel.count (p->paramID) == 0) { ++missing; std::printf ("  no control on the panel for %s\n", p->paramID.toRawUTF8()); }
    std::set<juce::String> known;
    for (auto* p : allParams (proc)) known.insert (p->paramID);
    for (const auto& id : onPanel)
        if (known.count (id) == 0) { ++unknown; std::printf ("  the panel has a control for unknown id %s\n", id.toRawUTF8()); }
    CHECK (missing == 0, "every one of the 26 controls has a control on the panel (%d missing)", missing);
    CHECK (unknown == 0, "the panel has no control for an unknown id (%d)", unknown);
    CHECK ((int) ed->controlledParameterIds().size() == (int) allParams (proc).size(),
           "the panel lists each control once (%d listed, %d in the plugin)", (int) ed->controlledParameterIds().size(), (int) allParams (proc).size());

    // draws at several sizes, not blank
    for (float s : { 0.6f, 1.0f, 1.8f })
    {
        ed->setSize (juce::roundToInt (CeoPanel::kWidth * s), juce::roundToInt (CeoPanel::kHeight * s));
        const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const int lit = img.isValid() ? litPixels (img, 0.55f) : 0;
        CHECK (img.isValid() && img.getWidth() == ed->getWidth() && lit > (int) (200 * s * s),
               "panel at %.0f%%: draws (%d x %d, %d bright pixels)", s * 100.0f, img.getWidth(), img.getHeight(), lit);
    }
    std::printf ("panel: opens at %d x %d, all 26 controls on it, draws at 60%%, 100%% and 180%%\n", CeoPanel::kWidth, CeoPanel::kHeight);
}


// ------------------------------------------------------------------------------------------------ 5. the title

static void testTitle()
{
    using namespace CeoLayout;
    juce::SharedResourcePointer<CeoArt> art;       // the panel's own fonts, as long as this runs

    const float w = CeoStyle::widthOf ("LEXR", CeoStyle::fontTitle());
    const auto bounds = CeoArt::titlePath().getBounds();
    CHECK (w > 60.0f && w <= titleRight - titleLeft, "title width %.1f fits the title area (%.0f)", w, titleRight - titleLeft);
    CHECK (bounds.getX() >= titleLeft && bounds.getRight() <= titleRight && std::abs (bounds.getCentreX() - titleCentre) < 4.0f,
           "title glyphs run from %.1f to %.1f (area %.0f to %.0f, centre %.1f)", bounds.getX(), bounds.getRight(), titleLeft, titleRight, bounds.getCentreX());
    std::printf ("title \"LEXR\": %.1f of %.0f panel units (glyphs %.1f to %.1f)\n", w, titleRight - titleLeft, bounds.getX(), bounds.getRight());

    for (float s : { 0.6f, 1.0f, 1.8f })
    {
        CeoAudioProcessor proc;
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (juce::roundToInt (CeoPanel::kWidth * s), juce::roundToInt (CeoPanel::kHeight * s));
        const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        // in the drawn pixels: the title's gold stays inside its area, and nothing bright sits in the gaps between the
        // title area and the two ornament lines
        int spill = 0, inside = 0;
        for (int y = (int) (10 * s); y < (int) (40 * s); ++y)
        {
            for (int x = (int) std::ceil (titleLeft * s); x < (int) (titleRight * s); ++x)
                if (img.getPixelAt (x, y).getBrightness() > 0.6f) ++inside;
            for (int x = (int) std::ceil ((ornamentLeftEnd + 1.5f) * s); x < (int) ((titleLeft - 0.5f) * s); ++x)
                if (img.getPixelAt (x, y).getBrightness() > 0.6f) ++spill;
            for (int x = (int) std::ceil ((titleRight + 0.5f) * s); x < (int) ((ornamentRightStart - 1.5f) * s); ++x)
                if (img.getPixelAt (x, y).getBrightness() > 0.6f) ++spill;
        }
        CHECK (inside > (int) (40.0f * s * s) && spill == 0, "size %.0f%%: title drawn inside its area (%d lit pixels inside, %d outside)", s * 100.0f, inside, spill);
    }
}

// ------------------------------------------------------------------------------------------------ 6. text fit

static void collect (juce::Component& c, std::vector<juce::TextButton*>& buttons, std::vector<juce::ComboBox*>& boxes)
{
    if (auto* b = dynamic_cast<juce::TextButton*> (&c)) buttons.push_back (b);
    if (auto* x = dynamic_cast<juce::ComboBox*> (&c)) boxes.push_back (x);
    for (auto* child : c.getChildren())
        collect (*child, buttons, boxes);
}

// The width of a status line as the panel draws it: Greek letters in the Greek font, the rest in the text font.
static float mixedWidth (const juce::String& text, const juce::Font& latin, const juce::Font& greek)
{
    float w = 0.0f;
    juce::String run;
    bool runGreek = false;
    auto flush = [&] { if (run.isNotEmpty()) w += juce::GlyphArrangement::getStringWidth (runGreek ? greek : latin, run); run.clear(); };
    for (auto it = text.getCharPointer(); ! it.isEmpty();)
    {
        const auto c = it.getAndAdvance();
        const bool gk = c >= 0x370 && c <= 0x3ff;
        if (gk != runGreek) { flush(); runGreek = gk; }
        run += juce::String::charToString (c);
    }
    flush();
    return w;
}

static void testTextFit()
{
    using namespace CeoLayout;
    using namespace CeoStyle;
    juce::SharedResourcePointer<CeoArt> art;

    // 1. Knob labels sit inside their section frame (3 units from its edge) and clear of the label next to them.
    {
        const auto& table = knobTable();
        float minEdge = 999.0f, minGap = 999.0f;
        int bad = 0;
        for (size_t i = 0; i < table.size(); ++i)
        {
            const auto& k = table[i];
            const float w = widthOf (k.label, knobLabelFont());
            const float left = (float) k.cx - w * 0.5f, right = (float) k.cx + w * 0.5f;
            const Frame* home = nullptr;
            for (const auto& f : frames) if ((float) k.cx > f.x && (float) k.cx < f.x + f.w) home = &f;
            if (home == nullptr) { ++bad; std::printf ("  %s is in no frame\n", k.label); continue; }
            const float edge = std::min (left - home->x, home->x + home->w - right);
            minEdge = std::min (minEdge, edge);
            if (edge < 3.0f) { ++bad; std::printf ("  %s is %.1f from its frame edge\n", k.label, edge); }
            for (size_t j = i + 1; j < table.size(); ++j)
                if (table[j].row == k.row)
                {
                    const float w2 = widthOf (table[j].label, knobLabelFont());
                    const float gap = std::abs ((float) (table[j].cx - k.cx)) - (w + w2) * 0.5f;
                    minGap = std::min (minGap, gap);
                    if (gap < 4.0f) { ++bad; std::printf ("  %s and %s are %.1f apart\n", k.label, table[j].label, gap); }
                }
        }
        CHECK (bad == 0, "the 15 knob labels fit their frames and each other (%d problems; least room to a frame edge %.1f, between two labels %.1f)", bad, minEdge, minGap);
        std::printf ("text fit: knob labels: least room to a frame edge %.1f, between labels %.1f units\n", minEdge, minGap);
    }

    // 2. Frame titles fit their frame and stay clear of the knob arcs under them.
    {
        int bad = 0;
        const float arcTop = (float) (rowTop (0) + knobSize / 2) - CeoGeo::knobArc;
        for (const auto& f : frames)
        {
            const float tw = widthOf (f.title, frameTitleFont());
            if (frameTitleInset + tw + 6.0f > f.w - 20.0f) { ++bad; std::printf ("  title %s is too wide for its frame\n", f.title); }
            if (f.y + 4.0f + 1.5f > arcTop - 2.0f)         { ++bad; std::printf ("  title %s touches the knob arcs\n", f.title); }
        }
        CHECK (bad == 0, "the section titles fit their frames and clear the knob arcs (%d problems)", bad);
    }

    // 3. Buttons, drop-down boxes, and the header boxes: read from the real panel.
    {
        CeoAudioProcessor proc;
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        std::vector<juce::TextButton*> buttons;
        std::vector<juce::ComboBox*> boxes;
        collect (*ed, buttons, boxes);
        CHECK (buttons.size() == 9, "the panel has 9 buttons (found %d)", (int) buttons.size());

        int bad = 0;
        float least = 999.0f;
        for (auto* b : buttons)
        {
            const bool lampStyle = b->getClickingTogglesState() && b->getHeight() < 40;
            const auto bt = buttonText (b->getWidth(), b->getHeight(), lampStyle);
            const float w = widthOf (b->getButtonText(), font (bt.size, false, bt.spacing));
            // the text is centred (a lamp button's a little to the right of the lamp); 5 units clear at each end
            const float room = lampStyle ? (float) b->getWidth() - 20.0f - 5.0f - 5.0f : (float) b->getWidth() - 10.0f;
            const float left = (float) b->getWidth() * 0.5f + (lampStyle ? 5.0f : 0.0f) - w * 0.5f;
            least = std::min (least, room - w);
            if (w > room || (lampStyle && left < 20.0f)) { ++bad; std::printf ("  button %s: text %.1f, room %.1f\n", b->getButtonText().toRawUTF8(), w, room); }
        }
        CHECK (bad == 0, "every button's text fits inside the button (%d problems; least spare room %.1f)", bad, least);
        std::printf ("text fit: 9 buttons, least spare room %.1f units\n", least);

        // drop-downs: short lists must show every choice whole; a long list (the 29 scales) may cut a long name with "...",
        // as long as at least 8 letters show
        int dropdowns = 0, cutShort = 0, cutLong = 0, tooShortShown = 0;
        for (auto* box : boxes)
        {
            if (box->getBounds() == juce::Rectangle<int> (sceneSlot.x, sceneSlot.y, sceneSlot.w, sceneSlot.h)) continue;
            if (box->getBounds() == juce::Rectangle<int> (loadWhatSlot.x, loadWhatSlot.y, loadWhatSlot.w, loadWhatSlot.h)) continue;
            ++dropdowns;
            const float room = (float) (box->getWidth() - CeoLookAndFeel::comboTextLeft - CeoLookAndFeel::comboTextRight);
            const bool longList = box->getNumItems() > 6;
            for (int i = 0; i < box->getNumItems(); ++i)
            {
                const auto name = box->getItemText (i);
                if (widthOf (name, comboFont()) <= room) continue;
                if (! longList) { ++cutShort; std::printf ("  drop-down choice \"%s\" is too wide (%.1f of %.1f)\n", name.toRawUTF8(), widthOf (name, comboFont()), room); continue; }
                ++cutLong;
                if (widthOf (name.substring (0, 8) + juce::String::charToString (0x2026), comboFont()) > room) ++tooShortShown;
            }
        }
        CHECK (dropdowns == 4, "the panel has 4 drop-down boxes (found %d)", dropdowns);
        CHECK (cutShort == 0, "every choice of the short drop-downs shows whole (%d too wide)", cutShort);
        CHECK (tooShortShown == 0, "a long scale name that is cut still shows 8 letters (%d show less)", tooShortShown);
        std::printf ("text fit: 4 drop-downs; %d long scale names are cut with \"...\" in the closed box (the open list shows them whole)\n", cutLong);

        // the Scene box and the Load box: every Load choice fits whole
        juce::ComboBox* loadWhat = nullptr;
        for (auto* box : boxes)
            if (box->getBounds() == juce::Rectangle<int> (loadWhatSlot.x, loadWhatSlot.y, loadWhatSlot.w, loadWhatSlot.h)) loadWhat = box;
        CHECK (loadWhat != nullptr, "the Load box is on the panel");
        if (loadWhat != nullptr)
        {
            float widest = 0.0f;
            for (int i = 0; i < 4; ++i)
            {
                proc.setLoadWhat (i);
                juce::MessageManager::getInstance()->runDispatchLoopUntil (120);      // the panel's timer updates the box
                widest = std::max (widest, widthOf (loadWhat->getText(), comboFont()));
            }
            const float room = (float) (loadWhat->getWidth() - CeoLookAndFeel::comboTextLeft - CeoLookAndFeel::comboTextRight);
            CHECK (widest > 40.0f && widest <= room, "every Load choice fits its box (widest %.1f of %.1f)", widest, room);
        }
    }

    // 4. The status lines under the layer frame: the fixed sentences fit the room they are centred in.
    {
        const auto a12 = font (12.5f, false, 0.3f), g14 = fontGreek (14.0f), b11 = font (11.0f, false, 0.3f), g12 = fontGreek (12.0f);
        const juce::String dot = juce::String (juce::CharPointer_UTF8 ("  \xc2\xb7  "));
        const juce::String linesA[] = { layerName (6) + "  Pick a layer " + layerName (0) + " to " + layerName (5) + " to save or load",
                                        layerName (1) + "  Not saved to a file: SAVE WAV to keep it",
                                        layerName (2) + "  empty  -  LOAD WAV to bring a file in",
                                        layerName (3) + "  recording...",
                                        layerName (4) + "  linked to stream_04.wav + 3 more (joined)  (file changed since the project was saved)" };
        const juce::String linesB[] = { "Home: ~/Music/Unofficial Ceo" + dot + "6 layers not saved",
                                        "(if nothing happens, press Play: Logic must run audio)",
                                        "Put the Scene folder back, or point Scene at it",
                                        "Put it back, or point FOLDER... at it" };
        int bad = 0;
        float widest = 0.0f;
        for (const auto& l : linesA) { const float w = mixedWidth (l, a12, g14); widest = std::max (widest, w); if (w > statusW) { ++bad; std::printf ("  status line too wide: %s (%.0f)\n", l.toRawUTF8(), w); } }
        for (const auto& l : linesB) { const float w = mixedWidth (l, b11, g12); widest = std::max (widest, w); if (w > statusW) { ++bad; std::printf ("  status line too wide: %s (%.0f)\n", l.toRawUTF8(), w); } }
        CHECK (bad == 0, "the fixed status sentences fit their room (%d too wide; widest %.0f of %.0f)", bad, widest, statusW);
        std::printf ("text fit: status lines: widest fixed sentence %.0f of %.0f units\n", widest, statusW);
    }

    // 5. In the drawn pixels: no text sits on a section frame's left or right line.
    for (float s : { 1.0f, 1.8f })
    {
        CeoAudioProcessor proc;
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (juce::roundToInt (CeoPanel::kWidth * s), juce::roundToInt (CeoPanel::kHeight * s));
        const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        int onLines = 0;
        for (const auto& f : frames)
            for (int y = (int) ((f.y + 10.0f) * s); y < (int) ((f.y + f.h - 10.0f) * s); ++y)
                for (float edge : { f.x, f.x + f.w })
                    for (int x = (int) std::floor ((edge - 1.5f) * s); x <= (int) std::ceil ((edge + 1.5f) * s); ++x)
                        if (img.getPixelAt (x, y).getBrightness() > 0.8f) ++onLines;
        CHECK (onLines == 0, "size %.0f%%: no text on the frame lines (%d bright pixels on them)", s * 100.0f, onLines);
    }
}

// ------------------------------------------------------------------------------------------------ 7. drawing cost

// What one 30-a-second update of the live parts costs (the stream display with its sparks, the direction lights and
// the status lines), against drawing the whole panel again from nothing. Software drawing on the check machine, so
// the numbers are an upper bound for a Mac; they are for comparing one build with another. (The 0.13.0 panel, the
// "Sparks" look, measured 1.63 ms and 11.81 ms live, 6.98 ms and 44.08 ms whole, at 100% and 180%, on the same kind of machine.)
static void testDrawingCost()
{
    Runner r (48000.0);
    r.run (0.1);
    setReal (param (r.proc, CeoParams::capture), 1.0f);
    r.run (4.0);
    setReal (param (r.proc, CeoParams::capture), 0.0f);
    setReal (param (r.proc, CeoParams::intensity), 0.9f);
    setReal (param (r.proc, CeoParams::scan), 0.4f);
    setReal (param (r.proc, CeoParams::spray), 0.5f);
    r.run (0.5);

    const double limitLive[2] = { 8.0, 25.0 };      // ms; 30 updates a second leave 33 ms each
    int k = 0;
    for (float s : { 1.0f, 1.8f })
    {
        std::unique_ptr<juce::AudioProcessorEditor> edBase (r.proc.createEditor());
        auto* ed = dynamic_cast<CeoEditor*> (edBase.get());
        if (ed == nullptr) { CHECK (false, "the panel opens"); return; }
        ed->setSize (juce::roundToInt (CeoPanel::kWidth * s), juce::roundToInt (CeoPanel::kHeight * s));
        auto& panel = ed->getPanel();
        juce::Image img (juce::Image::ARGB, ed->getWidth(), ed->getHeight(), true);

        // the places the panel repaints 30 times a second: the display, the direction lights, the status lines
        juce::RectangleList<int> live;
        live.add (juce::Rectangle<int> (CeoLayout::displaySlot.x, CeoLayout::displaySlot.y, CeoLayout::displaySlot.w, CeoLayout::displaySlot.h));
        live.add (juce::Rectangle<int> (574, 250, 80, 20));
        live.add (juce::Rectangle<int> ((int) CeoLayout::statusX, CeoLayout::statusRepaintY, (int) CeoLayout::statusW, CeoLayout::statusRepaintH));
        juce::RectangleList<int> scaled;
        for (const auto& a : live) scaled.add (a.toFloat().transformedBy (juce::AffineTransform::scale (s)).getSmallestIntegerContainer());

        auto paintWith = [&] (const juce::RectangleList<int>* clip)
        {
            juce::Graphics g (img);
            if (clip != nullptr) g.reduceClipRegion (*clip);
            ed->paintEntireComponent (g, true);
        };

        paintWith (nullptr);                                   // first draw: makes every cached picture
        double liveMs = 0.0;
        const int n = 40;
        int mostSparks = 0;
        for (int i = 0; i < n; ++i)
        {
            r.run (0.03);                                      // grains start, as while playing
            panel.getDisplay().tick();                         // the display takes them up
            mostSparks = std::max (mostSparks, panel.getDisplay().liveSparks());
            const auto t0 = std::chrono::steady_clock::now();
            paintWith (&scaled);
            liveMs += std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
        }
        liveMs /= n;

        // nothing changes: the ribbon picture is not made again
        const int before = panel.getDisplay().ribbonRenders();
        for (int i = 0; i < 20; ++i) paintWith (&scaled);
        const int again = panel.getDisplay().ribbonRenders() - before;

        double whole = 0.0;
        for (int i = 0; i < 8; ++i)
        {
            panel.forgetGround();
            const auto t0 = std::chrono::steady_clock::now();
            paintWith (nullptr);
            whole += std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
        }
        whole /= 8;

        std::printf ("drawing at %.0f%%: live update %.2f ms (up to %d sparks alive), whole panel from nothing %.2f ms\n",
                     s * 100.0f, liveMs, mostSparks, whole);
        CHECK (liveMs < limitLive[k], "size %.0f%%: the live update takes %.2f ms (limit %.0f ms; 30 updates a second)", s * 100.0f, liveMs, limitLive[k]);
        CHECK (liveMs < 0.6 * whole, "size %.0f%%: the live update (%.2f ms) is much lighter than drawing the whole panel (%.2f ms)", s * 100.0f, liveMs, whole);
        CHECK (mostSparks > 5 && mostSparks <= StreamDisplay::kMaxSparks, "size %.0f%%: sparks were alive while timing (%d, never more than %d)", s * 100.0f, mostSparks, StreamDisplay::kMaxSparks);
        CHECK (again == 0, "size %.0f%%: the ribbon picture is not made again while nothing changes (%d times)", s * 100.0f, again);
        ++k;
    }
}

// ------------------------------------------------------------------------------------------------ pictures of the panel

static void shoot (CeoAudioProcessor& proc, const juce::File& dir, const char* name, float scale)
{
    std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
    editor->setSize (juce::roundToInt (CeoPanel::kWidth * scale), juce::roundToInt (CeoPanel::kHeight * scale));
    // let the panel's own 30-times-a-second timer run for a moment, so the stream display and the status lines are up to date
    juce::MessageManager::getInstance()->runDispatchLoopUntil (400);
    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
    juce::PNGImageFormat png;
    juce::FileOutputStream out (dir.getChildFile (name));
    out.setPosition (0);
    out.truncate();
    png.writeImageToStream (image, out);
}

static void writeSnapshots (const juce::File& dir)
{
    dir.createDirectory();
    {
        Runner r (48000.0);
        shoot (r.proc, dir, "panel-first-load-100.png", 1.0f);
    }
    {
        // sound recorded into layer alpha, then another layer chosen, a few knobs moved, Follow and Onset on, menus changed
        Runner r (48000.0);
        r.run (0.1);
        setReal (param (r.proc, CeoParams::capture), 1.0f);
        r.run (4.0);
        setReal (param (r.proc, CeoParams::capture), 0.0f);
        setReal (param (r.proc, CeoParams::intensity), 0.8f);
        setReal (param (r.proc, CeoParams::scan), 0.35f);
        setReal (param (r.proc, CeoParams::spray), 0.25f);
        setReal (param (r.proc, CeoParams::pitch), 0.7f);
        setReal (param (r.proc, CeoParams::follow), 1.0f);
        setReal (param (r.proc, CeoParams::modTarget), 2.0f);
        setReal (param (r.proc, CeoParams::pitchSnap), 1.0f);
        setReal (param (r.proc, CeoParams::pitchScale), 3.0f);
        r.run (3.0);
        shoot (r.proc, dir, "panel-playing-100.png", 1.0f);
        setReal (param (r.proc, CeoParams::layer), 6.0f);        // Omega
        shoot (r.proc, dir, "panel-omega-60.png", 0.6f);
        setReal (param (r.proc, CeoParams::layer), 2.0f);
        shoot (r.proc, dir, "panel-gamma-180.png", 1.8f);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;

    bool writeGolden = false;
    juce::File goldenDir (CEO_GOLDEN_DIR);
    for (int i = 1; i < argc; ++i)
    {
        if (juce::String (argv[i]) == "--write-golden") writeGolden = true;
        if (juce::String (argv[i]) == "--snapshot" && i + 1 < argc) { writeSnapshots (juce::File (argv[i + 1])); return 0; }
    }

    {
        CeoAudioProcessor proc;
        testControlList (proc, goldenDir, writeGolden);
    }
    if (writeGolden) return 0;

    testSavedProjects();
    testHosting();
    testPanel();
    testTitle();
    testTextFit();
    testDrawingCost();

    std::printf ("plugin checks: %d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
