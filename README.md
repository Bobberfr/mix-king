# Mix King

All-in-one vocal mixing and mastering plugin (VST3 / AU / Standalone). Black UI, red text, giant red crown, and a hover overlay that explains every control. No autotune.

## Build it (GitHub, no install needed)

1. Create a new GitHub repository and upload everything in this folder (keep the `.github` folder).
2. Open the **Actions** tab. The **Build Mix King** workflow runs on every push (or press **Run workflow**).
3. When it finishes, open the run and download the artifact for your system: `MixKing-Windows`, `MixKing-macOS` or `MixKing-Linux`.

First build takes a few minutes because it downloads JUCE.

## Install

- **Windows:** copy `Mix King.vst3` to `C:\Program Files\Common Files\VST3\`
- **macOS:** copy `Mix King.vst3` to `/Library/Audio/Plug-Ins/VST3/` and `Mix King.component` to `/Library/Audio/Plug-Ins/Components/`. Because it is unsigned, run `xattr -cr "/Library/Audio/Plug-Ins/VST3/Mix King.vst3"` (same for the .component) if your DAW refuses to load it.
- **Linux:** copy `Mix King.vst3` to `~/.vst3/`

Rescan plugins in your DAW. The Standalone app runs on its own too.

## Signal chain

Input > Low Cut > Low-Mid > Compressor > De-Esser > Tone EQ (Bass / Presence / Treble / Air) > Distort > Crush (bit depth + sample rate) > Delay > Reverb > Width > Dry/Wet > Output > Ceiling limiter

## Controls (35)

| Panel | Controls |
|---|---|
| Master | Input, Dry/Wet, Width, Ceiling, Output |
| Clean-Up | Low Cut, Low-Mid, De-Ess Hz, De-Ess |
| Compressor | Threshold, Ratio, Attack, Release, Makeup, Comp Mix (parallel) |
| Tone EQ | Bass, Presence, Treble, Air |
| Distort | Drive, Tone, Dist Mix |
| Crush | Bit Depth, Sample Rate, Crush Mix |
| Delay | Time, Feedback, Tone, Spread, Mix |
| Reverb | Pre-Delay, Size, Damping, Width, Mix |

Hover over any knob for an explanation. Double-click a knob to reset it. The **Vocal Presets** menu loads starting points (Pop, Rap, Rock, Ballad, Lo-Fi, Telephone).

## Quick start for a pro vocal sound

1. Set **Input** so your loudest peaks hit about -10 dB.
2. **Low Cut** 80-100 Hz, **Low-Mid** -2 to -3 dB.
3. **Compressor:** Threshold until the GR meter shows 3-6 dB, Ratio 3-4, Attack 10 ms, Release 100 ms, add Makeup.
4. **De-Ess** 30-50%.
5. **Presence** +2, **Air** +3.
6. A touch of **Drive** (5-10%), **Delay Mix** ~8%, **Rev Mix** ~12%.
7. Leave **Ceiling** at -1 dB.

## Notes

- Built with JUCE 8 (fetched automatically by CMake). JUCE is GPL/commercial licensed: fine for personal use, check its license before selling the plugin.
- At very high Drive the distortion can alias a little (no oversampling) which suits gritty sounds; keep Drive moderate for clean polish.
- Reverb is a Freeverb-style algorithm; Pre-Delay, Damping and the built-in low cut keep it vocal-friendly.
