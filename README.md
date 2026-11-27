# Lexr (formerly Ceo)

An original AU / VST3 granular effect for Logic Pro, inspired by the feel of a granular
Eurorack module. All DSP is our own code; it is not a port or copy of anything.

Status: **0.14.0: restyled and renamed Lexr (tested on an Intel Mac with Logic).** The panel now has the gold "sections"
look: three gold frames (RECORD & OUTPUT, LAYER, GRAINS), the LEXR title between two ornament lines, cream-capped knobs with
a gold range arc, blue lit buttons and a blue scan needle. The layer colours stay as the functional colour. Fonts: Space
Grotesk, Marcellus and Didact Gothic (for the Greek letters), all under the SIL Open Font License. Only the plugin name and
panel title changed to Lexr: the plugin and manufacturer codes (`Ceo1` / `Pdot`), the 26 controls and the
`~/Music/Unofficial Ceo` folder are exactly as before, so old Logic projects load Lexr in place of Ceo.
`CeoCheck` (a host-less check run by the build) now also checks that the title fits, that every text fits its box, and
that drawing stays cheap. See `CHANGELOG.md` for the history.

Version 0.12.0 (milestone 12, waiting for a test in Logic): **joining short files**, **Onset capture from presets**.

- The **Load** menu has a new tick line, *Join short files into one layer* (off by default; remembered per computer).
  With it on, several files whose names start with the same digit 1 to 6 are laid one after another into that layer, in
  alphabetical order, with a 0.25 s gap, like an Arbhar library slot: files are added until the total is more than 10 s
  (the file that crosses 10 s is still included, the gap counts, later files are not even read) and anything past 13 s is
  cut. A few thousandths of a second of fade sit on each join. Mono and stereo files can be mixed (mono goes on both
  sides) and other sample rates are converted. With it off, only the first file of each layer loads, as before, and the
  report says how many more were not loaded. Folders without digits in the file names are not joined.
- A joined layer is linked to all its files: the project stores them (and the gap) so the layer comes back when the
  project reopens; moved or renamed files are found by size and fingerprint, a missing file shows "Missing: name" and the
  layer stays empty, a changed file is flagged. The status line shows "linked to name + N more (joined)". The load
  report lists the files joined, those not used, and the seconds.
- Presets from the Arbhar (OnsetMode alpha or beta) no longer switch Onset capture on: it records over the selected layer
  whenever sound arrives, which would overwrite the layers just loaded. OnsetMode 0 still switches it off. The report
  explains it. Ceo's own `Ceo scene.txt` still brings Onset capture back as it was saved.
- Mod target Pan is unchanged (decided with Bryn). No new parameters; all 26 ids unchanged; the audio engine is unchanged.

Version 0.11.0 (milestone 11, tested in Logic): **Scenes**. A Scene is a folder of up to six WAV files (one per
layer, α to ζ) plus a settings file, like the Arbhar's scene folders.

- Two boxes in the top corners. **Scene** (left): the Scenes in your Scenes folder, *Browse for a Scene folder...*,
  *Save Scene...*, *Scenes folder...* and *What the last load set and ignored...*. **Load** (right): *As the file says*,
  *Layers only*, *Scene (layers + settings)* or *Settings only*. Both are remembered per computer.
- Layer order: if any file name starts with a digit 1 to 6, that digit picks the layer; otherwise the first six audio files
  in alphabetical order go to α to ζ (as the Arbhar does). Hidden files and `_was_` files are skipped. A layer with no file
  in the Scene keeps what it had. All files are checked first: if one cannot be read, nothing is loaded.
- A real Arbhar scene folder loads (for example `4_4_scene`: six 13 s, 48 kHz, 24-bit stereo files and `MidSide.txt`).
  The `#ARB` file is read tolerantly (only `PARAMETER:` and `PRESET_NAME:` lines count; the damaged comment blocks in the
  real files do not matter). *As the file says* follows its Load Configuration (0 nothing, 1 settings only, 2 layers only,
  3 both); the Load box overrides it. Taken from a preset: InputMode, ModCV (Panning, Hold, Reverb, Delay), FollowMode,
  OnsetMode (0 switches Onset capture off; alpha/beta leave it alone since 0.12.0) and the QuantiseTable (nearest Pitch Scale, named in the report). Everything
  else is listed as ignored.
- *Save Scene...* writes `1_alpha.wav` to `6_zeta.wav` (only layers that hold audio, 16-bit) and `Ceo scene.txt`.
  Nothing is deleted: files already in the folder are renamed to `_was_<date>_<name>`, after all the audio has been
  collected and the new files written under temporary names. Arbhar's own `.txt` file is left alone.
- A Logic project stores a link to the Scene folder (relative to the Scenes folder when inside it) next to the per-layer
  links. The panel shows "(changed)" in amber when a layer is no longer the Scene's file, "(missing)" in red when the
  folder is gone. Opening a project does not re-apply the Scene's settings.
- If a Scene would replace layers that are not saved to a file, a question is asked first.
- No new parameters; all 26 ids unchanged; the audio engine is unchanged.

Version 0.10.0 (milestone 10, waiting for a test in Logic): **SAVE WAV, LOAD WAV and FOLDER...** for the six layers
(α to ζ), under Capture and Strike, with two status lines.

- SAVE WAV writes the selected layer (whole 13 s, 16-bit, mono layer = mono file, stereo layer = stereo file) and links
  the layer to the file. LOAD WAV loads a WAV of any sample rate (converted to the project's rate), mono or stereo,
  cut to 13 s, replacing the layer without asking (Undo does not bring back what a load replaced).
- A Logic project stores only the links: path (relative to the home folder when inside it), size and a fingerprint.
  A moved or renamed file is found again by size and fingerprint (searching the home folder); a file that is gone shows
  red "Missing" and the link is kept; a file changed since is loaded and flagged. Layers never saved do not come back.
- FOLDER... sets the home folder (default `~/Music/Unofficial Ceo`, remembered per computer, not per project).
- Recording over a linked layer, Erase and Undo drop the link. A sample-rate change reloads linked layers from their
  files at the new rate; unsaved layers are lost then.
- Omega selected, a recording running, or a save/load in progress: SAVE WAV and LOAD WAV are greyed.
- The audio thread never touches a file: it only copies memory between ready-made buffers; files are read and written
  on the main thread (a save/load finishes once Logic is processing audio).
- No new parameters; all 26 ids unchanged; projects from earlier builds open as before.

Version 0.9.1: the Input mode menu (under Sense) now starts on **Stereo** for a new plugin. Projects saved earlier keep the
mode they were saved with. On a mono track the plugin still behaves as Mono. Onset capture works in Mono mode only.

Milestone 8 (tested): **Pitch Snap** and **Pitch Scale**.

- **Pitch Snap** (menu under **Pitch**: Off / Steps / Semitones). Steps makes the knob land on octaves and fifths:
  the list is 0, 7, 12, 19, 24, 31, 36, 43, 48 semitones up and down, but this knob only travels +-24, so only
  0, 7, 12, 19 and 24 can be reached (nine resting places: -24 -19 -12 -7 0 +7 +12 +19 +24). Semitones lands on whole
  semitones. While you drag the knob, its value bubble shows the note that really plays (a whole number such as
  -12 or +7; with Snap Off, the smooth value to two decimals). The knob's pointer itself still moves smoothly.
  Wavetable mode follows Pitch Snap too.
- **Pitch Scale** (menu under **Pitch deviation**: Off + 28 scales, the same list as the other particledots
  plugins). With a scale on, the random jumps of Pitch deviation land only on notes of the scale, built on the
  Pitch knob's note (after Pitch Snap); there is no Key menu. Both sides of the knob then give whole-note jumps,
  1 to 12 semitones either way (just off centre only +-1, at the ends +-12), each note of the scale inside that
  reach equally likely, the Pitch knob's own note included.
- Both are **off by default**. With both Off the sound is exactly what it was before (checked sample by sample).
- Two new parameters, `pitchSnap` and `pitchScale`, added after the existing 24 (version 2, so the existing ones keep
  their places in the AU parameter list); every existing id is unchanged, and projects saved with earlier builds
  load with both menus Off.

Earlier milestones: the styled panel (milestones 6 and 7: squarer layout, round layer dial, stream display, Capture
switching itself off when the layer is full), six layers α to ζ (10 s plus a 3 s tail each) and Ω; Capture, Dub,
Erase, Undo, Strike, Pitch deviation, Follow mode, Onset capture with Hold and Sense, Mono/Stereo input, the Mod
section (Pan, Hold, Reverb, Delay) and Wavetable mode.
Not yet working: the Reaper VST3 test (milestone 13, optional).

## Folders

| Folder | What it is |
|---|---|
| `engine/` | The audio engine. Plain C++, no plugin code. This is the part reused for later plugins. |
| `plugin/` | The plugin wrapper: what Logic sees, the list of controls, and the styled panel (`PluginEditor`, `CeoControls`, `CeoLookAndFeel`, `StreamDisplay`). |
| `.github/workflows/` | The automatic build. |

The wrapper hands the engine the control values and the audio; the engine hands audio back.
Nothing in `engine/` knows about sliders or Logic.

## Getting the plugin

1. Open the **Actions** tab of this repo and click the latest **Build Lexr** run.
2. At the bottom, under **Artifacts**, download **Lexr-macOS** and unzip it (twice: the download is a zip containing `Lexr-macOS.zip`). The same zip is also attached to a private draft release of the repo.
3. **If you have the old Ceo installed, delete `Ceo.component` (and `Ceo.vst3`) first** from the Components / VST3 folders in `/Library/Audio/Plug-Ins` and `~/Library/Audio/Plug-Ins` (the installer only replaces a copy with the same file name, and Lexr uses the same codes as Ceo).
4. Inside the `Lexr-macOS` folder are `Lexr.component`, `Lexr.vst3`, `INSTALL.txt`, `auval.log` and
   `Install-Unofficial-Plugin.command`.
5. In Terminal, once, clear the download block: `xattr -dr com.apple.quarantine ~/Downloads/Lexr-macOS/*`
   (adjust the path if you unzipped elsewhere).
6. **Easy install (Logic, Audio Unit):** double-click `Install-Unofficial-Plugin.command`. It asks for your Mac
   password once, installs the AU for all users and restarts the AU registrar.
   Or by hand: copy `Lexr.component` to `~/Library/Audio/Plug-Ins/Components/` and `Lexr.vst3` to `~/Library/Audio/Plug-Ins/VST3/`.
7. Restart Logic. If it was already scanned, Logic Pro > Settings > Plug-In Manager > Reset & Rescan Selection.

The plugin appears under **Audio Units > particledots > Lexr**.

`tools/install/Install-Unofficial-Plugin.command` is the same generic installer used in the other plugins.
Do not edit it here; it finds any `.component` next to it, so it needs no changes.

## Notes

- Built as a universal binary (Apple Silicon and Intel), macOS 11 or newer.
- Signed ad-hoc only (no Apple Developer account), hence the quarantine step above.
- The folder, class and code names inside the project still say "Ceo" (the project's working name); only what you see in
  Logic and on the panel says Lexr.
