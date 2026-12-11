# LIBELLA

Polifoni sintisajzer (VST3 / AU / Standalone) po uzoru na klasični 5-glasni analogni polisint iz 1978.
Ciljna platforma: **macOS na Apple Silicon (M1–M4)**, native arm64.

## Status — korak 1 (zvučno jezgro) ✅

| Dio | Šta radi |
|---|---|
| OSC A | saw + pulse (sabiraju se), PW 1–99 %, hard sync na OSC B, ±24 polutona |
| OSC B | saw + triangle + pulse, Fine (0–1 poluton), LO FREQ (0,4–30 Hz), Keyboard on/off |
| Mixer | OSC A, OSC B, white noise |
| Filter | 24 dB/okt ZDF ladder; model **Rev3 (CEM3320)** ili **Rev1/2 (SSM2040)**; samooscilacija od ~7; keyboard tracking |
| Envelope | 2× ADSR, 1 ms – 30 s, analogne RC krive, retrigger od trenutnog nivoa (bez klikova) |
| Poly-Mod | izvori: filter envelope, OSC B → Freq A, PW A, Filter (audio-rate) |
| Wheel-Mod | LFO (saw/tri/square, 0,04–50 Hz) ↔ pink noise → Freq A/B, PW A/B, Filter |
| Glasovi | 5 (podesivo 1–16), dodjela "earliest-used" kao original; Unison (lowest-note), Glide |
| Proširenja | Velocity → Amp / Filter, Vintage (analogni drift po glasu), Unison Detune, Stereo Spread, Pedal: Sustain ili Release (kao original) |
| Karakter | **Double** (svaka nota = 2 glasa, lijevo/desno, kao dvostruko snimljen part), **Drive** (zaprljanost raste sa jačinom udarca), **Lo-Fi** (traka: visina "pliva", visoki se omekšaju), **Bell** (nagovještaj zvona na jakom udarcu) |
| Kvalitet | 2× oversampling, PolyBLEP sa anti-aliased sync-om (alias ≈ −50 dB na 2,6 kHz), IIR decimacija **bez latencije** |
| MIDI | sample-accurate note/CC1/CC64/pitch bend, MIDI thru na izlaz, MIDI clock → tempo (standalone), DAW tempo (plugin) |

## Preseti (123)

| Grupa | Šta je |
|---|---|
| **Libella**, **Libella Light** | Libella: tamna, zasićena, puno basa i srednjih. Light: prethodna, svjetlija verzija |
| **F1 1-1 … 5-8** (40) | Originalni fabrički programi File 1, **prepisani sa crteža panela iz manuala** (svaki knob izmjeren sa skena, visine oscilatora iz teksta) |
| **F2 / F3** (80) | Manual daje samo imena, bez postavki. Ovo su **LIBELLA interpretacije** po imenu |
| Init | osnovni zvuk |

Generator: `tools/gen_presets.py` → `Source/dsp/Presets.h`. Test svih preseta: `tests/presets_test.cpp`.

## Master efekti (strana EFFECTS)

Lanac: **Saturation → Tape Echo → Digital Delay → Vintage Verb → Dirty Verb → Shimmer**. Svaki ima ON i MIX.
Ništa ne dodaje latenciju.

| Efekat | Šta radi |
|---|---|
| SATURATION | Tape / Tube / Distortion, 2x oversampling, automatska kompenzacija glasnoće |
| TAPE ECHO | 3 glave (1:2:3, 7 kombinacija), saturacija i gubitak visokih u petlji (svako ponavljanje tamnije), wow & flutter, "motor" glide pri promjeni vremena, hiss sa AGE, stereo chorus; FEEDBACK > ~8 samooscilira (ograničeno) |
| DIGITAL DELAY | stereo / ping-pong, modulacija, low/high cut i difuzija u petlji, COLOR: čist digital → topli BBD |
| VINTAGE VERB | Room / Chamber / Plate / Hall / Concert Hall / Ambience × boje 1970s / 1980s / Now; predelay, decay, size, attack, early/late diffusion, mod rate/depth, high/low cut, bass mult + crossover, damping |
| DIRTY VERB | Dirty Ambient Hall i Distorted Vibroverb: drive u petlji, warp, width, modulacija |
| SHIMMER | pitch-shift u povratnoj petlji (+12, +7, +19, +24, −12, +5), do 60 s decay |

**Tempo sync:** kad je SYNC upaljen, TIME / PREDELAY / DELAY knob bira notnu vrijednost (1/64 … 1/1, triole, tačkaste).
Tempo dolazi iz DAW-a; u standalone modu iz MIDI clocka (bez clocka 120 BPM).
**MIDI learn:** desni klik na bilo koji knob ili prekidač (obje strane) → MIDI Learn → pomjeri kontroler.
Mapiranja se čuvaju u projektu.

Testovi: `tests/fx_test.cpp` (RT60, stabilnost na ekstremnim postavkama, tačnost tempo synca, CPU).

## GUI

U gornjoj traci lijevo: logo **fiftyONE³** (providna pozadina, `assets/`), pa natpis LIBELLA.
Dvije strane: **SYNTH** i **EFFECTS** (tabovi u gornjoj traci, desno od displeja preseta).
Antracit panel po rasporedu originala (Poly-Mod, LFO, Wheel-Mod, Osc A/B, Mixer, Filter, Amp) plus LIBELLA
sekcije (Voice, Character, Master). Amber LED prekidači, programator sa listom preseta (klik na displej),
◀ ▶ za listanje, Pedal mod, veličina 50 / 75 / 100 / 125 / 150 % (pamti se u projektu).
Dupli klik na knob vraća podrazumijevanu vrijednost.

Raspored je u `Source/gui/PanelLayout.h`. Iz iste tabele crtaju i JUCE editor i preview:
`python3 tools/render_gui_preview.py gui.png "Libella" 2.0` (treba `rsvg-convert`).

## Preset "Libella"

Topli, tamni sint za akorde, po boji iz uvoda *Everything in Its Right Place*: jedan filtrirani saw
uz šuplji pulse, zatvoren filter sa keyboard trackingom, udvostručen lijevo/desno. Dinamika kao Rhodes:

- tiho: mekano i tamno, unutrašnje note akorda se čuju
- jako: jasniji napad, više sjaja, malo prljavštine i trag zvona, pa se ton zatamni
- kratak release, pa se promjene akorda čuju čisto
- mod wheel: blagi vibrato. Detune (OSC B Fine) i Lo-Fi su odvojene kontrole.

Delay i reverb (room / hall) dolaze sa master efektima u koraku 3.

## Instaleri (macOS / Windows / Linux)

Svaki push na GitHub pokreće **GitHub Actions** (`.github/workflows/build.yml`), koji na tri prave mašine
builda plugin, pokreće DSP testove i pravi instalere:

| Platforma | Fajl | Šta instalira |
|---|---|---|
| macOS (Apple Silicon) | `Libella-<ver>-macOS-arm64.pkg` | AU, VST3, Standalone app (bira se u "Customize") |
| Windows 10/11 x64 | `Libella-<ver>-Windows-x64-Setup.exe` | VST3 (`C:\Program Files\Common Files\VST3`), Standalone |
| Linux x86_64 | `libella_<ver>_amd64.deb` / `Libella-<ver>-Linux-x86_64.tar.gz` | VST3, LV2, Standalone |

Preuzimanje: GitHub → **Actions** → zadnji run → **Artifacts**. Tag `v0.5.1` (npr.) automatski pravi **Release** sa sva tri instalera.

**Napomena o potpisivanju:** bez Apple Developer ID-a macOS paket je ad-hoc potpisan — pri prvom otvaranju:
desni klik → *Open*, ili *System Settings → Privacy & Security → Open Anyway*. Windows može prikazati SmartScreen
(*More info → Run anyway*). Za potpisane i notarizovane buildove dodaj secrets opisane u `packaging/macos/build_pkg.sh`.

Lokalni build jednom komandom: `scripts/build-macos.sh`, `scripts/build-linux.sh`, `scripts\build-windows.ps1`.

## Build na Mac-u (M čip)

Potrebno: Xcode (iz App Store-a) i CMake (`brew install cmake`).

```bash
cd LIBELLA
cmake -B build -G Xcode                 # JUCE 8 se sam preuzme
cmake --build build --config Release
```

Plugini se automatski kopiraju u:
- `~/Library/Audio/Plug-Ins/Components/Libella.component` (AU)
- `~/Library/Audio/Plug-Ins/VST3/Libella.vst3`
- Standalone: `build/Libella_artefacts/Release/Standalone/Libella.app`

Provjera AU: `auval -v aumu Lbl1 Lbla`

Universal build (i za Intel Mac): `cmake -B build -G Xcode -DLIBELLA_UNIVERSAL=ON`
Ako već imaš JUCE lokalno: `-DJUCE_DIR=/putanja/do/JUCE`

## DSP test bez DAW-a

```bash
cmake --build build --target libella_render --config Release
cd build && ./Release/libella_render     # (Ninja/Make: ./libella_render)
```
Renderuje demo WAV fajlove u `out/` i ispisuje vršni nivo, NaN provjeru i CPU.

## Struktura

```
Source/dsp/Params.h        tabela svih parametara (jedan izvor istine: engine, plugin, preseti)
Source/dsp/Oscillator.h    PolyBLEP oscilator sa hard sync-om
Source/dsp/LadderFilter.h  Rev3 / Rev1-2 filter
Source/dsp/Envelope.h      analogni ADSR
Source/dsp/Decimator.h     2x→1x eliptični IIR (bez latencije)
Source/dsp/SynthEngine.*   glasovi, modulacije, dodjela glasova, unison, double
Source/dsp/Presets.h       fabrički preseti (Libella, Init)
Source/PluginProcessor.*   JUCE omotač, MIDI, clock, stanje
Source/PluginEditor.*      panel (JUCE)
Source/gui/                raspored panela + look & feel
tools/                     generator preseta, GUI preview
tests/render.cpp           offline testovi i demo renderi
```

## Sljedeći koraci
2. ✅ Preseti · scale mode (mikrotonalno štimovanje) dolazi kasnije
3. ✅ Master efekti: 3 reverba, 2 delaya, saturacija, sync na tempo, MIDI learn
4. ✅ Antracit panel
5. ✅ Libella preset (dalje fino podešavanje po sluhu)
