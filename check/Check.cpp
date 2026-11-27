// CeoCheck: runs the plugin layer without a host, and draws pictures of the panel.
//
//   1. The list of controls (ids, order, versions, names, ranges, defaults, menu lists) is exactly the one in
//      golden/layout-0.13.0.txt, so saved projects and automation keep working. Anything added later goes at the end.
//   2. Saved projects: the state comes back exactly; an empty or damaged state does not crash.
//   3. Hosting like Logic: mono and stereo, common sample rates, odd block sizes, bypass, preparing again.
//      The output stays finite and bounded, also with Capture, Strike, Erase and Undo used.
//   4. The panel: opens at 784 x 672, every control of the plugin has a control on the panel, it draws at several
//      window sizes (not blank), and the panel's own list of controls matches the plugin's.
//
// The build workflow runs it on every push and fails if any check fails.
// "--snapshot <folder>" writes pictures of the panel. "--write-golden" rewrites the control list file.

#include "PluginEditor.h"
#include "PluginProcessor.h"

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

    std::printf ("plugin checks: %d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
