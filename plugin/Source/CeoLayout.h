// Where things are on the Lexr panel (all in the fixed 784 x 672 space). The panel, the fixed artwork and CeoCheck
// all read the same numbers from here, so the check measures what is really drawn.

#pragma once

#include "Parameters.h"

#include <array>

namespace CeoLayout
{
    constexpr int panelW = 784, panelH = 672;

    // Knobs: two columns left, two right, rows 116 apart from y 52; a knob is 60 high, its label sits 75 below the row top.
    constexpr int rowStart = 52, rowPitch = 116, knobSize = 60, labelDrop = 75, extraDrop = 82;
    constexpr int leftCol0 = 70, leftCol1 = 170, rightCol0 = panelW - 170, rightCol1 = panelW - 70, leftMiddle = 120;
    constexpr int rowTop (int row) { return rowStart + rowPitch * row; }

    struct KnobSpec { const char* id; const char* label; int cx; int row; };
    inline const std::array<KnobSpec, 15>& knobTable()
    {
        using namespace CeoParams;
        static const std::array<KnobSpec, 15> t = { {
            { inputLevel,     "INPUT LEVEL",     leftCol0,     0 },
            { sense,          "SENSE",           leftCol1,     0 },
            { hold,           "HOLD",            leftCol0,     1 },
            { dub,            "DUB",             leftCol1,     1 },
            { modAmount,      "MOD AMOUNT",      leftCol0,     2 },
            { dryWet,         "DRY/WET",         leftCol1,     2 },
            { outputLevel,    "OUTPUT LEVEL",    leftMiddle,   3 },
            { intensity,      "INTENSITY",       rightCol0,    0 },
            { grainWindow,    "GRAIN WINDOW",    rightCol1,    0 },
            { grainDirection, "GRAIN DIRECTION", rightCol0,    1 },
            { length,         "LENGTH",          rightCol1,    1 },
            { scan,           "SCAN",            rightCol0,    2 },
            { spray,          "SPRAY",           rightCol1,    2 },
            { pitch,          "PITCH",           rightCol0,    3 },
            { pitchDeviation, "PITCH DEVIATION", rightCol1,    3 },
        } };
        return t;
    }

    // The three sections (gold hairline frames, the title set into the top line).
    struct Frame { float x, y, w, h; const char* title; };
    constexpr std::array<Frame, 3> frames = { {
        { 14.5f,  44.5f, 212.0f, 442.0f, "RECORD & OUTPUT" },
        { 238.5f, 44.5f, 307.0f, 442.0f, "LAYER" },
        { 557.5f, 44.5f, 212.0f, 468.0f, "GRAINS" },
    } };
    constexpr float frameTitleInset = 18.0f;         // the title starts this far in from the frame's left edge

    // The title "LEXR" is centred at x = 392 and must stay between titleLeft and titleRight at every window size
    // (inside the two gold ornament lines; checked by CeoCheck, also in the drawn pixels).
    constexpr float titleCentre = 392.0f, titleLeft = 322.0f, titleRight = 462.0f, titleBaseline = 33.0f;
    constexpr float ornamentLeftStart = 272.0f, ornamentLeftEnd = 312.0f, ornamentRightStart = 472.0f, ornamentRightEnd = 512.0f;

    // Buttons and boxes (x, y, w, h)
    struct Box { int x, y, w, h; };
    constexpr Box captureSlot  { 240, 364, 100, 44 }, onsetSlot { 240, 416, 100, 28 };
    constexpr Box strikeSlot   { 444, 364, 100, 44 }, eraseSlot { 444, 416, 48, 28 }, undoSlot { 496, 416, 48, 28 };
    constexpr Box saveSlot     { 249, 452, 90, 26 }, loadSlot { 347, 452, 90, 26 }, folderSlot { 445, 452, 90, 26 };
    constexpr Box sceneSlot   { 20, 11, 226, 26 }, loadWhatSlot { 538, 11, 226, 26 };
    constexpr Box displaySlot  { 106, 520, 572, 138 };
    constexpr int dropdownH = 24;
    constexpr Box followSlot  { rightCol0 - 38, rowTop (2) + extraDrop, 76, dropdownH };
    constexpr Box modTargetSlot { leftCol0 - 46, rowTop (2) + extraDrop, 92, dropdownH };
    constexpr Box inputModeSlot { leftCol1 - 46, rowTop (0) + extraDrop, 92, dropdownH };
    constexpr Box pitchSnapSlot { rightCol0 - 48, rowTop (3) + extraDrop, 90, dropdownH };
    constexpr Box pitchScaleSlot { rightCol1 - 48, rowTop (3) + extraDrop, 96, dropdownH };

    // The two status lines under the layer frame (centred in these areas; text is cut with "..." if it is wider).
    constexpr float statusX = 92.0f, statusW = panelW - 184.0f;
    constexpr float statusAY = 489.0f, statusAH = 16.0f, statusBY = 505.0f, statusBH = 14.0f;
    constexpr int statusRepaintY = 487, statusRepaintH = 34;
}
