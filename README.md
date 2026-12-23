# LIBELLA 1.0

**Polifoni sintisajzer by fiftyONE³**, po uzoru na klasični 5-glasni analogni polisint iz 1978.
Formati: **AU** i **VST3** (macOS, Apple Silicon i Intel), **VST3** (Windows), **VST3 + LV2** (Linux) i **standalone** aplikacija na sva tri sistema.

![SYNTH strana](docs/gui-synth.png)

---

## Sadržaj
1. [Instalacija](#instalacija)
2. [Zvuk i kontrole](#zvuk-i-kontrole)
3. [Master efekti](#master-efekti-strana-effects)
4. [Setup: štimovanje, MIDI, korisnički preseti](#setup-strana-setup)
5. [Preseti](#preseti-123)
6. [Build iz koda](#build-iz-koda)
7. [Struktura projekta i testovi](#struktura-projekta-i-testovi)

---

## Instalacija

Instaleri nastaju automatski na GitHubu (**Actions → Build & package → Artifacts**), a pri izdavanju verzije
(tag `v1.0.0`) i u **Releases**.

| Sistem | Fajl | Instalira |
|---|---|---|
| macOS 11+ (M1–M4, Intel) | `Libella-1.0.0-macOS-arm64.pkg` / `-universal.pkg` | AU → `/Library/Audio/Plug-Ins/Components`, VST3 → `/Library/Audio/Plug-Ins/VST3`, app → `/Applications` |
| Windows 10/11 x64 | `Libella-1.0.0-Windows-x64-Setup.exe` | VST3 → `C:\Program Files\Common Files\VST3`, standalone + Start meni |
| Linux x86_64 | `libella_1.0.0_amd64.deb` ili `Libella-1.0.0-Linux-x86_64.tar.gz` | VST3, LV2, standalone (`.tar.gz`: `./install.sh`, bez root-a) |

**Nepotpisani instaleri:** dok se ne doda Apple Developer ID, macOS pri prvom otvaranju pita za dozvolu
(desni klik → *Open*, ili *System Settings → Privacy & Security → Open Anyway*). Windows može prikazati
SmartScreen (*More info → Run anyway*). Potpisivanje: vidi `packaging/macos/build_pkg.sh` (GitHub secrets).

---

## Zvuk i kontrole

Strana **SYNTH**, raspored kao na originalu, plus LIBELLA sekcije (teal naslovi).

| Sekcija | Šta radi |
|---|---|
| **Poly-Mod** | izvori: filter envelope i OSC B (audio-rate) → Freq A, PW A, Filter |
| **LFO** | saw / triangle / square (miješaju se), 0,04–50 Hz |
| **Wheel-Mod** | LFO ↔ pink noise → Freq A/B, PW A/B, Filter; INITIAL = količina bez točkića |
| **Oscillator A** | saw + pulse, PW 1–99 %, hard SYNC na OSC B, ±24 polutona (4 oktave kao original) |
| **Oscillator B** | saw + triangle + pulse, FINE (0–1 poluton), LO FREQ (0,4–30 Hz, kao LFO), KBD on/off |
| **Mixer** | OSC A, OSC B, white noise |
| **Filter** | 24 dB/okt, samooscilacija od ~7, keyboard tracking; model Rev3 (CEM3320) ili Rev1/2 (SSM2040) |
| **Envelope** | 2 × ADSR, 1 ms – 30 s, analogne krive, bez klikova pri promjeni glasa |
| **Amplifier** | ADSR + RELEASE prekidač (kao original) |
| **Voice** | GLIDE, UNISON (lowest-note), DETUNE, VOICES (1–16, original 5), **DOUBLE** (svaka nota lijevo + desno), SPREAD |
| **Character** | **DRIVE** (prljavština raste sa jačinom udarca), **LO-FI** (traka: visina pliva, visoki se omekšaju), **BELL** (nagovještaj zvona), **VINTAGE** (analogni drift), REV 1/2 filter |
| **Master** | velocity → amp / filter, pitch bend opseg, tune, volume |

Kvalitet: 2 × oversampling, anti-aliased oscilatori i sync, **bez latencije**. MIDI je sample-accurate
(note, mod wheel, sustain pedal, pitch bend).

**Prečice:** dupli klik na knob vraća podrazumijevanu vrijednost · desni klik na bilo koju kontrolu = **MIDI Learn** ·
SIZE gore desno: 50 / 75 / 100 / 125 / 150 %.

---

## Master efekti (strana EFFECTS)

![EFFECTS strana](docs/gui-fx.png)

Lanac: **Saturation → Tape Echo → Digital Delay → Vintage Verb → Dirty Verb → Shimmer**. Svaki ima ON i MIX.

| Efekat | Šta radi |
|---|---|
| **Saturation** | Tape / Tube / Distortion, 2 × oversampling, automatska kompenzacija glasnoće |
| **Tape Echo** | 3 glave (7 kombinacija), svako ponavljanje tamnije, wow & flutter, AGE (hiss), chorus; feedback > ~8 samooscilira |
| **Digital Delay** | stereo / ping-pong, modulacija, filteri i difuzija u petlji, COLOR: čist digital → topli BBD |
| **Vintage Verb** | Room / Chamber / Plate / Hall / Concert Hall / Ambience × 1970s / 1980s / Now, sve kontrole (predelay, decay, size, attack, diffusion, modulacija, cut, bass mult/xover, damping) |
| **Dirty Verb** | Dirty Ambient Hall i Distorted Vibroverb (drive, warp, width) |
| **Shimmer** | pitch shift u petlji (+12, +7, +19, +24, −12, +5), decay do 60 s |

**Tempo sync:** sa uključenim SYNC, TIME / PREDELAY / DELAY bira notnu vrijednost (1/64 … 1/1, triole, tačkaste).
Tempo dolazi iz DAW-a; standalone iz dolaznog MIDI clocka ili TEMPO knoba (strana SETUP).

---

## Setup (strana SETUP)

![SETUP strana](docs/gui-setup.png)

| Sekcija | Šta radi |
|---|---|
| **Scale mode** | kao na originalu: preštimavanje 12 nota. TUNING: Equal / Just / Pythagorean / Werckmeister III / Meantone 1/4 / Custom, ROOT (C…B), 12 knobova u centima za Custom. Štimuje i note koje već sviraju |
| **MIDI** | THRU (dolazni MIDI na izlaz), **CLOCK OUT** (šalje MIDI clock 24 ppq: u DAW-u prati transport sa Start/Stop, standalone po TEMPO knobu), TEMPO (40–240 BPM), PEDAL (Sustain ili Release kao original) |
| **User presets** | **SAVE** (gore u traci ili ovdje) snima trenutni zvuk (synth + efekti). Učitavanje: klik na displej → *User presets*. Folder: `Documents/fiftyONE3/Libella/Presets` (`.libella`, XML) |

Setup je **globalan**: promjena preseta ne mijenja štimovanje, MIDI ni pedal.
MIDI Learn mapiranja, veličina prozora i otvorena strana čuvaju se u projektu.

---

## Preseti (123)

Klik na displej otvara meni po grupama, ◀ ▶ lista redom.

| Grupa | Šta je |
|---|---|
| **Libella**, **Libella Light** | Libella: tamna, zasićena akordska boja (inspiracija: uvod *Everything in Its Right Place*), Rhodes dinamika, tape echo + tamni hall. Light: svjetlija, sa kratkim room-om |
| **F1 1-1 … 5-8** (40) | originalni fabrički programi File 1, **prepisani sa crteža panela iz manuala** (svaki knob izmjeren sa skena, visine oscilatora iz teksta) |
| **F2 / F3** (80) | manual daje samo imena, bez postavki: ovo su **LIBELLA interpretacije** po imenu |
| **Init** | osnovni zvuk |
| **User presets** | tvoji snimljeni zvukovi |

---

## Build iz koda

Jedna komanda po sistemu (pravi i instaler u `build/installer/`):

| Sistem | Potrebno | Komanda |
|---|---|---|
| macOS | Xcode (App Store) + CMake (`brew install cmake`) | `./scripts/build-macos.sh` (M čip) ili `./scripts/build-macos.sh universal` |
| Windows | Visual Studio 2022 (C++), CMake, Inno Setup 6 | `powershell -ExecutionPolicy Bypass -File scripts\build-windows.ps1` |
| Linux (Debian/Ubuntu) | instalira zavisnosti sama (apt) | `./scripts/build-linux.sh` |

JUCE (8.0.14) se preuzima automatski; lokalna kopija: `-DJUCE_DIR=/putanja/do/JUCE`.

### GitHub Actions (`.github/workflows/build.yml`)
- **push na `main`**: Windows + Linux build, testovi, instaleri
- **ručno** (Actions → *Build & package* → *Run workflow*) ili **tag `v*`**: i macOS (Apple Silicon + universal)
- **tag `v*`** (npr. `git tag v1.0.0 && git push --tags`): automatski **Release** sa svim instalerima
- `[skip ci]` u poruci commita: push bez builda

---

## Struktura projekta i testovi

```
Source/dsp/Params.h          svi parametri (jedan izvor istine: engine, plugin, preseti, GUI)
Source/dsp/SynthEngine.*     glasovi, modulacije, dodjela glasova, unison, double, scale mode
Source/dsp/Oscillator.h      PolyBLEP oscilator sa hard sync-om
Source/dsp/LadderFilter.h    Rev3 / Rev1-2 filter
Source/dsp/Envelope.h        analogni ADSR
Source/dsp/Decimator.h       2x → 1x eliptični IIR (bez latencije)
Source/dsp/MidiClock.h       MIDI clock izlaz (host grid / free running)
Source/dsp/Presets.h         fabrički preseti (generiše tools/gen_presets.py)
Source/dsp/fx/               saturacija, tape echo, digital delay, FDN reverb jezgro, 3 reverba
Source/PluginProcessor.*     JUCE plugin: MIDI, clock, tempo, MIDI learn, korisnički preseti, stanje
Source/PluginEditor.*        panel (3 strane)
Source/gui/                  raspored panela (PanelLayout.h) + look & feel
assets/                      fiftyONE³ logo
packaging/                   macOS .pkg, Windows Inno Setup, Linux .deb / .tar.gz
scripts/                     build jednom komandom
tools/                       generator preseta, GUI preview (tools/render_gui_preview.py)
tests/                       DSP testovi (bez JUCE-a)
```

Testovi (`ctest --test-dir build -C Release`), rade bez JUCE-a (`-DLIBELLA_BUILD_PLUGIN=OFF`):

| Test | Provjerava |
|---|---|
| `render` | demo renderi, nivoi, NaN, CPU |
| `presets_test` | svih 123 preseta: zvuk, bez klipovanja i NaN |
| `fx_test` | RT60 reverba, stabilnost svih efekata na ekstremnim postavkama, tačnost tempo synca |
| `setup_test` | scale mode (mjereno na zvuku, unutar 1 centa), MIDI clock tajming (24 ppq, ±1 sample) |

Verzije: vidi [CHANGELOG.md](CHANGELOG.md).
