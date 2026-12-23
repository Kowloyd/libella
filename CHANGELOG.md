# Changelog

## 1.0.0
- **User presets:** SAVE button, presets saved as `.libella` files in `Documents/fiftyONE3/Libella/Presets`,
  "User presets" menu, "Open preset folder"
- **MIDI clock out** (24 ppq): follows the DAW transport with Start / Continue / Stop, free running in standalone
- **MIDI thru** switch; incoming clock is replaced when CLOCK OUT is on
- **Scale mode** (as on the original): Equal / Just / Pythagorean / Werckmeister III / Meantone 1/4 / Custom,
  root key, 12 custom note offsets in cents, live retuning of sounding notes
- **Standalone tempo** knob (used when there is no DAW and no incoming MIDI clock)
- **SETUP page** (third tab): scale mode, MIDI, user presets, about; pedal mode moved here
- Setup settings are global: changing a preset no longer resets tuning, MIDI or pedal settings
- Plug-in tail length 30 s (long reverbs and echoes)
- CI: macOS builds only on manual runs and version tags; Windows + Linux on every push
- New test: `setup_test` (tuning measured on rendered audio, MIDI clock timing)

## 0.5.1
- fiftyONE³ logo in the header; macOS installer works with the built-in bash 3.2

## 0.5.0
- Master effects: saturation (tape / tube / distortion), tape echo, digital delay,
  vintage / dirty / shimmer reverbs; tempo sync; MIDI learn; EFFECTS page

## 0.3.0
- 123 factory presets (File 1 transcribed from the original manual, File 2/3 interpretations),
  anthracite GUI, new Libella preset

## 0.2.0
- Libella preset; Double, Drive, Lo-Fi and Bell character controls

## 0.1.0
- Sound engine: oscillators with sync, Rev3 / Rev1-2 filter, envelopes, Poly-Mod, Wheel-Mod,
  voice allocation, unison, glide, MIDI
