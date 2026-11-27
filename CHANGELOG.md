# Changelog

## 0.14.0: Lexr (restyle and rename)
- Panel restyled in the gold "sections" look: three gold frames (RECORD & OUTPUT, LAYER, GRAINS), LEXR title between two
  ornament lines, cream-capped knobs with a gold range arc, blue lit buttons and scan needle. Layer colours kept as the
  functional colour on the dial, ribbon and sparks.
- Fonts changed to Space Grotesk, Marcellus and Didact Gothic (Greek letters); Jost removed.
- Plugin name and panel title renamed **Lexr** (file `Lexr.component` / `Lexr.vst3`). Codes (`Ceo1` / `Pdot`), the 26
  controls and the `~/Music/Unofficial Ceo` folder are unchanged, so old projects load Lexr. Delete the old
  `Ceo.component` before installing.
- Small layout changes: main buttons moved up 8 units, the word "Layer" under the dial removed, status lines moved below
  the LAYER frame, Pitch Snap box 90 wide, Pitch Scale box 96 wide (long scale names cut with "..." when closed).
- `CeoCheck` now checks title fit, text fit and drawing cost (62 checks). Live update 1.33 ms at 100% and 5.61 ms at 180%
  (old look 1.63 and 11.81 ms); whole-panel redraw 2.77 and 17.61 ms (old 6.98 and 44.08 ms), on the build machine.
- Tested by Bryn on an Intel Mac with Logic: install, old project, panel, controls, resize, Scene/Load, home folder: all passed.

## 0.13.x
- CeoCheck added (host-less check of the control list, saved state, hosting and panel, with panel pictures).
- White (cream) Rogan-style knob caps; panel colour darker; title font and Greek letters changed.

## 0.13.0
- "Sparks" panel look: cached art, real-grain sparks, embedded fonts (milestone 13).

## 0.12.0
- Join short files into one layer; presets no longer switch Onset capture on (milestone 12).

## 0.11.0
- Scenes (milestone 11).

## 0.10.0
- SAVE WAV, LOAD WAV and FOLDER... for the six layers (milestone 10).

## 0.9.x
- 0.9.1: Input mode defaults to Stereo for new instances.
- 0.9.0: panel title "Ceo", pluginval step in the build (milestone 9).

## Earlier
- Milestone 8: Pitch Snap (Off / Steps / Semitones) and Pitch Scale (Off + 28 scales).
